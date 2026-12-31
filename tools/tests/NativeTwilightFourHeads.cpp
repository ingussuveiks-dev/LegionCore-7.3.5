#define TWILIGHT_COLLECTIONS_NATIVE_SUPPORT_ONLY
#include "NativeTwilightCollections.cpp"
#include "SpellPackets.h"

void AddSC_twilight_attack_signal();

namespace
{
constexpr Material Heads[] = {{46017, 154501, 61924, 1}, {46017, 154501, 61925, 1},
    {46018, 153203, 61926, 1}, {46018, 153203, 61927, 1}};
constexpr uint32 AttackSignal = 61511, SignalSpell = 85720, TowerFocus = 301003;

struct CitadelHandoff
{
    uint8 Race;
    uint32 Giver;
    uint64 GiverSpawn;
    uint32 SignalGiver;
    uint64 SignalGiverSpawn;
    uint32 Signal;
    uint32 AutomaticHeads;
    uint32 OfferedHeads;
    uint32 Citadel;
    uint32 LegacyReceiverQuest;
    uint32 LegacyReceiver;
    uint64 LegacyReceiverSpawn;
};

constexpr CitadelHandoff AllianceHeads{RACE_HUMAN, 45669, 153332, 45668, 153767, 27588, 27500, 27608, 27502, 27637, 45796, 910933};
constexpr CitadelHandoff HordeHeads{RACE_ORC, 45665, 153768, 45658, 153083, 27590, 27501, 27609, 27503, 27639, 45675, 192000};

void LoadFourHeads(char const* signalMigration)
{
    std::string const quests = "(27500,27501,27502,27503,27588,27590,27608,27609,27637,27639,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " SELECT * FROM legion_world." + table + " WHERE " + filter).c_str());
        auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Citadel loot checks require private table shadows");
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(153332,153768,153767,153083,154501,153203,910933,192000)");
    shadow("gameobject", "guid IN(103588,107412,301003)");
    shadow("gameobject_template", "entry IN(205831,205822,301323,205829)");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=4922) OR (SourceTypeOrReferenceId=17 AND SourceEntry=85720)");
    shadow("phase_definitions", "zoneId=4922");
    shadow("creature_loot_template", "Entry IN(1554,46017,46018)");
    if (signalMigration)
        shadow("spell_script_names", "spell_id=85720");
    if (signalMigration)
    {
        for (auto pass = 0; pass < 2; ++pass)
        {
            std::ifstream input(signalMigration);
            Require(bool(input), "The staged Attack Signal migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 21, 50242);
    LoadMulgoreActors(false);
    sConditionMgr->LoadConditions();
    if (signalMigration)
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_twilight_attack_signal();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
    HashMapHolder<GameObject>::SetSize(302000);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 911000);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(911000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
}

void UseSignal(LootPlayer& player, bool selectSelf)
{
    auto* signal = player.GetItemByEntry(AttackSignal);
    Require(signal, "The accepted quest must supply the original Attack Signal");
    player.RemoveSpellCooldown(SignalSpell);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(SignalSpell));
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = signal->GetGUID();
    use.bagIndex = signal->GetBagSlot();
    use.slot = signal->GetSlot();
    use.Cast.SpellID = SignalSpell;
    if (selectSelf)
    {
        use.Cast.Target.Flags = TARGET_FLAG_UNIT;
        use.Cast.Target.Unit = player.GetGUID();
    }
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, 4000);
}

void FinishSignal(LootPlayer& player, Map& map, CitadelHandoff const& route, bool baseline)
{
    auto& signalGiver = *Spawn(map, route.SignalGiver, route.SignalGiverSpawn);
    VisitMulgore(player, signalGiver);
    Accept(player, signalGiver, route.Signal);
    Require(player.GetQuestStatus(route.Signal) == QUEST_STATUS_INCOMPLETE, "The original commander must offer an unfinished Signal the Attack");
    UseSignal(player, !baseline && route.Race == RACE_ORC);
    Require(player.GetQuestStatus(route.Signal) == QUEST_STATUS_INCOMPLETE, "The signal must require the real tower focus");
    auto& tower = CollectionSource(map, TowerFocus);
    VisitMulgore(player, tower);
    UseSignal(player, !baseline && route.Race == RACE_ORC);
    if (baseline)
    {
        Require(player.GetQuestStatus(route.Signal) == QUEST_STATUS_INCOMPLETE,
            "The old explicit player target gate must block the item at the native focus when no target is sent");
        return;
    }
    Require(player.GetQuestStatus(route.Signal) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(route.Signal, 46000) == 1, "The original item at the tower must grant the native credit");
    auto* firework = player.GetGameObject(SignalSpell);
    Require(firework && firework->GetEntry() == 205829 && firework->GetGoState() == GO_STATE_ACTIVE &&
        firework->GetOwnerGUID() == player.GetGUID(), "The real firework must activate before the signal credits the quest");
    UseSignal(player, route.Race == RACE_ORC);
    Require(player.GetQuestObjectiveData(route.Signal, 46000) == 1, "Repeated use must leave exactly one signal credit");
    Reward(player, player, route.Signal);
    Require(player.GetQuestRewardStatus(route.Signal) && player.IsActiveQuest(route.AutomaticHeads),
        "The original self-turn-in must auto-accept the faction's legacy Heads quest");
}

void CheckFaction(Map& map, CitadelHandoff const& route, uint64 guid, bool baseline, bool signalBaseline)
{
    auto& giver = *Spawn(map, route.Giver, route.GiverSpawn);
    LootPlayer player(KeepSession(map, "Four Heads collector"), map, guid, giver.GetPosition());
    PrepareVisitor(player, route.Race);
    player.SetLevel(85);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    Require(!giver.hasQuest(route.AutomaticHeads) && giver.hasQuest(route.OfferedHeads), "Only the published faction variant uses a regular giver relation");
    VisitMulgore(player, giver);
    Accept(player, giver, route.OfferedHeads);
    Require(player.IsActiveQuest(route.OfferedHeads), "The current Four Heads offer must remain available");

    LootPet pet(player, map);
    pet.SetOwnerGUID(ObjectGuid::Empty);
    player.SetMinion(&pet, true);
    pet.SetOwnerGUID(player.GetGUID());
    pet.setFaction(player.getFaction());
    for (auto const& head : Heads)
        LootMaterial(player, map, head, 1, head.CreatureEntry == 46018 ? &pet : nullptr);
    player.SetMinion(&pet, false);
    Require(player.GetQuestStatus(route.OfferedHeads) == QUEST_STATUS_COMPLETE, "The two named ogres must loot all four heads");
    Abandon(player, route.OfferedHeads);
    for (auto const& head : Heads)
        Require(player.GetItemCount(head.Item) == (baseline ? 1 : 0), "All four quest heads must reflect the expected abandonment behavior");
    if (baseline)
        return;

    VisitMulgore(player, giver);
    Accept(player, giver, route.OfferedHeads);
    FinishSignal(player, map, route, signalBaseline);
    if (signalBaseline)
        return;
    for (auto const& head : Heads)
        LootMaterial(player, map, head, 1);
    Abandon(player, route.OfferedHeads);
    for (auto const& head : Heads)
        Require(player.GetItemCount(head.Item) == 1, "An older active variant must retain its four shared heads");
    Require(player.GetQuestStatus(route.AutomaticHeads) == QUEST_STATUS_COMPLETE, "The original automatic variant must still be ready to turn in");
    VisitMulgore(player, giver);
    Reward(player, giver, route.AutomaticHeads);
    for (auto const& head : Heads)
        Require(!player.GetItemCount(head.Item), "The legitimate reward must consume all four heads");
    Accept(player, giver, route.Citadel);
    Require(player.GetQuestRewardStatus(route.AutomaticHeads) && player.IsActiveQuest(route.Citadel),
        "A genuine automatic variant reward must unlock the faction's Citadel quest");

    auto& receiver = *Spawn(map, route.LegacyReceiver, route.LegacyReceiverSpawn);
    player.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(route.LegacyReceiverQuest), nullptr);
    VisitMulgore(player, receiver);
    Reward(player, receiver, route.LegacyReceiverQuest);
    Require(player.GetQuestRewardStatus(route.LegacyReceiverQuest), "The legitimate receiver must preserve turn-in of a saved legacy breadcrumb");
}

void CheckFourHeads()
{
    bool const baseline = std::getenv("LEGION_TWILIGHT_EXPECT_OLD_FOUR_HEADS") != nullptr;
    bool const signalBaseline = std::getenv("LEGION_TWILIGHT_EXPECT_OLD_SIGNAL") != nullptr;
    LoadFourHeads(std::getenv("LEGION_TWILIGHT_SIGNAL_MIGRATION"));
    Map map(0, 320, 0, DIFFICULTY_NONE);
    CheckFaction(map, AllianceHeads, 361461, baseline, signalBaseline);
    CheckFaction(map, HordeHeads, 361462, baseline, signalBaseline);
    if (signalBaseline)
    {
        std::cout << "PASS expected counterfactual: the old target condition blocked both factions at the tower focus" << std::endl;
        return;
    }
    std::cout << (baseline ? "PASS expected counterfactual: both factions kept all heads on abandonment" :
        "PASS repaired native tower signals, corpse and pet loot, legacy overlap, Citadel handoffs and both saved breadcrumb turn-ins") << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFourHeads, false); }
