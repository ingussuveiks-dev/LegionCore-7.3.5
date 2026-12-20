#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 PutridTask = 25090, Mills = 25004, Family = 25029, EarlierFamily = 354;
constexpr Material Claws[] = {{1525, 134707, 2855, 7}};
constexpr Material Remains[] = {{1655, 134654, 2828, 1}, {1654, 134573, 2829, 1}, {1656, 134571, 2830, 1}, {1657, 134648, 2831, 1}};
constexpr Material Bones[] = {{1520, 134524, 3162, 5}, {1522, 134487, 3163, 3}};

void LoadTirisfalGathering()
{
    std::string const quests = "(354,362,404,426,25004,25005,25006,25029,25090,40705,41105,42120,46089,48066,48067,48079,49756)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(134757,134814,134707,134654,134573,134571,134648,134524,134487)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=2570");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=142075");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=85) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(25004,25029,25090)) OR (SourceTypeOrReferenceId=1 AND SourceEntry IN(2828,2829,2830,2831,2855,3162,3163))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=85");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(1520,1522,1525,1654,1655,1656,1657)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 17);
    LoadMulgoreActors();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
}

void CheckEarlierFamily(Map& map, Creature& coleman)
{
    LootPlayer player(KeepSession(map, "Tirisfal saved family quest"), map, 361411, coleman.GetPosition());
    PrepareVisitor(player, RACE_UNDEAD_PLAYER);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    VisitMulgore(player, coleman);
    Accept(player, coleman, Family);
    player.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(EarlierFamily), nullptr);
    Require(player.IsActiveQuest(Family) && player.IsActiveQuest(EarlierFamily), "The overlap requires a current offer and a genuinely saved log");
    for (auto const& material : Remains)
        LootMaterial(player, map, material, 1);
    Abandon(player, Family);
    Require(player.GetItemCount(2828) == 1 && player.GetItemCount(2829) == 1
        && player.GetItemCount(2830) == 1 && !player.GetItemCount(2831),
        "Only the three remains needed by the earlier quest must stay in the bag");
    Abandon(player, EarlierFamily);
    for (auto const& material : Remains)
        Require(!player.GetItemCount(material.Item), "Abandoning the final family quest must remove the remaining bones");
    std::cout << "PASS shared remains retained for the earlier family quest" << std::endl;
}

void CheckSharedDevlinRemains(Map& map, Creature& coleman)
{
    constexpr uint32 SpeakWithSevren = 25005;
    constexpr uint32 DevlinsRemains = 2831;
    LootPlayer player(KeepSession(map, "Tirisfal concurrent Devlin's Remains quests"), map, 361412, coleman.GetPosition());
    PrepareVisitor(player, RACE_UNDEAD_PLAYER);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    VisitMulgore(player, coleman);
    Accept(player, coleman, Family);
    LootMaterial(player, map, Remains[3], 1);
    VisitMulgore(player, coleman);
    Accept(player, coleman, SpeakWithSevren);
    Require(player.IsActiveQuest(Family) && player.IsActiveQuest(SpeakWithSevren), "Coleman must admit both current Devlin's Remains paths");
    Abandon(player, Family);
    Require(player.GetItemCount(DevlinsRemains) == 1, "The remaining delivery still needs one set of Devlin's Remains");
    Abandon(player, SpeakWithSevren);
    Require(!player.GetItemCount(DevlinsRemains), "The final abandonment should remove the remaining set");

    VisitMulgore(player, coleman);
    Accept(player, coleman, SpeakWithSevren);
    Accept(player, coleman, Family);
    Abandon(player, SpeakWithSevren);
    Require(player.GetItemCount(DevlinsRemains) == 1, "The family quest must also retain its share if the delivery is abandoned first");
    Abandon(player, Family);
    Require(!player.GetItemCount(DevlinsRemains), "Abandoning the final family log must take the retained remains");
    std::cout << "PASS Devlin's Remains shared with the original Sevren delivery in both abandonment orders" << std::endl;
}

void CheckTirisfalGathering()
{
    LoadTirisfalGathering();
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto* dillinger = Spawn(map, 1496, 134757);
    auto* coleman = Spawn(map, 1500, 134814);
    LootPlayer player(KeepSession(map, "Tirisfal gathering"), map, 361410, dillinger->GetPosition());
    PrepareVisitor(player, RACE_UNDEAD_PLAYER);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    bool const fixed = std::getenv("LEGION_TIRISFAL_GATHERING_FIXED") != nullptr;
    GatherAndReward(player, map, *dillinger, PutridTask, Claws, fixed);
    GatherAndReward(player, map, *coleman, Mills, Bones, fixed);
    GatherAndReward(player, map, *coleman, Family, Remains, fixed);
    if (fixed)
    {
        CheckEarlierFamily(map, *coleman);
        CheckSharedDevlinRemains(map, *coleman);
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTirisfalGathering, false); }
