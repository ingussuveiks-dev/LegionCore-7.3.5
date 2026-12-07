#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "EventObjectData.h"
#include "Conversation.h"
#include "ConversationData.h"
#include "GameObjectPackets.h"
#include "ScriptsData.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "Vehicle.h"

void AddSC_SmartScripts();
void AddSC_deathknight_spell_scripts();

namespace
{
constexpr uint32 Durotar = 1, FirstbornRises = 42484, Grave = 186;
constexpr uint32 Button = 213932, RaiseNazgrim = 213614, Credit = 107719;
constexpr ObjectGuid::LowType GraveSpawn = 400344;
constexpr ObjectGuid::LowType ThassarianSpawn = 11657444;
constexpr uint32 FinaleEnd = 35562 + 4966 + 1000;

void Accept(Player& player)
{
    player.SetQuestStatus(FirstbornRises, QUEST_STATUS_INCOMPLETE);
    player.SetQuestSlot(0, FirstbornRises);
}

void UseGate(Player& player, GameObject const& gate)
{
    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = gate.GetGUID();
    Player::ScopedTeleportDelay delay(player);
    player.GetSession()->HandleGameObjectUse(packet);
    player.Unit::Update(100);
}

void CheckGate(NativePlayer& player, Map& map, GameObject& gate)
{
    Require(gate.GetEntry() == 252392 && gate.GetOwnerGUID() == player.GetGUID() && gate.HasQuestObjectScope(),
        "Nazgrim's actual portal did not publish for the raiser");
    gate.Update(5000);
    Require(gate.getLootState() == GO_READY, "The native spellcaster object did not reach its ready state");
    auto const origin = player.GetPosition();
    auto const gatePosition = gate.GetPosition();
    player.SetRewardedQuest(40715);
    map.PlayerRelocation(&player, gatePosition.GetPositionX() + 16.0f, gatePosition.GetPositionY(),
        gatePosition.GetPositionZ(), gatePosition.GetOrientation());
    UseGate(player, gate);
    Require(!gate.GetUseCount() && !player.HasPendingTeleport(), "The portal accepted an out-of-range owner");

    WorldSession visitorSession(0, "Nazgrim visitor", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer visitor(&visitorSession, map, 102, gatePosition);
    visitor.SetPhaseId({7121}, false);
    visitor.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEATH_KNIGHT);
    visitor.SetRewardedQuest(40715);
    Accept(visitor);
    visitor.KilledMonsterCredit(Credit);
    Require(visitor.GetQuestStatus(FirstbornRises) == QUEST_STATUS_COMPLETE, "The visitor does not meet the return criteria");
    Require(!visitor.canSeeOrDetect(&gate) && !gate.CanCollideWith(&visitor) && gate.CanCollideWith(&player),
        "The private gate affected a foreign Death Knight");
    UseGate(visitor, gate);
    Require(!gate.GetUseCount() && !visitor.HasPendingTeleport(), "A different player used the personal gate");
    visitorSession.SetPlayer(nullptr);

    map.PlayerRelocation(&player, gatePosition.GetPositionX(), gatePosition.GetPositionY(),
        gatePosition.GetPositionZ(), gatePosition.GetOrientation());
    player.SetPhaseId({1}, false);
    UseGate(player, gate);
    Require(!gate.GetUseCount() && !player.HasPendingTeleport(), "The gate accepted its owner from a different phase");
    player.SetPhaseId({7121}, false);
    UseGate(player, gate);
    Require(gate.GetUseCount() == 1 && player.HasPendingTeleport() && player.GetTeleportDest().GetMapId() == 1220 &&
        player.GetTeleportDest().GetExactDist(-1444.03f, 1158.03f, 275.26f) < 0.1f &&
        player.GetQuestObjectiveData(FirstbornRises, Credit) == 1,
        "The native gate packet did not request the Acherus transfer or changed the objective");
    std::cout << "PASS personal Death Gate requests Acherus and rejects incorrect phase, distance and user\n";
    map.PlayerRelocation(&player, origin.GetPositionX(), origin.GetPositionY(), origin.GetPositionZ(), origin.GetOrientation());
}

void CheckGrave(uint8 race, bool baseline)
{
    Map map(Durotar, 300, 0, DIFFICULTY_NONE);
    WorldSession session(0, "Nazgrim grave", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer player(&session, map, 101, Position{1179.03f, -4464.97f, 21.3549f, 3.78188f});
    player.SetLevel(100);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 0, race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEATH_KNIGHT);
    player.setFactionForRace(race);
    player.SetPhaseId({7121}, false);

    auto* const thassarian = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Durotar, 107554, ThassarianSpawn));
    Require(thassarian && thassarian->AI() && player.InSamePhase(thassarian), "The placed Thassarian did not load");

    auto* grave = map.GetEventObject(ObjectGuid::Create<HighGuid::EventObject>(Durotar, Grave, GraveSpawn));
    Require(grave && grave->GetDBTableGUIDLow() == GraveSpawn && player.InSamePhase(grave), "The placed Durotar grave did not load");
    grave->Update(10);
    if (baseline)
    {
        Require(grave->ActivatedForPlayer(&player), "Expected original visit to consume the grave before quest acceptance");
        std::cout << "EXPECTED COUNTERFACTUAL unqualified visit consumed the original grave, action=" << player.HasAura(Button)
            << ", race " << unsigned(race) << '\n';
        session.SetPlayer(nullptr);
        return;
    }
    Require(!player.HasAura(Button) && !grave->ActivatedForPlayer(&player), "An unqualified visit consumed the grave");

    Accept(player);
    auto* const conversationGuids = sObjectMgr->GetGenerator<HighGuid::Conversation>();
    auto const introductionGuid = conversationGuids->GetNextAfterMaxUsed();
    thassarian->AI()->sQuestAccept(&player, sQuestDataStore->GetQuestTemplate(FirstbornRises));
    auto* const introduction = ObjectAccessor::GetConversation(player, ObjectGuid::Create<HighGuid::Conversation>(Durotar, 2314, introductionGuid));
    Require(introduction && introduction->GetLine(0) && introduction->GetLine(0)->id == 4886,
        "Thassarian did not publish the authored introduction");
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
    grave->Update(10);
    Require(!player.HasAura(Button) && !grave->ActivatedForPlayer(&player), "A non-Death Knight received the action");
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEATH_KNIGHT);
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_MOUNT);
    grave->Update(10);
    Require(!player.HasAura(Button) && !grave->ActivatedForPlayer(&player), "A mounted visit consumed the grave");
    player.RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_MOUNT);
    grave->Update(10);
    Require(player.HasAura(Button) && grave->ActivatedForPlayer(&player), "Dismount did not restore the real action");
    auto* const button = player.GetAuraEffect(Button, EFFECT_0);
    auto* const overrideData = button ? sOverrideSpellDataStore.LookupEntry(button->GetMiscValue()) : nullptr;
    Require(overrideData && std::find(std::begin(overrideData->Spells), std::end(overrideData->Spells), RaiseNazgrim) !=
        std::end(overrideData->Spells), "The native button did not expose Raise Nazgrim");

    auto const gravePosition = grave->GetPosition();
    map.PlayerRelocation(&player, gravePosition.GetPositionX() + 8.0f, gravePosition.GetPositionY(),
        gravePosition.GetPositionZ(), gravePosition.GetOrientation());
    grave->Update(10);
    Require(!player.HasAura(Button) && !grave->ActivatedForPlayer(&player), "Leaving the grave retained its action");
    map.PlayerRelocation(&player, gravePosition.GetPositionX(), gravePosition.GetPositionY(),
        gravePosition.GetPositionZ(), gravePosition.GetOrientation());
    grave->Update(10);
    Require(player.HasAura(Button), "Returning to the grave did not restore the action");
    player.RemoveActiveQuest(FirstbornRises);
    player.SetQuestSlot(0, 0);
    grave->Update(10);
    Require(!player.HasAura(Button) && !grave->ActivatedForPlayer(&player), "Quest abandonment retained the action");
    Accept(player);
    grave->Update(10);
    Require(player.HasAura(Button) && !player.GetQuestObjectiveData(FirstbornRises, Credit),
        "Reacceptance did not restore the action or advanced the objective before the cast");

    auto const finaleGuid = conversationGuids->GetNextAfterMaxUsed();
    Require(player.CastSpell(&player, RaiseNazgrim, false) == SPELL_CAST_OK, "The native Raise Nazgrim spell failed");
    for (uint32 step = 0; step < 280 && player.GetQuestStatus(FirstbornRises) != QUEST_STATUS_COMPLETE; ++step)
        player.Unit::Update(50);
    std::cout << "Raise route: cast-time=" << sSpellMgr->GetSpellInfo(213633)->CalcCastTime()
        << " result aura=" << player.HasAura(213679) << " summons=" << player.GetSummonList(107597)->size()
        << " objective=" << player.GetQuestObjectiveData(FirstbornRises, Credit) << '\n';
    Require(player.GetQuestStatus(FirstbornRises) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(FirstbornRises, Credit) == 1, "The genuine Raise Nazgrim spell did not complete the objective");
    auto* const vehicle = player.FindNearestCreature(107597, 15.0f);
    Require(vehicle && vehicle->GetVehicleKit(), "The native Nazgrim vehicle did not publish");
    auto const vehicleGuid = vehicle->GetGUID();
    auto* const accessory = vehicle->FindNearestCreature(107602, 5.0f);
    Require(accessory && accessory->GetAnyOwner() == vehicle, "The native vehicle did not summon its own Nazgrim accessory");
    auto const nazgrimGuid = accessory->GetGUID();
    auto advanceActors = [&](uint32 duration)
    {
        for (uint32 elapsed = 0; elapsed < duration; elapsed += 50)
        {
            if (auto* const actor = map.GetCreature(vehicleGuid))
                actor->Update(50);
            if (auto* const passenger = map.GetCreature(nazgrimGuid))
                passenger->Update(50);
            map.RemoveAllObjectsInRemoveList();
        }
    };
    advanceActors(1000);
    auto* const nazgrim = vehicle->GetVehicleKit()->GetPassenger(0);
    Require(nazgrim == accessory, "The actual Nazgrim did not board the native vehicle");
    auto* const finale = ObjectAccessor::GetConversation(player, ObjectGuid::Create<HighGuid::Conversation>(Durotar, 2315, finaleGuid));
    Require(finale && finale->GetLine(4) && finale->GetLine(4)->id == 4891, "The authored Nazgrim finale did not publish");
    if (std::getenv("NAZGRIM_DIALOGUE_BASELINE"))
    {
        Require(finale->GetDuration() == 16216 && finale->GetDuration() < int32(finale->GetLine(4)->textId),
            "Expected the original publication to expire before the last line even starts");
        advanceActors(40000);
        Require(!map.GetCreature(vehicleGuid), "Expected the original vehicle lifetime to end during the finale");
        std::cout << "EXPECTED COUNTERFACTUAL Nazgrim dialogue expires before its final line, race " << unsigned(race) << '\n';
    }
    else
    {
        Require(finale->GetDuration() == int32(FinaleEnd + 5000) && finale->GetLine(4)->textId == 35562,
            "The published conversation did not keep its original final cue and full voice budget");
        advanceActors(25000);
        Require(!player.GetGameObject(220016), "The gate opened before Nazgrim's line");
        advanceActors(3000);
        bool const gateBaseline = std::getenv("NAZGRIM_GATE_BASELINE") != nullptr;
        Require(gateBaseline || nazgrim->HasUnitState(UNIT_STATE_CASTING), "The seated Nazgrim did not start the ordinary Death Gate cast");
        advanceActors(13000);
        auto* const present = map.GetCreature(vehicleGuid);
        Require(present && present->IsVisible() && present->GetVehicleKit()->GetPassenger(0) == nazgrim,
            "The actual Nazgrim disappeared while the final line was playing");
        auto* const gate = player.GetGameObject(220016);
        if (gateBaseline)
        {
            Require(!gate, "The original finale unexpectedly published a gate");
            std::cout << "EXPECTED COUNTERFACTUAL Nazgrim finishes without a gate, race " << unsigned(race) << '\n';
        }
        else
        {
            Require(gate, "Nazgrim's authored spell failed to publish the return gate");
            CheckGate(player, map, *gate);
        }
        advanceActors(12500);
        Require(!map.GetCreature(vehicleGuid) && !map.GetCreature(nazgrimGuid), "The finale retained the vehicle or its passenger after playback");
    }
    grave->Update(10);
    Require(!player.HasAura(Button) && !grave->ActivatedForPlayer(&player), "Finishing the objective retained the action");
    player.RemoveActiveQuest(FirstbornRises);
    if (auto* const gate = player.GetGameObject(220016))
    {
        Require(gate->IsQuestObjectExpired(), "Abandoning left the personal gate usable");
        gate->Update(50);
        map.RemoveAllObjectsInRemoveList();
        Require(!player.GetGameObject(220016), "The canceled gate did not clean up");
    }
    session.SetPlayer(nullptr);
    std::cout << "PASS grave admission, dismount, leave/reenter, abandonment recovery and native raise, race " << unsigned(race) << '\n';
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
        sQuestDataStore->LoadQuests();
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE eventobject AS SELECT * FROM legion_world.eventobject WHERE guid=400344");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE eventobject_template AS SELECT * FROM legion_world.eventobject_template WHERE entry=186");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE "
            "(entryorguid=186 AND source_type=13) OR (entryorguid IN (107554,107597,107602) AND source_type=0)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
            "WHERE SourceTypeOrReferenceId=22 AND SourceEntry=186");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=11657444");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_creature AS SELECT * FROM legion_world.conversation_creature WHERE entry IN (2314,2315)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_actor AS SELECT * FROM legion_world.conversation_actor WHERE entry IN (2314,2315)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_data AS SELECT * FROM legion_world.conversation_data WHERE entry IN (2314,2315)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=107597");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=107597");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN (52751,53822,187753)");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_SmartScripts();
        AddSC_deathknight_spell_scripts();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->LoadSpellScriptNames();
        sScriptDataStore->ValidateSpellScripts();
        sEventObjectDataStore->LoadEventObjectTemplates();
        sEventObjectDataStore->LoadEventObjects();
        sSmartScriptMgr->LoadSmartAIFromDB();
        sConditionMgr->LoadConditions();
        sObjectMgr->LoadNPCSpellClickSpells();
        sObjectMgr->LoadVehicleTemplateAccessories();
        sConversationDataStore->LoadConversationData();
        sObjectMgr->LoadCreatures();
        ObjectAccessor::SetGuidSize(HighGuid::Creature, ThassarianSpawn + 1);
        ObjectAccessor::SetGuidSize(HighGuid::Conversation, 1000);
        ObjectAccessor::SetGuidSize(HighGuid::EventObject, GraveSpawn + 1);
        auto* const button = sSpellMgr->GetSpellInfo(Button);
        Require(button && sSpellMgr->GetSpellInfo(RaiseNazgrim), "The 7.3.5 grave spells are missing");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Durotar, {}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Durotar, {}}});
        auto const baseline = std::getenv("NAZGRIM_GRAVE_BASELINE") != nullptr;
        CheckGrave(RACE_HUMAN, baseline);
        CheckGrave(RACE_ORC, baseline);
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
