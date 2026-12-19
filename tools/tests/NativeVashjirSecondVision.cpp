#define VASHJIR_FIRST_VISION_SUPPORT_ONLY
#include "NativeVashjirFirstVision.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "MotionMaster.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"
#include "VashjirTerraceWavespeaker.h"

namespace
{
constexpr uint32 SecondFocusSpawn = 800101, SecondMaiden = 41225, StoryCredit = 41221;
constexpr uint32 HerLadysWord = 25858, NoTrespass = 25859, StolenProperty = 25862, ChosenBurden = 25863, Culmination = 26191;
constexpr uint32 ShamanQuest = 25861, Executioner = 41457, ExecutionerSpawn = 202244;

void LoadSecondVision()
{
    LoadBarrensQuests(
#include "NativeVashjirSecondVision.inc"
        , 10);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(160976,161689,161778,161905,161907,162054,163836,202244,202245,910800) OR guid BETWEEN 160736 AND 160748 OR guid BETWEEN 910831 AND 910849");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(800100,800101,106364)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(25755,25858,25859,25861,25862,25863,25892,25966,25967,26191)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(25755,25858,25859,25861,25862,25863,25892,25966,25967,26191)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE id=203305 AND quest=25863");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE id=203305 AND quest=25862");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(41049,41455,41456,41457,41537)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=13 AND SourceEntry=77292) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(25858,25859,25861,25862,25863,26191)) OR (SourceTypeOrReferenceId IN(14,15) AND SourceGroup IN(41049,41455,41456))");
    bool const terrace = std::getenv("LEGION_VASHJIR_TERRACE_CHECK") != nullptr;
    if (terrace)
        LoadTerraceBindings(std::getenv("LEGION_VASHJIR_TERRACE_MIGRATION"), std::getenv("LEGION_VASHJIR_TERRACE_RIDE_MIGRATION"));
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    if (terrace)
        ReloadTerraceBindings();
    if (std::getenv("LEGION_VASHJIR_TERRACE_RIDE_MIGRATION"))
        sObjectMgr->LoadNPCSpellClickSpells();

    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellTargetPositions();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    sQuestDataStore->LoadPointsOfInterest();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 911000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 801000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_zone_vashjir();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

GameObject& BindObject(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry, "An original second-vision object is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, entry, spawn));
    Require(object && object->isSpawned(), "A second-vision object failed to publish");
    return *object;
}

void TalkToAdviser(LootPlayer& player, Creature& maiden, Creature& adviser)
{
    SwimTo(player, maiden, adviser.GetPosition());
    player.PrepareGossipMenu(&adviser, adviser.GetEntry(), true);
    player.SendPreparedGossip(&adviser);
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = adviser.GetGUID();
    select.GossipID = adviser.GetEntry();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    Require(player.GetQuestObjectiveData(HerLadysWord, adviser.GetEntry()) == 1, "A real adviser gossip selection did not give its own report");
}

void CheckHighShaman(Map& map, LootPlayer& player, Creature& maiden, bool horde)
{
    Creature* executioner = GetActor(map, Executioner, ExecutionerSpawn);
    Creature* shaman = GetActor(map, 41537, 202245);
    Require(player.GetQuestStatus(ShamanQuest) == QUEST_STATUS_INCOMPLETE, "The authentic executioner did not offer his optional errand");

    Position position = shaman->GetPosition();
    SwimTo(player, maiden, position);
    if (horde)
    {
        LootPet pet(player, map);
        pet.setFaction(player.getFaction());
        pet.SetPhaseMask(player.GetPhaseMask(), false);
        pet.SetPhaseId(player.GetPhases(), false);
        pet.SetOwnerGUID(ObjectGuid::Empty);
        player.SetMinion(&pet, true);
        pet.CombatStart(shaman);
        pet.DealDamage(shaman, shaman->GetMaxHealth(), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        player.SetMinion(&pet, false);
    }
    else
    {
        maiden.CombatStart(shaman);
        maiden.DealDamage(shaman, shaman->GetMaxHealth(), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }
    Require(shaman->IsAlive() && shaman->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE &&
        !player.GetQuestObjectiveData(ShamanQuest, Executioner), "A lethal strike skipped the living shaman's native follow or awarded early credit");

    Position const arrival = executioner->GetPosition();
    SwimTo(player, maiden, arrival);
    map.CreatureRelocation(shaman, arrival.GetPositionX() + 2.0f, arrival.GetPositionY(), arrival.GetPositionZ(), arrival.GetOrientation());
    map.MoveAllCreaturesInMoveList();
    for (uint32 elapsed = 0; elapsed < 20000; elapsed += 100)
    {
        executioner->Update(100);
        shaman->Update(100);
    }
    Require(player.GetQuestStatus(ShamanQuest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(ShamanQuest, Executioner) == 1,
        "The real binding failed to credit the errand once");
    Require(!shaman->IsAlive(), "The executioner's final authored speech failed to kill the bound shaman");
    Reward(player, *executioner, ShamanQuest);
    Require(player.GetQuestRewardStatus(ShamanQuest), "The real executioner did not reward the completed errand");
}

void CheckSecondVision()
{
    LoadSecondVision();
    Map map(0, 331, 0, DIFFICULTY_NONE);
    bool const horde = sConfigMgr->GetBoolDefault("NativeVashjirSecondVision.Horde", false);
    uint32 const wrapper = horde ? 25966 : 25755;
    Creature* speaker = horde ? GetActor(map, 40919, 161907) : GetActor(map, 39881, 161905);
    bool const terrace = std::getenv("LEGION_VASHJIR_TERRACE_CHECK") != nullptr;
    bool const terraceFixed = std::getenv("LEGION_VASHJIR_TERRACE_MIGRATION") != nullptr;
    LootPlayer player(KeepSession(map, "Vashj'ir second Battlemaiden native probe"), map, terrace ? 6601996 : 762, speaker->GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(81);
    Accept(player, *speaker, wrapper);
    Require(player.GetQuestStatus(wrapper) == QUEST_STATUS_INCOMPLETE, "The Wavespeaker did not give the second vision");

    GameObject& initial = BindObject(map, Focus, FocusSpawn);
    Visit(player, initial.GetPosition());
    UseBlade(player);
    Require(!player.GetVehicleBase(), "The first focus admitted a second-vision attempt");

    GameObject& focus = BindObject(map, Focus, SecondFocusSpawn);
    Visit(player, focus.GetPosition());
    Creature* horse = terrace ? GetActor(map, LosingGround::Departure, LosingGround::DepartureSpawn) : nullptr;
    uint32 const terraceSpeaker = VashjirTerraceWavespeaker::EntryFor(player);
    if (horse)
    {
        horse->AI()->MoveInLineOfSight_Safe(&player);
        Require(!Owned(player, terraceSpeaker), "The terrace published a reward actor for an incomplete vision");
    }
    UseBlade(player);
    Creature* maiden = Owned(player, SecondMaiden);
    Require(maiden && maiden->HasQuestObjectScope() && player.GetVehicleBase() == maiden && player.GetUnitBeingMoved() == maiden &&
        player.HasAura(77565) && !player.GetQuestObjectiveData(wrapper, StoryCredit), "The Blade did not establish the real second vehicle and phase");

    Creature* firstLady = GetActor(map, 42076, 910831);
    SwimTo(player, *maiden, firstLady->GetPosition());
    Accept(player, *firstLady, HerLadysWord);
    Require(player.GetQuestStatus(HerLadysWord) == QUEST_STATUS_INCOMPLETE, "The real first Lady Naz'jar did not offer the report chain");
    TalkToAdviser(player, *maiden, *GetActor(map, 41049, 910800));
    TalkToAdviser(player, *maiden, *GetActor(map, 41455, 910832));
    TalkToAdviser(player, *maiden, *GetActor(map, 41456, 161689));
    Require(player.GetQuestStatus(HerLadysWord) == QUEST_STATUS_COMPLETE, "The three separate advisers did not complete By Her Lady's Word");

    Creature* azjentus = GetActor(map, 42074, 910833);
    SwimTo(player, *maiden, azjentus->GetPosition());
    Reward(player, *azjentus, HerLadysWord);
    Accept(player, *azjentus, NoTrespass);
    Require(player.GetQuestStatus(NoTrespass) == QUEST_STATUS_INCOMPLETE, "Azjentus did not start No Trespass Forgiven");
    for (uint64 spawn : {160736ULL, 160737ULL, 160738ULL, 160739ULL, 160740ULL, 160741ULL, 160742ULL, 160743ULL, 160744ULL,
        160745ULL, 160746ULL, 160747ULL, 160748ULL, 910840ULL, 910841ULL, 910842ULL, 910843ULL, 910844ULL, 910845ULL, 910846ULL})
    {
        Creature* defender = GetActor(map, 41105, spawn);
        SwimTo(player, *maiden, defender->GetPosition());
        KillInVision(player, *maiden, *defender);
    }
    Require(player.GetQuestStatus(NoTrespass) == QUEST_STATUS_COMPLETE, "Twenty actual ledge kills did not complete the native quest");
    SwimTo(player, *maiden, azjentus->GetPosition());
    Reward(player, *azjentus, NoTrespass);

    Creature* executioner = GetActor(map, Executioner, ExecutionerSpawn);
    SwimTo(player, *maiden, executioner->GetPosition());
    Accept(player, *executioner, ShamanQuest);
    if (horde)
        CheckHighShaman(map, player, *maiden, true);

    Creature* guard = GetActor(map, 41476, 161778);
    SwimTo(player, *maiden, guard->GetPosition());
    Accept(player, *guard, StolenProperty);
    Require(player.GetQuestStatus(StolenProperty) == QUEST_STATUS_COMPLETE, "The original guard did not offer Stolen Property");
    GameObject& crucible = BindObject(map, 203305, 106364);
    SwimTo(player, *maiden, crucible.GetPosition());
    Reward(player, crucible, StolenProperty);
    Accept(player, crucible, ChosenBurden);
    Require(player.GetQuestRewardStatus(StolenProperty) && player.GetQuestStatus(ChosenBurden) == QUEST_STATUS_COMPLETE,
        "The actual Crucible failed to receive Stolen Property and offer Chosen Burden");

    Creature* upperLady = GetActor(map, 42076, 910834);
    SwimTo(player, *maiden, upperLady->GetPosition());
    Reward(player, *upperLady, ChosenBurden);
    Accept(player, *upperLady, Culmination);
    Require(player.GetQuestRewardStatus(ChosenBurden) && player.GetQuestStatus(Culmination) == QUEST_STATUS_NONE,
        "The ridge turn-in skipped the final physical audience");

    Creature* finalLady = GetActor(map, 42076, 160976);
    SwimTo(player, *maiden, finalLady->GetPosition());
    Accept(player, *finalLady, Culmination);
    Require(player.GetQuestStatus(Culmination) == QUEST_STATUS_COMPLETE && !player.GetQuestObjectiveData(wrapper, StoryCredit),
        "The final audience was not separate from the credited reward");
    Reward(player, *finalLady, Culmination);
    Require(player.GetQuestStatus(wrapper) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(wrapper, StoryCredit) == 1 &&
        player.GetVehicleBase() == maiden, "The real culmination reward did not record one vision credit and preserve the exit choice");

    WorldPackets::Vehicle::RequestVehicleExit exit{WorldPacket(CMSG_REQUEST_VEHICLE_EXIT)};
    player.GetSession()->HandleRequestVehicleExit(exit);
    Require(!player.GetVehicleBase() && !player.HasAura(77565) && !player.HasAura(77665) && player.GetUnitBeingMoved() == &player,
        "The second vision did not return ordinary control on exit");
    AcknowledgeReturn(player, focus);
    // The fixture advances Unit updates directly, so finish the normal Player phase update after the teleport.
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    maiden->m_Events.Update(200);
    map.RemoveAllObjectsInRemoveList();
    Creature* turnIn = speaker;
    uint32 const follow = LosingGround::QuestFor(player);
    if (horse)
    {
        Require(VashjirTerraceWavespeaker::NeedsSpeaker(player), "The acknowledged second-vision return did not satisfy the terrace admission state");
        Require(horse->InSamePhase(&player) && horse->GetExactDist(&player) < 40.f,
            "The acknowledged return does not reach the phase and range of the original seahorse");
        horse->AI()->MoveInLineOfSight_Safe(&player);
        turnIn = Owned(player, terraceSpeaker);
        if (!terraceFixed)
        {
            Require(!turnIn, "The baseline needs the absent terrace wavespeaker after actual return");
            player.GetSession()->SetPlayer(nullptr);
            std::cout << "EXPECTED COUNTERFACTUAL the genuine vision returns to Nar'shola Terrace without its questgiver\n";
            return;
        }
        if (!turnIn)
        {
            auto const cast = player.CastSpell(horse, VashjirTerraceWavespeaker::PostVision, true);
            throw std::runtime_error("The terrace anchor did not publish its actor. Binding: " + std::string(horse->GetScriptName()) +
                ", direct diagnostic cast result: " + std::to_string(cast));
        }
        Require(turnIn && turnIn->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == VashjirTerraceWavespeaker::PostVision &&
            turnIn->IsInPersonnalVisibilityList(player.GetGUID()) && !player.GetQuestRewardStatus(wrapper),
            "The native terrace trigger did not publish the correct private speaker after returning");
        horse->AI()->MoveInLineOfSight_Safe(&player);
        Require(player.GetSummonList(terraceSpeaker)->size() == 1, "A second visit duplicated the terrace speaker");
        Visit(player, turnIn->GetPosition());
        LootPlayer visitor(KeepSession(map, "Vashj'ir terrace visitor"), map, 6601997, turnIn->GetPosition());
        PrepareVisitor(visitor, horde ? RACE_ORC : RACE_HUMAN);
        visitor.SetLevel(81);
        Require(!visitor.GetNPCIfCanInteractWith(turnIn->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER) &&
            visitor.GetQuestDialogStatus(turnIn) == QuestGiverStatus::None, "A bystander could interact with someone else's terrace speaker");
        visitor.GetSession()->SetPlayer(nullptr);
        Accept(player, *turnIn, follow);
        Require(!player.IsActiveQuest(follow), "The terrace skipped the actual vision reward");
    }
    else
        Visit(player, speaker->GetPosition());

    Reward(player, *turnIn, wrapper);
    Accept(player, *turnIn, follow);
    Require(player.GetQuestRewardStatus(wrapper) && player.GetQuestStatus(follow) != QUEST_STATUS_NONE,
        "The original Wavespeaker did not reward the finished second vision and continue the faction chain");

    if (terraceFixed)
    {
        ObjectGuid const previousSpeaker = turnIn->GetGUID();
        turnIn->AI()->UpdateAI(100);
        map.RemoveAllObjectsInRemoveList();
        Require(!map.GetCreature(previousSpeaker), "The terrace speaker remained after its handoff");
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(follow);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        horse->AI()->MoveInLineOfSight_Safe(&player);
        auto* recovered = Owned(player, terraceSpeaker);
        Require(recovered && recovered->GetGUID() != previousSpeaker, "A rewarded vision could not recover the abandoned follow-up at the terrace");
        Accept(player, *recovered, follow);
        Require(player.IsActiveQuest(follow), "The recovered speaker did not offer the original follow-up again");
        std::cout << "PASS actual second-vision return, private native Wavespeaker trigger, terrace reward, and abandon recovery\n";

        if (std::getenv("LEGION_VASHJIR_TERRACE_RIDE_MIGRATION"))
        {
            Visit(player, horse->GetPosition());
            WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
            click.SpellClickUnitGuid = horse->GetGUID();
            player.GetSession()->HandleSpellClick(click);
            Creature* mount = Owned(player, LosingGround::Seahorse);
            Require(mount && mount->GetVehicleKit(), "Acceptance on the terrace did not unlock the original horse's click");
            for (uint32 elapsed = 0; elapsed < 1000; elapsed += 100)
            {
                player.Unit::Update(100);
                mount->Update(100);
                map.MoveAllCreaturesInMoveList();
            }
            Require(player.GetVehicleBase() == mount && mount->GetVehicleKit()->GetPassenger(0) == &player &&
                !player.GetQuestObjectiveData(follow, LosingGround::LookoutFor(player)),
                "The terrace-to-horse handoff did not board the original seat or credited the distant lookout early");
            ObjectGuid const mountGuid = mount->GetGUID();
            player.ExitVehicle();
            for (uint32 elapsed = 0; elapsed < 2000; elapsed += 100)
            {
                player.Unit::Update(100);
                if (Creature* retiringMount = map.GetCreature(mountGuid))
                    retiringMount->Update(100);
                map.MoveAllCreaturesInMoveList();
                map.RemoveAllObjectsInRemoveList();
            }
            Require(!player.GetVehicle() && !map.GetCreature(mountGuid) && player.movespline->Finalized(),
                "The continued seahorse did not finish its exit movement and clean up");
            // The test will now reposition to the cave and back, skipping the ordinary swimming time.
            GameTime::UpdateGameTimers();
            std::cout << "PASS the terrace quest enables the original seahorse click and passenger seat\n";
        }
    }

    if (!horde)
    {
        Visit(player, speaker->GetPosition());
        Require(!player.HasItemCount(Blade, 1, true), "The main reward should consume its original quest source blade");
        WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        hello.Unit = speaker->GetGUID();
        player.GetSession()->HandleGossipHelloOpcode(hello);
        WorldPackets::NPC::GossipSelectOption replacement{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
        replacement.GossipUnit = speaker->GetGUID();
        replacement.GossipIndex = 0;
        player.GetSession()->HandleGossipSelectOption(replacement);
        player.GetSession()->HandleGossipSelectOption(replacement);
        Require(player.GetItemCount(Blade, true) == 1, "The original Wavespeaker did not replace exactly one consumed quest blade");
        Visit(player, focus.GetPosition());
        // The probe advances unit events without advancing the global cooldown clock.
        player.RemoveSpellCooldown(77292, false);
        UseBlade(player);
        maiden = Owned(player, SecondMaiden);
        Require(maiden && player.GetVehicleBase() == maiden, "The unfinished optional errand did not admit re-entry after the main reward");
        CheckHighShaman(map, player, *maiden, false);
        player.GetSession()->HandleRequestVehicleExit(exit);
        AcknowledgeReturn(player, focus);
    }

    std::cout << "PASS native second Battlemaiden from the authentic blade and three audiences through the ledge, crucible, culmination, exit and Wavespeaker\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckSecondVision, false);
}
