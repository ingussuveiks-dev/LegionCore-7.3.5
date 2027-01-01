#define EARLY_OUTLAND_NATIVE_SUPPORT_ONLY
#include "NativeOutlandEarlyQuestLoot.cpp"

namespace
{
constexpr Actor Ceyla{21402, 28482}, Thelis{21955, 30330};
constexpr Actor AllianceDeathforge{21357, 28377}, HordeDeathforge{21359, 28378};
constexpr Actor Gnomus{21777, 29679}, Tiorus{21770, 29674};
constexpr Collection AldorTablets{10568, Ceyla, {21455, 28836, 30596, 12}};
constexpr Collection ScryerTablets{10683, Thelis, {21455, 28836, 30596, 12}};
constexpr Collection AldorOronu{10571, Ceyla, {21663, 29326, 30649, 1}};
constexpr Collection ScryerOronu{10684, Thelis, {21663, 29326, 30649, 1}};
constexpr Collection AllianceAccess{10589, AllianceDeathforge, {19755, 24316, 30695, 1}};
constexpr Collection HordeAccess{10604, HordeDeathforge, {19755, 24316, 30695, 1}};
constexpr Collection AllianceSpleens{10661, Gnomus, {21408, 28496, 30819, 8}};
constexpr Collection HordeSpleens{10660, Tiorus, {21408, 28496, 30819, 8}};
constexpr Collection AllianceFelspine{10678, Gnomus, {21897, 35974, 30851, 1}};
constexpr Collection HordeFelspine{10673, Tiorus, {21897, 35974, 30851, 1}};

void LoadShadowmoonCollections(char const* migration)
{
    std::string const quests = "(10568,10571,10574,10586,10589,10603,10604,10660,10661,10672,10673,10677,10678,10683,10684,10685,10766,10767,"
        "38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    std::string const loot = "(1554,19755,21408,21455,21462,21663,21897)";
    auto const& shadow = ShadowEarlyOutlandTable;
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("quest_objectives", "QuestID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(24316,28377,28378,28482,28496,28836,28906,29326,29674,29679,30330,35974,36838,89402)");
    shadow("gameobject", "map=530 AND zoneId=3520 AND phaseMask=1 AND id IN(184869,184870)");
    shadow("gameobject_template", "entry IN(184869,184870)");
    shadow("gameobject_loot_template", "Entry=21231");
    shadow("creature_loot_template", "Entry IN" + loot);
    shadow("phase_definitions", "zoneId=3520");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=3520) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests +
        ") OR (SourceTypeOrReferenceId=1 AND SourceGroup IN" + loot + ") OR (SourceTypeOrReferenceId=4 AND SourceGroup=21231)");
    auto gizzard = WorldDatabase.Query("SELECT Chance FROM creature_loot_template WHERE Entry=21462 AND Item=30867 AND QuestRequired=1 AND MinCount=1 AND MaxCount=1");
    Require(gizzard && std::abs(gizzard->Fetch()[0].GetFloat() - 1.8704f) < 0.00005f, "The original gizzard source must have its live chance");
    // Sample a real successful gizzard roll on the original creature, even in a short probe.
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Entry=21462 AND Item=30867 AND QuestRequired=1");
    if (migration)
    {
        ApplyEarlyOutlandMigration(migration);
        ApplyEarlyOutlandMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 29, 50242);
    for (auto const& [id, quest] : sQuestDataStore->GetQuestTemplates())
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
    Require(sQuestDataStore->mExclusiveQuestGroups.count(10568) == 2, "Both original affiliation variants must be in the same exclusive group");
    LoadMulgoreActors(false, Outland);
    LootIdSet used;
    Require(LootTemplates_Gameobject.LoadAndCollectLootIds(used) > 0, "The original tablet objects must load their loot");
    sConditionMgr->LoadConditions();
}

void SetAffiliation(LootPlayer& player, uint32 preferred, uint32 opposed)
{
    auto const* ally = sFactionStore.LookupEntry(preferred);
    auto const* rival = sFactionStore.LookupEntry(opposed);
    Require(ally && rival, "Both original Shattrath reputations must load");
    player.GetReputationMgr().SetReputation(rival, -3000);
    player.GetReputationMgr().SetReputation(ally, 3000);
    Require(player.GetReputationMgr().GetRank(ally) == REP_FRIENDLY && player.GetReputationMgr().GetRank(rival) < REP_FRIENDLY,
        "A saved character must meet just the selected affiliation standing");
}

void CheckBaaRi(LootPlayer& player, Map& map, LootPet* pet, bool aldor, bool fixed)
{
    Collection const& tablets = aldor ? AldorTablets : ScryerTablets;
    Collection const& otherTablets = aldor ? ScryerTablets : AldorTablets;
    Collection const& oronu = aldor ? AldorOronu : ScryerOronu;
    uint32 const preferred = aldor ? 932 : 934, opposed = aldor ? 934 : 932;
    auto& giver = FindOutlandActor(map, tablets.Giver);
    auto& other = FindOutlandActor(map, otherTablets.Giver);
    std::cout << "SITE Shadowmoon tablets " << tablets.Quest << std::endl;
    auto const* quest = sQuestDataStore->GetQuestTemplate(tablets.Quest);
    Require(quest->ItemDrop[0] == (fixed ? tablets.Loot.Item : 0u) && quest->ItemDropQuantity[0] == (fixed ? tablets.Loot.Count : 0u),
        "The native tablet quest must have the expected drop cleanup");
    Locked(player, giver, tablets.Quest);
    Locked(player, other, otherTablets.Quest);
    SetAffiliation(player, preferred, opposed);
    Require(!player.HasQuestForItem(tablets.Loot.Item), "Affiliation alone must leave tablet loot unavailable");
    Locked(player, giver, oronu.Quest);
    AcceptAt(player, giver, tablets.Quest);
    Require(player.HasQuestForItem(tablets.Loot.Item), "The selected affiliation must offer its tablet quest");
    LootCorpse(player, map, tablets.Loot, 1, pet);

    SetAffiliation(player, opposed, preferred);
    Locked(player, other, otherTablets.Quest);
    Require(player.IsActiveQuest(tablets.Quest) && player.GetItemCount(tablets.Loot.Item) == 1,
        "Changing allegiance with an active tablet quest must preserve its existing attempt and item");
    SetAffiliation(player, preferred, opposed);
    Abandon(player, tablets.Quest);
    Require(player.GetItemCount(tablets.Loot.Item) == (fixed ? 0u : 1u) && !player.HasQuestForItem(tablets.Loot.Item),
        "Abandonment must match the expected tablet bag and loot admission state");
    if (!fixed)
        player.DestroyItemCount(tablets.Loot.Item, 1, true);

    AcceptAt(player, giver, tablets.Quest);
    Require(!player.GetItemCount(tablets.Loot.Item) && player.HasQuestForItem(tablets.Loot.Item), "The new tablet attempt must begin at zero");
    LootPlacedObjects(player, map, 184869, tablets.Loot.Item, 6, 6477);
    LootPlacedObjects(player, map, 184870, tablets.Loot.Item, tablets.Loot.Count, 6477);
    Locked(player, giver, oronu.Quest);
    FinishAt(player, giver, tablets.Quest);
    Require(!player.GetItemCount(tablets.Loot.Item), "The tablet turn-in must consume the original 12 items");
    SetAffiliation(player, opposed, preferred);
    Locked(player, other, otherTablets.Quest);
    SetAffiliation(player, preferred, opposed);
    std::cout << (fixed ? "PASS repaired abandonment and reward " : "PASS expected counterfactual retained quest loot ")
        << tablets.Quest << std::endl;

    uint32 const corruptors = aldor ? 10574 : 10685;
    Locked(player, giver, corruptors);
    CheckCollection(player, map, pet, oronu, fixed);
    CheckFollowUp(player, giver, oronu.Quest, corruptors);
}

void CheckDeathforge(LootPlayer& player, Map& map, LootPet* pet, bool alliance, bool fixed)
{
    Collection const& access = alliance ? AllianceAccess : HordeAccess;
    Collection const& other = alliance ? HordeAccess : AllianceAccess;
    Actor const receiver = alliance ? Actor{21790, 36838} : Actor{21789, 89402};
    uint32 const previous = alliance ? 10586 : 10603, next = alliance ? 10766 : 10767;
    auto& giver = FindOutlandActor(map, access.Giver);
    Locked(player, FindOutlandActor(map, other.Giver), other.Quest);
    Locked(player, giver, access.Quest);
    Locked(player, giver, next);
    player.SetRewardedQuest(previous);
    CheckCollection(player, map, pet, access, fixed);
    CheckFollowUp(player, giver, access.Quest, next);
    AcceptAt(player, giver, next);
    FinishAt(player, FindOutlandActor(map, receiver), next);
    std::cout << "PASS Invasion Point delivery " << next << std::endl;
}

void CheckFelspine(LootPlayer& player, Map& map, LootPet* pet, bool alliance, bool fixed)
{
    Collection const& spleens = alliance ? AllianceSpleens : HordeSpleens;
    Collection const& felspine = alliance ? AllianceFelspine : HordeFelspine;
    Collection const& other = alliance ? HordeFelspine : AllianceFelspine;
    uint32 const middle = alliance ? 10677 : 10672;
    auto& giver = FindOutlandActor(map, spleens.Giver);
    Locked(player, FindOutlandActor(map, other.Giver), other.Quest);
    Locked(player, giver, middle);
    Locked(player, giver, felspine.Quest);
    CheckCollection(player, map, pet, spleens, fixed);
    CheckFollowUp(player, giver, spleens.Quest, middle);
    AcceptAt(player, giver, middle);
    Locked(player, giver, felspine.Quest);
    if (alliance)
    {
        LootCorpse(player, map, {21462, 28906, 30867, 1}, 1, pet);
        FinishAt(player, giver, middle);
        Require(!player.GetItemCount(30867), "Gnomus must consume the original gizzard");
    }
    else
    {
        // The native Arcano-Scorp control sequence remains a separate gameplay check.
        Abandon(player, middle);
        player.SetRewardedQuest(middle);
    }
    CheckCollection(player, map, pet, felspine, fixed);
}

void CheckShadowmoon()
{
    char const* migration = std::getenv("LEGION_SHADOWMOON_COLLECTION_MIGRATION");
    LoadShadowmoonCollections(migration);
    bool const fixed = migration != nullptr;
    uint32 guid = fixed ? 361396 : 361394;
    auto run = [&](uint8 race, bool petFinisher)
    {
        Map map(Outland, 325, 0, DIFFICULTY_NONE);
        auto& start = FindOutlandActor(map, race == RACE_HUMAN ? Gnomus : Tiorus);
        LootPlayer player(KeepSession(map, "Shadowmoon Valley collections"), map, guid++, start.GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(69);
        player.SetMaxHealth(50000);
        player.SetFullHealth();
        player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        player.GetSession()->SetServerControlledPlayer();
        LootPet pet(player, map);
        if (petFinisher)
        {
            pet.SetOwnerGUID(ObjectGuid::Empty);
            player.SetMinion(&pet, true);
            pet.SetOwnerGUID(player.GetGUID());
            pet.setFaction(player.getFaction());
        }
        LootPet* finisher = petFinisher ? &pet : nullptr;
        bool const alliance = race == RACE_HUMAN;
        CheckBaaRi(player, map, finisher, alliance, fixed);
        CheckDeathforge(player, map, finisher, alliance, fixed);
        CheckFelspine(player, map, finisher, alliance, fixed);
        if (petFinisher)
            player.SetMinion(&pet, false);
    };
    run(RACE_HUMAN, true);
    run(RACE_ORC, false);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckShadowmoon, false); }
