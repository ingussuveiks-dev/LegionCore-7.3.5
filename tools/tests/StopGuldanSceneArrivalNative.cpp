#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "MovementPackets.h"
#include "ScriptsData.h"

void AddSC_warden_prison();

struct GuldanArrivalQueueTag
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(GuldanArrivalQueueTag);
};
template struct FixtureAccess<GuldanArrivalQueueTag, &Unit::m_Functions>;

namespace
{
constexpr uint32 Prison = 1468, Zone = 7814, Tomb = 7871, Quest = 38723;
constexpr uint32 Maiev = 92718, MaievSpawn = 366529, SceneSpell = 187864, Scene = 1016, Entered = 99303;
Position const Route{4235.61f, -294.157f, -281.312f, 3.31505f};
Position const Chamber{4084.27f, -298.11f, -282.07f, 3.118031f};

void CheckChamber(uint8 race, bool baseline)
{
    Map map(Prison, 310, 0, DIFFICULTY_NONE);
    WorldSession session(0, "Betrayer chamber fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer player(&session, map, 101, Route);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 0, race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEMON_HUNTER);
    player.setFactionForRace(race);
    player.SetLevel(100);
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    Require(zone == Zone && area == Tomb, "The real Maiev position did not resolve to the Tomb of the Penitent");
    player.UpdateZone(zone, area);
    player.SetPhaseId({5495, 5129}, false);
    Creature* maiev = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Prison, Maiev, MaievSpawn));
    Require(maiev && maiev->AI() && player.InSamePhase(maiev), "The placed Maiev or her native phase is missing");
    auto start = [&]
    {
        player.SetQuestStatus(Quest, QUEST_STATUS_INCOMPLETE);
        player.SetQuestSlot(0, Quest);
        map.ScriptsStart(sQuestStartScripts, Quest, maiev, &player);
        player.m_Events.Update(20);
    };
    auto abandon = [&]
    {
        player.RemoveActiveQuest(Quest);
        player.SetQuestSlot(0, 0);
        player.UpdateArea(Tomb);
    };
    start();
    Require(player.HasAura(SceneSpell) == !baseline, "The real quest-start script did not match its spell-area mask");
    if (!baseline)
    {
        Require(player.HasSceneStatus(Scene, SCENE_LAUNCH), "The native spell did not start the authored scene");
        player.RemoveAurasDueToSpell(SceneSpell);
        Require(!player.HasPendingTeleport() && !player.GetQuestObjectiveData(Quest, Entered),
            "Removing an unfinished scene sent the player to the Chamber");
        maiev->AI()->MoveInLineOfSight_Safe(&player);
        Require(player.HasAura(SceneSpell), "The real Maiev could not recover the scene for an accepted quest");
        abandon();
        Require(!player.HasPendingTeleport() && !player.HasAura(SceneSpell), "Abandonment retained the scene or started a transfer");
        start();
        Require(player.HasAura(SceneSpell), "A new attempt could not start the scene");
        player.CompleteActiveSpellScene(Scene);
        Require(player.IsBeingTeleportedNear() && player.GetTeleportDest().GetExactDist(Chamber) < 0.1f &&
            !player.GetQuestObjectiveData(Quest, Entered), "The scene did not request its actual transfer, or granted credit before arrival");
        (player.*Access(GuldanArrivalQueueTag{})).Update(250);
        Require(!player.GetQuestObjectiveData(Quest, Entered), "An unacknowledged movement gave entrance credit");
        WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
        ack.MoverGUID = player.GetGUID();
        session.HandleMoveTeleportAck(ack);
        (player.*Access(GuldanArrivalQueueTag{})).Update(250);
        Require(!player.HasPendingTeleport() && player.GetExactDist(&Chamber) < 0.1f &&
            player.GetQuestObjectiveData(Quest, Entered) == 1 && !player.GetQuestObjectiveData(Quest, 106241),
            "The real arrival did not acknowledge the entrance exactly once or granted combat credit");
    }
    abandon();
    session.SetPlayer(nullptr);
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL Maiev's native quest-start scene is blocked, race " :
        "PASS native Maiev quest-start scene, retry, abandonment and acknowledged Chamber arrival, race ") << unsigned(race) << '\n';
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadTrinityStrings();
        sQuestDataStore->LoadQuests();
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=366529");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue=1016");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=187864");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_start_scripts AS SELECT * FROM legion_world.quest_start_scripts WHERE id=38723");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_warden_prison();
        sScriptMgr->SwapScriptContext(true);
        sObjectMgr->LoadEquipmentTemplates();
        sObjectMgr->LoadCreatures();
        sScriptDataStore->LoadQuestStartScripts();
        sScriptDataStore->LoadSpellScriptNames();
        sSpellMgr->LoadSpellAreas();
        sSpellMgr->LoadSpellScene();
        ObjectAccessor::SetGuidSize(HighGuid::Creature, MaievSpawn + 1);
        std::unordered_map<uint32, std::vector<uint32>> maps{{Prison, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        bool const baseline = std::getenv("GULDAN_SCENE_BASELINE") != nullptr;
        CheckChamber(RACE_NIGHTELF, baseline);
        CheckChamber(RACE_BLOODELF, baseline);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
