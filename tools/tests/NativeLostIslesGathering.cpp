#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 LostIsles = 648;
constexpr Material ThreshadonMeat[] = {{36681, 240844, 50381, 5}};
constexpr Material NagaHide[] = {{38359, 240908, 50437, 5}};
constexpr Material TurtleOffering[] = {{38845, 242202, 52035, 5}};
constexpr Material SI7Heads[] = {{39141, 242501, 52346, 1}, {39142, 242511, 52347, 1}, {39143, 242508, 52349, 1}};

struct GatheringRoute
{
    uint32 Quest;
    uint32 Previous;
    uint32 PhaseQuest;
    uint32 PhaseSpell;
    uint32 Giver;
    uint32 GiverSpawn;
    uint32 Receiver;
    uint32 ReceiverSpawn;
    std::span<Material const> Materials;
};

constexpr GatheringRoute Routes[] = {
    {24816, 24744, 14245, 68750, 38120, 240808, 38124, 240795, ThreshadonMeat},
    {24859, 24856, 14245, 68750, 38381, 240913, 38381, 240913, NagaHide},
    {24954, 24952, 24929, 72676, 38120, 242215, 38120, 242215, TurtleOffering},
    {25093, 25023, 24958, 73065, 39065, 242434, 39065, 242434, SI7Heads},
};

class GatheringPet : public LootPet
{
public:
    GatheringPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
    }
};

void LoadLostIslesGathering(char const* phaseMigration)
{
    std::string const quests = "(14245,24744,24816,24856,24859,24868,24929,24952,24954,24958,25023,25093,25184,25213)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN"
        "(240808,240795,240913,242215,242434,240844,240908,242202,242501,242511,242508)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4720) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(24816,24859,24954,25093)) OR "
        "(SourceTypeOrReferenceId=1 AND SourceEntry IN(50381,50437,52035,52346,52347,52349))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN"
        "(36681,38359,38845,39141,39142,39143)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(68750,72676,73065)");
    auto table = WorldDatabase.Query("SHOW CREATE TABLE spell_area");
    Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The gathering probe requires an isolated spell_area table");
    // Apply the already deployed Volcanoth phase rows to the older fixture.
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=41 WHERE area=4720 AND quest_end_status=66 "
        "AND ((spell=72676 AND quest_start=24929 AND quest_end=24958) OR (spell=73065 AND quest_start=24958 AND quest_end=25184))");
    Require(phaseMigration && *phaseMigration, "Pass the deployed Lost Isles quest phase migration");
    std::ifstream input(phaseMigration);
    Require(bool(input), "The deployed Lost Isles phase migration must be readable");
    for (std::string statement; std::getline(input, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 14);
    LoadMulgoreActors();
    sSpellMgr->LoadSpellAreas();
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});

    // Keep the original corpse loot rows and make the material rolls deterministic.
    for (auto rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE})
        sWorld->setRate(rate, 10.f);
}

void CheckGatheringRoute(Map& map, GatheringRoute const& route, uint32 guid, bool baseline)
{
    std::string const context = "Quest " + std::to_string(route.Quest) + ": ";
    auto& giver = *Spawn(map, route.Giver, route.GiverSpawn);
    LootPlayer player(KeepSession(map, "Lost Isles gathering"), map, guid, giver.GetPosition());
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    player.SetRewardedQuest(route.PhaseQuest);
    VisitMulgore(player, giver);
    Require(player.HasAura(route.PhaseSpell) && giver.InSamePhase(&player), (context + "the given phase must expose the actual quest giver").c_str());
    Accept(player, giver, route.Quest);
    Require(!player.IsActiveQuest(route.Quest), (context + "the original prerequisite must gate acceptance").c_str());
    player.SetRewardedQuest(route.Previous);
    Accept(player, giver, route.Quest);
    Require(player.IsActiveQuest(route.Quest), (context + "the original quest giver must offer the material quest").c_str());
    for (auto const& material : route.Materials)
        LootMaterial(player, map, material, 1);
    Abandon(player, route.Quest);
    for (auto const& material : route.Materials)
    {
        Require(player.GetItemCount(material.Item) == (baseline ? 1u : 0u),
            (context + "the material must follow the expected abandonment behavior").c_str());
        if (baseline)
            player.DestroyItemCount(material.Item, 1, true);
    }

    VisitMulgore(player, giver);
    Accept(player, giver, route.Quest);
    for (auto const& material : route.Materials)
    {
        if (route.Quest == 24859)
        {
            GatheringPet pet(player, map);
            LootMaterial(player, map, material, material.Count, &pet);
        }
        else
            LootMaterial(player, map, material, material.Count);
    }
    auto& receiver = route.GiverSpawn == route.ReceiverSpawn ? giver : *Spawn(map, route.Receiver, route.ReceiverSpawn);
    VisitMulgore(player, receiver);
    Reward(player, receiver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest), (context + "the original receiver must grant the reward").c_str());
    for (auto const& material : route.Materials)
        Require(!player.GetItemCount(material.Item), (context + "the reward must consume the material").c_str());
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL " : "PASS ") << context
        << (baseline ? "partial collection retained on abandonment" : "native loot, cleanup and reward after reacceptance") << std::endl;
}

void CheckGathering()
{
    LoadLostIslesGathering(std::getenv("LEGION_LOST_ISLES_GATHERING_MIGRATION"));
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    char const* baseline = std::getenv("LEGION_LOST_ISLES_GATHERING_BASELINE");
    bool const expectedBaseline = baseline && std::string_view(baseline) == "1";
    for (std::size_t index = 0; index < std::size(Routes); ++index)
        CheckGatheringRoute(map, Routes[index], 361410 + uint32(index), expectedBaseline);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckGathering, false); }
