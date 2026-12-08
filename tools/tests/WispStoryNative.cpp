#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "AreaTriggerData.h"
#include "AreaTrigger.h"
#include "MoveSpline.h"
#include "MovementPackets.h"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "Vehicle.h"

void AddSC_valsharah_quest_support();

namespace
{
constexpr uint32 Story = 39354, Alternate = 44825, Pools = 8387;
constexpr uint32 Wisp = 110572, Source = 25310572, Seed = 111876, SyndrelleEntry = 95202, SyndrelleSpawn = 287137;
Position const Landmark{2456.01f, 6615.9f, 136.568f, 5.81974f};
std::array<uint32, 8> const Seeds{287129, 287130, 287153, 287154, 287156, 287160, 287162, 287165};

void LoadWispStory(std::string const& migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(39354,44825)");
    ShadowWorldTable("quest_template_addon", "ID IN(39354,44825)");
    ShadowWorldTable("quest_objectives", "QuestID IN(39354,44825)");
    ShadowWorldTable("creature_queststarter", "quest IN(39354,44825)");
    ShadowWorldTable("creature_questender", "quest IN(39354,44825)");
    ShadowWorldTable("creature_template", "entry IN(95202,110572,111876)");
    ShadowWorldTable("creature", "guid IN(25310572,287137,287128,287131,287132,287151,287152,287155,287157,287158,287159,287161,287164) OR id=111876");
    ShadowWorldTable("smart_scripts", "source_type=0 AND entryorguid IN(-287128,-287131,-287132,-287151,-287152,-287155,-287157,-287158,-287159,-287161,-287164)");
    ShadowWorldTable("areatrigger_template", "entry=8262 AND customEntry=12452");
    ShadowWorldTable("areatrigger_actions", "entry=8262 OR customEntry=12452");
    ShadowWorldTable("areatrigger_data", "entry=8262 OR customEntry=12452");
    ShadowWorldTable("areatrigger_scripts", "entry=12452");
    ShadowWorldTable("phase_definitions", "zoneId=7558 AND entry=1747");
    ShadowWorldTable("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=7558 AND SourceEntry=1747) OR (SourceTypeOrReferenceId=18 AND SourceGroup=110572) OR (SourceTypeOrReferenceId=13 AND SourceEntry=222728)");
    ShadowWorldTable("spell_script_names", "spell_id IN(219856,222728)");
    ShadowWorldTable("npc_spellclick_spells", "npc_entry=110572");
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "WispStory.inc"
        , 2);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, Source + 1);
    sObjectMgr->LoadCreatures();
    if (migration.empty())
        return;
    sObjectMgr->LoadPhaseDefinitions();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadNPCSpellClickSpells();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sAreaTriggerDataStore->LoadAreaTriggerActionsAndData();
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_valsharah_quest_support();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* Actor(Map& map, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    if (!placement)
        return nullptr;
    map.LoadGrid(placement->posX, placement->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
}

void ClickWisp(LootPlayer& player, Creature& source)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = source.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    Advance(player, 1500);
    for (unsigned tick = 0; tick < 10 && !player.GetVehicleBase(); ++tick)
    {
        Advance(player, 100);
        auto const summons = *player.GetSummonList(Wisp);
        for (auto const& guid : summons)
            if (auto* creature = player.GetMap()->GetCreature(guid))
                creature->Update(100);
    }
}

Creature* FlyToPools(LootPlayer& player, Map& map, Creature& source, uint32 quest)
{
    ClickWisp(player, source);
    auto* ride = player.GetVehicleBase() ? player.GetVehicleBase()->ToCreature() : nullptr;
    Require(ride && ride != &source && ride->GetEntry() == Wisp && player.GetTransSeat() == 1 && player.GetQuestObjectiveData(quest, Wisp) == 1,
        "The native spell click did not publish a private Wisp and board seat one");
    auto const rideId = ride->GetGUID();
    for (unsigned tick = 0; tick < 600 && map.GetCreature(rideId) && !ride->HasUnitMovementFlag(MOVEMENTFLAG_HOVER); ++tick)
    {
        ride->Update(100);
        map.MoveAllCreaturesInMoveList();
        Advance(player, 100);
    }
    Require(map.GetCreature(rideId) && ride->HasUnitMovementFlag(MOVEMENTFLAG_HOVER) && ride->GetAreaId() == Pools,
        "The actual spline did not reach the Hidden Pools in Wisp form");
    return ride;
}

void CheckStoryRoute(uint8 race, uint32 quest)
{

    uint32 const guid = quest * 10 + race;
    Map map(MapId, guid, 0, DIFFICULTY_NONE);
    auto* source = Actor(map, Wisp, Source);
    auto* syndrelle = Actor(map, SyndrelleEntry, SyndrelleSpawn);
    Require(source && syndrelle && syndrelle->hasQuest(Story) && !syndrelle->hasQuest(Alternate), "Wisp story entry or original Syndrelle is incomplete");
    auto player = std::make_unique<LootPlayer>(KeepSession(map, "Wisp in the Willows"), map, guid, Landmark);
    PrepareVisitor(*player, race);
    player->SetLevel(110);
    player->GetPhaseMgr().NotifyStoresReloaded();
    ClickWisp(*player, *source);
    Require(!player->GetVehicleBase(), "An unqualified visitor entered the Wisp");
    if (quest == Story)
    {
        WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        accept.QuestGiverGUID = syndrelle->GetGUID();
        accept.QuestID = quest;
        player->GetSession()->HandleQuestGiverAcceptQuest(accept);
    }
    else
        player->AddQuest(sQuestDataStore->GetQuestTemplate(quest), syndrelle);
    Advance(*player, 400);
    Require(player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player->InSamePhase(source), "The active story did not publish the eligible Wisp");
    Creature* ride = FlyToPools(*player, map, *source, quest);
    for (unsigned i = 0; i < Seeds.size(); ++i)
    {
        auto* tree = Actor(map, Seed, Seeds[i]);
        Require(tree, "The existing seed is absent from Hidden Pools");
        map.CreatureRelocation(ride, tree->GetPositionX() - 0.6f, tree->GetPositionY(), tree->GetPositionZ(), 0.f);
        map.MoveAllCreaturesInMoveList();
        Require(ride->GetExactDist(tree) < 2.f, "The Wisp fixture did not move to its selected seed");
        auto const cast = ride->CastSpell(ride, 222728, false);
        Require(cast == SPELL_CAST_OK, "The native vehicle action did not start Grow Tree");
        for (unsigned tick = 0; tick < 20 && player->GetQuestObjectiveData(quest, Seed) == i; ++tick)
        {
            ride->Update(100);
            map.MoveAllCreaturesInMoveList();
        }
        Require(player->GetQuestObjectiveData(quest, Seed) == i + 1, "The native Grow Tree spell missed its distinct seed credit");
        if (i == 0)
        {
            ride->CastSpell(ride, 222728, true);
            Require(player->GetQuestObjectiveData(quest, Seed) == 1, "A repeated cast grew the same tree twice");
            auto* bunny = Actor(map, 55370, 287128);
            auto* trigger = bunny ? bunny->GetAreaObject(222684) : nullptr;
            Require(trigger && trigger->GetCustomEntry() == 12452, "The original Grouper Trigger did not publish at the existing pool hazard");
            map.CreatureRelocation(ride, bunny->GetPositionX(), bunny->GetPositionY(), bunny->GetPositionZ(), 0.f);
            map.MoveAllCreaturesInMoveList();
            trigger->Update(400);
            map.MoveAllCreaturesInMoveList();
            Require(ride->HasAura(222682) && ride->GetExactDist2d(2554.f, 6849.f) < 3.f && player->GetQuestObjectiveData(quest, Seed) == 1,
                "A grouper did not reset the actual Wisp position and preserve the grown seed");
            for (unsigned tick = 0; tick < 80 && ride->HasAura(222682); ++tick)
                ride->Update(100);
            Require(!ride->HasAura(222682), "The native fish stun did not expire");
            if (race == RACE_ORC)
            {

                sScriptMgr->OnPlayerBeforeLogout(player.get());

                Require(!player->GetVehicleBase() && !player->HasAura(219856) && player->GetExactDist(&Landmark) < 10.f &&
                    player->GetQuestObjectiveData(quest, Seed) == 1 && player->getQuestStatus(quest)->SavedScriptData == 1,
                    "Logout did not preserve the first grow receipt and return the player to land");
                auto const savedPosition = player->GetPosition();
                auto const savedGrow = player->getQuestStatus(quest)->SavedScriptData;
                player.reset();
                map.RemoveAllObjectsInRemoveList();
                player = std::make_unique<LootPlayer>(KeepSession(map, "Wisp returning from logout"), map, guid, savedPosition);
                PrepareVisitor(*player, race);
                player->SetLevel(110);
                auto* definition = sQuestDataStore->GetQuestTemplate(quest);
                player->AddQuest(definition, syndrelle);
                player->getQuestStatus(quest)->SavedScriptData = savedGrow;
                for (auto const& objective : definition->GetObjectives())
                    player->SetQuestObjectiveData(definition, &objective, 1);
                player->GetPhaseMgr().NotifyStoresReloaded();
                player->UpdatePosition(Landmark, true);
                Advance(*player, 400);

                ride = FlyToPools(*player, map, *source, quest);
                map.CreatureRelocation(ride, tree->GetPositionX() - 0.6f, tree->GetPositionY(), tree->GetPositionZ(), 0.f);
                map.MoveAllCreaturesInMoveList();
                ride->CastSpell(ride, 222728, true);
                Require(player->GetQuestObjectiveData(quest, Seed) == 1, "A fresh vehicle did not honor the saved grow receipt");
            }
        }
    }
    Require(player->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && !player->GetVehicleBase() && player->IsBeingTeleportedNear() &&
        player->GetTeleportDest().GetExactDist(&Landmark) < 10.f,
        "The last growth did not return the player to Syndrelle in turn-in state");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player->GetGUID();
    player->GetSession()->HandleMoveTeleportAck(ack);
    Advance(*player, 200);

    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = quest;
    reward.QuestGiverGUID = syndrelle->GetGUID();
    reward.ItemChoiceID = sQuestDataStore->GetQuestTemplate(quest)->RewardChoiceItemId[0];
    player->GetSession()->HandleQuestGiverChooseReward(reward);

    Require(player->GetQuestRewardStatus(quest) && player->GetItemCount(130127) == 1 && !player->HasAura(219856),
        "Native Syndrelle turn-in did not grant one ring and clean up the bond");
    std::cout << "PASS Wisp story " << quest << ", race " << unsigned(race) << ": click, pilot seat, flight, fish, eight seeds and ring\n";
}

void CheckWispStory()
{
    auto const migration = sConfigMgr->GetStringDefault("WispStory.Migration", "");
    LoadWispStory(migration);
    Require(sQuestDataStore->GetQuestTemplate(Story) && sQuestDataStore->GetQuestTemplate(Alternate), "Both original story templates must be retained");
    if (migration.empty())
    {
        Require(!sObjectMgr->GetCreatureData(Source), "The missing story Wisp was not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: the story had no placed Wisp\n";
        return;
    }
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
        CheckStoryRoute(race, Story);
    CheckStoryRoute(RACE_HUMAN, Alternate);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckWispStory, false); }
