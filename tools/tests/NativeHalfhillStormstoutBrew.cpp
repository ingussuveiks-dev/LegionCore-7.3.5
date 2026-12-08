#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "AreaTriggerData.h"
#include "GameObjectModel.h"
#include "InstanceSaveMgr.h"
#include "LFGMgr.h"
#include "MapInstanced.h"
#include "LootPackets.h"
#include "QuestPackets.h"
#include "../../src/server/scripts/Pandaria/StormstoutBrewery/stormstout_brewery.h"

void AddSC_boss_hoptallus();
void AddSC_boss_yan_zhu();
void AddSC_instance_stormstout_brewery();

namespace
{
constexpr uint32 Measurement = 33024;
constexpr uint32 Brew = 103651;
constexpr uint32 Sources[] = {59518, 59519, 59520, 59521, 59522, 66413};
constexpr uint32 Brewery = 961;
constexpr uint32 UncleGao = 59074;
Position const RoomEntrance{-688.f, 1187.f, 166.797f};

void LoadBrew(std::string const& migration, bool checkWaves)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(33022,33024,33026)");
    ShadowWorldTable("quest_template_addon", "ID IN(33022,33024,33026)");
    ShadowWorldTable("quest_objectives", "QuestID IN(33022,33024,33026)");
    ShadowWorldTable("creature_loot_template", checkWaves ?
        "Entry IN(56717,59479,59518,59519,59520,59521,59522,66413)" :
        "Item=103651 AND Entry IN(59479,59518,59519,59520,59521,59522,66413)");
    if (checkWaves)
    {
        ShadowWorldTable("instance_template", "map=961");
        ShadowWorldTable("instance_encounters", "creditEntry IN(56637,56717,59479)");
        ShadowWorldTable("creature", "map=961 AND id IN(56717,59074,59479,59518,59519,59520,59521,59522,66413)");
        ShadowWorldTable("gameobject", "(map=961 AND id IN(211126,211135,211136,211137)) OR (map=870 AND guid=76023)");
        ShadowWorldTable("gameobject_template", "entry IN(211126,211135,211136,211137,214058)");
    }
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "NativeHalfhillCartQuests.inc"
        " WHERE ID IN(33022,33024,33026) ORDER BY ID"
        , 3);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadCreatureScalingData();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellPrcoCheck();
    sWorld->setRate(RATE_DROP_ITEM_NORMAL, 1.f);
    auto const lootRows = (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    Require(checkWaves ? LootTemplates_Creature.GetLootFor(NPC_HOPTALLUS) && LootTemplates_Creature.GetLootFor(NPC_YAN_ZHU) : lootRows == 7,
        "The original alemental and dungeon boss loot must load");
    if (checkWaves)
    {
        sObjectMgr->LoadEquipmentTemplates();
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 201031);
        ObjectAccessor::SetGuidSize(HighGuid::GameObject, 76024);
        sObjectMgr->LoadCreatures();
        sObjectMgr->LoadGameObjectTemplate();
        sObjectMgr->LoadGameobjects();
        sObjectMgr->LoadInstanceTemplate();
        sAreaTriggerDataStore->LoadAreaTriggerTeleports();
        sLFGMgr->LoadLFGDungeons();
        sObjectMgr->LoadInstanceEncounters();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_boss_hoptallus();
        AddSC_boss_yan_zhu();
        AddSC_instance_stormstout_brewery();
        sScriptMgr->SwapScriptContext(true);
        LoadGameObjectModelList(sWorld->GetDataPath());
    }
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Brewery,{}}, {870,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Brewery,{}}, {870,{}}});
}

uint32 TakeBrew(LootPlayer& cook, Creature& victim)
{
    Require(victim.isDead(false), "Alemental loot was queried before the actual kill");

    uint32 const before = cook.GetItemCount(Brew);
    auto personal = cook.personalLoot.find(victim.GetGUID());
    // Legion dungeon corpses can have ordinary personal loot and an independent quest loot view.
    for (Loot* loot : {&victim.loot, personal == cook.personalLoot.end() ? nullptr : &personal->second})
        if (loot)
            for (uint32 slot = 0; slot < loot->GetMaxSlotInLootFor(&cook); ++slot)
                if (auto const* item = loot->LootItemInSlot(slot, &cook); item && item->item.ItemID == Brew)
                {
                    cook.StoreLootItem(slot, loot);
                    Require(cook.GetItemCount(Brew) == before + 1, "The native corpse did not supply exactly one quest beer");
                    cook.StoreLootItem(slot, loot);
                    Require(cook.GetItemCount(Brew) == before + 1, "Repeated receipt of the same loot slot duplicated brew");
                    break;
                }
    cook.personalLoot.erase(victim.GetGUID());
    return cook.GetItemCount(Brew) - before;
}

void KillInBrewery(LootPlayer& cook, Creature& victim, Unit& killer)
{
    victim.LowerPlayerDamageReq(uint32(victim.GetMaxHealth()));
    victim.SetLootRecipient(&cook);
    killer.Kill(&victim, false);
}

uint32 TakeFromCorpse(LootPlayer& cook, Unit& killer, uint32 entry)
{
    static uint32 lowGuid = 43000;
    Actor victim(cook.GetMap(), entry, ++lowGuid, cook.GetPosition());
    Require(cook.GetMap()->AddToMap(static_cast<Creature*>(&victim)), "An original alemental template could not enter the instance");
    KillInBrewery(cook, victim, killer);
    return TakeBrew(cook, victim);
}

void CheckBrew(Difficulty difficulty, uint8 race, bool fixed)
{
    MapInstanced parent(961, 300);
    InstanceMap map(961, 300, 33024 + difficulty, difficulty, &parent);
    LootPlayer cook(KeepSession(map, "Brewery cook"), map, 33024 + difficulty, {-671.63f, 1126.3f, 166.816f});
    PrepareVisitor(cook, race);
    cook.SetLevel(90);
    cook.SetSkill(SKILL_COOKING, 1, 600, 600);
    for (uint32 entry : Sources)
        Require(!TakeFromCorpse(cook, cook, entry), "An inactive character received quest-only brew");

    cook.SetRewardedQuest(33022);
    auto const* quest = sQuestDataStore->GetQuestTemplate(Measurement);
    Require(cook.CanTakeQuest(quest, false), "The matching Halfhill introduction did not enable the brew quest");
    cook.AddQuestAndCheckCompletion(quest, nullptr);
    if (!fixed)
    {
        auto rows = WorldDatabase.Query("SELECT COUNT(*) FROM creature_loot_template WHERE Item=103651 AND Entry<>59479 AND Chance<10");
        Require(rows && rows->Fetch()[0].GetUInt32() == 6 && !quest->ItemDrop[0], "The original chance and cleanup defects did not reproduce");
        std::cout << "BASELINE six ordinary alementals had chances under 10 percent and the quest had no abandonment cleanup\n";
        return;
    }

    LootPet pet(cook, map);
    for (uint32 kill = 0; kill < 20; ++kill)
    {
        Unit& killer = kill % 2 ? static_cast<Unit&>(pet) : static_cast<Unit&>(cook);
        Require(TakeFromCorpse(cook, killer, Sources[kill % std::size(Sources)]) == 1, "An eligible ordinary alemental corpse omitted the quest beer");
        Require(cook.GetQuestObjectiveData(Measurement, Brew) == int32(kill + 1), "Loot did not update the actual brew objective");
    }
    Require(!TakeFromCorpse(cook, cook, Sources[0]) && cook.GetQuestStatus(Measurement) == QUEST_STATUS_INCOMPLETE &&
        !cook.CanRewardQuest(quest, false), "Brew alone completed the quest or exceeded its unique item count");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = cook.FindQuestSlot(Measurement);
    cook.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(cook.GetQuestStatus(Measurement) == QUEST_STATUS_NONE && !cook.GetItemCount(Brew),
        "Native abandonment retained the original quest brew");
    Require(!TakeFromCorpse(cook, cook, Sources[0]), "A cancelled quest still received beer");
    cook.AddQuestAndCheckCompletion(quest, nullptr);
    Require(TakeFromCorpse(cook, pet, Sources[0]) == 1 && cook.GetQuestObjectiveData(Measurement, Brew) == 1,
        "Reacceptance did not restore normal pet-owner loot");
    std::cout << "PASS Brewery difficulty " << uint32(difficulty) << " actual kills, pet ownership, twenty Sloshes of Brew and cancellation\n";
}

struct BreweryMembership
{
    BreweryMembership(LootPlayer& cook, InstanceMap& map) : Cook(cook), Dungeon(map) { Cook.GetMapRef().link(&map, &cook); }
    ~BreweryMembership()
    {
        Cook.UnbindInstance(Dungeon.GetId(), Dungeon.GetDifficultyID(), true);
        Cook.GetMapRef().unlink();
    }
    LootPlayer& Cook;
    InstanceMap& Dungeon;
};

struct BreweryParty
{
    BreweryParty(Player& cook, Player& companion) : Participants{&cook, &companion}
    {
        Party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(cook.GetGUIDLow(), 0);
        Party.SetLootMethod(PERSONAL_LOOT);
        for (auto* player : Participants)
        {
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(Party.GetMemberSlots()).push_back(slot);
            player->SetGroup(&Party, 0);
        }
        sGroupMgr->AddGroup(&Party);
    }

    ~BreweryParty()
    {
        for (auto* player : Participants)
            player->SetGroup(nullptr);
        sGroupMgr->RemoveGroup(&Party);
    }

    Group Party;
    std::array<Player*, 2> Participants;
};

void Relocate(LootPlayer& cook, Position const& point)
{
    cook.GetMap()->PlayerRelocation(&cook, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ(), point.GetOrientation());
}

std::vector<Creature*> FindBrewAdds(LootPlayer& cook, bool summoned)
{
    std::list<Creature*> nearby;
    for (uint32 entry : Sources)
        cook.GetCreatureListWithEntryInGridAppend(nearby, entry, 100.f);

    std::vector<Creature*> adds;
    for (Creature* creature : nearby)
        if (creature->IsAlive() && creature->IsInWorld() && creature->isSummon() == summoned)
            adds.push_back(creature);
    return adds;
}

void CheckSavedTastingRoom(Difficulty difficulty, uint8 race, std::string const& data)
{
    MapInstanced parent(Brewery, 300);
    InstanceMap map(Brewery, 300, 33424 + difficulty, difficulty, &parent);
    map.CreateInstanceData(nullptr);
    auto* instance = map.GetInstanceScript();
    Require(instance, "The reloaded tasting room had no instance script");
    instance->Load(data.c_str());
    map.LoadGrid(RoomEntrance.GetPositionX(), RoomEntrance.GetPositionY());
    LootPlayer visitor(KeepSession(map, "Reloaded tasting room visitor"), map, 33424 + difficulty, RoomEntrance);
    BreweryMembership membership(visitor, map);
    PrepareVisitor(visitor, race);
    auto* boss = map.GetCreature(instance->GetGuidData(NPC_YAN_ZHU));
    Require(boss && boss->GetDBTableGUIDLow() == 201030 && visitor.canSeeOrDetect(boss) &&
        !boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE), "Saved tasting waves did not preserve the boss unlock");
    instance->Update(30000);
    Require(FindBrewAdds(visitor, true).empty(), "Opening an existing cleared room duplicated an alemental wave");
}

void CheckTastingRoom(Difficulty difficulty, uint8 race, bool restored)
{
    MapInstanced parent(Brewery, 300);
    InstanceMap map(Brewery, 300, 33324 + difficulty, difficulty, &parent);
    auto* save = sInstanceSaveMgr->AddInstanceSave(Brewery, map.GetInstanceId(), difficulty, 0, {}, 0, true, true);
    Require(save, "The tasting room needs the standard instance save");
    map.CreateInstanceData(nullptr);
    auto* instance = map.GetInstanceScript();
    Require(instance, "The original Brewery instance script did not load");
    map.LoadGrid(RoomEntrance.GetPositionX(), RoomEntrance.GetPositionY());
    LootPlayer cook(KeepSession(map, "Tasting room cook"), map, 33324 + difficulty, RoomEntrance);
    BreweryMembership membership(cook, map);
    PrepareVisitor(cook, race);
    cook.SetLevel(90);
    cook.SetSkill(SKILL_COOKING, 1, 600, 600);
    cook.SetRewardedQuest(33022);
    auto const* quest = sQuestDataStore->GetQuestTemplate(Measurement);
    Require(cook.CanTakeQuest(quest, false), "The tasting room visitor could not accept the brew quest");
    cook.AddQuestAndCheckCompletion(quest, nullptr);

    auto tick = [&](uint32 seconds)
    {
        for (uint32 i = 0; i < seconds; ++i)
        {
            instance->Update(1000);
            map.RemoveAllObjectsInRemoveList();
        }
    };
    auto* gao = cook.FindNearestCreature(UncleGao, 40.f);
    auto* boss = map.GetCreature(instance->GetGuidData(NPC_YAN_ZHU));
    Require(gao && gao->GetDBTableGUIDLow() == 198590 && boss && boss->GetDBTableGUIDLow() == 201030,
        "Original Uncle Gao and Yan-Zhu did not load");
    tick(12);
    Require(FindBrewAdds(cook, true).empty(), "The tasting room started before the real Hoptallus kill");
    if (restored)
        Require(!cook.canSeeOrDetect(boss) && boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE),
            "Yan-Zhu could be approached before the original waves");

    Relocate(cook, {-693.672f, 1249.14f, 162.794f});
    auto* hoptallus = cook.FindNearestCreature(NPC_HOPTALLUS, 15.f);
    Require(hoptallus && hoptallus->GetDBTableGUIDLow() == 201029, "The original Hoptallus did not load");
    KillInBrewery(cook, *hoptallus, cook);
    Require(instance->GetBossState(DATA_HOPTALLUS) == DONE && (instance->GetCompletedEncounterMask() & (1u << 1)),
        "Hoptallus's real death failed to mark the original dungeon encounter");
    Relocate(cook, RoomEntrance);
    tick(12);
    if (!restored)
    {
        Require(FindBrewAdds(cook, true).empty() && FindBrewAdds(cook, false).size() == 7 && cook.canSeeOrDetect(boss),
            "Original no-wave tasting room did not reproduce");
        std::cout << "BASELINE seven original static alementals and no tasting waves after Hoptallus\n";
        return;
    }

    auto adds = FindBrewAdds(cook, false);
    Require(adds.size() == 7, "The original alemental approach was altered");
    LootPlayer companion(KeepSession(map, "Tasting room companion"), map, 33524 + difficulty, RoomEntrance);
    BreweryMembership companionMembership(companion, map);
    PrepareVisitor(companion, race);
    companion.SetLevel(90);
    companion.SetSkill(SKILL_COOKING, 1, 600, 600);
    companion.SetRewardedQuest(33022);
    Require(companion.CanTakeQuest(quest, false), "A qualified companion could not accept the brew quest");
    companion.AddQuestAndCheckCompletion(quest, nullptr);
    BreweryParty party(cook, companion);
    for (Creature* creature : adds)
    {
        Relocate(cook, creature->GetPosition());
        Relocate(companion, creature->GetPosition());
        KillInBrewery(cook, *creature, cook);
        Require(TakeBrew(cook, *creature) == 1, "An original static alemental did not supply a slosh of brew");
        Require(TakeBrew(companion, *creature) == 1, "A qualified companion did not get independent quest loot");
    }
    Relocate(cook, RoomEntrance);
    Relocate(companion, RoomEntrance);
    LootPet pet(cook, map);
    constexpr uint32 Entries[] = {59518, 66413, 59520};
    constexpr std::size_t Counts[] = {2, 9, 4};
    for (std::size_t stage = 0; stage < std::size(Counts); ++stage)
    {
        tick(12);
        adds = FindBrewAdds(cook, true);
        Require(adds.size() == Counts[stage], "A tasting wave had the wrong number of actors");
        for (Creature* creature : adds)
        {
            Require(creature->GetEntry() == Entries[stage] && creature->ToTempSummon()->GetSummonerGUID() == gao->GetGUID(),
                "A tasting wave did not use the authentic alemental and Uncle Gao");
            float const floor = creature->GetHeight(creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ() + 1.f, true, 4.f);
            Require(std::abs(floor - creature->GetPositionZ()) < 1.f, "An original tasting wave position was not on the native room floor");
        }

        if (stage == 0)
        {
            Creature* killed = adds.front();
            ObjectGuid const abandoned = adds.back()->GetGUID();
            Relocate(cook, killed->GetPosition());
            Relocate(companion, killed->GetPosition());
            KillInBrewery(cook, *killed, cook);
            Require(TakeBrew(cook, *killed) == 1 && TakeBrew(companion, *killed) == 1 && !cook.canSeeOrDetect(boss),
                "Partial wave failed to grant individual loot or revealed Yan-Zhu");
            Relocate(cook, {-699.909f, 1153.52f, 141.512f});
            Relocate(companion, cook.GetPosition());
            tick(12);
            Require(!map.GetCreature(abandoned), "Leaving the tasting room left a live wave actor behind");
            Relocate(cook, RoomEntrance);
            Relocate(companion, RoomEntrance);
            tick(12);
            adds = FindBrewAdds(cook, true);
            Require(adds.size() == 1 && adds.front()->GetEntry() == Entries[stage] && adds.front()->GetGUID() != abandoned,
                "Retrying a partly defeated tasting wave repeated a kill or skipped its remaining actor");
        }

        for (Creature* creature : adds)
        {
            Relocate(cook, creature->GetPosition());
            Relocate(companion, creature->GetPosition());
            uint32 const before = cook.GetItemCount(Brew);
            Unit& killer = difficulty == DIFFICULTY_HEROIC ? static_cast<Unit&>(pet) : static_cast<Unit&>(cook);
            KillInBrewery(cook, *creature, killer);
            Require(TakeBrew(cook, *creature) == uint32(before < 20), "A real tasting wave corpse did not respect native brew loot");
            Require(TakeBrew(companion, *creature) == uint32(before < 20), "A tasting wave withheld individual group loot");
        }
        Relocate(cook, RoomEntrance);
        Relocate(companion, RoomEntrance);
        Require(save->GetData() == instance->GetSaveData(), "The last actual death did not save its completed wave");
    }

    Require(cook.GetQuestObjectiveData(Measurement, Brew) == 20 && !cook.CanRewardQuest(quest, false),
        "A single visit did not provide twenty sloshes or bypassed the separately required cart");
    tick(15);
    Require(FindBrewAdds(cook, true).empty() && cook.canSeeOrDetect(boss) && !boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE),
        "Final wave did not unlock the original Yan-Zhu or spawned duplicate adds");
    Require(companion.GetQuestObjectiveData(Measurement, Brew) == 20, "The nearby group member could not finish in one run");
    CheckSavedTastingRoom(difficulty, race, save->GetData());
    Relocate(cook, boss->GetPosition());
    KillInBrewery(cook, *boss, cook);
    Require(instance->GetBossState(DATA_YAN_ZHU) == DONE && (instance->GetCompletedEncounterMask() & (1u << 2)),
        "The original boss could not complete its native encounter after the tasting waves");
    std::cout << "PASS Brewery difficulty " << uint32(difficulty) << " actual Hoptallus, three tasting waves, twenty beers and Yan-Zhu\n";
}

void CheckBrewery()
{
    auto const migration = sConfigMgr->GetStringDefault("HalfhillBrew.Migration", "");
    auto const waves = sConfigMgr->GetStringDefault("HalfhillBrew.Waves", "");
    LoadBrew(migration, !waves.empty());
    if (!waves.empty())
    {
        CheckTastingRoom(DIFFICULTY_NORMAL, RACE_HUMAN, waves == "Fixed");
        if (waves == "Fixed")
            CheckTastingRoom(DIFFICULTY_HEROIC, RACE_ORC, true);
        return;
    }
    CheckBrew(DIFFICULTY_NORMAL, RACE_HUMAN, !migration.empty());
    if (!migration.empty())
        CheckBrew(DIFFICULTY_HEROIC, RACE_ORC, true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBrewery, false); }
