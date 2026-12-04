#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "ScenePackets.h"
#include "ScriptsData.h"
#include "SpellPackets.h"
#include "TanaanAriokEscort.h"

void AddSC_wod_dark_portal();
struct AriokSceneTag { using Type = std::unordered_map<uint32, uint32> Player::*; friend Type Access(AriokSceneTag); };
template struct FixtureAccess<AriokSceneTag, &Player::m_sceneInstanceID>;

namespace
{
using namespace TanaanAriokEscort;
constexpr uint32 Giver = 78559, NativeMenu = 16641;
constexpr uint64 GiverSpawn = 258579;

void LoadAriok()
{
    LoadBarrensQuests(
#include "NativeTanaanAriok.inc"
        , 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(258579,258580,258587,258601,258606,258628)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34422,34423,34425)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=34423");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=80087");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=16641");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=16641");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID IN(SELECT TextID FROM gossip_menu)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE quest_start=34423 OR spell=164877");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue IN(694,782,788)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue IN(694,782,788)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=167955");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=83670");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=17 AND SourceEntry=161771) OR (SourceTypeOrReferenceId IN(13,18) AND SourceEntry=167955) OR (SourceTypeOrReferenceId=15 AND SourceGroup=16641)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_dark_portal();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellScene();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadNPCSpellClickSpells();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300100);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* FindActor(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry, "An original Altar Altercation actor is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
    Require(actor && actor->IsAlive(), "An original Altar Altercation actor did not load");
    return actor;
}

void WalkTo(Player& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void TalkToAriok(Player& player, Creature const& actor)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == NativeMenu && menu.GetItem(0), "The original Ariok gossip option did not open");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = actor.GetGUID();
    select.GossipID = NativeMenu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void Pump(LootPlayer& player, uint32 duration)
{
    auto map = player.GetMap();
    for (uint32 tick = 0; tick < duration; tick += 100)
    {
        player.Unit::Update(100);
        sScriptMgr->OnUpdate(&player, 100);
        if (auto actor = Owned(player, Companion))
            actor->Update(100);
        map->MoveAllCreaturesInMoveList();
        map->RemoveAllObjectsInRemoveList();
    }
}

void StartOrbCast(LootPlayer& player, Creature const& orb)
{
    player.RemoveSpellCooldown(DestroyOrb);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(DestroyOrb));
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = orb.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
}

void ClickOrb(LootPlayer& player, Creature const& orb)
{
    StartOrbCast(player, orb);
    Pump(player, sSpellMgr->GetSpellInfo(DestroyOrb)->CalcCastTime(&player) + 1500);
}

uint32 Instance(Player const& player, uint32 scene)
{
    uint32 instance = 0;
    for (auto const& pair : player.*Access(AriokSceneTag{}))
        if (pair.second == scene)
            instance = std::max(instance, pair.first);
    return instance;
}

void Trigger(Player& player, uint32 instance, char const* event)
{
    WorldPackets::Scene::SceneTriggerEvent packet{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
    packet.SceneInstanceID = instance;
    packet.Event = event;
    player.GetSession()->HandleSceneTriggerEvent(packet);
}

void CheckRoute(Races race, bool baseline, uint32 guid)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto giver = FindActor(map, Giver, GiverSpawn);
    auto contact = FindActor(map, Ariok, ContactSpawn);
    auto receiver = FindActor(map, Khadgar, ReceiverSpawn);
    std::array<Creature*, 3> orbs;
    for (uint8 index = 0; index < orbs.size(); ++index)
        orbs[index] = FindActor(map, Orb, OrbSpawns[index]);

    LootPlayer player(KeepSession(map, "Altar Altercation native probe"), map, guid, giver->GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(90);
    player.SetPhaseId({3265, 3394, 4011}, false);
    WalkTo(player, giver->GetPosition());
    if (!baseline)
    {
        Accept(player, *giver, QuestId);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Khadgar skipped Blaze of Glory");
    }
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(34422);
    Accept(player, *giver, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The original Khadgar did not offer Altar Altercation");
    WalkTo(player, orbs[0]->GetPosition());
    ClickOrb(player, *orbs[0]);
    if (!baseline)
    {
        player.KilledMonsterCredit(EscortCredit); // An ineligible recipient of a native group credit must still have spoken to Ariok.
        player.KilledMonsterCredit(BridgeCredit);
        Require(!player.GetQuestObjectiveData(QuestId, OrbCredit) && !player.GetQuestObjectiveData(QuestId, EscortCredit),
            "An orb or location skipped the actual escort");
        Require(!player.GetQuestObjectiveData(QuestId, BridgeCredit), "An early native group credit skipped the altar and bridge");
    }

    WalkTo(player, contact->GetPosition());
    TalkToAriok(player, *contact);
    Pump(player, 1500);
    if (baseline)
    {
        Require(!player.GetQuestObjectiveData(QuestId, Ariok) && !Owned(player, Companion), "The original gossip unexpectedly restored Ariok");
        std::cout << "EXPECTED COUNTERFACTUAL: the authenticated original option failed to start Ariok\n";
        return;
    }

    auto actor = Owned(player, Companion);
    Require(player.GetQuestObjectiveData(QuestId, Ariok) == 1 && actor && actor->ToTempSummon() &&
        IsCompanion(*actor->ToTempSummon(), player) && !player.GetQuestObjectiveData(QuestId, EscortCredit),
        "The original choice did not start a scoped native companion independently of the altar objective");
    auto const first = actor->GetGUID();
    auto const origin = actor->GetPosition();
    WalkTo(player, contact->GetNearPosition(7.5f, 0.0f));
    Pump(player, 3600);
    Require(actor->GetExactDist(origin) > 2.0f, "The player-owned Ariok did not genuinely follow nearby movement");
    WalkTo(player, receiver->GetPosition());
    Pump(player, 8000);
    Require(!player.GetQuestObjectiveData(QuestId, BridgeCredit) && !map.GetCreature(first),
        "Going ahead advanced the bridge or retained the separated escort");
    WalkTo(player, orbs[0]->GetPosition());
    Pump(player, 4000);
    Require(player.GetQuestObjectiveData(QuestId, EscortCredit) == 1 && Instance(player, 782),
        "Ariok and the owner at the altar did not activate the native arrival and Eye scene");

    StartOrbCast(player, *orbs[0]);
    Pump(player, 200);
    Require(player.HasUnitState(UNIT_STATE_CASTING), "The genuine spellclick did not start its native cast");
    player.CastStop();
    Pump(player, 500);
    Require(!player.GetQuestObjectiveData(QuestId, OrbCredit), "Interrupting the cast burned an orb");

    std::array<uint8, 3> const order = race == RACE_ORC ? std::array<uint8, 3>{0, 1, 2} : std::array<uint8, 3>{2, 1, 0};
    uint32 count = 0;
    for (uint8 index : order)
    {
        WalkTo(player, orbs[index]->GetPosition());
        ClickOrb(player, *orbs[index]);
        if (player.GetQuestObjectiveData(QuestId, OrbCredit) != int32(count + 1))
        {
            auto orb = orbs[index];
            auto conditions = sConditionMgr->GetConditionsForSpellClickEvent(Orb, DestroyOrb);
            ConditionSourceInfo conditionInfo(&player, orb);
            std::cerr << "Orb index=" << unsigned(index) << " progress=" << player.GetQuestObjectiveData(QuestId, OrbCredit)
                << " dist=" << player.GetExactDist(orb) << " LOS=" << orb->IsWithinLOSInMap(&player)
                << " phase=" << orb->InSamePhase(&player) << " visible=" << player.canSeeOrDetect(orb)
                << " condition=" << sConditionMgr->IsObjectMeetToConditions(conditionInfo, conditions)
                << " castTime=" << sSpellMgr->GetSpellInfo(DestroyOrb)->CalcCastTime(&player) << '\n';
        }
        Require(player.GetQuestObjectiveData(QuestId, OrbCredit) == ++count,
            "Clicking the actual native ritual orb failed to credit it exactly once");
        ClickOrb(player, *orbs[index]);
        Require(player.GetQuestObjectiveData(QuestId, OrbCredit) == count, "A second click awarded credit for an already destroyed orb");
        Require((player.getQuestStatus(QuestId)->SavedScriptData & OrbBit(*orbs[index])) != 0,
            "The personal orb identity was lost after the successful cast");
    }

    auto const scene = Instance(player, RevealScene);
    Require(scene && player.HasAura(Camera) && !player.GetQuestObjectiveData(QuestId, BridgeCredit),
        "The third orb did not publish the Kilrogg reveal and begin the native camera aura");
    Trigger(player, scene, "Teleport");
    if (race == RACE_ORC)
        Require(!player.IsBeingTeleportedNear(), "A participant on the upper altar was moved again");
    else
    {
        Require(player.IsBeingTeleportedNear(), "The original lower-floor scene event failed to request a transfer");
        WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
        ack.MoverGUID = player.GetGUID();
        player.GetSession()->HandleMoveTeleportAck(ack);
        Require(!player.IsBeingTeleportedNear() && player.GetExactDist2d(UpperAltar) < 0.15f &&
            std::abs(player.GetPositionZ() - UpperAltar.GetPositionZ()) < 3.0f, "The native transfer acknowledgement missed the upper altar floor");
    }
    Trigger(player, scene, "FreeCamera");
    Pump(player, 400);
    if (player.HasAura(Camera))
        std::cerr << "Camera still held after " << unsigned(race) << " scene=" << scene << " current=" << Instance(player, RevealScene)
            << " reveal=" << player.HasAura(Reveal) << " pending=" << player.HasPendingTeleport() << " area=" << player.GetAreaId() << '\n';
    Require(!player.HasAura(Camera), "FreeCamera retained control of the player");
    WorldPackets::Scene::SceneInstance complete{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
    complete.SceneInstanceID = scene;
    player.GetSession()->HandleScenePlaybackComplete(complete);
    Pump(player, 500);
    Require(Instance(player, 788) && !player.GetQuestObjectiveData(QuestId, BridgeCredit), "The native march did not start separately from reaching the bridge");

    player.SetPhaseId({3266, 3394}, false);
    WalkTo(player, receiver->GetPosition());
    Pump(player, 2000);
    if (!player.GetQuestObjectiveData(QuestId, BridgeCredit))
        std::cerr << "Bridge area=" << player.GetAreaId() << " zone=" << player.GetZoneId() << '\n';
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId, BridgeCredit),
        "The authentic bridge receiver did not complete the final objective");
    Reward(player, *receiver, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "Bridge Khadgar did not reward Altar Altercation");
    Accept(player, *receiver, 34425);
    Require(player.GetQuestStatus(34425) == QUEST_STATUS_INCOMPLETE, "The next bridge quest was not offered through its original actor");
    std::cout << "PASS native Ariok route, real spellclicks, cinematic and bridge reward, race=" << unsigned(race) << '\n';
}

void CheckAriok()
{
    LoadAriok();
    bool const baseline = sConfigMgr->GetBoolDefault("NativeTanaanAriok.Baseline", false);
    CheckRoute(RACE_HUMAN, baseline, 711);
    if (!baseline)
        CheckRoute(RACE_ORC, false, 712);
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckAriok);
}
