#define main RetainedKhadgarTaskMain
#include "NativeKhadgarTask.cpp"
#undef main
#include "AreaTrigger.h"
#include "AreaTriggerData.h"
#include "KhadgarTask.h"

namespace
{
using KhadgarTask::KirinTorCredit;
using KhadgarTask::KirinTorQuest;
using KhadgarTask::KirinTorScene;
constexpr uint32 Hunt = KhadgarTask::HunterHunted, Foundry = 36009, RitualOption = 5, Ritual = 170197, CreditSpell = 170199;
constexpr uint32 BeamActor = 87035, BeamSpell = 173473, Light = 173462;
Position const TowerPoint{3168.f, 754.f, 81.32f, 0.f};

void AtTower(LootPlayer& player, Position const& location)
{
    player.UpdatePosition(location.GetPositionX(), location.GetPositionY(), location.GetPositionZ(), location.GetOrientation());
}

Creature* PersonalBeam(Player& player)
{
    for (auto const& guid : *player.GetSummonList(BeamActor))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn() &&
            creature->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Ritual)
            return creature;
    return nullptr;
}

void UseColumn(LootPlayer& player, LootPlayer& witness)
{
    auto* beam = PersonalBeam(player);
    auto* column = beam ? beam->GetAreaObject(BeamSpell) : nullptr;
    Require(beam && column && beam->HasQuestObjectScope() && column->HasQuestObjectScope() &&
        !witness.canSeeOrDetect(column), "The original 87035 column was missing or visible to an outsider");
    AtTower(witness, column->GetPosition());
    column->Update(150);
    Require(!witness.HasAura(Light, beam->GetGUID()), "The column admitted a different quest attempt");
    AtTower(player, column->GetPosition());
    Require(column->IsInArea(&player), "The actual tower position was outside the native column");
    column->Update(150);
    Require(player.HasAura(Light, beam->GetGUID()) && ConditionMgr::IsPlayerMeetingCondition(&player, 28915),
        "Entering the real column did not satisfy the original scene condition");
}

void RemoveColumn(LootPlayer& player)
{
    auto* beam = PersonalBeam(player);
    Require(beam && beam->GetAreaObject(BeamSpell) && player.HasAura(Light, beam->GetGUID()),
        "The column-loss test needs a real column and its owner's aura");
    beam->RemoveAreaObject(BeamSpell);
    Require(!beam->GetAreaObject(BeamSpell) && player.HasAura(Light, beam->GetGUID()),
        "Removing the native area trigger did not preserve the stale light aura");
}

void ClaimKirinTorRing(LootPlayer& player, Creature& tower, bool fullBags)
{
    auto const* choices = sDB2Manager.GetQuestPackageItems(605);
    Require(choices && choices->size() == 5, "The native 605 package is incomplete");
    uint32 item = 0;
    for (auto const* choice : *choices)
        if (player.CanSelectQuestPackageItem(choice))
        {
            item = choice->ItemID;
            break;
        }
    Require(item >= 118300 && item <= 118304, "The loot specialization could not choose a Kirin Tor ring");
    WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    packet.QuestGiverGUID = tower.GetGUID();
    packet.QuestID = KirinTorQuest;
    packet.ItemChoiceID = item;
    if (fullBags)
    {
        FillCoinBags(player);
        player.GetSession()->HandleQuestGiverChooseReward(packet);
        Require(!player.HasItemCount(item) && !player.GetQuestRewardStatus(KirinTorQuest), "Full bags consumed the valid upgrade");
        player.DestroyItemCount(25, player.GetItemCount(25), true);
    }
    player.GetSession()->HandleQuestGiverChooseReward(packet);
    player.GetSession()->HandleQuestGiverChooseReward(packet);
    Require(player.GetQuestRewardStatus(KirinTorQuest) && player.GetItemCount(item) == 1,
        "Khadgar did not issue exactly one specialization-appropriate native ring");
    Accept(player, tower, Foundry);
    Require(player.GetQuestStatus(Foundry) == QUEST_STATUS_INCOMPLETE, "The original Heart of the Fury follow-up did not open");
    std::cout << "PASS Touch of the Kirin-Tor real ring " << item << " for race " << unsigned(player.getRace()) << '\n';
}

void CheckKirinTorUpgrade()
{
    auto const* intro = std::getenv("LEGION_KHADGAR_TASK_UPDATE");
    auto const* hunt = std::getenv("LEGION_HUNTER_HUNTED_UPDATE");
    auto const* kirinTor = std::getenv("LEGION_TOUCH_KIRIN_TOR_UPDATE");
    Require(intro && hunt, "The released Khadgar and Hunter quest bindings are required");
    Load(intro, hunt, kirinTor);
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    sAreaTriggerDataStore->LoadAreaTriggerActionsAndData();
    ObjectAccessor::SetGuidSize(HighGuid::AreaTrigger, 100000);
    VMAP::VMapFactory::createOrGetVMapManager()->setEnableLineOfSightCalc(true);
    Map tower(MapId, 328, 0, DIFFICULTY_NONE);
    tower.LoadGrid(TowerPoint.GetPositionX(), TowerPoint.GetPositionY());
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Khadgar, KhadgarSpawn));
    auto const* quest = sQuestDataStore->GetQuestTemplate(KirinTorQuest);
    Require(khadgar && quest && khadgar->hasQuest(KirinTorQuest) && khadgar->hasQuest(Foundry), "The original tower offers are missing");

    LootPlayer alliance(KeepSession(tower, "Alliance Kirin Tor ritual"), tower, 360071, TowerPoint);
    LootPlayer horde(KeepSession(tower, "Horde Kirin Tor ritual"), tower, 360072, TowerPoint);
    LootPlayer witness(KeepSession(tower, "Kirin Tor no-beam witness"), tower, 360073, TowerPoint);
    LootPlayer late(KeepSession(tower, "Kirin Tor late beam"), tower, 360074, TowerPoint);
    LootPlayer lost(KeepSession(tower, "Kirin Tor removed column"), tower, 360075, TowerPoint);
    for (auto* player : {&alliance, &horde, &witness, &late, &lost})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(100);
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player->SetUInt32Value(PLAYER_FIELD_CURRENT_SPEC_ID, SPEC_WARRIOR_ARMS);
        player->SetLootSpecID(SPEC_WARRIOR_ARMS);
        Accept(*player, *khadgar, KirinTorQuest);
        Require(!player->IsActiveQuest(KirinTorQuest), "The upgrade accepted a character ahead of Cordana's reward");
        player->SetRewardedQuest(Hunt);
        Accept(*player, *khadgar, KirinTorQuest);
        Require(player->GetQuestStatus(KirinTorQuest) == QUEST_STATUS_INCOMPLETE, "The original upgrade did not admit its eligible character");
    }

    if (!kirinTor)
    {
        Open(alliance, *khadgar);
        Choose(alliance, *khadgar, RitualOption);
        Require(!alliance.HasAura(Ritual) && !PersonalBeam(alliance) && !alliance.GetQuestObjectiveData(KirinTorQuest, KirinTorCredit),
            "The old quest unexpectedly ran the original ring ritual");
        std::cout << "EXPECTED COUNTERFACTUAL the native ring upgrade had no scene or private column caller\n";
        return;
    }

    if (std::getenv("LEGION_KIRIN_TOR_COLUMN_LOSS_BASELINE"))
    {
        uint32 const attempt = Start(lost, *khadgar, KirinTorScene, Ritual, RitualOption);
        UseColumn(lost, witness);
        RemoveColumn(lost);
        khadgar->AI()->UpdateAI(1000);
        Require(lost.HasAura(Ritual) && PersonalBeam(lost), "The old build unexpectedly canceled the ritual when the column disappeared");
        std::cout << "POINT the old ritual is still active with only the stale light aura" << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(47));
        Finish(lost, attempt);
        Require(lost.GetQuestObjectiveData(KirinTorQuest, KirinTorCredit) == 1 && lost.CanRewardQuest(quest, false),
            "The old build did not reproduce credit from a removed column");
        std::cout << "EXPECTED COUNTERFACTUAL the removed column blocked retry and its stale aura still admitted the ring reward\n";
        return;
    }

    witness.CompleteQuest(KirinTorQuest);
    Require(witness.GetQuestStatus(KirinTorQuest) == QUEST_STATUS_COMPLETE && !witness.CanRewardQuest(quest, false) &&
        witness.GetQuestStatus(KirinTorQuest) == QUEST_STATUS_INCOMPLETE, "An old completed log without a real ring objective could claim the upgrade");
    auto const* scene = sSpellMgr->GetSpellScene(KirinTorScene);
    Require(scene && scene->SceneScriptPackageID == 1008, "The original ring upgrade package did not load");
    alliance.CastSpell(&alliance, CreditSpell, true);
    Require(!alliance.GetQuestObjectiveData(KirinTorQuest, KirinTorCredit), "A direct cleanup cast awarded the upgrade");

    auto const first = Start(alliance, *khadgar, KirinTorScene, Ritual, RitualOption);
    UseColumn(alliance, witness);
    Finish(alliance, first, true);
    Require(!alliance.HasAura(Ritual) && !alliance.HasAura(Light) && !PersonalBeam(alliance) &&
        !alliance.GetQuestObjectiveData(KirinTorQuest, KirinTorCredit), "Cancellation preserved a beam receipt or awarded credit");
    AtTower(alliance, TowerPoint);
    auto const early = Start(alliance, *khadgar, KirinTorScene, Ritual, RitualOption);
    UseColumn(alliance, witness);
    Finish(alliance, early);
    Require(!alliance.GetQuestObjectiveData(KirinTorQuest, KirinTorCredit), "Premature playback with a real beam awarded the upgrade");

    AtTower(alliance, TowerPoint);
    AtTower(witness, TowerPoint);
    uint32 const removed = Start(alliance, *khadgar, KirinTorScene, Ritual, RitualOption);
    UseColumn(alliance, witness);
    RemoveColumn(alliance);
    khadgar->AI()->UpdateAI(1000);
    Require(!alliance.HasAura(Ritual) && !alliance.HasAura(Light) && !PersonalBeam(alliance) &&
        !alliance.GetQuestObjectiveData(KirinTorQuest, KirinTorCredit), "A removed column left a blocked or credited ritual");

    uint32 const disconnected = Start(horde, *khadgar, KirinTorScene, Ritual, RitualOption);
    UseColumn(horde, witness);
    sScriptMgr->OnPlayerBeforeLogout(&horde);
    sScriptMgr->OnPlayerLogin(&horde);
    Finish(horde, disconnected);
    Require(!horde.HasAura(Ritual) && !horde.HasAura(Light) && !PersonalBeam(horde) &&
        !horde.GetQuestObjectiveData(KirinTorQuest, KirinTorCredit), "Logout retained the old column or awarded credit");

    AtTower(alliance, TowerPoint);
    AtTower(horde, TowerPoint);
    AtTower(witness, TowerPoint);
    uint32 const human = Start(alliance, *khadgar, KirinTorScene, Ritual, RitualOption);
    uint32 const orc = Start(horde, *khadgar, KirinTorScene, Ritual, RitualOption);
    uint32 const withoutBeam = Start(witness, *khadgar, KirinTorScene, Ritual, RitualOption);
    uint32 const delayedBeam = Start(late, *khadgar, KirinTorScene, Ritual, RitualOption);
    uint32 const lostBeam = Start(lost, *khadgar, KirinTorScene, Ritual, RitualOption);
    Finish(alliance, first);
    Finish(alliance, removed);
    Require(alliance.HasAura(Ritual) && !alliance.GetQuestObjectiveData(KirinTorQuest, KirinTorCredit),
        "An earlier playback changed the replacement ritual");
    UseColumn(alliance, witness);
    UseColumn(horde, witness);
    UseColumn(lost, witness);
    Require(!witness.HasAura(Light), "A player in overlapping columns picked up another attempt's light");
    AtTower(witness, TowerPoint);
    std::cout << "POINT matching native columns reached, waiting for the authored pacing" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(47));
    Finish(witness, withoutBeam);
    Require(!witness.GetQuestObjectiveData(KirinTorQuest, KirinTorCredit), "Full playback without its own beam awarded the upgrade");
    UseColumn(late, witness);
    Finish(late, delayedBeam);
    Require(!late.GetQuestObjectiveData(KirinTorQuest, KirinTorCredit), "Full playback with a late beam skipped the native epilogue interval");
    RemoveColumn(lost);
    Finish(lost, lostBeam);
    Require(!lost.GetQuestObjectiveData(KirinTorQuest, KirinTorCredit) && !lost.HasAura(Ritual) && !lost.HasAura(Light) &&
        !PersonalBeam(lost), "Mature playback credited a removed column before the next Khadgar update");
    AtTower(lost, TowerPoint);
    uint32 const retried = Start(lost, *khadgar, KirinTorScene, Ritual, RitualOption);
    Finish(lost, retried, true);

    for (auto const& [player, id] : {std::pair{&alliance, human}, std::pair{&horde, orc}})
    {
        Finish(*player, id);
        Finish(*player, id);
        Tick(*player, 250);
        Require(player->GetQuestStatus(KirinTorQuest) == QUEST_STATUS_COMPLETE && !player->HasAura(Ritual) &&
            !player->HasAura(Light) && player->GetQuestObjectiveData(KirinTorQuest, KirinTorCredit) == 1,
            "The original scene and real column did not complete the upgrade exactly once");
        AtTower(*player, TowerPoint);
        ClaimKirinTorRing(*player, *khadgar, player == &horde);
    }
    std::cout << "PASS Touch of the Kirin-Tor original playback, column, reward package and Blackrock Foundry handoff\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckKirinTorUpgrade, false); }
