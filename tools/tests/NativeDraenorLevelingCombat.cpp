#define main LegionBonusObjectiveMain
#include "NativeLegionBonusObjectiveResources.cpp"
#undef main

#include "ConditionMgr.h"
#include "QuestPackets.h"

namespace
{
constexpr uint32 Draenor = 1116, BurningSky = 33740, Echoes = 35023;

struct Route
{
    uint32 Quest;
    uint8 Race, Level;
    ObjectGuid::LowType Giver, Receiver;
    std::vector<uint32> Prerequisites;
    std::vector<uint32> Credits;
};

Route const Routes[] =
{
    {33120, RACE_HUMAN, 90, 308419, 308419, {33113}, {73101}},
    {33582, RACE_HUMAN, 94, 330449, 330449, {33581}, {75353}},
    {33582, RACE_ORC, 94, 330449, 330449, {33581}, {75353}},
    {BurningSky, RACE_HUMAN, 94, 329640, 377216, {}, {75283}},
    {BurningSky, RACE_ORC, 94, 329640, 377216, {}, {75283}},
    {33828, RACE_ORC, 90, 1000013, 1000013, {33785, 33826}, {76594}},
    {33884, RACE_HUMAN, 94, 331617, 331617, {}, {76685, 76687}},
    {33884, RACE_ORC, 94, 331617, 331617, {}, {76685, 76687}},
    {34066, RACE_ORC, 90, 333405, 333405, {34063}, {77147}},
    {34075, RACE_ORC, 90, 333405, 333405, {34073}, {77104}},
    {Echoes, RACE_HUMAN, 98, 376878, 376878, {35393}, {80905}},
    {Echoes, RACE_ORC, 98, 376878, 376878, {35231}, {80905}},
    {35024, RACE_HUMAN, 98, 376877, 376877, {35022, Echoes}, {80747}},
    {35024, RACE_ORC, 98, 376877, 376877, {35022, Echoes}, {80747}},
    {35259, RACE_HUMAN, 96, 323035, 323276, {}, {81933, 81934}},
    {35259, RACE_ORC, 96, 323035, 323276, {}, {81933, 81934}},
    {35640, RACE_HUMAN, 92, 303708, 12849319, {}, {80714}},
    {35644, RACE_HUMAN, 92, 12849319, 12849319, {}, {80721}},
};

struct CombatGuardian : DungeonGuardian
{
    CombatGuardian(DungeonPlayer& owner, Map& map) : DungeonGuardian(owner, map)
    {
        // A live player-owned minion receives this flag during SetMinion.
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
    }
};

void LoadCombatFixture()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon AS SELECT * FROM legion_world.quest_template_addon");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(33120,33582,33740,33828,33884,34066,34075,35023,35024,35259,35640,35644)");
    for (char const* setting : {"LEGION_DRAENOR_ECHOES_SQL", "LEGION_DRAENOR_BURNING_SKY_SQL"})
        if (char const* migration = std::getenv(setting))
        {
            std::ifstream sql(migration);
            Require(bool(sql), "A scoped quest migration is missing");
            for (std::string statement; std::getline(sql, statement, ';');)
                if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT c.* FROM legion_world.creature c "
        "WHERE c.map=1116 AND c.phaseId='' AND (c.guid IN(308419,330449,329640,377216,1000013,331617,333405,376878,376877,323035,323276,303708,12849319) "
        "OR c.id IN (SELECT w.Entry FROM legion_world.creature_template_wdb w WHERE w.Entry IN(73101,75353,75283,76594,76685,76687,77147,77104,80905,80747,81933,81934,80714,80721) "
        "OR w.KillCredit1 IN(73101,75283,80905) OR w.KillCredit2 IN(73101,75283,80905)))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(33120,33582,33740,33828,33884,34066,34075,35023,35024,35259,35640,35644)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(33120,33582,33740,33828,33884,34066,34075,35023,35024,35259,35640,35644)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT l.* FROM legion_world.creature_loot_template l "
        "WHERE l.Entry IN(SELECT DISTINCT t.lootid FROM creature c JOIN legion_world.creature_template t ON t.entry=c.id WHERE t.lootid>0)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sQuestDataStore->LoadQuests();
    auto largest = WorldDatabase.Query("SELECT MAX(guid) FROM creature");
    Require(bool(largest), "The scoped native creature placements are missing");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, largest->Fetch()[0].GetUInt64() + 1);
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    (LootTemplates_Creature.*Access(BonusLootTableTag{}))();
    sConditionMgr->LoadConditions();
}

void KillWithGuardian(DungeonPlayer& player, Map& map, Creature& enemy)
{
    Approach(player, map, enemy);
    CombatGuardian guardian(player, map);
    double const damage = std::ceil(double(enemy.GetHealth(&guardian)) * enemy.GetHealthMultiplierForTarget(&guardian)) + 1;
    Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "Invalid scaled guardian damage");
    guardian.DealDamage(&enemy, uint32(damage));
    Require(!enemy.IsAlive(), "The guardian did not deal the lethal hit");
    (player.*Access(BonusKillQueueTag{})).Update(100);
}

uint32 ChooseReward(Player const& player, Quest const& quest)
{
    for (uint32 item : quest.RewardChoiceItemId)
        if (item)
            return item;
    if (auto options = sDB2Manager.GetQuestPackageItems(quest.PackageID))
        for (auto option : *options)
            if (player.CanSelectQuestPackageItem(option))
                return option->ItemID;
    if (auto options = sDB2Manager.GetQuestPackageItemsFallback(quest.PackageID); options && !options->empty())
        return options->front()->ItemID;
    return 0;
}

void CheckRoute(Route const& route, bool baseline, bool patched, bool alternateKiller)
{
    Map map(Draenor, route.Quest + route.Race, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, route.Race, 2620000 + route.Quest * 4 + route.Race);
    Prepare(player);
    player.SetLevel(route.Prerequisites.empty() ? route.Level - 1 : route.Level);
    auto& giver = FindEnemy(map, route.Giver);
    auto accept = [&]
    {
        Approach(player, map, giver);
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestGiverGUID = giver.GetGUID();
        packet.QuestID = route.Quest;
        player.GetSession()->HandleQuestGiverAcceptQuest(packet);
    };
    for (uint32 prerequisite : route.Prerequisites)
    {
        accept();
        Require(!player.IsActiveQuest(route.Quest), "The original giver offered the quest before all prerequisites");
        player.SetRewardedQuest(prerequisite);
    }
    if (route.Prerequisites.empty())
    {
        accept();
        Require(!player.IsActiveQuest(route.Quest), "The original giver offered the quest below its minimum level");
    }
    player.SetLevel(route.Level);
    accept();
    if (baseline && route.Quest == Echoes && route.Race == RACE_HUMAN)
    {
        Require(!player.IsActiveQuest(route.Quest), "The original Alliance admission failure did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL quest 35023 was unavailable after Alliance Spiritual Matters\n";
        return;
    }
    if (baseline && route.Quest == BurningSky)
    {
        Require(!player.IsActiveQuest(route.Quest), "The original breadcrumb lockout did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL quest 33740 race " << uint32(route.Race) << " required a breadcrumb reward\n";
        player.SetRewardedQuest(34685);
        accept();
    }
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original actor did not offer the quest");
    if (patched && route.Quest == BurningSky)
        for (uint32 id : {33577u, 34685u, 36843u})
        {
            Quest const* breadcrumb = sQuestDataStore->GetQuestTemplate(id);
            Require(breadcrumb && breadcrumb->NextQuestIdChain == BurningSky && !breadcrumb->NextQuestID,
                "A breadcrumb no longer points to the original follow-up or still requires its reward");
        }
    if (patched && route.Quest == Echoes)
    {
        DungeonPlayer otherTeamHistory(map, route.Race, 2700000 + route.Race);
        Prepare(otherTeamHistory);
        otherTeamHistory.SetLevel(route.Level);
        otherTeamHistory.SetRewardedQuest(route.Race == RACE_HUMAN ? 35231 : 35393);
        Approach(otherTeamHistory, map, giver);
        WorldPackets::Quest::QuestGiverAcceptQuest wrong{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        wrong.QuestGiverGUID = giver.GetGUID();
        wrong.QuestID = route.Quest;
        otherTeamHistory.GetSession()->HandleQuestGiverAcceptQuest(wrong);
        Require(!otherTeamHistory.IsActiveQuest(route.Quest), "The other faction's Spiritual Matters unlocked the quest");
    }

    Quest const* definition = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(definition && definition->GetObjectives().size() == route.Credits.size(), "The authored combat objective set changed");
    uint32 kills = 0;
    for (QuestObjective const& objective : definition->GetObjectives())
    {
        uint32 const credit = objective.ObjectID;
        Require(objective.Type == QUEST_OBJECTIVE_MONSTER && std::find(route.Credits.begin(), route.Credits.end(), credit) != route.Credits.end(),
            "The authored combat credit changed");
        auto placements = WorldDatabase.PQuery("SELECT c.guid FROM creature c JOIN creature_template_wdb w ON w.Entry=c.id "
            "WHERE c.id=%u OR w.KillCredit1=%u OR w.KillCredit2=%u "
            "ORDER BY ROW_NUMBER() OVER (PARTITION BY c.id ORDER BY c.guid), c.id", credit, credit, credit);
        Require(bool(placements), "No original creature supplies the combat credit");
        int32 count = 0;
        do
        {
            auto& target = FindEnemy(map, placements->Fetch()[0].GetUInt64());
            uint32 const killer = (kills++ + (alternateKiller ? 2 : route.Race - 1)) % 3;
            if (killer == 2)
                KillWithGuardian(player, map, target);
            else
                Kill(player, map, target, killer == 1);
            int32 const received = player.GetQuestObjectiveData(route.Quest, credit);
            std::string const message = "Killer " + std::to_string(killer) + " got " + std::to_string(received) +
                " credits after killing " + std::to_string(target.GetEntry()) + " with alias " +
                std::to_string(target.GetCreatureTemplate()->KillCredit[0]) + ", expected " + std::to_string(++count);
            Require(received == count, message.c_str());
        } while (count < objective.Amount && placements->NextRow());
        Require(count == objective.Amount, "There are too few original creatures to finish the objective");
    }
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "The native combat objectives did not complete the quest");

    auto& receiver = FindEnemy(map, route.Receiver);
    Approach(player, map, receiver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = route.Quest;
    reward.QuestGiverGUID = receiver.GetGUID();
    reward.ItemChoiceID = ChooseReward(player, *definition);
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    bool const rewarded = player.GetQuestRewardStatus(route.Quest) && !player.IsActiveQuest(route.Quest);
    uint64 const money = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    bool const repeated = money != player.GetMoney();
    bool const choiceReceived = !reward.ItemChoiceID || player.HasItemCount(reward.ItemChoiceID, 1);
    if (reward.ItemChoiceID)
        if (uint32 count = player.GetItemCount(reward.ItemChoiceID))
            player.DestroyItemCount(reward.ItemChoiceID, count, true);
    Require(rewarded && choiceReceived && !repeated, "The original receiver did not grant the expected reward exactly once");
    std::cout << "PASS quest " << route.Quest << " race " << uint32(route.Race) << " credited " << kills << " original kills and received the reward\n";
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        sSpellMgr->LoadSpellProcEvents();
        sSpellMgr->LoadSpellProcs();
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellThreats();
        LoadCombatFixture();
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Draenor, {}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Draenor, {}}});
        char const* quest = std::getenv("LEGION_DRAENOR_COMBAT_QUEST");
        uint32 const selected = quest ? uint32(std::stoul(quest)) : 0;
        bool const echoesBaseline = std::getenv("LEGION_DRAENOR_ECHOES_BASELINE");
        bool const burningBaseline = std::getenv("LEGION_DRAENOR_BURNING_SKY_BASELINE");
        for (Route const& route : Routes)
            if (!selected || selected == route.Quest)
                try
                {
                    bool const baseline = (route.Quest == Echoes && echoesBaseline) || (route.Quest == BurningSky && burningBaseline);
                    bool const patched = (route.Quest == Echoes && std::getenv("LEGION_DRAENOR_ECHOES_SQL")) ||
                        (route.Quest == BurningSky && std::getenv("LEGION_DRAENOR_BURNING_SKY_SQL"));
                    CheckRoute(route, baseline, patched, std::getenv("LEGION_DRAENOR_GUARDIAN_FINAL"));
                }
                catch (std::exception const& error)
                {
                    std::cerr << "Quest " << route.Quest << " race " << uint32(route.Race) << ": " << error.what() << '\n';
                    result = EXIT_FAILURE;
                }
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
