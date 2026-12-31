#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY

#include "CreatureAIRegistry.h"
#include "GameObjectModel.h"
#include "LootMgr.h"
#include "LootPackets.h"
#include "QuestPackets.h"
#include "ScriptsData.h"
#include <fstream>

namespace
{
constexpr uint32 PoisonWater = 20440, Winterhoof = 24440, ThunderhornTotem = 24441, Thunderhorn = 24456;
constexpr uint32 VisionPreamble = 24457, RiteOfVision = 20441, WildmaneTotem = 24523, Wildmane = 24524, ThunderBluff = 24550;
constexpr uint32 Caravan = 751, Fizsprocket = 26180;

struct Material
{
    uint32 CreatureEntry;
    uint32 Spawn;
    uint32 Item;
    uint32 Count;
};

constexpr Material WaterMaterials[] = {{2958, 93714, 4758, 6}, {2956, 93379, 4759, 4}};
constexpr Material ThunderhornMaterials[] = {{2959, 93367, 4801, 6}, {3035, 93370, 4802, 6}};
constexpr Material WildmaneMaterials[] = {{2960, 376693, 4803, 4}};
constexpr Material FizsprocketMaterials[] = {{3051, 94638, 4819, 1}};

struct Well
{
    uint32 Quest;
    uint32 Totem;
    uint32 Spell;
    uint32 FocusEntry;
    uint32 FocusSpawn;
    uint32 AuraSpawn;
};

constexpr Well Wells[] = {{Winterhoof, 5411, 4975, 2913, 32659, 32672}, {Thunderhorn, 5415, 4977, 2911, 32604, 32923},
    {Wildmane, 5416, 4978, 2909, 139488, 139489}};

void LoadMulgoreQuestTemplates(std::string const& quests, uint64 count, uint32 maxQuestId = 50000)
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(sql.c_str(), count, maxQuestId);
    auto info = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon");
    Require(bool(info), "The original Mulgore quest addons must load");
    do
    {
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(info->Fetch()[0].GetUInt32()));
        uint32 const flags = quest->SpecialFlags;
        quest->LoadQuestTemplateAddon(info->Fetch());
        quest->SetSpecialFlag(flags);
        if (auto* next = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(std::abs(quest->NextQuestID))))
            next->prevQuests.push_back(quest->NextQuestID < 0 ? -int32(quest->Id) : int32(quest->Id));
    } while (info->NextRow());
}

void LoadMulgoreActors(bool loadConditions = true, uint32 mapId = 1)
{
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPhaseDefinitions();
    if (loadConditions)
        sConditionMgr->LoadConditions();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sObjectMgr->LoadGameObjectTemplate();
    LootIdSet used;
    LootTemplates_Creature.LoadAndCollectLootIds(used);
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);
    AIRegistry::Initialize();

    ObjectAccessor::SetGuidSize(HighGuid::Player, 361499);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 377000);
    HashMapHolder<GameObject>::SetSize(140000);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(377000);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(361220000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe({{mapId, {}}});
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{mapId, {}}});
}

void LoadCleansing(char const* migration)
{
    std::string const quests = "(748,751,756,759,765,20440,20441,24440,24441,24456,24457,24523,24524,24550,26180,24540,48066,48067,48079,49756,46089)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(93755,258052,94350,93809,93714,93379,93367,93370,376693,94638)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(2904,2909,2911,2913,185549)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(139488,139489,32604,32659,32672,32923,46424,46425)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts SELECT * FROM legion_world.event_scripts WHERE id IN(466,467,468)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(215,1638)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup IN(215,1638)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(2958,2956,2959,3035,2960,3051)");
    for (auto const* name : {"quest_template_addon", "gameobject", "event_scripts"})
    {
        auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The fixture needs isolated Mulgore data");
    }
    WorldDatabase.DirectExecute("ALTER TABLE gameobject ADD PRIMARY KEY (guid)");
    if (migration)
    {
        std::ifstream input(migration);
        Require(bool(input), "The staged Mulgore cleansing migration is missing");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    else
    {
        WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=24440 AND PrevQuestID=20440");
        WorldDatabase.DirectExecute("UPDATE gameobject SET spawntimesecs=-1 WHERE guid=139488 AND id=2909 AND spawntimesecs=120");
        WorldDatabase.DirectExecute("UPDATE gameobject SET spawntimesecs=120 WHERE guid IN(32672,32923) AND id=2904 AND spawntimesecs=-120");
        WorldDatabase.DirectExecute("DELETE FROM gameobject WHERE guid=139489 AND id=2904 AND map=1 AND areaId=398");
        WorldDatabase.DirectExecute("UPDATE event_scripts SET datalong=46424 WHERE id=466 AND command=9 AND datalong=32672");
        WorldDatabase.DirectExecute("UPDATE event_scripts SET datalong=46425 WHERE id=467 AND command=9 AND datalong=32923");
        WorldDatabase.DirectExecute("DELETE FROM event_scripts WHERE id=468 AND command=9 AND datalong=139489");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 21);
    LoadMulgoreActors();
    sScriptDataStore->LoadEventScripts();
}

void VisitMulgore(LootPlayer& player, WorldObject& actor)
{
    Move(player, actor.GetNearPosition(1.0f, 0.f));
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

void Abandon(LootPlayer& player, uint32 quest)
{
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!player.IsActiveQuest(quest), "The original Mulgore quest must be abandonable");
}

void KillQuestLootSource(LootPlayer& player, Creature& creature, Unit& killer)
{
    double const health = double(creature.GetHealth(&killer));
    uint32 const damage = uint32(std::ceil(health * std::max(1.0f, creature.GetHealthMultiplierForTarget(&killer)))) + 1;
    killer.DealDamage(&creature, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!creature.IsAlive(), "The original material source must be killed through native damage");
    Advance(player, 200);
}

void TakeQuestCorpseLoot(LootPlayer& player, Creature& creature, uint32 itemId)
{
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = creature.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    auto take = [&](Loot& loot)
    {
        WorldPackets::Loot::LootResponse response;
        loot.BuildLootResponse(response, &player, ALL_PERMISSION);
        for (auto const& item : response.Items)
            if (item.Loot.ItemID == itemId)
            {
                WorldPackets::Loot::AutoStoreLootItem request{WorldPacket(CMSG_LOOT_ITEM)};
                request.Loot.push_back({loot.GetGUID(), item.LootListID});
                player.GetSession()->HandleAutostoreLootItemOpcode(request);
            }
    };
    take(creature.loot);
    if (auto* personal = player.GetPersonalLoot(creature.GetGUID()))
        take(*personal);
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = creature.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void LootMaterial(LootPlayer& player, Map& map, Material const& material, uint32 count, Unit* finisher = nullptr, uint32 attempts = 30)
{
    auto const* placement = sObjectMgr->GetCreatureData(material.Spawn);
    Require(placement && placement->id == material.CreatureEntry, "The original Mulgore loot placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), material.CreatureEntry, material.Spawn));
    Require(creature, "The original Mulgore material source is missing");
    VisitMulgore(player, *creature);
    Unit& killer = finisher ? *finisher : player;
    if (finisher)
    {
        finisher->SetPhaseMask(player.GetPhaseMask(), false);
        finisher->NearTeleportTo(player.GetPosition());
    }
    for (uint32 trial = 0; trial < attempts && player.GetItemCount(material.Item) < count; ++trial)
    {
        if (!creature->IsAlive())
        {
            creature->Respawn(true, 0);
            creature->Respawn();
            creature->Update(2000);
        }
        KillQuestLootSource(player, *creature, killer);
        TakeQuestCorpseLoot(player, *creature, material.Item);
    }
    Require(player.GetItemCount(material.Item) == count, "The current quest must receive the actual material from native corpse loot");
}

uint32 LootMaterialSurplus(LootPlayer& player, Map& map, Material const& material, uint32 quest, Unit& finisher, uint32 maximumBundle)
{
    auto const* placement = sObjectMgr->GetCreatureData(material.Spawn);
    Require(placement && placement->id == material.CreatureEntry, "The original bundled loot placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), material.CreatureEntry, material.Spawn));
    Require(creature, "The original bundled loot source must load");
    VisitMulgore(player, *creature);
    if (&finisher != &player)
    {
        finisher.SetPhaseMask(player.GetPhaseMask(), false);
        finisher.NearTeleportTo(player.GetPosition());
    }

    for (uint32 attempt = 0; attempt < 160 && player.GetItemCount(material.Item) <= material.Count; ++attempt)
    {
        if (player.GetItemCount(material.Item) == material.Count)
        {
            // Discard one collected item so the next native bundle can overshoot.
            player.DestroyItemCount(material.Item, 1, true);
            Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Discarding a required item must reopen collection");
        }
        if (!creature->IsAlive())
        {
            creature->Respawn(true, 0);
            creature->Respawn();
            creature->Update(2000);
        }
        KillQuestLootSource(player, *creature, finisher);
        TakeQuestCorpseLoot(player, *creature, material.Item);
    }

    uint32 const found = player.GetItemCount(material.Item);
    Require(found > material.Count && found < material.Count + maximumBundle, "Native bundle loot must produce an actual surplus");
    return found;
}

void GatherAndReward(LootPlayer& player, Map& map, Creature& giver, uint32 quest, std::span<Material const> materials, bool fixed)
{
    VisitMulgore(player, giver);
    Accept(player, giver, quest);
    Require(player.IsActiveQuest(quest), "Mulgore material quest did not open after its prerequisite");
    for (auto const& material : materials)
        LootMaterial(player, map, material, 1);
    Abandon(player, quest);
    for (auto const& material : materials)
    {
        Require(player.GetItemCount(material.Item) == (fixed ? 0u : 1u), "The gathered quest item did not follow the expected abandonment behavior");
        if (!fixed)
            player.DestroyItemCount(material.Item, 1, true);
    }
    VisitMulgore(player, giver);
    Accept(player, giver, quest);
    for (auto const& material : materials)
        LootMaterial(player, map, material, material.Count);
    VisitMulgore(player, giver);
    Reward(player, giver, quest);
    Require(player.GetQuestRewardStatus(quest), "The original Mulgore questgiver must accept the gathered materials");
    for (auto const& material : materials)
        Require(!player.GetItemCount(material.Item), "The original reward must consume the required materials");
    std::cout << (fixed ? "PASS repaired material abandonment and reward " : "EXPECTED COUNTERFACTUAL retained material on abandonment ") << quest << std::endl;
}

GameObject& FindWell(Map& map, Well const& well)
{
    auto const* placement = sObjectMgr->GetGOData(well.FocusSpawn);
    Require(placement && placement->id == well.FocusEntry, "The original cleansing well placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* result = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, well.FocusEntry, well.FocusSpawn));
    Require(result && result->GetGoType() == GAMEOBJECT_TYPE_SPELL_FOCUS, "The native spell focus did not publish at the well");
    return *result;
}

void UseTotem(LootPlayer& player, Well const& well)
{
    auto* totem = player.GetItemByEntry(well.Totem);
    Require(totem, "The original accepted quest must grant its totem");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = totem->GetGUID();
    use.bagIndex = totem->GetBagSlot();
    use.slot = totem->GetSlot();
    use.Cast.SpellID = well.Spell;
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, 3500);
}

void CleanseWell(LootPlayer& player, Map& map, Creature& giver, Well const& well, Well const& other, bool fixed)
{
    auto& focus = FindWell(map, well);
    auto* aura = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, 2904, well.AuraSpawn));
    if (fixed)
        Require(focus.isSpawned() && aura && !aura->isSpawned(), "The real focus must be available with the ritual aura dormant");

    VisitMulgore(player, giver);
    Accept(player, giver, well.Quest);
    Require(player.GetQuestStatus(well.Quest) == QUEST_STATUS_INCOMPLETE, "Cleansing must wait for an actual ritual");
    UseTotem(player, well);
    Require(player.GetQuestStatus(well.Quest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(well.Totem) == 1,
        "A cast away from the original focus must preserve the totem and quest");
    VisitMulgore(player, FindWell(map, other));
    UseTotem(player, well);
    Require(player.GetQuestStatus(well.Quest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(well.Totem) == 1,
        "The totem must reject a different original well");
    if (fixed)
        Require(!aura->isSpawned(), "A transfer or a different well must not activate this cleansing aura");
    VisitMulgore(player, focus);
    UseTotem(player, well);
    Require(player.GetQuestStatus(well.Quest) == QUEST_STATUS_COMPLETE && !player.GetItemCount(well.Totem),
        "The original item and spell focus must complete the ritual and consume exactly one totem");
    if (fixed)
        Require(aura->isSpawned() && aura->GetRespawnDelay() == 5, "The original spell event must activate the native aura for five seconds");
    VisitMulgore(player, giver);
    Reward(player, giver, well.Quest);
    Require(player.GetQuestRewardStatus(well.Quest) && !player.GetItemCount(well.Totem), "The original cleansing turn-in must consume any remaining totem");
    std::cout << "PASS original focused ritual and reward " << well.Quest << std::endl;
}

void CheckSavedWildmane(Map& map, Creature& una)
{
    constexpr uint32 OldWildmane = 759;
    LootPlayer visitor(KeepSession(map, "Saved Wildmane Totem"), map, 361411, una.GetPosition());
    PrepareVisitor(visitor, RACE_TAUREN);
    visitor.SetLevel(10);
    visitor.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    visitor.GetSession()->SetServerControlledPlayer();
    VisitMulgore(visitor, una);
    visitor.SetRewardedQuest(RiteOfVision);
    Accept(visitor, una, WildmaneTotem);
    Require(visitor.IsActiveQuest(WildmaneTotem), "The current Wildmane Totem offer must remain available");
    visitor.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(OldWildmane), nullptr);
    Require(visitor.IsActiveQuest(OldWildmane), "The fixture needs an already accepted earlier Wildmane variant");
    LootMaterial(visitor, map, WildmaneMaterials[0], 8);
    Abandon(visitor, OldWildmane);
    Require(visitor.GetItemCount(4803) == 8, "Abandoning one saved variant must preserve the other active Wildmane quest's materials");
    Abandon(visitor, WildmaneTotem);
    Require(!visitor.GetItemCount(4803), "Abandoning the final Wildmane variant must remove all eight old quest-only teeth");
    std::cout << "PASS earlier and current Wildmane quests share the actual eight-tooth stack through abandonment" << std::endl;
}

void CheckCleansing()
{
    char const* migration = std::getenv("LEGION_MULGORE_CLEANSING_UPDATE");
    LoadCleansing(migration);
    Map kalimdor(1, 320, 0, DIFFICULTY_NONE);
    auto* mull = Spawn(kalimdor, 2948, 93755);
    auto* una = Spawn(kalimdor, 37024, 258052);
    auto* baine = Spawn(kalimdor, 36648, 94350);
    auto* morin = Spawn(kalimdor, 2988, 93809);
    Require(mull && una && baine && morin, "The original Mulgore quest actors must publish");
    LootPlayer player(KeepSession(kalimdor, "Mulgore well cleansing"), kalimdor, 361410, mull->GetPosition());
    PrepareVisitor(player, RACE_TAUREN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    VisitMulgore(player, *mull);
    Accept(player, *mull, Winterhoof);
    Require(player.IsActiveQuest(Winterhoof) != bool(migration), "Winterhoof Cleansing must wait for the real Poison Water turn-in after repair");
    if (!migration)
    {
        std::cout << "EXPECTED COUNTERFACTUAL Mull supplied a cleansing totem before collecting the materials" << std::endl;
        Abandon(player, Winterhoof);
    }
    GatherAndReward(player, kalimdor, *mull, PoisonWater, WaterMaterials, bool(migration));
    CleanseWell(player, kalimdor, *mull, Wells[0], Wells[1], bool(migration));
    GatherAndReward(player, kalimdor, *mull, ThunderhornTotem, ThunderhornMaterials, bool(migration));
    CleanseWell(player, kalimdor, *mull, Wells[1], Wells[2], bool(migration));
    Accept(player, *mull, VisionPreamble);
    Require(player.IsActiveQuest(VisionPreamble), "Cleansing the Thunderhorn well must still open the Rite of Vision");
    player.SetRewardedQuest(RiteOfVision);
    GatherAndReward(player, kalimdor, *una, WildmaneTotem, WildmaneMaterials, bool(migration));
    CleanseWell(player, kalimdor, *una, Wells[2], Wells[0], bool(migration));
    Accept(player, *una, ThunderBluff);
    Require(player.GetQuestStatus(ThunderBluff) == QUEST_STATUS_COMPLETE, "Una must open the original journey after Wildmane Cleansing");
    VisitMulgore(player, *baine);
    Reward(player, *baine, ThunderBluff);
    Require(player.GetQuestRewardStatus(ThunderBluff), "Baine must accept the original journey hand-in");
    player.SetRewardedQuest(Caravan);
    GatherAndReward(player, kalimdor, *morin, Fizsprocket, FizsprocketMaterials, bool(migration));
    if (migration)
        CheckSavedWildmane(kalimdor, *una);
}
}

#ifndef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCleansing, false); }
#endif
