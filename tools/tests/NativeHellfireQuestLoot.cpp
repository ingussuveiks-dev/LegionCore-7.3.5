#define EARLY_OUTLAND_NATIVE_SUPPORT_ONLY
#include "NativeOutlandEarlyQuestLoot.cpp"

namespace
{
constexpr Actor Screed{19367, 22814}, Thiah{16991, 13249}, Mirren{16851, 11885};
constexpr Collection Voidwalkers{9351, Screed, {16974, 13218, 23218, 10}};
constexpr Collection BuzzardWings{9356, Legassi, {16972, 13108, 23239, 12}};
constexpr Collection Felblood{9366, {16791, 11661}, {16951, 12971, 23269, 6}};
constexpr Collection Contamination{9372, Thiah, {16880, 12231, 23336, 6}};
constexpr Collection Arrows{9381, {16790, 11660}, {16973, 13162, 23387, 8}};
constexpr Collection Corruption{9387, {16794, 11664}, {17058, 13316, 29113, 5}};
constexpr Collection Scrolls{9396, {16792, 11662}, {16966, 13058, 23483, 4}};
constexpr Collection Down{9420, Mirren, {17034, 38330, 23588, 8}};
constexpr Collection Vengeance{9424, {16833, 11773}, {16846, 11848, 23589, 10}};
constexpr Collection Matriarch{9490, {16799, 11669}, {17057, 13315, 23687, 1}};
constexpr Material OtherVoidwalker{16975, 13230, 23218, 10}, OtherArakkoa{16967, 13071, 23483, 4};
constexpr Material OtherKaliri{17035, 13282, 23588, 8}, OtherAncestor{16847, 11866, 23589, 10};
constexpr Material RawHelboar{16880, 12231, Tainted, 8};

void LoadHellfireCollections(char const* migration)
{
    std::string const quests = "(9349,9351,9356,9361,9366,9370,9372,9381,9387,9390,9396,9420,9423,9424,9466,9490,9563,10161,10255,10442,10443,"
        "38807,40579,40705,41105,42120,45415,45843,46089,48066,48067,48079,49756,50242)";
    std::string const loot = "(1554,16846,16847,16863,16879,16880,16951,16966,16967,16972,16973,16974,16975,17034,17035,17057,17058)";
    std::string const objects = "(181638,183394,183395,183396)";
    auto const& shadow = ShadowEarlyOutlandTable;
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("quest_objectives", "QuestID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("gameobject_queststarter", "quest=9466");
    shadow("creature", "guid IN(11659,11660,11661,11662,11664,11666,11669,11773,11774,11848,11866,11885,11917,12167,12231,12971,"
        "13058,13071,13108,13162,13218,13230,13249,13282,13315,13316,22678,22814,36723,38330)");
    shadow("creature_loot_template", "Entry IN" + loot);
    shadow("gameobject", "map=530 AND zoneId=3483 AND phaseMask=1 AND id IN" + objects);
    shadow("gameobject_template", "entry IN" + objects);
    shadow("gameobject_loot_template", "Entry=19885");
    shadow("phase_definitions", "zoneId=3483");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=3483) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR (SourceTypeOrReferenceId=1 AND SourceGroup IN" + loot +
        ") OR (SourceTypeOrReferenceId=4 AND SourceGroup=19885)");
    shadow("spell_script_names", "spell_id=29200");

    LoadEarlyOutlandItemBindings();
    ApplyReleasedOutlandUpdate("2027_01_01_02_outland_quest_item_cleanup.sql");
    ApplyReleasedOutlandUpdate("2027_01_01_03_helboar_meat_quest_source.sql");
    if (migration)
    {
        ApplyEarlyOutlandMigration(migration);
        ApplyEarlyOutlandMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 34, 50242);
    LoadMulgoreActors(false, Outland);
    sQuestDataStore->LoadGameobjectQuestRelations();
    LootIdSet used;
    Require(LootTemplates_Gameobject.LoadAndCollectLootIds(used) > 0, "The original zeppelin debris must load its loot");
    sConditionMgr->LoadConditions();
    RegisterEarlyOutlandItemScripts();
}

void CheckCenarionRoute(LootPlayer& player, Map& map, LootPet* pet, Actor questgiver, uint32 introduction, bool fixed)
{
    auto& thiah = FindOutlandActor(map, Thiah);
    auto& starter = FindOutlandActor(map, questgiver);
    Locked(player, thiah, Contamination.Quest);
    Locked(player, thiah, 10255);
    AcceptAt(player, starter, introduction);
    Locked(player, thiah, Contamination.Quest);
    FinishAt(player, thiah, introduction);
    CheckCollection(player, map, pet, Contamination, fixed);
    CheckFollowUp(player, thiah, Contamination.Quest, 10255, 23337);
    std::cout << "PASS Cenarion introduction " << introduction << " and quest reward " << Contamination.Quest << std::endl;
}

void CheckHordeBounty(LootPlayer& player, Map& map)
{
    constexpr uint32 WantedPoster = 181638, PosterSpawn = 7692, BlacktalonBounty = 9466;
    auto const* placement = sObjectMgr->GetGOData(PosterSpawn);
    Require(placement && placement->id == WantedPoster && placement->mapid == map.GetId(), "The original Horde bounty poster must be placed in Hellfire");
    map.LoadGrid(placement->posX, placement->posY);
    auto* poster = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), WantedPoster, PosterSpawn));
    Require(poster, "The original Horde bounty poster must load");
    VisitMulgore(player, *poster);
    Require(player.InSamePhase(poster), "The bounty poster must be in the Horde player's phase");
    Accept(player, *poster, BlacktalonBounty);
    Require(player.IsActiveQuest(BlacktalonBounty), "The original Horde bounty must remain available");
    LootCorpse(player, map, Matriarch.Loot, Matriarch.Loot.Count, nullptr);
    FinishAt(player, FindOutlandActor(map, {16789, 11659}), BlacktalonBounty);
    Require(!player.GetItemCount(Matriarch.Loot.Item), "The original Horde bounty must consume the shared claw");
    std::cout << "PASS Horde counterpart uses the shared Blacktalon claw " << BlacktalonBounty << std::endl;
}

void CheckHellfire()
{
    char const* migration = std::getenv("LEGION_HELLFIRE_COLLECTION_MIGRATION");
    LoadHellfireCollections(migration);
    bool const fixed = migration != nullptr;
    uint32 guid = fixed ? 361388 : 361386;
    auto run = [&](uint8 race, bool petFinisher, auto const& checks)
    {
        Map map(Outland, 323, 0, DIFFICULTY_NONE);
        auto& start = FindOutlandActor(map, Screed);
        LootPlayer player(KeepSession(map, "Hellfire Peninsula collections"), map, guid++, start.GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(65);
        player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player.GetSession()->SetServerControlledPlayer();
        if (petFinisher)
        {
            LootPet pet(player, map);
            pet.SetOwnerGUID(ObjectGuid::Empty);
            player.SetMinion(&pet, true);
            pet.SetOwnerGUID(player.GetGUID());
            pet.setFaction(player.getFaction());
            checks(player, map, &pet);
            player.SetMinion(&pet, false);
        }
        else
            checks(player, map, nullptr);
    };

    run(RACE_ORC, false, [&](LootPlayer& player, Map& map, LootPet* pet)
    {
        auto& screed = FindOutlandActor(map, Screed);
        Locked(player, screed, Voidwalkers.Quest);
        AcceptAt(player, screed, 10161);
        LootPlacedObjects(player, map, 183394, 28116, 8);
        LootPlacedObjects(player, map, 183395, 28116, 20);
        LootPlacedObjects(player, map, 183396, 28116, 30);
        Locked(player, screed, Voidwalkers.Quest);
        FinishAt(player, screed, 10161);
        CheckCollection(player, map, pet, Voidwalkers, fixed, 0, &OtherVoidwalker);

        auto& ryathen = FindOutlandActor(map, Felblood.Giver);
        Locked(player, ryathen, 9370);
        CheckCollection(player, map, pet, Felblood, fixed);
        CheckFollowUp(player, ryathen, Felblood.Quest, 9370, 23358);
        CheckCenarionRoute(player, map, pet, Arrows.Giver, 10442, fixed);
        CheckCollection(player, map, pet, Arrows, fixed);
        CheckCollection(player, map, pet, Corruption, fixed);
        CheckCollection(player, map, pet, Scrolls, fixed, 0, &OtherArakkoa);
        Locked(player, FindOutlandActor(map, Matriarch.Giver), Matriarch.Quest);
        CheckHordeBounty(player, map);
    });
    run(RACE_HUMAN, true, [&](LootPlayer& player, Map& map, LootPet* pet)
    {
        auto& legassi = FindOutlandActor(map, Legassi);
        Locked(player, legassi, BuzzardWings.Quest);
        Locked(player, legassi, Helboar);
        player.SetRewardedQuest(Eggs.Quest);
        AcceptAt(player, legassi, Helboar);
        LootCorpse(player, map, RawHelboar, 1, pet);
        CheckCenarionRoute(player, map, pet, {16796, 11666}, 10443, fixed);
        Require(player.IsActiveQuest(Helboar) && player.GetItemCount(Tainted) == 1 && player.GetItemCount(Mixture) == 1,
            "Blood sample cleanup must preserve the tainted meat and mixture from the same boar source");
        Abandon(player, Helboar);
        Require(!player.GetItemCount(Tainted) && !player.GetItemCount(Mixture), "Only the Helboar abandonment can clear the other quest's items");
        CheckHelboar(player, map, pet, true);
        CheckCollection(player, map, pet, BuzzardWings, fixed);

        auto& mirren = FindOutlandActor(map, Mirren);
        Locked(player, mirren, Down.Quest);
        AcceptAt(player, mirren, 9563);
        Require(player.IsActiveQuest(9563) && player.AddItem(23848, 1), "Prepare the original vendor item for Mirren's trust quest");
        auto const* honorHold = sFactionStore.LookupEntry(946);
        Require(honorHold && player.GetReputationMgr().GetRank(honorHold) < REP_FRIENDLY && player.GetQuestStatus(9563) == QUEST_STATUS_INCOMPLETE,
            "Mirren's trust quest must still require Friendly with Honor Hold");
        player.GetReputationMgr().SetReputation(honorHold, 3000);
        Locked(player, mirren, Down.Quest);
        FinishAt(player, mirren, 9563);
        CheckCollection(player, map, pet, Down, fixed, 0, &OtherKaliri);

        auto& makuru = FindOutlandActor(map, Vengeance.Giver);
        auto& sedai = FindOutlandActor(map, {16852, 36723});
        Locked(player, makuru, Vengeance.Quest);
        Locked(player, sedai, 9423);
        player.SetRewardedQuest(9390);
        AcceptAt(player, sedai, 9423);
        Locked(player, makuru, Vengeance.Quest);
        FinishAt(player, FindOutlandActor(map, {16834, 11774}), 9423);
        CheckCollection(player, map, pet, Vengeance, fixed, 0, &OtherAncestor);

        Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(9466), false), "Alliance cannot take the Horde claw quest");
        CheckCollection(player, map, pet, Matriarch, fixed);
    });
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHellfire, false); }
