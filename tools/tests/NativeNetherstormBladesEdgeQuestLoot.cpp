#define EARLY_OUTLAND_NATIVE_SUPPORT_ONLY
#include "NativeOutlandEarlyQuestLoot.cpp"

namespace
{
constexpr Actor Boots{19617, 23708}, Khayji{19880, 24647}, Ravandwyr{19217, 22481}, Dieworth{19488, 23527};
constexpr Actor Pore{20921, 27275}, Dabiri{20907, 27268}, Sablemane{22103, 31217};
constexpr Collection Kick{10199, Boots, {18879, 21348, 28417, 5}};
constexpr Collection Ethereals{10262, Khayji, {18875, 21298, 29209, 10}};
constexpr Collection Staff{10300, Ravandwyr, {18872, 21256, 29216, 4}};
constexpr Collection Annals{10312, Dieworth, {19543, 23630, 29331, 1}};
constexpr Collection Shale{10342, Boots, {20210, 25481, 29464, 5}};
constexpr Collection Pelts{10433, Pore, {20671, 26559, 29801, 10}};
constexpr Collection Fragments{10437, Dabiri, {18870, 21249, 29822, 8}};
constexpr Collection Crystals{10510, {21197, 27941}, {21238, 28063, 30315, 5}};
constexpr Collection HordeGulch{10715, Sablemane, {21381, 28416, 31132, 7}};
constexpr Collection AllianceGulch{10799, Sablemane, {21381, 28416, 31132, 7}};
constexpr Material OtherRay{18880, 21414, 28417, 5}, OtherEthereal{19642, 23731, 29209, 10};
constexpr Material OtherShard{18873, 21279, 29216, 4}, OtherFragment{18869, 21235, 29822, 8};
constexpr Material OtherBurster{21380, 28414, 31132, 7};

void LoadNetherstormBladesEdge(bool fixed)
{
    std::string const quests = "(10173,10174,10184,10199,10262,10264,10265,10300,10308,10312,10316,10342,10348,10433,10434,10437,10438,10510,"
        "10714,10715,10783,10797,10798,10799,10800,10970,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    std::string const loot = "(1554,18869,18870,18872,18873,18875,18879,18880,19543,19641,19642,19853,19881,20210,20215,20671,21238,21380,21381)";
    auto const& shadow = ShadowEarlyOutlandTable;
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("quest_objectives", "QuestID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(21235,21249,21256,21279,21298,21348,21414,22481,23527,23630,23708,23731,24647,24648,25463,25481,"
        "25540,26559,27268,27275,27941,28063,28414,28416,30371,31217,31344)");
    shadow("gameobject", "map=530 AND zoneId=3522 AND id=184689");
    shadow("gameobject_template", "entry=184689");
    shadow("gameobject_loot_template", "Entry=184689");
    shadow("creature_loot_template", "Entry IN" + loot);
    shadow("phase_definitions", "zoneId IN(3522,3523)");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup IN(3522,3523)) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests +
        ") OR (SourceTypeOrReferenceId=1 AND SourceGroup IN" + loot + ") OR (SourceTypeOrReferenceId=4 AND SourceGroup=184689)");
    ApplyReleasedOutlandUpdate("2026_12_22_19_arklon_crystal_artifact.sql");
    if (fixed)
        for (auto pass = 0; pass < 2; ++pass)
        {
            ApplyEarlyOutlandMigration(std::getenv("LEGION_NETHERSTORM_BLADES_EDGE_MIGRATION"));
            ApplyEarlyOutlandMigration(std::getenv("LEGION_KIRIN_VAR_ANNALS_MIGRATION"));
        }
    auto odds = WorldDatabase.Query("SELECT Chance FROM creature_loot_template WHERE Entry=19543 AND Item=29331 AND QuestRequired=1 AND MinCount=1 AND MaxCount=1");
    Require(odds && std::abs(odds->Fetch()[0].GetFloat() - (fixed ? 100.0f : 64.829f)) < 0.00005f,
        "Dathric's original or restored odds must apply to the existing quest-only row");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 37, 50242);
    LoadMulgoreActors(false, Outland);
    LootIdSet used;
    Require(LootTemplates_Gameobject.LoadAndCollectLootIds(used) > 0, "The placed Draenethyst Crystals must load their loot");
    sConditionMgr->LoadConditions();
}

void ResetCollectionCreature(Creature& creature)
{
    if (!creature.IsAlive())
    {
        creature.Respawn(true, 0);
        creature.Respawn();
        creature.Update(2000);
    }
}

void CheckKirinVar(LootPlayer& player, Map& map, LootPet& pet, bool fixed)
{
    constexpr uint32 Remnants = 10184;
    auto& giver = FindOutlandActor(map, Dieworth);
    Locked(player, giver, Remnants);
    Locked(player, giver, Annals.Quest);
    player.SetRewardedQuest(10174);
    AcceptAt(player, giver, Remnants);
    Require(player.GetQuestStatus(Remnants) == QUEST_STATUS_INCOMPLETE, "The original spirit hunt must accept a player after Curse of the Violet Tower");
    auto& spirit = FindOutlandActor(map, {19881, 24648});
    VisitMulgore(player, spirit);
    Require(player.InSamePhase(&spirit) && player.IsValidAttackTarget(&spirit), "The placed spirit must be visible and attackable");
    pet.SetPhaseMask(player.GetPhaseMask(), false);
    pet.NearTeleportTo(player.GetPosition());
    for (int32 kill = 1; kill <= 20; ++kill)
    {
        ResetCollectionCreature(spirit);
        KillQuestLootSource(player, spirit, pet);
        Require(player.GetQuestObjectiveData(Remnants, 19881) == kill, "Each original spirit death must advance the prerequisite once");
    }
    Locked(player, giver, Annals.Quest);
    FinishAt(player, giver, Remnants);

    AcceptAt(player, giver, Annals.Quest);
    auto& dathric = FindOutlandActor(map, {Annals.Loot.CreatureEntry, Annals.Loot.Spawn});
    uint32 misses = 0;
    for (uint32 count = 0; count < 32; ++count)
    {
        ResetCollectionCreature(dathric);
        VisitMulgore(player, dathric);
        Require(player.IsAlive() && player.InSamePhase(&dathric) && player.IsValidAttackTarget(&dathric)
            && player.HasQuestForItem(Annals.Loot.Item), "Dathric's normal loot must be tested with a live eligible player and attackable target");
        pet.SetPhaseMask(player.GetPhaseMask(), false);
        pet.NearTeleportTo(player.GetPosition());
        KillQuestLootSource(player, dathric, pet);
        TakeQuestCorpseLoot(player, dathric, Annals.Loot.Item);
        if (player.GetItemCount(Annals.Loot.Item) == 1)
        {
            Require(player.GetQuestStatus(Annals.Quest) == QUEST_STATUS_COMPLETE, "The genuine book must complete the original objective");
            player.DestroyItemCount(Annals.Loot.Item, 1, true);
        }
        else
            ++misses;
    }
    Require(fixed ? misses == 0 : misses > 0, "Dathric's old odds must reproduce missing books and the repaired roll must award every book");
    Abandon(player, Annals.Quest);
    CheckCollection(player, map, &pet, Annals, fixed);
    CheckFollowUp(player, giver, Annals.Quest, 10316);
    std::cout << "PASS Dathric book rolls with " << misses << " misses in 32 eligible kills" << std::endl;
}

void CheckConsortium(LootPlayer& player, Map& map, LootPet* pet, bool fixed)
{
    auto& giver = FindOutlandActor(map, Khayji);
    Locked(player, giver, 10265);
    Locked(player, giver, Ethereals.Quest);
    player.SetRewardedQuest(10264);
    AcceptAt(player, giver, 10265);
    LootCorpse(player, map, {20215, 25540, 28829, 1}, 1, pet);
    Locked(player, giver, Ethereals.Quest);
    FinishAt(player, giver, 10265);
    CheckCollection(player, map, pet, Ethereals, fixed, 0, &OtherEthereal);

    Locked(player, giver, 10308);
    auto const* consortium = sFactionStore.LookupEntry(933);
    Require(consortium, "The Consortium faction must load");
    player.GetReputationMgr().SetReputation(consortium, 3000);
    AcceptAt(player, giver, 10308);
    Require(player.HasQuestForItem(Ethereals.Loot.Item) && !player.GetItemCount(Ethereals.Loot.Item),
        "The existing repeatable offer must use its own new supply of insignias");
    LootCorpse(player, map, OtherEthereal, OtherEthereal.Count, pet);
    VisitMulgore(player, giver);
    Reward(player, giver, 10308);
    Require(!player.GetItemCount(Ethereals.Loot.Item) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(10308), false),
        "The existing repeatable turn-in must consume its insignias and offer the quest again");
    std::cout << "PASS Consortium artifact and insignia handoffs 10265 and 10308" << std::endl;
}

void CheckGulch(LootPlayer& player, Map& map, LootPet* pet, bool alliance, bool fixed)
{
    Collection const& route = alliance ? AllianceGulch : HordeGulch;
    Collection const& other = alliance ? HordeGulch : AllianceGulch;
    Actor const introductionGiver = alliance ? Actor{22149, 31344} : Actor{21984, 30371};
    uint32 const introduction = alliance ? 10798 : 10783;
    auto& baron = FindOutlandActor(map, Sablemane);
    auto& starter = FindOutlandActor(map, introductionGiver);
    Locked(player, baron, other.Quest);
    Locked(player, baron, route.Quest);
    Locked(player, starter, introduction);
    player.SetRewardedQuest(alliance ? 10797 : 10714);
    AcceptAt(player, starter, introduction);
    Locked(player, baron, route.Quest);
    FinishAt(player, baron, introduction);
    CheckCollection(player, map, pet, route, fixed, 0, &OtherBurster);
    if (alliance)
        CheckFollowUp(player, baron, route.Quest, 10800, 31403);
}

void CheckNetherstormAndBladesEdge()
{
    bool const fixed = std::getenv("LEGION_NETHERSTORM_BLADES_EDGE_MIGRATION") != nullptr;
    LoadNetherstormBladesEdge(fixed);
    uint32 guid = fixed ? 361400 : 361398;
    auto run = [&](uint8 race, bool petFinisher, auto const& checks)
    {
        Map map(Outland, 326, 0, DIFFICULTY_NONE);
        auto& start = FindOutlandActor(map, Boots);
        LootPlayer player(KeepSession(map, "Netherstorm and Blade's Edge collections"), map, guid++, start.GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(69);
        player.SetMaxHealth(75000);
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
        checks(player, map, petFinisher ? &pet : nullptr);
        if (petFinisher)
            player.SetMinion(&pet, false);
    };

    run(RACE_ORC, false, [&](LootPlayer& player, Map& map, LootPet* pet)
    {
        Locked(player, FindOutlandActor(map, Boots), Kick.Quest);
        CheckCollection(player, map, pet, Shale, fixed);
        CheckCollection(player, map, pet, Kick, fixed, 0, &OtherRay);
        CheckConsortium(player, map, pet, fixed);

        auto& ravandwyr = FindOutlandActor(map, Ravandwyr);
        Locked(player, ravandwyr, Staff.Quest);
        Locked(player, ravandwyr, 10174);
        player.SetRewardedQuest(10173);
        CheckCollection(player, map, pet, Staff, fixed, 0, &OtherShard);
        CheckFollowUp(player, ravandwyr, Staff.Quest, 10174, 28455);
        CheckGulch(player, map, pet, false, fixed);
    });
    run(RACE_HUMAN, true, [&](LootPlayer& player, Map& map, LootPet* pet)
    {
        CheckKirinVar(player, map, *pet, fixed);
        auto& pore = FindOutlandActor(map, Pore);
        Locked(player, pore, 10434);
        CheckCollection(player, map, pet, Pelts, fixed);
        CheckFollowUp(player, pore, Pelts.Quest, 10434);
        AcceptAt(player, pore, 10434);
        FinishAt(player, FindOutlandActor(map, {20205, 25463}), 10434);

        auto& dabiri = FindOutlandActor(map, Dabiri);
        Locked(player, dabiri, 10438);
        CheckCollection(player, map, pet, Fragments, fixed, 0, &OtherFragment);
        CheckFollowUp(player, dabiri, Fragments.Quest, 10438, 29778);

        auto& receiver = FindOutlandActor(map, Crystals.Giver);
        AcceptAt(player, receiver, Crystals.Quest);
        LootPlacedObjects(player, map, 184689, Crystals.Loot.Item, 1, 6477);
        Abandon(player, Crystals.Quest);
        Require(player.GetItemCount(Crystals.Loot.Item) == (fixed ? 0u : 1u), "A crystal from the original mine object must follow the same cleanup rule");
        if (!fixed)
            player.DestroyItemCount(Crystals.Loot.Item, 1, true);
        CheckCollection(player, map, pet, Crystals, fixed);
        CheckGulch(player, map, pet, true, fixed);
    });
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckNetherstormAndBladesEdge, false); }
