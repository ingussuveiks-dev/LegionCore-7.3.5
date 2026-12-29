#define main RetainedKhadgarTaskMain
#include "NativeKhadgarTask.cpp"
#undef main
#include "AreaTrigger.h"
#include "AreaTriggerData.h"
#include "KhadgarTask.h"

namespace
{
using KhadgarTask::UnbrokenCircleCredit;
using KhadgarTask::UnbrokenCircleQuest;
using KhadgarTask::UnbrokenCircleScene;
constexpr uint32 RitualOption = 3, Ritual = 170589, CreditSpell = 170590;
constexpr uint32 BeamActor = 87272, BeamSummon = 174588, BeamSpell = 174575, Vision = 174577;
constexpr std::array<uint32, 4> Findings{36009, 36010, 36012, 36013};
Position const TowerPoint{3168.f, 754.f, 81.32f, 0.f};

void AtTower(LootPlayer& player, Position const& location)
{
    player.UpdatePosition(location.GetPositionX(), location.GetPositionY(), location.GetPositionZ(), location.GetOrientation());
}

Creature* PersonalBeam(Player& player)
{
    for (auto const& guid : *player.GetSummonList(BeamActor))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn() &&
            creature->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == BeamSummon)
            return creature;
    return nullptr;
}

void EnterBeam(LootPlayer& player, LootPlayer& witness)
{
    auto* beam = PersonalBeam(player);
    auto* column = beam ? beam->GetAreaObject(BeamSpell) : nullptr;
    Require(beam && column && beam->HasQuestObjectScope() && column->HasQuestObjectScope() &&
        !witness.canSeeOrDetect(column), "The original Foundry column was missing or visible to an outsider");
    AtTower(witness, column->GetPosition());
    column->Update(150);
    Require(!witness.HasAura(Vision, beam->GetGUID()), "The private beam affected a different quest attempt");
    AtTower(player, column->GetPosition());
    Require(column->IsInArea(&player), "The authored ring beam did not contain its owner");
    column->Update(150);
    Require(player.IsAlive() && player.HasAura(Vision, beam->GetGUID()) && ConditionMgr::IsPlayerMeetingCondition(&player, 29342),
        "The original beam did not give its owner the scripted vision condition");
}

void CheckRetry(LootPlayer& player, Creature& khadgar, uint32 interrupted)
{
    Require(!player.HasAura(Ritual) && !player.HasAura(Vision) && !PersonalBeam(player) &&
        player.GetQuestStatus(UnbrokenCircleQuest) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(UnbrokenCircleQuest, UnbrokenCircleCredit), "The interrupted scene retained an aura, actor or credit");
    AtTower(player, TowerPoint);
    uint32 const retry = Start(player, khadgar, UnbrokenCircleScene, Ritual, RitualOption);
    Finish(player, interrupted);
    Require(retry != interrupted && player.HasAura(Ritual) && PersonalBeam(player) &&
        !player.GetQuestObjectiveData(UnbrokenCircleQuest, UnbrokenCircleCredit), "A stale playback packet changed the retry");
    Finish(player, retry, true);
}

void ClaimRing(LootPlayer& player, Creature& khadgar, bool fullBags)
{
    auto const* choices = sDB2Manager.GetQuestPackageItems(604);
    Require(choices && choices->size() == 5, "The original Foundry ring package is incomplete");
    uint32 itemId = 0;
    for (auto const* choice : *choices)
        if (player.CanSelectQuestPackageItem(choice))
        {
            itemId = choice->ItemID;
            break;
        }
    Require(itemId >= 118305 && itemId <= 118309, "The loot specialization could not choose a runic ring");
    WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    packet.QuestGiverGUID = khadgar.GetGUID();
    packet.QuestID = UnbrokenCircleQuest;
    packet.ItemChoiceID = itemId;
    if (fullBags)
    {
        FillCoinBags(player);
        player.GetSession()->HandleQuestGiverChooseReward(packet);
        Require(!player.HasItemCount(itemId) && !player.GetQuestRewardStatus(UnbrokenCircleQuest), "Full bags consumed the valid ring upgrade");
        player.DestroyItemCount(25, player.GetItemCount(25), true);
    }
    player.GetSession()->HandleQuestGiverChooseReward(packet);
    player.GetSession()->HandleQuestGiverChooseReward(packet);
    Require(player.GetQuestRewardStatus(UnbrokenCircleQuest) && player.GetItemCount(itemId) == 1,
        "The original reward packet did not grant one native runic ring");
}

void CheckUnbrokenCircle()
{
    auto const* intro = std::getenv("LEGION_KHADGAR_TASK_UPDATE");
    auto const* hunt = std::getenv("LEGION_HUNTER_HUNTED_UPDATE");
    auto const* kirinTor = std::getenv("LEGION_TOUCH_KIRIN_TOR_UPDATE");
    auto const* foundry = std::getenv("LEGION_FOUNDRY_CIRCLE_UPDATE");
    bool const retryBaseline = std::getenv("LEGION_FOUNDRY_CIRCLE_RETRY_BASELINE");
    Require(intro && hunt && kirinTor, "The earlier released tower quests are required");
    Load(intro, hunt, kirinTor, foundry);
    if (foundry)
    {
        auto bindings = WorldDatabase.Query("SELECT COUNT(*) FROM spell_script_names WHERE "
            "(spell_id, ScriptName) IN ((170590,'spell_talador_khadgar_task_credit'),"
            "(174577,'spell_talador_ring_vision'),(174588,'spell_talador_ritual_anchor'))");
        Require(bindings && bindings->Fetch()[0].GetUInt64() == 3, "The fixture must load each released ritual binding once");
    }
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    sAreaTriggerDataStore->LoadAreaTriggerActionsAndData();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360400);
    ObjectAccessor::SetGuidSize(HighGuid::AreaTrigger, 100000);
    VMAP::VMapFactory::createOrGetVMapManager()->setEnableLineOfSightCalc(true);
    Map tower(MapId, 328, 0, DIFFICULTY_NONE);
    tower.LoadGrid(TowerPoint.GetPositionX(), TowerPoint.GetPositionY());
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Khadgar, KhadgarSpawn));
    auto const* quest = sQuestDataStore->GetQuestTemplate(UnbrokenCircleQuest);
    Require(khadgar && quest && khadgar->hasQuest(UnbrokenCircleQuest), "The original Khadgar offer is missing");
    Require(sSpellMgr->GetSpellInfo(Vision) && sSpellMgr->GetSpellInfo(Vision)->GetDuration() == 28000,
        "The original 28-second vision did not load");

    uint32 const firstCharacter = retryBaseline ? 360380 : 360360;
    LootPlayer alliance(KeepSession(tower, "Alliance Foundry ring upgrade"), tower, firstCharacter, TowerPoint);
    LootPlayer horde(KeepSession(tower, "Horde Foundry ring upgrade"), tower, firstCharacter + 1, TowerPoint);
    LootPlayer witness(KeepSession(tower, "Foundry upgrade without its own beam"), tower, firstCharacter + 2, TowerPoint);
    LootPlayer dispelled(KeepSession(tower, "Foundry upgrade with interrupted vision"), tower, firstCharacter + 3, TowerPoint);
    LootPlayer lost(KeepSession(tower, "Foundry upgrade with missing column"), tower, firstCharacter + 4, TowerPoint);
    LootPlayer disconnected(KeepSession(tower, "Foundry upgrade during logout"), tower, firstCharacter + 5, TowerPoint);
    for (auto* player : {&alliance, &horde, &witness, &dispelled, &lost, &disconnected})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(100);
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player->SetUInt32Value(PLAYER_FIELD_CURRENT_SPEC_ID, SPEC_WARRIOR_ARMS);
        player->SetLootSpecID(SPEC_WARRIOR_ARMS);
        if (!foundry)
        {
            player->SetRewardedQuest(Findings.back());
            Accept(*player, *khadgar, UnbrokenCircleQuest);
            Require(player->IsActiveQuest(UnbrokenCircleQuest), "The original offer did not reproduce admission with only the tablets");
            continue;
        }

        constexpr unsigned allFindings = (1u << Findings.size()) - 1;
        for (unsigned findings = 0; findings <= allFindings; ++findings)
        {
            for (size_t index = 0; index < Findings.size(); ++index)
                if (findings & (1u << index))
                    player->SetRewardedQuest(Findings[index]);
                else
                    player->RemoveRewardedQuest(Findings[index]);
            Accept(*player, *khadgar, UnbrokenCircleQuest);
            Require(player->IsActiveQuest(UnbrokenCircleQuest) == (findings == allFindings),
                "The native offer did not require all four Foundry rewards");
        }
    }

    if (!foundry)
    {
        Open(alliance, *khadgar);
        Choose(alliance, *khadgar, RitualOption);
        Require(!alliance.HasAura(Ritual) && !PersonalBeam(alliance) &&
            !alliance.GetQuestObjectiveData(UnbrokenCircleQuest, UnbrokenCircleCredit), "The original quest unexpectedly ran its Foundry scene");
        std::cout << "EXPECTED COUNTERFACTUAL the native Foundry upgrade had no scene or private beam caller and admitted incomplete prerequisites\n";
        return;
    }

    witness.CompleteQuest(UnbrokenCircleQuest);
    Require(!witness.CanRewardQuest(quest, false) && witness.GetQuestStatus(UnbrokenCircleQuest) == QUEST_STATUS_INCOMPLETE,
        "An old completed log without a real vision objective could take the ring");
    alliance.CastSpell(&alliance, CreditSpell, true);
    Require(!alliance.GetQuestObjectiveData(UnbrokenCircleQuest, UnbrokenCircleCredit), "A direct cleanup cast awarded the upgrade");

    uint32 const canceled = Start(alliance, *khadgar, UnbrokenCircleScene, Ritual, RitualOption);
    Require(PersonalBeam(alliance) && !PersonalBeam(alliance)->GetAreaObject(BeamSpell), "The original beam activated before the native charge interval");
    Finish(alliance, canceled, true);
    Require(!PersonalBeam(alliance) && !alliance.HasAura(Vision), "Cancellation retained the private ring beam");

    uint32 const early = Start(alliance, *khadgar, UnbrokenCircleScene, Ritual, RitualOption);
    Finish(alliance, early);
    Require(!alliance.GetQuestObjectiveData(UnbrokenCircleQuest, UnbrokenCircleCredit), "Premature completion awarded the ring");

    if (!retryBaseline)
    {
        uint32 const missingAnchor = Start(alliance, *khadgar, UnbrokenCircleScene, Ritual, RitualOption);
        auto* beam = PersonalBeam(alliance);
        Require(beam, "The original anchor was missing before the charge");
        beam->DespawnOrUnsummon();
        khadgar->AI()->UpdateAI(1100);
        CheckRetry(alliance, *khadgar, missingAnchor);
    }

    uint32 const human = Start(alliance, *khadgar, UnbrokenCircleScene, Ritual, RitualOption);
    uint32 const orc = Start(horde, *khadgar, UnbrokenCircleScene, Ritual, RitualOption);
    uint32 const withoutBeam = Start(witness, *khadgar, UnbrokenCircleScene, Ritual, RitualOption);
    uint32 const withoutExpiry = Start(dispelled, *khadgar, UnbrokenCircleScene, Ritual, RitualOption);
    uint32 const withoutColumn = Start(lost, *khadgar, UnbrokenCircleScene, Ritual, RitualOption);
    uint32 const logout = Start(disconnected, *khadgar, UnbrokenCircleScene, Ritual, RitualOption);
    Finish(alliance, canceled);
    Require(alliance.HasAura(Ritual) && !alliance.GetQuestObjectiveData(UnbrokenCircleQuest, UnbrokenCircleCredit),
        "An earlier playback changed the replacement Foundry ritual");
    std::cout << "POINT Waiting for the original beam charge" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(26));
    khadgar->AI()->UpdateAI(1100);
    EnterBeam(dispelled, witness);
    dispelled.RemoveAurasDueToSpell(Vision);
    if (!retryBaseline)
    {
        khadgar->AI()->UpdateAI(1100);
        CheckRetry(dispelled, *khadgar, withoutExpiry);
    }
    EnterBeam(lost, witness);
    PersonalBeam(lost)->RemoveAreaObject(BeamSpell);
    Require(lost.HasAura(Vision), "Removing the real column did not retain the stale vision");
    Tick(lost, 28200);
    if (retryBaseline)
    {
        khadgar->AI()->UpdateAI(1100);
        for (auto const& [player, id] : {std::pair{&dispelled, withoutExpiry}, std::pair{&lost, withoutColumn}})
        {
            Require(player->HasAura(Ritual) && PersonalBeam(*player), "The old build unexpectedly canceled the interrupted vision");
            AtTower(*player, TowerPoint);
            Open(*player, *khadgar);
            Require(player->PlayerTalkClass->GetGossipMenu().GetItem(RitualOption), "The old retry option did not publish");
            Choose(*player, *khadgar, RitualOption);
            auto const& scenes = player->*Access(SceneInstancesTag{});
            Require(scenes.size() == 1 && scenes.begin()->first == id, "The old build unexpectedly started a fresh attempt");
        }
        std::this_thread::sleep_for(std::chrono::seconds(38));
        Finish(lost, withoutColumn);
        Require(lost.GetQuestObjectiveData(UnbrokenCircleQuest, UnbrokenCircleCredit) == 1 && lost.CanRewardQuest(quest, false),
            "The old build did not reproduce credit after losing the column during the vision");
        for (auto const& [player, id] : {std::pair{&alliance, human}, std::pair{&horde, orc}, std::pair{&witness, withoutBeam},
            std::pair{&dispelled, withoutExpiry}, std::pair{&disconnected, logout}})
            Finish(*player, id, true);
        std::cout << "EXPECTED COUNTERFACTUAL interrupted visions blocked retry and a missing column still gave credit\n";
        return;
    }

    EnterBeam(disconnected, witness);
    sScriptMgr->OnPlayerBeforeLogout(&disconnected);
    sScriptMgr->OnPlayerLogin(&disconnected);
    CheckRetry(disconnected, *khadgar, logout);
    EnterBeam(alliance, witness);
    EnterBeam(horde, witness);
    Require(!witness.HasAura(Vision), "A different accepted player copied a private vision");
    std::cout << "POINT The original private vision started" << std::endl;
    for (auto* player : {&alliance, &horde})
    {
        Tick(*player, 28200);
        Require(player->IsAlive() && !player->HasAura(Vision) && !ConditionMgr::IsPlayerMeetingCondition(player, 29342),
            "The original fake-death aura did not expire while leaving the player alive");
    }
    PersonalBeam(horde)->RemoveAreaObject(BeamSpell);
    std::this_thread::sleep_for(std::chrono::seconds(38));
    Finish(witness, withoutBeam);
    Finish(lost, withoutColumn);
    CheckRetry(lost, *khadgar, withoutColumn);
    Require(!witness.GetQuestObjectiveData(UnbrokenCircleQuest, UnbrokenCircleCredit) &&
        !dispelled.GetQuestObjectiveData(UnbrokenCircleQuest, UnbrokenCircleCredit),
        "Playback with a missing beam or an interrupted vision awarded the ring");
    for (auto const& [player, id] : {std::pair{&alliance, human}, std::pair{&horde, orc}})
    {
        Finish(*player, id);
        Finish(*player, id);
        Tick(*player, 250);
        Require(player->GetQuestStatus(UnbrokenCircleQuest) == QUEST_STATUS_COMPLETE && !player->HasAura(Ritual) &&
            player->GetQuestObjectiveData(UnbrokenCircleQuest, UnbrokenCircleCredit) == 1, "The genuine vision and playback did not complete the Foundry spell");
        AtTower(*player, TowerPoint);
        ClaimRing(*player, *khadgar, player == &horde);
    }
    std::cout << "PASS Unbroken Circle original beam, fake death, full playback and runic ring for both factions\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckUnbrokenCircle, false); }
