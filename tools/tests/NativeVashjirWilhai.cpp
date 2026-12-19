#define LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "NativeVashjirDesperatePlan.cpp"
#undef LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "GroupMgr.h"
#include "VashjirWilhai.h"

void AddSC_SmartScripts();
void AddSC_vashjir_wilhai();

namespace
{
namespace WilhaiQuest = VashjirWilhai;
constexpr uint32 TotemItem = 57409;
constexpr uint32 TotemEntry = 42394;
constexpr uint32 SummonTotem = 79127;

void LoadWilhai(char const* migration)
{
    std::string const quests = "(26056,26057,26065)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(158946,158990,162890) OR guid BETWEEN 158993 AND 158999");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(41641,41642,42395)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(79127,79139)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon SELECT * FROM legion_world.creature_template_addon WHERE entry IN(41640,41641,41642,42394,42395)");
    for (auto const* table : {"creature", "creature_template", "smart_scripts", "spell_script_names"})
    {
        auto shadow = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
        Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
            "The free Wil'hai migration must use connection-local placements, types and scripts");
    }
    WorldDatabase.DirectExecute("ALTER TABLE smart_scripts ADD PRIMARY KEY(entryorguid,source_type,id,link)");
    if (migration && *migration)
        ApplyRescueMigration(migration);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(query.c_str(), 3);
    auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(WilhaiQuest::QuestId));
    auto provided = WorldDatabase.Query("SELECT ProvidedItemCount FROM quest_template_addon WHERE ID=26065");
    Require(provided && quest->SourceItemId == TotemItem, "The original Valoren source item is missing");
    quest->SourceItemIdCount = provided->Fetch()[0].GetUInt32();
    auto branches = WorldDatabase.Query("SELECT ID FROM quest_template_addon WHERE ID IN(26056,26057) AND NextQuestID=26065");
    Require(branches && branches->GetRowCount() == 2, "The native reverse quest chain links are missing");
    do
        quest->prevQuests.push_back(branches->Fetch()[0].GetInt32());
    while (branches->NextRow());

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    if (migration && *migration)
        sScriptDataStore->LoadSpellScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatureTemplateAddons();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    loaded.clear();
    LootTemplates_Reference.LoadAndCollectLootIds(loaded);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    if (migration && *migration)
        AddSC_vashjir_wilhai();
    sScriptMgr->SwapScriptContext(true);
}

void AdvanceActors(LootPlayer& player, Creature& shark, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        if (shark.IsInWorld())
            shark.Update(100);
        auto const summons = *player.GetSummonList(TotemEntry);
        for (auto const& guid : summons)
            if (auto* totem = player.GetMap()->GetCreature(guid))
                totem->Update(100);
        player.GetMap()->MoveAllCreaturesInMoveList();
    }
}

void UseTotem(LootPlayer& player, Creature& target)
{
    auto* item = player.GetItemByEntry(TotemItem);
    Require(item && item->IsInWorld(), "The native totem is absent from the carried inventory");
    Position position = target.GetPosition();
    position.m_positionZ += 2.f;
    Move(player, position);
    player.RemoveSpellCooldown(SummonTotem);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(SummonTotem));
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = SummonTotem;
    std::cout << "POINT totem cast request: area=" << player.GetAreaId() << " combat=" << player.isInCombat()
        << " usable in combat=" << sSpellMgr->GetSpellInfo(SummonTotem)->CanBeUsedInCombat()
        << " item in use=" << item->IsInUse() << " cooldown=" << player.HasSpellCooldown(SummonTotem)
        << " LOS=" << player.IsWithinLOSInMap(&target) << '\n';
    player.GetSession()->HandleUseItemOpcode(use);
    std::cout << "POINT native totem casting=" << bool(player.GetCurrentSpell(CURRENT_GENERIC_SPELL)) << '\n';
}

void KillTentacle(LootPlayer& player, Creature& target, bool pet)
{
    auto strike = [&target](Unit& killer)
    {
        double const damage = std::ceil(double(target.GetHealth(&killer)) * target.GetHealthMultiplierForTarget(&killer)) + 1.0;
        Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "A tentacle had invalid scaling");
        killer.DealDamage(&target, uint32(damage));
    };
    if (pet)
    {
        CollectionPet ownerPet(player, *player.GetMap());
        ownerPet.Relocate(target.GetPosition());
        strike(ownerPet);
    }
    else
        strike(player);
    player.Unit::Update(200);
    Require(target.getDeathState() == CORPSE, "An actual scaled final blow did not leave the tentacle corpse");
}

void CheckWilhai()
{
    auto const* migration = std::getenv("LEGION_VASHJIR_WILHAI_MIGRATION");
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    bool const fixed = migration && *migration;
    LoadWilhai(migration);
    constexpr uint32 quest = WilhaiQuest::QuestId;
    uint32 const breadcrumb = horde ? 26057 : 26056;
    auto const race = horde ? RACE_ORC : RACE_HUMAN;
    auto const* info = sQuestDataStore->GetQuestTemplate(quest);
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto& officer = horde ? Actor(map, 41636, 158990) : Actor(map, 41598, 158946);
    auto& valer = Actor(map, 41640, 162890);
    auto& shark = Actor(map, WilhaiQuest::Wilhai, WilhaiQuest::WilhaiSpawn);
    LootPlayer player(KeepSession(map, "Vashj'ir Wil'hai visitor"), map, 6601996, valer.GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(82);
    Accept(player, valer, quest);
    Require(!player.IsActiveQuest(quest), "Valoren offered Free Wil'hai before The Wavespeaker was rewarded");
    Move(player, officer.GetPosition());
    Accept(player, officer, breadcrumb);
    Require(player.IsActiveQuest(breadcrumb), "The original faction officer lost The Wavespeaker");
    Move(player, valer.GetPosition());
    Reward(player, valer, breadcrumb);
    Require(player.GetQuestRewardStatus(breadcrumb), "The original Wavespeaker did not accept the real breadcrumb reward");
    Accept(player, valer, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(TotemItem),
        "The original Valoren did not offer Free Wil'hai with its actual quest item");

    if (!fixed)
    {
        Move(player, shark.GetPosition());
        AdvanceActors(player, shark, 7000);
        Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(quest, WilhaiQuest::Wilhai) == 1,
            "The original untethered five-second release credit did not reproduce");
        player.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL original idle Wil'hai granted his objective without use or combat\n";
        return;
    }

    auto actors = WorldDatabase.Query("SELECT guid FROM creature WHERE map=0 AND areaId=5102 AND id=41641 ORDER BY guid");
    Require(actors && actors->GetRowCount() == 3, "The production migration did not restore three distinct tentacles");
    Position const captivePosition = shark.GetPosition();
    Require(map.getLiquidStatus(captivePosition.m_positionX, captivePosition.m_positionY, captivePosition.m_positionZ, MAP_ALL_LIQUIDS) & LIQUID_MAP_UNDER_WATER,
        "The restored shark position was not actually underwater");
    Move(player, shark.GetPosition());
    AdvanceActors(player, shark, 7000);
    Require(shark.HasAura(78326) && !player.GetQuestObjectiveData(quest, WilhaiQuest::Wilhai), "An idle player freed the trapped shark");
    player.KilledMonsterCredit(WilhaiQuest::Wilhai, shark.GetGUID());
    Move(player, valer.GetPosition());
    Reward(player, valer, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(quest, WilhaiQuest::Wilhai),
        "The legacy timer's objective could still be used to claim the reward");

    auto& first = Actor(map, WilhaiQuest::Tentacle, WilhaiQuest::TentacleSpawns.front());
    UseTotem(player, first);
    Require(player.GetCurrentSpell(CURRENT_GENERIC_SPELL), "The genuine totem item did not start its native cast");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    AdvanceActors(player, shark, 4500);
    Require(first.GetEntry() == WilhaiQuest::Tentacle && !Owned(player, TotemEntry) && !player.HasItemCount(TotemItem),
        "The cancelled native cast published or transformed an actor");
    Move(player, valer.GetPosition());
    Accept(player, valer, quest);

    LootPlayer companion(KeepSession(map, "Vashj'ir Wil'hai group member"), map, 6601997, valer.GetPosition());
    PrepareVisitor(companion, race);
    companion.SetLevel(82);
    companion.SetRewardedQuest(breadcrumb);
    Accept(companion, valer, quest);
    Require(companion.IsActiveQuest(quest), "The nearby group member could not take the legitimate quest");
    auto removeGroup = [&player, &companion](Group* group)
    {
        player.SetGroup(nullptr);
        companion.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(group);
        delete group;
    };
    std::unique_ptr<Group, decltype(removeGroup)> group(new Group(), removeGroup);
    (*group).*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(quest, 0);
    for (auto* member : {&player, &companion})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group->GetMemberSlots()).push_back(slot);
        member->SetGroup(group.get(), 0);
    }
    sGroupMgr->AddGroup(group.get());

    uint32 mask = 0;
    for (auto guid : WilhaiQuest::TentacleSpawns)
    {
        auto& target = Actor(map, WilhaiQuest::Tentacle, guid);
        bool const firstTentacle = !mask;
        Move(companion, target.GetPosition());
        if (firstTentacle)
        {
            Move(player, target.GetPosition());
            KillTentacle(player, target, false);
            Require(!player.getQuestStatus(quest)->SavedScriptData, "A full-size tentacle death counted without Shrinkage");
            target.Respawn(true, 0);
            target.Respawn(false, 0);
            target.Update(200);
            Require(target.IsAlive(), "The original tentacle did not respawn normally");
        }
        UseTotem(player, target);
        AdvanceActors(player, shark, 4500);
        Creature const* totem = nullptr;
        for (auto const& summon : *player.GetSummonList(TotemEntry))
            if (auto* candidate = map.GetCreature(summon); candidate && candidate->IsAlive())
            {
                std::cout << "POINT authored totem " << candidate->GetGUID().ToString() << " area=" << candidate->GetAreaId()
                    << " x=" << candidate->GetPositionX() << " y=" << candidate->GetPositionY() << " z=" << candidate->GetPositionZ()
                    << " LOS=" << candidate->IsWithinLOSInMap(&target) << '\n';
                if (!totem || candidate->GetExactDist(&target) < totem->GetExactDist(&target))
                    totem = candidate;
            }
        std::cout << "POINT totem=" << (totem ? totem->GetGUID().ToString() : "missing") << " tentacle=" << target.GetEntry()
            << " native area=" << target.GetAreaId() << " separation=" << (totem ? totem->GetExactDist(&target) : -1.f) << '\n';
        Require(totem && totem->HasQuestObjectScope() && target.GetEntry() == WilhaiQuest::Shrunken,
            "A genuine cast did not publish the owned totem and transform the authored tentacle");
        KillTentacle(player, target, mask != 0);
        companion.Unit::Update(200);
        mask |= WilhaiQuest::TentacleBit(guid);
        Require(player.getQuestStatus(quest)->SavedScriptData == mask && companion.getQuestStatus(quest)->SavedScriptData == mask,
            "The actual player, pet or group kill did not record this distinct tentacle");
        Require(!player.GetQuestObjectiveData(quest, WilhaiQuest::Wilhai), "A tentacle death awarded credit before the real escape movement ended");
        if (firstTentacle)
        {
            target.Respawn(true, 0);
            target.Respawn(false, 0);
            target.Update(200);
            Require(target.IsAlive() && target.GetEntry() == WilhaiQuest::Tentacle, "A shrunken death did not restore the full-size respawn");
            UseTotem(player, target);
            AdvanceActors(player, shark, 4500);
            Require(target.GetEntry() == WilhaiQuest::Shrunken, "The new tentacle life could not be shrunk again");
            KillTentacle(player, target, true);
            companion.Unit::Update(200);
            Require(player.getQuestStatus(quest)->SavedScriptData == mask && companion.getQuestStatus(quest)->SavedScriptData == mask,
                "A second death of the same tentacle counted as another of the three positions");
        }
    }

    for (uint32 elapsed = 0; elapsed < 18000 && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE; elapsed += 100)
        AdvanceActors(player, shark, 100);
    std::cout << "POINT Wil'hai escape distance=" << shark.GetExactDist(&captivePosition)
        << " player status=" << uint32(player.GetQuestStatus(quest)) << " group status=" << uint32(companion.GetQuestStatus(quest))
        << " objective=" << player.GetQuestObjectiveData(quest, WilhaiQuest::Wilhai) << '\n';
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && companion.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(quest, WilhaiQuest::Wilhai) == 1 && player.CanRewardQuest(info, false) &&
        shark.GetExactDist(&captivePosition) > 40.f,
        "The genuine escape movement did not release the objective to both eligible players");
    Move(player, valer.GetPosition());
    Reward(player, valer, quest);
    Require(player.GetQuestRewardStatus(quest) && !player.HasItemCount(TotemItem), "Valoren did not take the item and grant the original reward");
    group.reset();
    companion.GetSession()->SetPlayer(nullptr);
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS faction Wavespeaker breadcrumb, real totem, abandon, three distinct shrunken kills, respawn, player and pet and group, actual escape and Valoren reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckWilhai, false); }
