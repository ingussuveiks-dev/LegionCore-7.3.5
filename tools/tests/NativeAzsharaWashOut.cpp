#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 WashOut = 14345, Retired = 14133, DressedToImpress = 14340;
constexpr uint32 Errands[] = {14131, 14132, 14324};

void LoadWashOut()
{
    std::string const quests = "(14131,14132,14133,14323,14324,14340,14345,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(99620,99277)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND guid=35160");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195686");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry=14345) OR (SourceTypeOrReferenceId=13 AND SourceEntry=66301)");
    auto const conditions = WorldDatabase.Query("SHOW CREATE TABLE conditions");
    auto const addon = WorldDatabase.Query("SHOW CREATE TABLE quest_template_addon");
    Require(conditions && conditions->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE") &&
        addon && addon->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The replay must only use temporary fixture tables");
    WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId, SourceGroup, SourceEntry, SourceId, "
        "ElseGroup, ConditionTypeOrReference, ConditionTarget, ConditionValue1, ConditionValue2, ConditionValue3)");

    if (auto const* path = std::getenv("LEGION_AZSHARA_WASH_OUT_MIGRATION"))
    {
        std::ifstream input(path);
        Require(bool(input), "The staged Wash Out migration must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                for (uint8 pass = 0; pass < 2; ++pass)
                    WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 14);
    for (uint32 id : {WashOut, DressedToImpress})
        if (auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id)); quest && quest->PrevQuestID)
            quest->prevQuests.push_back(quest->PrevQuestID);
    LoadMulgoreActors();
}

void CheckWashOut()
{
    LoadWashOut();
    Map map(1, 392, 0, DIFFICULTY_NONE);
    auto& ergll = *Spawn(map, 35142, 99620);
    auto& sorata = *Spawn(map, 36210, 99277);
    auto const* quest = sQuestDataStore->GetQuestTemplate(WashOut);
    Require(quest && ergll.hasQuest(WashOut) && sorata.hasInvolvedQuest(WashOut) && !ergll.hasQuest(Retired),
        "The original Wash Out giver and receiver must remain available without offering retired 14133");

    for (uint8 mask = 0; mask <= 8; ++mask)
    {
        LootPlayer player(KeepSession(map, "Wash Out progression"), map, 361420 + mask, ergll.GetPosition());
        PrepareVisitor(player, RACE_ORC);
        player.SetLevel(20);
        player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player.GetSession()->SetServerControlledPlayer();
        for (uint8 index = 0; index < std::size(Errands); ++index)
            if (mask & (1 << index))
                player.SetRewardedQuest(Errands[index]);
        if (mask == 8)
            player.SetRewardedQuest(Retired);

        VisitMulgore(player, ergll);
        bool const eligible = mask == 7 || mask == 8;
        Require(player.CanTakeQuest(quest, false) == eligible, "Wash Out must admit three completed errands or a genuine legacy reward");
        if (!eligible)
            continue;

        Accept(player, ergll, WashOut);
        Require(player.GetQuestStatus(WashOut) == QUEST_STATUS_COMPLETE, "The actual Ergll offer must start the original delivery quest");
        VisitMulgore(player, sorata);
        Reward(player, sorata, WashOut);
        Require(player.GetQuestRewardStatus(WashOut) && sorata.hasQuest(DressedToImpress), "Sorata must accept the delivery and retain the next offer");
        Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(DressedToImpress), false),
            "Dressed to Impress must be admissible after rewarding Wash Out");
    }
    std::cout << "PASS Wash Out partial errands, complete errands, legacy reward, Sorata and next offer" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckWashOut, false); }
