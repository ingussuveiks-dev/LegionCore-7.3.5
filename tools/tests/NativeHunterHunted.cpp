#define main RetainedKhadgarTaskMain
#include "NativeKhadgarTask.cpp"
#undef main
#include "KhadgarTask.h"

namespace
{
constexpr uint32 Hunt = 36006, Touch = 36007;
constexpr uint32 FelFire = 85132, Garona = 85134, FindTrail = 84938, TrackGarona = 84939, CornerGarona = 84940;
constexpr uint32 DefeatGarona = 84941, CaptureGarona = 84942;
constexpr uint32 Flames = 170047, Poison = 171149, Defeat = 178041, Capture = 170076, Conclusion = 173712;
Position const TowerPoint{3168.f, 754.f, 81.32f, 0.f};
Position const Courtyard{3175.99f, 777.092f, 78.39f, 0.f};
Position const FirstTrail{3212.82f, 777.13f, 80.28f, 0.f};
Position const LowTrail{3135.f, 633.f, -0.376f, 0.f};
Position const Ambush{3129.34f, 604.23f, -0.379f, 0.f};
Position const Entrance{3296.29f, 812.9f, 1.24f, 0.f};
Position const Cave{3236.67f, 818.87f, -0.69f, 0.f};

void WalkHunter(LootPlayer& player, Position const& location)
{
    player.UpdatePosition(location.GetPositionX(), location.GetPositionY(), location.GetPositionZ(), location.GetOrientation());
    sScriptMgr->OnUpdate(&player, 250);
}

bool HunterCredit(Player const& player, uint32 objective)
{
    return player.GetQuestObjectiveData(Hunt, objective) == 1;
}

Creature* PersonalHunterActor(Player& player, uint32 entry, uint32 marker)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* actor = player.GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
            actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == marker)
            return actor;
    return nullptr;
}

void HunterAccept(LootPlayer& player)
{
    WalkHunter(player, Courtyard);
    auto* cordana = PersonalHunterActor(player, KhadgarTask::Cordana, KhadgarTask::SecondScryingCleanup);
    Require(cordana && cordana->hasQuest(Hunt), "The genuine Cordana after the second scrying is not available");
    Accept(player, *cordana, Hunt);
    Require(player.GetQuestStatus(Hunt) == QUEST_STATUS_INCOMPLETE, "Cordana did not accept Hunter: Hunted");
}

void RewardHunt(LootPlayer& player, Creature const& cordana)
{
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = cordana.GetGUID();
    reward.QuestID = Hunt;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
}

void CheckSavedHunt(Map& tower, bool baseline)
{
    auto schema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Hunt reload requires the private character schema");
    auto occupied = CharacterDatabase.Query("SELECT "
        "(SELECT COUNT(*) FROM character_queststatus WHERE guid BETWEEN 360064 AND 360069) + "
        "(SELECT COUNT(*) FROM character_queststatus_objectives WHERE guid BETWEEN 360064 AND 360069)");
    Require(occupied && !occupied->Fetch()[0].GetUInt64(), "Hunt reload IDs already have saved progress");
    struct SavedRows
    {
        ~SavedRows()
        {
            CharacterDatabase.DirectExecute("DELETE FROM character_queststatus_objectives WHERE guid BETWEEN 360064 AND 360069 AND quest=36006 AND account=0");
            CharacterDatabase.DirectExecute("DELETE FROM character_queststatus WHERE guid BETWEEN 360064 AND 360069 AND quest=36006 AND account=0");
        }
    } rows;

    auto const* quest = sQuestDataStore->GetQuestTemplate(Hunt);
    std::array<uint32, 6> const missingObjectives {FindTrail, TrackGarona, CornerGarona, DefeatGarona, CaptureGarona, 0};
    Require(quest && quest->GetObjectives().size() == missingObjectives.size() - 1, "The five hunt objectives are missing");
    uint32 guid = 360064;
    for (uint32 missing : missingObjectives)
    {
        LootPlayer player(KeepSession(tower, "Saved Hunter: Hunted"), tower, guid++, Courtyard);
        PrepareVisitor(player, RACE_HUMAN);
        player.SetLevel(100);
        player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player.SetRewardedQuest(KhadgarTask::SecondScryingQuest);
        CharacterDatabase.DirectPExecute("INSERT INTO character_queststatus (guid,quest,status,timer,account) "
            "VALUES (%u,36006,%u,0,0)", player.GetGUIDLow(), uint32(QUEST_STATUS_COMPLETE));
        for (auto const& objective : quest->GetObjectives())
        {
            Require(objective.Amount == 1 && objective.StorageIndex >= 0, "A hunt objective changed amount or storage");
            if (uint32(objective.ObjectID) != missing)
                CharacterDatabase.DirectPExecute("INSERT INTO character_queststatus_objectives (guid,quest,objective,data,account) "
                    "VALUES (%u,36006,%d,1,0)", player.GetGUIDLow(), int32(objective.StorageIndex));
        }
        (player.*Access(LoadScryingStatusTag{}))(ReadSavedScrying(player, CHAR_SEL_CHARACTER_QUESTSTATUS));
        auto const slot = player.FindQuestSlot(Hunt);
        Require(slot < MAX_QUEST_LOG_SIZE && bool(player.GetQuestSlotState(slot) & QUEST_STATE_COMPLETE), "Saved hunt did not load");
        (player.*Access(LoadScryingObjectivesTag{}))(ReadSavedScrying(player, CHAR_SEL_CHARACTER_QUESTSTATUS_OBJECTIVES));
        bool const complete = baseline || !missing;
        Require(player.GetQuestStatus(Hunt) == (complete ? QUEST_STATUS_COMPLETE : QUEST_STATUS_INCOMPLETE) &&
            bool(player.GetQuestSlotState(slot) & QUEST_STATE_COMPLETE) == complete && player.CanRewardQuest(quest, false) == complete,
            "Loaded hunt accepted a false completion or lost earned completion");
        for (uint32 objective : missingObjectives)
            if (objective)
                Require(HunterCredit(player, objective) == (objective != missing), "Hunt reload changed a stored objective");
        if (baseline)
            continue;

        WalkHunter(player, Courtyard);
        Require(player.HasAura(Conclusion) == complete, "Cordana's conclusion did not match persisted hunt progress");
        if (missing == FindTrail)
        {
            WalkHunter(player, FirstTrail);
            Require(HunterCredit(player, FindTrail) && player.GetQuestStatus(Hunt) == QUEST_STATUS_COMPLETE,
                "A later receipt blocked recovery of the missing trail");
        }
        if (missing == DefeatGarona)
        {
            WalkHunter(player, Cave);
            auto* garona = PersonalHunterActor(player, Garona, Defeat);
            Require(garona && garona->IsAlive(), "A later receipt blocked recovery of the missing cave fight");
            player.DealDamage(garona, uint32(garona->GetHealth()));
            for (unsigned step = 0; step < 15 && !HunterCredit(player, DefeatGarona); ++step)
            {
                garona->Unit::Update(100);
                Tick(player, 100);
            }
            Require(HunterCredit(player, DefeatGarona) && garona->IsAlive() && player.GetQuestStatus(Hunt) == QUEST_STATUS_COMPLETE,
                "Recovering the missing fight did not finish through the native surrender");
        }
        sScriptMgr->OnPlayerBeforeLogout(&player);
    }

    if (baseline)
        std::cout << "EXPECTED COUNTERFACTUAL Cordana's reward validation accepted a saved hunt missing any one of the five objectives\n";
    else
        std::cout << "PASS saved hunts require all five objectives and resume at the missing trail or surrender\n";
}

void CheckHunterHunted()
{
    auto const* introUpdate = std::getenv("LEGION_KHADGAR_TASK_UPDATE");
    auto const* hunterUpdate = std::getenv("LEGION_HUNTER_HUNTED_UPDATE");
    Require(introUpdate, "Missing released Khadgar scene bindings");
    Load(introUpdate, hunterUpdate);
    VMAP::VMapFactory::createOrGetVMapManager()->setEnableLineOfSightCalc(true);
    Map tower(MapId, 328, 0, DIFFICULTY_NONE);
    tower.LoadGrid(TowerPoint.GetPositionX(), TowerPoint.GetPositionY());
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Khadgar, KhadgarSpawn));
    auto const* touch = sQuestDataStore->GetQuestTemplate(Touch);
    Require(khadgar && touch && khadgar->hasQuest(Touch), "The original Khadgar upgrade offer is missing from the fixture");

    if (hunterUpdate)
    {
        bool const baseline = std::getenv("LEGION_HUNTER_HUNTED_RECOVERY_BASELINE");
        CheckSavedHunt(tower, baseline);
        if (baseline)
            return;
    }

    LootPlayer alliance(KeepSession(tower, "Alliance Hunter: Hunted"), tower, 360061, Courtyard);
    LootPlayer horde(KeepSession(tower, "Horde Hunter: Hunted"), tower, 360062, Courtyard);
    LootPlayer witness(KeepSession(tower, "Unrelated Hunter witness"), tower, 360063, Courtyard);
    for (auto* player : {&alliance, &horde, &witness})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(100);
        player->SetMaxHealth(250000);
        player->SetHealth(player->GetMaxHealth());
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player->SetRewardedQuest(KhadgarTask::SecondScryingQuest);
    }
    HunterAccept(alliance);
    HunterAccept(horde);

    if (!hunterUpdate)
    {
        for (auto const& step : {FirstTrail, LowTrail, Ambush, Entrance, Cave})
            WalkHunter(alliance, step);
        Require(!PersonalHunterActor(alliance, FelFire, Flames) && !PersonalHunterActor(alliance, Garona, Defeat) &&
            !HunterCredit(alliance, FindTrail) && alliance.CanTakeQuest(touch, false),
            "The old pursuit or premature Touch offer changed since the audit");
        std::cout << "EXPECTED COUNTERFACTUAL the native accepted hunt had no trail, ambush, combat or capture, and Khadgar admitted the upgrade early\n";
        return;
    }

    Group party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(36006, 0);
    sGroupMgr->AddGroup(&party);
    struct Detach
    {
        Group& Party;
        LootPlayer& A;
        LootPlayer& B;
        ~Detach() { A.SetGroup(nullptr, 0); B.SetGroup(nullptr, 0); sGroupMgr->RemoveGroup(&Party); }
    } detach{party, alliance, witness};
    for (auto* player : {&alliance, &witness})
    {
        player->SetGroup(&party, 0);
        Group::MemberSlot slot;
        slot.Guid = player->GetGUID();
        slot.Class = player->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
    }
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);

    for (auto* player : {&alliance, &horde})
    {
        Require(!player->CanTakeQuest(touch, false), "Khadgar admitted the upgrade before Cordana's actual turn-in");
        WalkHunter(*player, Cave);
        player->CastSpell(player, Capture, true);
        Require(!HunterCredit(*player, TrackGarona) && !HunterCredit(*player, CornerGarona) && !HunterCredit(*player, CaptureGarona),
            "Skipping the trail or directly casting the rune awarded an objective");
        WalkHunter(*player, FirstTrail);
        Require(HunterCredit(*player, FindTrail), "The actual first flame did not locate Garona's trail");
        if (player == &alliance)
        {
            WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
            abandon.Entry = player->FindQuestSlot(Hunt);
            player->GetSession()->HandleQuestLogRemoveQuest(abandon);
            HunterAccept(*player);
            WalkHunter(*player, Ambush);
            Require(!HunterCredit(*player, FindTrail) && !HunterCredit(*player, TrackGarona), "An abandoned trail finished on the new attempt");
            WalkHunter(*player, FirstTrail);

            player->CompleteQuest(Hunt);
            WalkHunter(*player, Courtyard);
            auto* cordana = PersonalHunterActor(*player, KhadgarTask::Cordana, KhadgarTask::SecondScryingCleanup);
            Require(cordana && !player->HasAura(Conclusion), "False completion started Cordana's conclusion");
            RewardHunt(*player, *cordana);
            Require(!player->GetQuestRewardStatus(Hunt) && !player->CanTakeQuest(touch, false) &&
                player->GetQuestStatus(Hunt) == QUEST_STATUS_INCOMPLETE && HunterCredit(*player, FindTrail),
                "Cordana did not reject and reopen a falsely completed hunt");
        }
        WalkHunter(*player, LowTrail);
        WalkHunter(*player, Ambush);
        auto* ambusher = PersonalHunterActor(*player, Garona, Poison);
        for (unsigned step = 0; step < 20 && !HunterCredit(*player, TrackGarona); ++step)
        {
            if (ambusher && !ambusher->IsDespawn())
                ambusher->Unit::Update(100);
            Tick(*player, 100);
            sScriptMgr->OnUpdate(player, 100);
        }
        if (!HunterCredit(*player, TrackGarona) || !player->HasAura(Poison))
        {
            auto* fire = PersonalHunterActor(*player, FelFire, Flames);
            std::cout << "POINT failed ambush has fire=" << bool(fire) << " index=" << (fire ? fire->GetCustomData() : 99) <<
                " ambusher=" << bool(ambusher) << " aura=" << player->HasAura(Poison) << " tracked=" << HunterCredit(*player, TrackGarona) << '\n';
            if (ambusher)
                std::cout << "POINT ambusher faction=" << ambusher->getFaction() << " hostile=" << ambusher->IsHostileTo(player) <<
                    " cast result=" << unsigned(ambusher->CastSpell(player, Poison, true)) << '\n';
        }
        Require(HunterCredit(*player, TrackGarona) && player->HasAura(Poison), "The native Garona ambush did not poison and advance its owner");
        WalkHunter(*player, Position{Entrance.GetPositionX(), Entrance.GetPositionY(), 24.3f, 0.f});
        Require(!HunterCredit(*player, CornerGarona), "The cave roof triggered the cornered objective");
        WalkHunter(*player, Entrance);
        Require(HunterCredit(*player, CornerGarona), "Actual lower cave entry did not corner Garona");
        WalkHunter(*player, Cave);
        auto* garona = PersonalHunterActor(*player, Garona, Defeat);
        Require(garona && player->canSeeOrDetect(garona), "The cave Garona did not publish for her real hunter");
        WalkHunter(witness, Cave);
        Require(!witness.canSeeOrDetect(garona), "A nearby group member saw another player's private encounter");
        uint32 const health = uint32(garona->GetHealth());
        Require(health > 1, "Garona had no genuine combat health");
        witness.DealDamage(garona, health);
        Require(garona->GetHealth() == health && !HunterCredit(witness, DefeatGarona), "A group witness could fight someone else's Garona");
        if (player == &horde)
        {
            LootPet pet(*player, tower);
            pet.*Access(CoinPetOwner{}) = true;
            pet.DealDamage(garona, health);
        }
        else
            player->DealDamage(garona, health);
        for (unsigned step = 0; step < 15 && (!HunterCredit(*player, DefeatGarona) || player->HasAura(Poison)); ++step)
        {
            garona->Unit::Update(100);
            Tick(*player, 100);
        }
        if (!HunterCredit(*player, DefeatGarona) || player->HasAura(Poison))
            std::cout << "POINT failed surrender race=" << unsigned(player->getRace()) << " health=" << garona->GetHealth() <<
                " state=" << garona->AI()->GetData(1) << " native credit=" << HunterCredit(*player, DefeatGarona) <<
                " poison=" << player->HasAura(Poison) << " distance=" << garona->GetDistance(player) << '\n';
        Require(HunterCredit(*player, DefeatGarona) && garona->IsAlive() && !player->HasAura(Poison) &&
            !HunterCredit(witness, DefeatGarona), "The genuine player or pet finish did not surrender Garona and remove the native poison");
        player->CastSpell(player, Capture, true);
        Require(!HunterCredit(*player, CaptureGarona), "A direct rune cast bypassed Garona's actual surrender gossip");
        if (player == &horde)
        {
            auto const old = garona->GetGUID();
            sScriptMgr->OnPlayerBeforeLogout(player);
            Require(!PersonalHunterActor(*player, Garona, Defeat), "The old cave actor persisted on logout");
            sScriptMgr->OnPlayerLogin(player);
            sScriptMgr->OnUpdate(player, 250);
            garona = PersonalHunterActor(*player, Garona, Defeat);
            Require(garona && garona->GetGUID() != old && HunterCredit(*player, DefeatGarona) &&
                !HunterCredit(*player, CaptureGarona), "Re-entry did not recover the real surrendered captive");
        }
        Open(*player, *garona);
        auto const& gossip = player->PlayerTalkClass->GetGossipMenu();
        Require(gossip.GetItem(0), "The original Incarceration Rune choice is missing");
        WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
        select.GossipUnit = garona->GetGUID();
        select.GossipID = gossip.GetMenuId();
        select.GossipIndex = 0;
        player->GetSession()->HandleGossipSelectOption(select);
        Tick(*player, 6500);
        Require(HunterCredit(*player, CaptureGarona) && player->GetQuestStatus(Hunt) == QUEST_STATUS_COMPLETE,
            "The real rune did not capture the defeated actor and finish all five objectives");
        WalkHunter(*player, Courtyard);
        auto* cordana = PersonalHunterActor(*player, KhadgarTask::Cordana, KhadgarTask::SecondScryingCleanup);
        sScriptMgr->OnUpdate(player, 250);
        Require(cordana && player->HasAura(Conclusion) && !PersonalHunterActor(*player, Khadgar, KhadgarTask::SecondScryingCleanup),
            "The original return scene did not begin at the courtyard receiver or duplicated its own wounded actor");
        RewardHunt(*player, *cordana);
        Require(player->GetQuestRewardStatus(Hunt) && player->CanTakeQuest(touch, false), "The real Cordana turn-in did not unlock the original Khadgar offer");
        WalkHunter(*player, TowerPoint);
        Accept(*player, *khadgar, Touch);
        Require(player->GetQuestStatus(Touch) == QUEST_STATUS_INCOMPLETE, "The original upgrade quest could not be accepted");
    }
    std::cout << "PASS Hunter: Hunted all five objectives and Cordana turn-in for both factions, one-hit player and pet surrender, reconnection and Touch admission\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHunterHunted, false); }
