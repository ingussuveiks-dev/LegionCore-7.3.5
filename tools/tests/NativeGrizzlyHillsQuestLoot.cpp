#define EARLY_OUTLAND_NATIVE_SUPPORT_ONLY
#include "NativeOutlandEarlyQuestLoot.cpp"

namespace
{
constexpr uint32 Northrend = 571;
constexpr Actor Junik{27037, 55170}, Kilian{26885, 42787}, Vortakh{26666, 45286};
constexpr Actor Grayhorn{27262, 52299}, Thayreen{27295, 55409}, Drake{27391, 64185}, Nazgrim{27388, 63828};
constexpr Collection WorgHides{12175, Junik, {26592, 61220, 37010, 3}};
constexpr Collection BearHides{12176, Junik, {27131, 63362, 37020, 6}};
constexpr Collection AllianceUniform{12183, Kilian, {27177, 45283, 37035, 1}};
constexpr Collection HordeUniform{12201, Vortakh, {27177, 45283, 37035, 1}};
constexpr Collection HordeSamples{12207, Grayhorn, {26366, 64096, 37199, 6}};
constexpr Collection AllianceSamples{12219, Thayreen, {26366, 64096, 37199, 6}};
constexpr Collection HordeLink{12229, Grayhorn, {26428, 46963, 37251, 8}};
constexpr Collection AllianceLink{12246, Thayreen, {26428, 46963, 37251, 8}};
constexpr Collection AllianceTalismans{12222, Drake, {27259, 52108, 37229, 3}};
constexpr Collection HordeTalismans{12256, Nazgrim, {27259, 52108, 37229, 3}};
constexpr Material OtherFurbolg{26357, 62711, 37251, 8};

void LoadGrizzlyHills(char const* cleanup, char const* voldrune)
{
    std::string const quests = "(12175,12176,12177,12180,12183,12184,12201,12202,12204,12207,12219,12220,12222,12223,12229,12246,12255,"
        "12256,12257,12259,12308,12310,12412,12413,12468,41782,41783,38807,40579,40705,41105,42120,46089,48066,48067,48079,49756,50242)";
    std::string const loot = "(1554,26357,26366,26428,26592,27131,27177,27259,27260,27546,27547,27676)";
    auto const& shadow = ShadowEarlyOutlandTable;
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("quest_objectives", "QuestID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(42787,44002,45283,45286,46963,52108,52210,52299,55077,55132,55170,55409,61220,62039,62711,63356,63362,63828,64096,64185)");
    shadow("gameobject", "guid=103588");
    shadow("gameobject_template", "entry=205831");
    shadow("creature_loot_template", "Entry IN" + loot);
    shadow("phase_definitions", "zoneId=394");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=394) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests +
        ") OR (SourceTypeOrReferenceId=1 AND SourceGroup IN" + loot + ")");
    if (voldrune)
    {
        ApplyEarlyOutlandMigration(voldrune);
        ApplyEarlyOutlandMigration(voldrune);
    }
    if (cleanup)
    {
        ApplyEarlyOutlandMigration(cleanup);
        ApplyEarlyOutlandMigration(cleanup);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 38, 50242);
    for (auto const& [id, quest] : sQuestDataStore->GetQuestTemplates())
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
    Require(sQuestDataStore->mExclusiveQuestGroups.count(-12256) == 4 && sQuestDataStore->mExclusiveQuestGroups.count(-12219) == 2,
        "The native Voldrune and Vordrassil predecessor groups must load in full");
    LoadMulgoreActors(false, Northrend);
    sConditionMgr->LoadConditions();
}

void KillGrizzlyTargets(LootPlayer& player, Map& map, LootPet* pet, uint32 quest, Actor target, int32 count)
{
    auto& creature = FindOutlandActor(map, target);
    VisitMulgore(player, creature);
    Require(player.InSamePhase(&creature) && player.IsValidAttackTarget(&creature), "The original hunt target must be visible and attackable");
    Unit& killer = pet ? static_cast<Unit&>(*pet) : player;
    for (int32 kill = 1; kill <= count; ++kill)
    {
        if (!creature.IsAlive())
        {
            creature.Respawn(true, 0);
            creature.Respawn();
            creature.Update(2000);
        }
        if (pet)
        {
            pet->SetPhaseMask(player.GetPhaseMask(), false);
            pet->NearTeleportTo(player.GetPosition());
        }
        KillQuestLootSource(player, creature, killer);
        Require(player.GetQuestObjectiveData(quest, target.Entry) == kill, "Each original death must give exactly one credit");
    }
}

void CheckVoldrune(LootPlayer& player, Map& map, LootPet* pet, bool alliance, bool fixed)
{
    Collection const& talismans = alliance ? AllianceTalismans : HordeTalismans;
    uint32 const ranks = alliance ? 12223 : 12257, thane = alliance ? 12255 : 12259;
    auto& giver = FindOutlandActor(map, talismans.Giver);
    Locked(player, giver, thane);
    auto finishRanks = [&]
    {
        AcceptAt(player, giver, ranks);
        Require(player.GetQuestStatus(ranks) == QUEST_STATUS_INCOMPLETE, "The original ranks quest must start independently of the talismans");
        KillGrizzlyTargets(player, map, pet, ranks, {27260, 52210}, 12);
        FinishAt(player, giver, ranks);
    };

    if (alliance)
    {
        CheckCollection(player, map, pet, talismans, fixed);
        Locked(player, giver, thane);
        finishRanks();
    }
    else
    {
        Locked(player, giver, ranks);
        player.SetRewardedQuest(12468);
        finishRanks();
        Locked(player, giver, thane);
        CheckCollection(player, map, pet, talismans, fixed);
    }
    AcceptAt(player, giver, thane);
    Require(player.GetQuestStatus(thane) == QUEST_STATUS_INCOMPLETE, "The original thane offer must open after both actual rewards");
    Abandon(player, thane);
    std::cout << "PASS Voldrune two-reward admission " << thane << std::endl;
}

void CheckUniform(LootPlayer& player, Map& map, LootPet* pet, bool alliance, bool fixed)
{
    Collection const& uniform = alliance ? AllianceUniform : HordeUniform;
    Collection const& other = alliance ? HordeUniform : AllianceUniform;
    uint32 const previous = alliance ? 12180 : 12204, followup = alliance ? 12184 : 12202;
    auto& giver = FindOutlandActor(map, uniform.Giver);
    Locked(player, FindOutlandActor(map, other.Giver), other.Quest);
    Locked(player, giver, uniform.Quest);
    Locked(player, giver, followup);
    player.SetRewardedQuest(previous);
    CheckCollection(player, map, pet, uniform, fixed);
    CheckFollowUp(player, giver, uniform.Quest, followup, alliance ? 37045 : 37125);
}

void CheckHordeVordrassil(LootPlayer& player, Map& map, LootPet* pet, bool fixed)
{
    auto& grayhorn = FindOutlandActor(map, Grayhorn);
    auto& krenna = FindOutlandActor(map, {26860, 62039});
    Locked(player, grayhorn, HordeSamples.Quest);
    Locked(player, krenna, 12413);
    player.SetRewardedQuest(12412);
    AcceptAt(player, krenna, 12413);
    KillGrizzlyTargets(player, map, pet, 12413, {27676, 44002}, 8);
    Locked(player, grayhorn, HordeSamples.Quest);
    FinishAt(player, krenna, 12413);

    AcceptAt(player, grayhorn, HordeSamples.Quest);
    LootCorpse(player, map, HordeSamples.Loot, 1, pet);
    CheckCollection(player, map, pet, HordeLink, fixed, 0, &OtherFurbolg);
    Require(player.IsActiveQuest(HordeSamples.Quest) && player.GetItemCount(HordeSamples.Loot.Item) == 1,
        "Abandoning and then rewarding the blood quest must preserve the concurrently collected slime");
    Abandon(player, HordeSamples.Quest);
    Require(player.GetItemCount(HordeSamples.Loot.Item) == (fixed ? 0u : 1u), "The slime quest must control its own cleanup");
    if (!fixed)
        player.DestroyItemCount(HordeSamples.Loot.Item, 1, true);
    CheckCollection(player, map, pet, HordeSamples, fixed);
}

void CheckAllianceVordrassil(LootPlayer& player, Map& map, LootPet* pet, bool fixed)
{
    auto& thayreen = FindOutlandActor(map, Thayreen);
    auto& dumont = FindOutlandActor(map, {26875, 63356});
    Locked(player, thayreen, AllianceSamples.Quest);
    Locked(player, thayreen, AllianceLink.Quest);
    Locked(player, dumont, 12310);
    player.SetRewardedQuest(12308);
    AcceptAt(player, dumont, 12310);
    KillGrizzlyTargets(player, map, pet, 12310, {27546, 55077}, 7);
    KillGrizzlyTargets(player, map, pet, 12310, {27547, 55132}, 1);
    Locked(player, thayreen, AllianceSamples.Quest);
    FinishAt(player, dumont, 12310);

    Locked(player, thayreen, AllianceLink.Quest);
    player.SetRewardedQuest(12220);
    Locked(player, thayreen, AllianceLink.Quest);
    CheckCollection(player, map, pet, AllianceSamples, fixed);
    CheckCollection(player, map, pet, AllianceLink, fixed, 0, &OtherFurbolg);
}

void CheckGrizzlyHills()
{
    char const* cleanup = std::getenv("LEGION_GRIZZLY_HILLS_COLLECTION_MIGRATION");
    char const* voldrune = std::getenv("LEGION_VOLDRUNE_MIGRATION");
    LoadGrizzlyHills(cleanup, voldrune);
    bool const fixed = cleanup != nullptr;
    uint32 guid = fixed ? 361404 : voldrune ? 361402 : 361406;
    auto run = [&](uint8 race, bool petFinisher, auto const& checks)
    {
        Map map(Northrend, 327, 0, DIFFICULTY_NONE);
        auto& start = FindOutlandActor(map, race == RACE_HUMAN ? Drake : Junik);
        LootPlayer player(KeepSession(map, "Grizzly Hills collections"), map, guid++, start.GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(75);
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
    if (!voldrune)
    {
        run(RACE_HUMAN, false, [](LootPlayer& player, Map& map, LootPet*)
        {
            auto& giver = FindOutlandActor(map, Drake);
            Locked(player, giver, 12222);
            Locked(player, giver, 12223);
            AcceptAt(player, giver, 12255);
            Require(player.IsActiveQuest(12255), "The original missing predecessor links must reproduce the premature thane offer");
            Abandon(player, 12255);
            std::cout << "PASS expected counterfactual blocked Alliance introductions and premature thane offer" << std::endl;
        });
        return;
    }
    run(RACE_ORC, false, [&](LootPlayer& player, Map& map, LootPet* pet)
    {
        auto& junik = FindOutlandActor(map, Junik);
        Locked(player, junik, BearHides.Quest);
        CheckCollection(player, map, pet, WorgHides, fixed);
        CheckCollection(player, map, pet, BearHides, fixed);
        CheckFollowUp(player, junik, BearHides.Quest, 12177);
        CheckUniform(player, map, pet, false, fixed);
        CheckHordeVordrassil(player, map, pet, fixed);
        CheckVoldrune(player, map, pet, false, fixed);
    });
    run(RACE_HUMAN, true, [&](LootPlayer& player, Map& map, LootPet* pet)
    {
        CheckUniform(player, map, pet, true, fixed);
        CheckAllianceVordrassil(player, map, pet, fixed);
        CheckVoldrune(player, map, pet, true, fixed);
    });
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckGrizzlyHills, false); }
