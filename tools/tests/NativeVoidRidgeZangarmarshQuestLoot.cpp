#define EARLY_OUTLAND_NATIVE_SUPPORT_ONLY
#include "NativeOutlandEarlyQuestLoot.cpp"

namespace
{
constexpr Actor Hamoot{17858, 17354}, Gambarinka{18015, 17494}, Janidi{18017, 17496}, Conall{18295, 19396}, Reavij{18012, 17491};
constexpr Actor Althen{19736, 24259}, Ogath{19683, 23846}, Vurtok{21256, 28100};
constexpr Collection Welcome{9728, Hamoot, {18086, 17725, 24280, 30}};
constexpr Collection Venom{9830, {18009, 17488}, {18133, 18501, 24485, 6}};
constexpr Collection Blades{9842, Gambarinka, {18131, 18404, 24493, 10}};
constexpr Collection Totems{9846, Janidi, {18113, 17838, 24497, 10}};
constexpr Collection AllianceBlacksting{9896, Conall, {18283, 19347, 25448, 1}};
constexpr Collection HordeBlacksting{9898, Reavij, {18283, 19347, 25448, 1}};
constexpr Collection Horn{10230, Althen, {16978, 13248, 28562, 1}};
constexpr Collection VoidRidge{10294, Ogath, {17014, 13254, 29161, 40}};
constexpr Collection Blood{10450, Vurtok, {19701, 23928, 30327, 12}};
constexpr Collection Grillok{10834, {22231, 31536}, {19457, 23382, 31529, 1}};
constexpr Material OtherNaga{18089, 17772, 24280, 30}, OtherBleeder{20198, 25436, 24485, 6};
constexpr Material OtherSlicer{18285, 19348, 24493, 10}, OtherFeralfen{18114, 17855, 24497, 10};
constexpr Material OtherBonechewer{16876, 12126, 30327, 12};
constexpr uint32 LastRidgeSpawn = 13280;

void LoadVoidRidgeZangarmarsh(char const* migration)
{
    std::string const quests = "(9728,9770,9778,9830,9841,9842,9846,9847,9896,9898,9901,10229,10230,10250,10278,10294,10295,10449,10450,10813,10834,"
        "38807,40579,40705,41105,42120,45415,45843,46089,48066,48067,48079,49756,50242)";
    std::string const loot = "(1554,16876,16906,16978,17014,18086,18089,18113,18114,18130,18131,18133,18280,18283,18285,19457,19701,20198)";
    auto const& shadow = ShadowEarlyOutlandTable;
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("quest_objectives", "QuestID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(12126,12475,13248,17293,17354,17488,17491,17494,17496,17725,17772,17838,17855,18343,18404,18501,"
        "19344,19347,19348,19396,23382,23846,23928,24259,25436,28100,28101,31536) OR guid BETWEEN 13254 AND 13280");
    shadow("gameobject", "guid=103588");
    shadow("gameobject_template", "entry=205831");
    shadow("creature_loot_template", "Entry IN" + loot);
    shadow("phase_definitions", "zoneId IN(3483,3521)");
    shadow("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup IN(3483,3521)) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR (SourceTypeOrReferenceId=1 AND SourceGroup IN" + loot + ")");
    auto bundle = WorldDatabase.Query("SELECT MinCount,MaxCount FROM creature_loot_template WHERE Entry=17014 AND Item=29161 AND QuestRequired=1 AND LootMode=0");
    Require(bundle && bundle->Fetch()[0].GetUInt8() == 1 && bundle->Fetch()[1].GetUInt8() == 3, "The original voidwalker must drop bundles of one to three shards");
    // Replay the original maximum roll so the last counted kill reliably overfills the objective.
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET MinCount=3 WHERE Entry=17014 AND Item=29161 AND MinCount=1 AND MaxCount=3");
    if (migration)
    {
        ApplyEarlyOutlandMigration(migration);
        ApplyEarlyOutlandMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 34, 50242);
    LoadMulgoreActors(false, Outland);
    LoadTavernCrawlConditionEvent();
    sConditionMgr->LoadConditions();
}

void RewardAfterHunt(LootPlayer& player, Map& map, LootPet* pet, Collection const& route, uint32 hunt, Actor const& target, int32 count)
{
    auto& giver = FindOutlandActor(map, route.Giver);
    Locked(player, giver, route.Quest);
    AcceptAt(player, giver, hunt);
    Require(player.GetQuestStatus(hunt) == QUEST_STATUS_INCOMPLETE, "The original prerequisite hunt must be accepted");
    auto& creature = FindOutlandActor(map, target);
    VisitMulgore(player, creature);
    Require(player.InSamePhase(&creature) && player.IsValidAttackTarget(&creature), "The hunt target must be visible and attackable");
    if (pet)
    {
        pet->SetPhaseMask(player.GetPhaseMask(), false);
        pet->NearTeleportTo(player.GetPosition());
    }
    Unit& killer = pet ? static_cast<Unit&>(*pet) : player;
    for (int32 kill = 1; kill <= count; ++kill)
    {
        if (!creature.IsAlive())
        {
            creature.Respawn(true, 0);
            creature.Respawn();
            creature.Update(2000);
        }
        KillQuestLootSource(player, creature, killer);
        Require(player.GetQuestObjectiveData(hunt, target.Entry) == kill, "Each real death must credit exactly one prerequisite kill");
    }
    Locked(player, giver, route.Quest);
    FinishAt(player, giver, hunt);
    std::cout << "PASS prerequisite kills and reward " << hunt << std::endl;
}

void CheckVoidRidge(LootPlayer& player, Map& map, LootPet* pet, bool fixed)
{
    auto& giver = FindOutlandActor(map, VoidRidge.Giver);
    auto const* quest = sQuestDataStore->GetQuestTemplate(VoidRidge.Quest);
    Require(quest->ItemDrop[0] == (fixed ? VoidRidge.Loot.Item : 0u) && quest->ItemDropQuantity[0] == 0,
        "The repaired data must select the native full-stack cleanup");
    Require(!player.HasQuestForItem(VoidRidge.Loot.Item), "Void Ridge loot must wait for actual quest acceptance");
    Locked(player, giver, VoidRidge.Quest);
    player.SetRewardedQuest(10278);
    Locked(player, giver, 10295);

    uint32 spawn = VoidRidge.Loot.Spawn;
    auto collect = [&]
    {
        AcceptAt(player, giver, VoidRidge.Quest);
        Require(!player.GetItemCount(VoidRidge.Loot.Item) && player.HasQuestForItem(VoidRidge.Loot.Item),
            "The fresh attempt must begin with no shards and an active collection");
        uint32 const item = VoidRidge.Loot.Item, required = VoidRidge.Loot.Count;
        Unit& killer = pet ? static_cast<Unit&>(*pet) : player;
        for (uint32 attempt = 0; attempt < 100 && player.GetItemCount(item) < required; ++attempt)
        {
            Require(player.IsAlive() && player.HasQuestForItem(item), "Only a live player with an unfinished collection can loot more shards");
            auto& source = FindOutlandActor(map, {VoidRidge.Loot.CreatureEntry, spawn});
            spawn = spawn == LastRidgeSpawn ? VoidRidge.Loot.Spawn : spawn + 1;
            if (!source.IsAlive())
            {
                source.Respawn(true, 0);
                source.Respawn();
                source.Update(2000);
            }
            VisitMulgore(player, source);
            Require(player.InSamePhase(&source) && player.IsValidAttackTarget(&source), "The placed voidwalker must be in phase and attackable");
            if (pet)
            {
                pet->SetPhaseMask(player.GetPhaseMask(), false);
                pet->NearTeleportTo(player.GetPosition());
            }
            KillQuestLootSource(player, source, killer);
            VisitMulgore(player, source);
            TakeQuestCorpseLoot(player, source, item);
        }
        uint32 const collected = player.GetItemCount(item);
        std::cout << "SITE Void Ridge observed shard stack " << collected << ", remaining health " << player.GetHealth() << std::endl;
        Require(collected > required && collected <= required + 2, "Native bundles must produce a stack of 41 or 42 shards");
        Require(player.GetQuestStatus(VoidRidge.Quest) == QUEST_STATUS_COMPLETE && !player.HasQuestForItem(VoidRidge.Loot.Item)
            && player.GetQuestObjectiveData(VoidRidge.Quest, VoidRidge.Loot.Item) == int32(VoidRidge.Loot.Count),
            "The native objectives must cap at 40 despite the additional shards in bags");
        return collected;
    };
    uint32 const abandoned = collect();
    Abandon(player, VoidRidge.Quest);
    Require(player.GetItemCount(VoidRidge.Loot.Item) == (fixed ? 0u : abandoned), "Abandonment must match the expected whole-stack cleanup");
    if (!fixed)
        player.DestroyItemCount(VoidRidge.Loot.Item, abandoned, true);

    uint32 const rewarded = collect();
    Locked(player, giver, 10295);
    FinishAt(player, giver, VoidRidge.Quest);
    Require(player.GetItemCount(VoidRidge.Loot.Item) == (fixed ? 0u : rewarded - VoidRidge.Loot.Count),
        "The turn-in must match the expected surplus cleanup");
    CheckFollowUp(player, giver, VoidRidge.Quest, 10295, 29226);
    std::cout << (fixed ? "PASS repaired surplus abandonment and reward " : "PASS expected counterfactual retained surplus ")
        << VoidRidge.Quest << " (actual stacks " << abandoned << ", " << rewarded << ')' << std::endl;
}

void CheckBattleHorn(LootPlayer& player, Map& map, LootPet* pet, bool fixed)
{
    constexpr uint32 Decipher = 10229, Tome = 28552;
    auto& althen = FindOutlandActor(map, Horn.Giver);
    Locked(player, althen, Horn.Quest);
    Locked(player, althen, 10250);
    LootCorpse(player, map, {16906, 12475, Tome, 1}, 1, pet);
    auto* tome = player.GetItemByEntry(Tome);
    Require(tome && tome->GetTemplate()->GetStartQuestID() == Decipher, "The original tome must start the correct quest");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = tome->GetGUID();
    accept.QuestID = Decipher;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Locked(player, althen, Horn.Quest);
    FinishAt(player, althen, Decipher);
    Require(!player.GetItemCount(Tome), "Decipher the Tome must consume its actual dropped starter");
    CheckCollection(player, map, pet, Horn, fixed);
    CheckFollowUp(player, althen, Horn.Quest, 10250, 28651);
}

void CheckVoidRidgeAndZangarmarsh()
{
    char const* migration = std::getenv("LEGION_VOID_RIDGE_ZANGARMARSH_MIGRATION");
    LoadVoidRidgeZangarmarsh(migration);
    bool const fixed = migration != nullptr;
    uint32 guid = fixed ? 361392 : 361390;
    auto run = [&](uint8 race, bool petFinisher, auto const& checks)
    {
        Map map(Outland, 324, 0, DIFFICULTY_NONE);
        auto& start = FindOutlandActor(map, Hamoot);
        LootPlayer player(KeepSession(map, "Void Ridge and Zangarmarsh collections"), map, guid++, start.GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(65);
        // The probe runs a long sequence of combat without the downtime between quests.
        player.SetMaxHealth(50000);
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
            checks(player, map, &pet);
            player.SetMinion(&pet, false);
        }
        else
            checks(player, map, nullptr);
    };

    run(RACE_ORC, true, [&](LootPlayer& player, Map& map, LootPet* pet)
    {
        CheckBattleHorn(player, map, pet, fixed);
        CheckVoidRidge(player, map, pet, fixed);
        Locked(player, FindOutlandActor(map, Vurtok), 10449);
        CheckCollection(player, map, pet, Blood, fixed, 0, &OtherBonechewer);
        auto& vurtok = FindOutlandActor(map, Vurtok);
        CheckFollowUp(player, vurtok, Blood.Quest, 10449, 30326);
        AcceptAt(player, vurtok, 10449);
        FinishAt(player, FindOutlandActor(map, {21257, 28101}), 10449);
        Require(!player.GetItemCount(30326), "Zelana must consume the actual delivery from Vurtok");

        Locked(player, FindOutlandActor(map, Grillok.Giver), Grillok.Quest);
        player.SetRewardedQuest(10813);
        CheckCollection(player, map, pet, Grillok, fixed);
        RewardAfterHunt(player, map, pet, Blades, 9841, {18133, 18501}, 8);
        CheckCollection(player, map, pet, Blades, fixed, 0, &OtherSlicer);
        Locked(player, FindOutlandActor(map, Janidi), 9847);
        CheckCollection(player, map, pet, Totems, fixed, 0, &OtherFeralfen);
        CheckFollowUp(player, FindOutlandActor(map, Janidi), Totems.Quest, 9847, 24498);
        Locked(player, FindOutlandActor(map, Conall), AllianceBlacksting.Quest);
        RewardAfterHunt(player, map, pet, HordeBlacksting, 9770, {18130, 18343}, 10);
        CheckCollection(player, map, pet, HordeBlacksting, fixed);
    });
    run(RACE_HUMAN, false, [&](LootPlayer& player, Map& map, LootPet* pet)
    {
        auto& hamoot = FindOutlandActor(map, Hamoot);
        Locked(player, hamoot, Welcome.Quest);
        AcceptAt(player, FindOutlandActor(map, {17841, 17293}), 9778);
        Locked(player, hamoot, Welcome.Quest);
        FinishAt(player, hamoot, 9778);
        CheckCollection(player, map, pet, Welcome, fixed, 0, &OtherNaga);
        auto& puluu = FindOutlandActor(map, Venom.Giver);
        auto const* kurenai = sFactionStore.LookupEntry(978);
        auto const* faction = sFactionTemplateStore.LookupEntry(puluu.getFaction());
        Require(kurenai && faction && faction->Faction == kurenai->ID, "Puluu must use the original Kurenai faction");
        AcceptAt(player, puluu, Venom.Quest);
        Require(!player.IsActiveQuest(Venom.Quest), "Puluu must reject a player with the initial Kurenai standing");
        player.GetReputationMgr().SetReputation(kurenai, 0);
        Require(player.GetReputationMgr().GetRank(kurenai) == REP_NEUTRAL, "The test character must have an eligible saved Kurenai standing");
        CheckCollection(player, map, pet, Venom, fixed, 0, &OtherBleeder);
        Locked(player, FindOutlandActor(map, Reavij), HordeBlacksting.Quest);
        RewardAfterHunt(player, map, pet, AllianceBlacksting, 9901, {18280, 19344}, 1);
        CheckCollection(player, map, pet, AllianceBlacksting, fixed);
    });
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckVoidRidgeAndZangarmarsh, false); }
