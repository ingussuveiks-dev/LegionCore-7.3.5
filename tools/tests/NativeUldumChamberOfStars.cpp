#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObject.h"
#include "SpellPackets.h"
#include "UldumChamberOfStars.h"
#include <fstream>

void AddSC_uldum_chamber_of_stars();

namespace
{
using namespace UldumChamberOfStars;
constexpr uint32 Orb = 62054, Activation = 89314, Credit = 46283, Starter = 45296, Receiver = 48034, Mechanism = 206501;
constexpr uint64 StarterSpawn = 259908, ReceiverSpawn = 19616942, MechanismSpawn = 36921;
Position const ChamberRail{-9310.85f, -1552.06f, -169.209f};

void LoadStars()
{
    // Abandoning a quest with an actual provided item updates the disposable character schema.
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=259908",
        "ALTER TABLE creature ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=36921",
        "ALTER TABLE gameobject ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(206023,206501)",
        "CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(89314,89324)",
        "CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE ID=89322",
        "ALTER TABLE spell_target_position ADD PRIMARY KEY(ID)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=27669",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=27669"})
        WorldDatabase.DirectExecute(statement);

    auto* path = std::getenv("LEGION_ULDUM_STARS_UPDATE");
    Require(path, "Missing staged Chamber of the Stars update");
    for (unsigned pass = 0; pass < 2; ++pass)
    {
        std::ifstream update(path);
        Require(bool(update), "Unreadable Chamber of the Stars update");
        for (std::string statement; std::getline(update, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(27624,27669,27899)");
    LoadBarrensQuests(query.c_str(), 3);
    sObjectMgr->LoadScriptNames();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_uldum_chamber_of_stars();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellTargetPositions();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 19616943);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
}

Creature& FindHarrison(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "The original Harrison placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor && actor->IsAlive(), "Harrison did not load from his world spawn");
    return *actor;
}

void AdvanceStars(LootPlayer& player, uint32 time)
{
    for (uint32 elapsed = 0; elapsed < time && !player.HasPendingTeleport(); elapsed += 100)
    {
        player.Unit::Update(100);
        if (auto* camera = Owned(player, Camera))
            camera->Update(100);
        player.GetMap()->MoveAllCreaturesInMoveList();
        player.GetMap()->RemoveAllObjectsInRemoveList();
    }
}

void UseOrb(LootPlayer& player)
{
    auto* item = player.GetItemByEntry(Orb);
    Require(item && item->IsInWorld(), "Harrison did not provide the carried original Orbs of the Stars");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Activation;
    player.GetSession()->HandleUseItemOpcode(use);
}

void TestRoute(uint8 race, bool retry)
{
    Map map(MapId, 0, 0, DIFFICULTY_NONE);
    auto& starter = FindHarrison(map, Starter, StarterSpawn);
    auto& receiver = FindHarrison(map, Receiver, ReceiverSpawn);
    auto* placement = sObjectMgr->GetGOData(MechanismSpawn);
    Require(placement && placement->id == Mechanism, "The original mechanism data is absent");
    auto* focus = sObjectMgr->GetGOData(202612181);
    Require(focus && focus->id == 206023 && sSpellMgr->GetSpellInfo(Activation)->CastingReq.RequiresSpellFocus == 1690,
        "The native spell focus did not return to the Chamber of the Stars");
    map.LoadGrid(placement->posX, placement->posY);
    LootPlayer traveler(KeepSession(map, "Stars traveler"), map, 2766900 + race, starter.GetPosition());
    LootPlayer visitor(KeepSession(map, "Stars visitor"), map, 2766910 + race, ChamberRail);
    std::list<GameObject*> mechanisms;
    visitor.GetGameObjectListWithEntryInGrid(mechanisms, Mechanism, 75.f);
    Require(std::any_of(mechanisms.begin(), mechanisms.end(), [](GameObject const* mechanism)
    {
        return mechanism->GetDBTableGUIDLow() == MechanismSpawn && mechanism->isSpawned();
    }), "The actual Chamber of the Stars mechanism was not spawned");
    PrepareVisitor(traveler, race);
    PrepareVisitor(visitor, race);
    traveler.SetLevel(85);
    traveler.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(traveler.getLevel()));
    traveler.SetRewardedQuest(27624);

    Accept(traveler, starter, QuestId);
    Require(traveler.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && traveler.GetItemCount(Orb, false) == 1,
        "The original quest did not provide the correct item");
    UseOrb(traveler);
    AdvanceStars(traveler, 1100);
    Require(!Owned(traveler, Camera) && !traveler.HasAura(Activation), "Gossip-side orb use started the camera away from the mechanism");
    Require(visitor.CastSpell(&visitor, 89324, true) != SPELL_CAST_OK && !receiver.AI()->CanBeVisibleFor(&visitor),
        "The unrelated visitor got credit or saw the reward actor");

    Move(traveler, ChamberRail);
    traveler.UpdateZone(traveler.GetZoneId(), traveler.GetAreaId());
    UseOrb(traveler);
    AdvanceStars(traveler, 6500);
    auto* camera = Owned(traveler, Camera);
    Require(camera && traveler.GetViewpoint() == camera && !visitor.canSeeOrDetect(camera) &&
        !traveler.GetQuestObjectiveData(QuestId, Credit), "The chamber item did not start a private, uncredited camera sequence");
    if (retry)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = traveler.FindQuestSlot(QuestId);
        traveler.GetSession()->HandleQuestLogRemoveQuest(abandon);
        AdvanceStars(traveler, 1000);
        Require(!traveler.GetViewpoint() && !Owned(traveler, Camera) && !traveler.HasPendingTeleport(), "Abandonment retained the camera or transfer");
        Move(traveler, starter.GetPosition());
        Accept(traveler, starter, QuestId);
        Move(traveler, ChamberRail);
        auto const* use = sSpellMgr->GetSpellInfo(Activation);
        for (uint32 elapsed = 0; elapsed < 3000 && (traveler.HasSpellCooldown(Activation) ||
            traveler.GetGlobalCooldownMgr().HasGlobalCooldown(use)); elapsed += 50)
        {
            Sleep(50);
            GameTime::UpdateGameTimers();
        }
        UseOrb(traveler);
        AdvanceStars(traveler, 6500);
        Require(traveler.GetViewpoint() == Owned(traveler, Camera) && traveler.GetViewpoint(), "The new quest attempt could not restart the camera");
    }

    AdvanceStars(traveler, 45000);
    Require(traveler.IsBeingTeleportedNear() && !traveler.GetViewpoint() && traveler.GetQuestObjectiveData(QuestId, Credit) == 0,
        "The original camera scene did not reach a real uncredited exterior transfer");
    WorldPackets::Movement::MoveTeleportAck arrival{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    arrival.MoverGUID = traveler.GetGUID();
    traveler.GetSession()->HandleMoveTeleportAck(arrival);
    AdvanceStars(traveler, 1500);
    Require(traveler.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && traveler.GetQuestObjectiveData(QuestId, Credit) == 1 &&
        receiver.AI()->CanBeVisibleFor(&traveler) && !Owned(traveler, Camera), "The real arrival did not earn credit and reveal Harrison");

    auto const before = traveler.GetMoney();
    Reward(traveler, receiver, QuestId);
    Require(traveler.GetQuestRewardStatus(QuestId) && traveler.GetMoney() > before, "The real exterior Harrison did not award Do the Honors");
    auto const paid = traveler.GetMoney();
    Reward(traveler, receiver, QuestId);
    Require(traveler.GetMoney() == paid, "Do the Honors paid a second reward");
    traveler.GetSession()->SetPlayer(nullptr);
    visitor.GetSession()->SetPlayer(nullptr);
    std::cout << "SITE race=" << unsigned(race) << " true orb use, two camera positions, arrival, credit and reward\n";
}

void TestStars()
{
    LoadStars();
    TestRoute(RACE_HUMAN, false);
    TestRoute(RACE_ORC, true);
    std::cout << "PASS Chamber of the Stars completed with the real item, camera and exterior NPC for both factions\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, TestStars, false); }
