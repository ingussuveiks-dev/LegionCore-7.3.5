#define EARLY_OUTLAND_NATIVE_SUPPORT_ONLY
#include "NativeOutlandEarlyQuestLoot.cpp"

namespace
{
constexpr uint32 Northrend = 571;
constexpr Actor Skully{27350, 60132}, Leoric{27156, 73323}, Wroth{27243, 50576};
constexpr Actor Itharius{27785, 369641}, Eligor{27784, 75039}, Cogwheel{28284, 38034};
constexpr Actor Moonshard{28283, 38035}, Arnath{28045, 53611}, Dagoda{28480, 47244};
constexpr Material Abbendis{27210, 36496, 37565, 1};
constexpr Collection Prayer{12254, Skully, {27246, 51062, 37350, 1}};
constexpr Collection Mine{12269, Leoric, {27401, 42907, 37411, 10}};
constexpr Collection DoUntoOthers{12285, Wroth, Abbendis};
constexpr Collection Seeds{12458, Itharius, {27254, 51764, 37882, 3}};
constexpr Collection Enemy{12464, Eligor, Abbendis};
constexpr Collection Spinnerets{12553, Cogwheel, {28258, 49869, 38514, 5}};
constexpr Collection Malas{12554, Moonshard, {28255, 49667, 38521, 1}};
constexpr Collection Shelves{12609, Arnath, {28221, 47022, 38610, 7}};
constexpr Collection Wings{12610, Arnath, {28233, 47774, 38620, 7}};
constexpr Collection FrozenEarth{12639, Dagoda, {28411, 63516, 38681, 7}};
constexpr Material Spirits{29129, 58995, 40066, 5};

void LoadQuestCollections(char const* cleanup)
{
    std::string const quests =
        "(12239,12251,12254,12260,12269,12283,12285,12458,12459,12464,12552,12553,12554,12555,12583,12598,12609,12610,12622,12639,12799,"
        "38807,40579,40705,41105,41782,41783,42120,42377,43386,46089,48066,48067,48079,49756,50242)";
    std::string const loot = "(27210,27246,27254,27401,28221,28233,28255,28258,28411,29129)";
    auto const& shadow = ShadowEarlyOutlandTable;
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("quest_objectives", "QuestID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(36496,38034,38035,42907,47022,47244,47774,49667,49869,50576,51062,51764,"
        "53611,58995,60132,63516,73323,75039,369641)");
    shadow("gameobject", "guid=103588");
    shadow("creature_loot_template", "Entry IN" + loot);
    shadow("phase_definitions", "zoneId IN(65,66)");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup IN(65,66)) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests +
        ") OR (SourceTypeOrReferenceId=1 AND SourceGroup IN" + loot + ")");
    if (cleanup)
    {
        ApplyEarlyOutlandMigration(cleanup);
        ApplyEarlyOutlandMigration(cleanup);
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 36, 50242);
    for (auto const& [id, quest] : sQuestDataStore->GetQuestTemplates())
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
    Require(sQuestDataStore->mExclusiveQuestGroups.count(-12583) == 3, "All three Argent Stand prerequisites must be loaded");
    sObjectMgr->LoadPageTexts();
    LoadMulgoreActors(false, Northrend);
    sConditionMgr->LoadConditions();
}

void CheckAttackAdmission(LootPlayer& player, Map& map, Material const& source)
{
    auto& target = FindOutlandActor(map, {source.CreatureEntry, source.Spawn});
    VisitMulgore(player, target);
    Require(player.IsValidAttackTarget(&target), "The original creature must be a valid attack target");
}

void CheckAlliance(LootPlayer& player, Map& map, LootPet& pet, bool fixed)
{
    auto& leoric = FindOutlandActor(map, Leoric);
    auto& eligor = FindOutlandActor(map, Eligor);
    Locked(player, FindOutlandActor(map, Skully), Prayer.Quest);
    Locked(player, FindOutlandActor(map, Wroth), DoUntoOthers.Quest);
    Locked(player, leoric, Mine.Quest);
    Locked(player, eligor, Enemy.Quest);
    player.SetRewardedQuest(12251);
    CheckCollection(player, map, &pet, Mine, fixed);
    CheckAttackAdmission(player, map, Abbendis);
    CheckCollection(player, map, &pet, Enemy, fixed);
    CheckCollection(player, map, &pet, Seeds, fixed);
    CheckFollowUp(player, FindOutlandActor(map, Itharius), Seeds.Quest, 12459, 37887);
}

void CheckHorde(LootPlayer& player, Map& map, bool fixed)
{
    auto& skully = FindOutlandActor(map, Skully);
    auto& wroth = FindOutlandActor(map, Wroth);
    Locked(player, FindOutlandActor(map, Eligor), Enemy.Quest);
    Locked(player, FindOutlandActor(map, Leoric), Mine.Quest);
    Locked(player, skully, Prayer.Quest);
    Locked(player, wroth, DoUntoOthers.Quest);
    player.SetRewardedQuest(12239);
    CheckAttackAdmission(player, map, Prayer.Loot);
    CheckCollection(player, map, nullptr, Prayer, fixed);
    CheckFollowUp(player, skully, Prayer.Quest, 12260, 37381);
    player.SetRewardedQuest(12283);
    CheckAttackAdmission(player, map, Abbendis);
    CheckCollection(player, map, nullptr, DoUntoOthers, fixed);
}

void CheckZulDrak(LootPlayer& player, Map& map, LootPet* pet, bool fixed)
{
    auto& cogwheel = FindOutlandActor(map, Cogwheel);
    auto& moonshard = FindOutlandActor(map, Moonshard);
    auto& arnath = FindOutlandActor(map, Arnath);
    auto& dagoda = FindOutlandActor(map, Dagoda);
    Locked(player, cogwheel, 12555);
    CheckCollection(player, map, pet, Spinnerets, fixed);
    Locked(player, cogwheel, 12555);
    player.SetRewardedQuest(12583);
    Locked(player, cogwheel, 12555);
    player.SetRewardedQuest(12598);
    AcceptAt(player, cogwheel, 12555);
    Require(player.IsActiveQuest(12555) && player.GetItemCount(38515) == 1, "Only all three rewarded branches must open A Tangled Skein");
    Abandon(player, 12555);
    Require(!player.GetItemCount(38515), "Abandonment must remove the follow-up tool");
    std::cout << "PASS three prerequisites and follow-up 12555" << std::endl;

    Locked(player, moonshard, Malas.Quest);
    player.SetRewardedQuest(12552);
    CheckCollection(player, map, pet, Malas, fixed);

    Locked(player, arnath, Shelves.Quest);
    Locked(player, arnath, Wings.Quest);
    AcceptAt(player, arnath, 12799);
    LootCorpse(player, map, Spirits, Spirits.Count, pet);
    Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Shelves.Quest), false) &&
        !player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Wings.Quest), false),
        "Completing Siphoning the Spirits without turning it in must keep both collections locked");
    FinishAt(player, arnath, 12799);
    Collection const& first = pet ? Shelves : Wings;
    Collection const& second = pet ? Wings : Shelves;
    AcceptAt(player, arnath, second.Quest);
    LootCorpse(player, map, second.Loot, 1, pet);
    AcceptAt(player, arnath, first.Quest);
    Abandon(player, first.Quest);
    Require(player.IsActiveQuest(second.Quest) && player.GetItemCount(second.Loot.Item) == 1,
        "Abandoning either collection must preserve the concurrently active collection and its item");
    CheckCollection(player, map, pet, first, fixed);
    Require(player.IsActiveQuest(second.Quest) && player.GetItemCount(second.Loot.Item) >= 1,
        "Rewarding either collection must preserve the concurrently active collection and its loot");
    uint32 const collected = player.GetItemCount(second.Loot.Item);
    Abandon(player, second.Quest);
    Require(player.GetItemCount(second.Loot.Item) == (fixed ? 0u : collected),
        "Abandoning the second collection must clear its own loot in the repaired data");
    if (!fixed)
        player.DestroyItemCount(second.Loot.Item, collected, true);
    CheckCollection(player, map, pet, second, fixed);
    std::cout << "PASS Siphoning the Spirits opens both collections" << std::endl;

    Locked(player, dagoda, FrozenEarth.Quest);
    player.SetRewardedQuest(12622);
    AcceptAt(player, dagoda, FrozenEarth.Quest);
    LootCorpse(player, map, FrozenEarth.Loot, FrozenEarth.Loot.Count, pet);
    Require(player.GetQuestStatus(FrozenEarth.Quest) == QUEST_STATUS_COMPLETE, "All seven essences must complete The Frozen Earth");
    Abandon(player, FrozenEarth.Quest);
    Require(player.GetItemCount(FrozenEarth.Loot.Item) == (fixed ? 0u : FrozenEarth.Loot.Count),
        "Abandonment of a completed collection must remove all seven essences");
    if (!fixed)
        player.DestroyItemCount(FrozenEarth.Loot.Item, FrozenEarth.Loot.Count, true);
    CheckCollection(player, map, pet, FrozenEarth, fixed);
}

void CheckDragonblightAndZulDrak()
{
    char const* cleanup = std::getenv("LEGION_ZULDRAK_COLLECTION_MIGRATION");
    LoadQuestCollections(cleanup);
    bool const fixed = cleanup != nullptr;
    auto run = [fixed](uint8 race)
    {
        bool const alliance = race == RACE_HUMAN;
        Map map(Northrend, 327, 0, DIFFICULTY_NONE);
        auto& start = FindOutlandActor(map, alliance ? Leoric : Skully);
        uint32 const guid = (fixed ? 361425 : 361427) + (alliance ? 0 : 1);
        LootPlayer player(KeepSession(map, "Dragonblight and Zul'Drak quest collections"), map, guid, start.GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(75);
        player.SetMaxHealth(75000);
        player.SetFullHealth();
        player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player.GetSession()->SetServerControlledPlayer();
        if (alliance)
        {
            LootPet pet(player, map);
            pet.SetOwnerGUID(ObjectGuid::Empty);
            player.SetMinion(&pet, true);
            pet.SetOwnerGUID(player.GetGUID());
            pet.setFaction(player.getFaction());
            CheckAlliance(player, map, pet, fixed);
            CheckZulDrak(player, map, &pet, fixed);
            player.SetMinion(&pet, false);
        }
        else
        {
            CheckHorde(player, map, fixed);
            CheckZulDrak(player, map, nullptr, fixed);
        }
    };
    run(RACE_HUMAN);
    run(RACE_ORC);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDragonblightAndZulDrak, false); }
