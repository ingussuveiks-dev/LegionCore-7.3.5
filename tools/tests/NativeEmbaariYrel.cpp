#define EMBAARI_ARRIVAL_NATIVE_SUPPORT_ONLY
#include "NativeEmbaariArrival.cpp"
#include "EmbaariYrel.h"
#include "MotionMaster.h"

void AddSC_embaari_yrel();

namespace
{
void CheckEmbaariYrel()
{
    using namespace EmbaariYrel;
    LoadEmbaari(true);
    auto* summonSpell = sSpellMgr->GetSpellInfo(SummonSpell);
    Require(summonSpell && summonSpell->Effects[0]->Effect == SPELL_EFFECT_SUMMON &&
        summonSpell->Effects[0]->MiscValue == Companion && summonSpell->Effects[0]->MiscValueB == Properties,
        "The original 7.3.5 Yrel summon does not match the escort");
#ifndef EMBAARI_YREL_ORIGINAL_BUILD
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_embaari_yrel();
    sScriptMgr->SwapScriptContext(true);
#endif

    constexpr uint32 playerId = 330752;
    Map field(Shadowmoon, 0, 0, DIFFICULTY_NONE);
    MapInstanced parent(EmbaariYrel::Lunarfall, 0);
    GarrisonMap home(EmbaariYrel::Lunarfall, 0, playerId, &parent, ObjectGuid::Create<HighGuid::Player>(playerId));
    LootPlayer player(KeepSession(home, "Yrel's traveling companion"), home, playerId, SpawnPoint(YrelSpawn));
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(91);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    ResourceGarrison estate(player);
    player.*Access(ResourceGarrisonTag{}) = &estate;
    struct Detach
    {
        LootPlayer& player;
        ~Detach() { player.*Access(ResourceGarrisonTag{}) = nullptr; player.GetSession()->SetPlayer(nullptr); }
    } detach{player};
    Require(estate.Create(SITE_ID_GARRISON_ALLIANCE, true), "The player's Lunarfall could not be established");
    auto& questgiver = FindActor(player, Yrel, YrelSpawn);
    sScriptMgr->OnUpdate(&player, 1100);
    Require(!FindCompanion(player), "Yrel appeared before the quest was accepted");
    player.SetRewardedQuest(Mission);
    Accept(player, questgiver, Welcome);
    Require(player.GetQuestStatus(Welcome) == QUEST_STATUS_INCOMPLETE, "Yrel did not offer the original quest");
    sScriptMgr->OnUpdate(&player, 1100);
    Advance(player, 200);
#ifdef EMBAARI_YREL_ORIGINAL_BUILD
    Require(player.GetSummonList(Companion)->empty(), "The original build unexpectedly summoned a companion");
    std::cout << "EXPECTED COUNTERFACTUAL the Lunarfall quest starts without its native Yrel follower\n";
    return;
#endif

    auto* companion = FindCompanion(player);
    Require(companion && companion->IsInPersonnalVisibilityList(player.GetGUID()), "The native spell did not publish the owner's private Yrel");
    Require(companion->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE,
        "The companion is not following the player");
    ObjectGuid const first = companion->GetGUID();
    player.CastSpell(&player, SummonSpell, true);
    Advance(player, 200);
    Require(player.GetSummonList(Companion)->size() == 1 && FindCompanion(player)->GetGUID() == first,
        "A repeated native cast created a duplicate companion");

    LootPlayer guest(KeepSession(home, "Lunarfall visitor"), home, playerId + 1, player.GetPosition());
    PrepareVisitor(guest, RACE_HUMAN);
    guest.AddQuest(sQuestDataStore->GetQuestTemplate(Welcome), nullptr);
    sScriptMgr->OnUpdate(&guest, 1500);
    Require(!guest.canSeeOrDetect(companion) && !FindCompanion(guest), "The visitor accessed a private Yrel or spawned one in another garrison");
    guest.GetSession()->SetPlayer(nullptr);

    Position const trail = {1283.87f, 34.7049f, 75.6997f, 0.0f};
    Require(player.GetQuestStatus(Welcome) == QUEST_STATUS_INCOMPLETE, "Yrel awarded arrival in Lunarfall");
    EnterQuestMap(player, field, trail);
    companion->AI()->UpdateAI(100);
    sScriptMgr->OnPlayerEnterMap(&field, &player);
    sScriptMgr->OnUpdate(&player, 1100);
    Advance(player, 200);
    companion = FindCompanion(player);
    Require(companion && companion->GetMap() == &field && companion->GetGUID() != first,
        "Yrel did not recover as a private follower in Shadowmoon Valley");

    Position const followerStart = companion->GetPosition();
    Position trailStep = trail;
    trailStep.m_positionY -= 8.0f;
    trailStep.m_positionZ = field.GetHeight(player.GetPhases(), trailStep.GetPositionX(),
        trailStep.GetPositionY(), trailStep.GetPositionZ() + 3.0f);
    Require(std::abs(trailStep.GetPositionZ() - trail.GetPositionZ()) < 4.0f, "The follow probe did not find the original trail surface");
    Move(player, trailStep);
    for (unsigned tick = 0; tick < 35; ++tick)
    {
        companion->Update(100);
        Advance(player, 100);
    }
    Require(companion->GetExactDist(followerStart) > 2.0f && companion->IsWithinDistInMap(&player, 6.0f),
        "Yrel did not follow along the native trail");

    Position const grove = {1677.27f, -53.3837f, 117.5851f, 0.0f};
    Move(player, grove);
    player.UpdateZone(ShadowmoonValley, GloomshadeGrove);
    Require(player.GetAreaId() == GloomshadeGrove, "The original Gloomshade approach did not resolve");
    companion->AI()->UpdateAI(100);
    sScriptMgr->OnUpdate(&player, 1100);
    Require(!FindCompanion(player), "The companion followed into Gloomshade");
    Move(player, trail);
    player.UpdateZone(ShadowmoonValley, 6922);
    sScriptMgr->OnUpdate(&player, 1100);
    Advance(player, 200);
    companion = FindCompanion(player);
    Require(companion && player.GetQuestStatus(Welcome) == QUEST_STATUS_INCOMPLETE, "Leaving Gloomshade did not restore Yrel cleanly");

    auto const slot = player.FindQuestSlot(Welcome);
    Require(slot < MAX_QUEST_LOG_SIZE, "The escort lost its accepted quest slot");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = slot;
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(companion->IsQuestObjectExpired() && !FindCompanion(player), "Abandoning left an active personal escort");

    EnterQuestMap(player, home, SpawnPoint(YrelSpawn));
    Accept(player, questgiver, Welcome);
    sScriptMgr->OnUpdate(&player, 1100);
    Advance(player, 200);
    Require(FindCompanion(player), "A restarted quest did not replace Yrel");
    auto& sister = FindSamaara(field, VillageSpawn);
    Position approach = sister.GetPosition();
    approach.m_positionX += 10.0f;
    EnterQuestMap(player, field, approach);
    player.SetPhaseId({4996}, false);
    sScriptMgr->OnUpdate(&player, 1100);
    Advance(player, 200);
    companion = FindCompanion(player);
    Require(companion, "The escort is missing when arriving at Samaara");
    // The test map transition prepares the actor's original phase explicitly.
    player.SetPhaseId({4996}, false);
    Require(player.IsWithinDistInMap(&sister, 20.0f), "Player phase no longer matches the original village actor");
    companion->AI()->UpdateAI(100);
    Require(companion->GetMotionMaster()->GetCurrentMovementGeneratorType() == IDLE_MOTION_TYPE,
        "The escort did not stop for Samaara's conversation");
    companion->AI()->UpdateAI(2500);
    companion->AI()->UpdateAI(4000);
    TriggerArrival(player, sister);
    Require(player.GetQuestStatus(Welcome) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Welcome, Arrival) == 1,
        "The original Samaara did not give the arrival credit");
    Move(player, sister.GetPosition());
    player.SetPhaseId({4996}, false);
    Require(player.CanInteractWithQuestGiver(&sister), "Samaara was unavailable for the actual turn-in");
    Reward(player, sister, Welcome);
    Require(player.GetQuestRewardStatus(Welcome) && !FindCompanion(player), "The turn-in did not clear the accepted personal escort");
    std::cout << "PASS private Yrel summon, map transition, Gloomshade pause, retry, conversation and turn-in\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckEmbaariYrel, false); }
