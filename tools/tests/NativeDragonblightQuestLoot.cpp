#define EARLY_OUTLAND_NATIVE_SUPPORT_ONLY
#include "NativeOutlandEarlyQuestLoot.cpp"

namespace
{
constexpr uint32 Northrend = 571;
constexpr Actor Konani{26194, 48501}, Tuakea{26245, 52799}, Zivlix{26661, 44734};
constexpr Actor Borus{26564, 58551}, Gort{26618, 63309}, Aurastrasza{26983, 73291};
constexpr Actor Jodi{26973, 49407}, Middleton{27172, 44709}, Molder{27320, 57654};
constexpr Collection Waste{11958, Konani, {26197, 48725, 35686, 6}};
constexpr Collection Bait{12016, Tuakea, {26521, 74352, 35831, 1}};
constexpr Collection Ice{12045, Zivlix, {26316, 59204, 36728, 4}};
constexpr Collection Packaging{12046, Zivlix, {26483, 51489, 36729, 12}};
constexpr Collection Armaments{12048, Borus, {26606, 62140, 36736, 8}};
constexpr Collection Zangus{12056, Gort, {26655, 44416, 36741, 1}};
constexpr Collection Bonesunder{12148, Aurastrasza, {27006, 52314, 36854, 1}};
constexpr Collection Cultists{12167, Jodi, {26319, 59432, 36957, 5}};
constexpr Collection Blight{12188, Middleton, {27225, 49128, 37121, 10}};
constexpr Collection Siegesmiths{12230, Molder, {27410, 43508, 37248, 6}};
constexpr Material Wolvar{26198, 48817, 35686, 6};
constexpr Material Tunneler{26467, 49927, 36729, 12};
constexpr Material CultistArmaments{26319, 59432, 36736, 8};
constexpr Material Footman{27229, 49419, 37121, 10};

void LoadDragonblight(char const* cleanup)
{
    std::string const quests =
        "(11958,11959,12011,12016,12017,12039,12045,12046,12047,12048,12056,12146,12147,12148,12149,12166,12167,"
        "12181,12182,12188,12189,12200,12230,12232,38807,40579,40705,41105,41782,41783,42120,42377,43386,"
        "46089,48066,48067,48079,49756,50242)";
    std::string const loot = "(1554,26197,26198,26316,26319,26467,26483,26521,26606,26655,27006,27225,27229,27410)";
    auto const& shadow = ShadowEarlyOutlandTable;
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("quest_objectives", "QuestID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(43508,44416,44709,44734,48501,48725,48817,49128,49407,49419,49927,51489,52314,52799,"
        "57654,58551,59204,59432,62140,63309,73291,74352)");
    shadow("gameobject", "guid=103588");
    shadow("creature_loot_template", "Entry IN" + loot);
    shadow("phase_definitions", "zoneId=65");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=65) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" +
        quests + ") OR (SourceTypeOrReferenceId=1 AND SourceGroup IN" + loot + ")");
    if (cleanup)
    {
        ApplyEarlyOutlandMigration(cleanup);
        ApplyEarlyOutlandMigration(cleanup);
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 39, 50242);
    for (auto const& [id, quest] : sQuestDataStore->GetQuestTemplates())
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
    Require(sQuestDataStore->mExclusiveQuestGroups.count(-12182) == 2, "Both Venomspite prerequisites must be loaded");
    sObjectMgr->LoadPageTexts();
    LoadMulgoreActors(false, Northrend);
    sConditionMgr->LoadConditions();
}

void CheckAlliance(LootPlayer& player, Map& map, LootPet* pet, bool fixed)
{
    auto& tuakea = FindOutlandActor(map, Tuakea);
    auto& zivlix = FindOutlandActor(map, Zivlix);
    auto& jodi = FindOutlandActor(map, Jodi);
    Locked(player, FindOutlandActor(map, Gort), Zangus.Quest);
    Locked(player, tuakea, Bait.Quest);
    CheckCollection(player, map, pet, Waste, fixed, 0, &Wolvar);
    CheckFollowUp(player, FindOutlandActor(map, Konani), Waste.Quest, 11959);
    player.SetRewardedQuest(11959);
    Locked(player, tuakea, Bait.Quest);
    player.SetRewardedQuest(12011);
    CheckCollection(player, map, pet, Bait, fixed);
    CheckFollowUp(player, tuakea, Bait.Quest, 12017, 35838);

    Locked(player, zivlix, Packaging.Quest);
    CheckCollection(player, map, pet, Ice, fixed);
    AcceptAt(player, zivlix, Packaging.Quest);
    LootCorpse(player, map, Tunneler, Packaging.Loot.Count, pet);
    Require(player.GetQuestStatus(Packaging.Quest) == QUEST_STATUS_COMPLETE, "Collecting all twelve pelts must complete Soft Packaging");
    Abandon(player, Packaging.Quest);
    Require(player.GetItemCount(Packaging.Loot.Item) == (fixed ? 0u : Packaging.Loot.Count),
        "Abandonment of a completed collection must remove all twelve pelts");
    if (!fixed)
        player.DestroyItemCount(Packaging.Loot.Item, Packaging.Loot.Count, true);
    CheckCollection(player, map, pet, Packaging, fixed, 0, &Tunneler);
    CheckFollowUp(player, zivlix, Packaging.Quest, 12047);

    Locked(player, jodi, Cultists.Quest);
    player.SetRewardedQuest(12166);
    CheckCollection(player, map, pet, Cultists, fixed);

    auto& aurastrasza = FindOutlandActor(map, Aurastrasza);
    Locked(player, aurastrasza, Bonesunder.Quest);
    player.SetRewardedQuest(12146);
    CheckCollection(player, map, pet, Bonesunder, fixed);
    CheckFollowUp(player, aurastrasza, Bonesunder.Quest, 12149);
}

void CheckHorde(LootPlayer& player, Map& map, bool fixed)
{
    auto& aurastrasza = FindOutlandActor(map, Aurastrasza);
    auto& borus = FindOutlandActor(map, Borus);
    auto& middleton = FindOutlandActor(map, Middleton);
    Locked(player, FindOutlandActor(map, Jodi), Cultists.Quest);
    Locked(player, borus, Armaments.Quest);
    player.SetRewardedQuest(12039);
    CheckCollection(player, map, nullptr, Armaments, fixed, 0, &CultistArmaments);
    CheckCollection(player, map, nullptr, Zangus, fixed);

    Locked(player, aurastrasza, Bonesunder.Quest);
    player.SetRewardedQuest(12147);
    CheckCollection(player, map, nullptr, Bonesunder, fixed);
    CheckFollowUp(player, aurastrasza, Bonesunder.Quest, 12149);

    Locked(player, middleton, Blight.Quest);
    player.SetRewardedQuest(12182);
    Locked(player, middleton, Blight.Quest);
    player.SetRewardedQuest(12189);
    CheckCollection(player, map, nullptr, Blight, fixed, 0, &Footman);
    CheckFollowUp(player, middleton, Blight.Quest, 12200);
    CheckCollection(player, map, nullptr, Siegesmiths, fixed);
    CheckFollowUp(player, FindOutlandActor(map, Molder), Siegesmiths.Quest, 12232, 37259);
}

void CheckDragonblight()
{
    char const* cleanup = std::getenv("LEGION_DRAGONBLIGHT_COLLECTION_MIGRATION");
    LoadDragonblight(cleanup);
    bool const fixed = cleanup != nullptr;
    auto run = [fixed](uint8 race, bool petFinisher)
    {
        Map map(Northrend, 327, 0, DIFFICULTY_NONE);
        auto& start = FindOutlandActor(map, petFinisher ? Konani : Gort);
        uint32 const guid = (fixed ? 361421 : 361423) + (petFinisher ? 0 : 1);
        LootPlayer player(KeepSession(map, "Dragonblight quest collections"), map, guid, start.GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(75);
        player.SetMaxHealth(75000);
        player.SetFullHealth();
        player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player.GetSession()->SetServerControlledPlayer();
        if (petFinisher)
        {
            LootPet pet(player, map);
            pet.SetOwnerGUID(ObjectGuid::Empty);
            player.SetMinion(&pet, true);
            pet.SetOwnerGUID(player.GetGUID());
            pet.setFaction(player.getFaction());
            CheckAlliance(player, map, &pet, fixed);
            player.SetMinion(&pet, false);
        }
        else
            CheckHorde(player, map, fixed);
    };
    run(RACE_HUMAN, true);
    run(RACE_ORC, false);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDragonblight, false); }
