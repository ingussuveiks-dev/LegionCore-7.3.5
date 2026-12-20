#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 Graverobbers = 24997, EarlierGraverobbers = 358;
constexpr Material Fur[] = {{1553, 260861, 2876, 5}};
constexpr Material Blood[] = {{1547, 134379, 2858, 5}};
constexpr Material Scales[] = {{1545, 134861, 2859, 5}};
constexpr Material Ribs[] = {{1674, 134846, 2834, 6}};
constexpr Material Claw[] = {{1753, 135135, 3635, 1}};
constexpr Material Essence[] = {{1555, 136160, 2872, 4}};
constexpr uint32 GraverobberSpawns[] = {134811, 134812, 134816, 134817, 134847, 134849, 134850, 134851};
constexpr uint32 MongrelSpawns[] = {134865, 134866, 134867, 134868, 134870};

void LoadBrillGathering()
{
    std::string const quests = "(358,367,368,369,375,398,24988,24990,24994,24995,24997,24998,25013,25056,40705,41105,42120,46089,48066,48067,48079,49756)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(135680,135377,135417,135416,136177,260861,134379,134861,134846,135135,136160,134811,134812,134816,134817,134847,134849,134850,134851,134865,134866,134867,134868,134870)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=2570");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=142075");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=85) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(24988,24990,24995,24997,24998,25013)) OR (SourceTypeOrReferenceId=1 AND SourceEntry IN(2876,2858,2859,2834,3635,2872))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=85");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(1553,1547,1545,1674,1675,1941,1753,1555)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 22);
    LoadMulgoreActors();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});

    // Keep the live loot rows while making repeated corpse checks deterministic.
    for (auto rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE})
        sWorld->setRate(rate, 10.f);
}

void DefeatGraveEnemy(LootPlayer& player, Map& map, Unit& finisher, uint32 entry, uint32 guid)
{
    auto* victim = Spawn(map, entry, guid);
    VisitMulgore(player, *victim);
    if (&finisher != &player)
        finisher.NearTeleportTo(player.GetPosition());
    double const health = double(victim->GetHealth(&finisher));
    uint32 const damage = uint32(std::ceil(health * std::max(1.0f, victim->GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(victim, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!victim->IsAlive(), "The original spawned grave enemy must die through native damage");
    Advance(player, 200);
}

class BrillHuntingPet : public LootPet
{
public:
    BrillHuntingPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
    }
};

void CheckGraverobbers(LootPlayer& player, Map& map, Creature& crispin, bool fixed)
{
    VisitMulgore(player, crispin);
    Accept(player, crispin, Graverobbers);
    Require(player.IsActiveQuest(Graverobbers), "Crispin must offer the current Graverobbers quest");
    LootMaterial(player, map, Ribs[0], 1);
    Abandon(player, Graverobbers);
    Require(player.GetItemCount(2834) == (fixed ? 0u : 1u), "The partially gathered ribs must follow the expected abandonment policy");
    if (!fixed)
        player.DestroyItemCount(2834, 1, true);

    VisitMulgore(player, crispin);
    Accept(player, crispin, Graverobbers);
    LootMaterial(player, map, Ribs[0], 6);
    Require(player.GetQuestStatus(Graverobbers) == QUEST_STATUS_INCOMPLETE, "The ribs alone must leave both defeat objectives unfinished");
    for (uint32 guid : GraverobberSpawns)
        DefeatGraveEnemy(player, map, player, 1941, guid);
    for (std::size_t i = 0; i + 1 < std::size(MongrelSpawns); ++i)
        DefeatGraveEnemy(player, map, player, 1675, MongrelSpawns[i]);
    Require(player.GetQuestStatus(Graverobbers) == QUEST_STATUS_INCOMPLETE, "Four mongrels must leave one real defeat pending");
    BrillHuntingPet pet(player, map);
    DefeatGraveEnemy(player, map, pet, 1675, MongrelSpawns[std::size(MongrelSpawns) - 1]);
    Require(player.GetQuestStatus(Graverobbers) == QUEST_STATUS_COMPLETE
        && player.GetQuestObjectiveData(Graverobbers, 1941) == 8 && player.GetQuestObjectiveData(Graverobbers, 1675) == 5,
        "The original pet finisher must count once alongside the eight graverobbers");

    VisitMulgore(player, crispin);
    Reward(player, crispin, Graverobbers);
    Require(player.GetQuestRewardStatus(Graverobbers) && !player.GetItemCount(2834), "Crispin must consume the six actual ribs and reward Graverobbers");
    std::cout << (fixed ? "PASS repaired Graverobbers rib cleanup" : "EXPECTED COUNTERFACTUAL retained ribs on abandonment")
        << " with both real defeat objectives and Crispin's reward" << std::endl;
}

void CheckEarlierGraverobbers(Map& map, Creature& crispin)
{
    LootPlayer player(KeepSession(map, "Tirisfal saved Graverobbers"), map, 361411, crispin.GetPosition());
    PrepareVisitor(player, RACE_UNDEAD_PLAYER);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    VisitMulgore(player, crispin);
    Accept(player, crispin, Graverobbers);
    player.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(EarlierGraverobbers), nullptr);
    Require(player.IsActiveQuest(Graverobbers) && player.IsActiveQuest(EarlierGraverobbers),
        "The overlap requires the live offer and a saved earlier log");
    LootMaterial(player, map, Ribs[0], 8);
    Abandon(player, Graverobbers);
    Require(player.GetItemCount(2834) == 8, "The earlier eight-rib quest must keep its full stack");
    Abandon(player, EarlierGraverobbers);
    Require(!player.GetItemCount(2834), "Abandoning the saved quest must take back eight ribs");

    VisitMulgore(player, crispin);
    Accept(player, crispin, Graverobbers);
    player.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(EarlierGraverobbers), nullptr);
    LootMaterial(player, map, Ribs[0], 8);
    Abandon(player, EarlierGraverobbers);
    Require(player.GetItemCount(2834) == 6, "The current quest must keep six ribs after the earlier quest is dropped");
    Abandon(player, Graverobbers);
    Require(!player.GetItemCount(2834), "Abandoning the last quest must remove the remaining six ribs");

    VisitMulgore(player, crispin);
    Accept(player, crispin, Graverobbers);
    player.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(EarlierGraverobbers), nullptr);
    LootMaterial(player, map, Ribs[0], 4);
    Abandon(player, EarlierGraverobbers);
    Require(player.GetItemCount(2834) == 4, "A partial stack must remain available to the current quest");
    Abandon(player, Graverobbers);
    Require(!player.GetItemCount(2834), "Abandoning the remaining quest must also clear a partial stack");
    std::cout << "PASS six and eight rib quantities in both abandonment orders and with a partial stack" << std::endl;
}

void CheckBrillGathering()
{
    LoadBrillGathering();
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto* gretchen = Spawn(map, 1521, 135680);
    auto* holland = Spawn(map, 10665, 135377);
    auto* jerrod = Spawn(map, 38977, 135417);
    auto* crispin = Spawn(map, 38978, 135416);
    auto* dithers = Spawn(map, 11057, 136177);
    LootPlayer player(KeepSession(map, "Current Brill gathering"), map, 361410, holland->GetPosition());
    PrepareVisitor(player, RACE_UNDEAD_PLAYER);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    bool const fixed = std::getenv("LEGION_TIRISFAL_BRILL_GATHERING_FIXED") != nullptr;

    GatherAndReward(player, map, *gretchen, 24988, Fur, fixed);
    GatherAndReward(player, map, *holland, 24990, Blood, fixed);
    VisitMulgore(player, *jerrod);
    Accept(player, *jerrod, 24995);
    Require(!player.IsActiveQuest(24995), "Off the Scales must wait for Doom Weed");
    player.SetRewardedQuest(24994);
    GatherAndReward(player, map, *jerrod, 24995, Scales, fixed);
    VisitMulgore(player, *crispin);
    Accept(player, *crispin, 24998);
    Require(!player.IsActiveQuest(24998), "Maggot Eye must wait for Graverobbers");
    CheckGraverobbers(player, map, *crispin, fixed);
    GatherAndReward(player, map, *crispin, 24998, Claw, fixed);
    VisitMulgore(player, *dithers);
    Accept(player, *dithers, 25013);
    Require(!player.IsActiveQuest(25013), "A Little Oomph must wait for its current introduction");
    player.SetRewardedQuest(25056);
    GatherAndReward(player, map, *dithers, 25013, Essence, fixed);
    if (fixed)
        CheckEarlierGraverobbers(map, *crispin);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBrillGathering, false); }
