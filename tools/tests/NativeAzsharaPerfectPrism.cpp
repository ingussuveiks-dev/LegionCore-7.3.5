#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 StoneCold = 14165;
constexpr uint32 PerfectPrism = 14190;
constexpr uint32 Prismbreak = 14192;
constexpr uint32 Refleshification = 14194;
constexpr uint32 Pendant = 47819;
constexpr uint32 Drill = 48104;

void LoadPrism(char const* migration)
{
    std::string const quests = "(14165,14190,14192,14194,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template", "quest_template_addon"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender", "gameobject_queststarter", "gameobject_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(250493,98119)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND guid IN(34821,34826)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(195431,195435)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196 OR (Entry=35312 AND Item=47819)");
    if (migration)
    {
        auto table = WorldDatabase.Query("SHOW CREATE TABLE quest_template");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The migration requires a shadow quest table");
        std::ifstream input(migration);
        Require(bool(input), "The staged Prism migration is required");
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            input.clear();
            input.seekg(0);
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 11);
    LoadMulgoreActors();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
}

GameObject& MineQuestgiver(Map& map, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry && placement->areaId == 4744, "The original mine questgiver placement must load");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, entry, spawn));
    Require(object && object->IsInWorld(), "The mine questgiver must be present");
    return *object;
}

void AcceptAtMineObject(LootPlayer& player, GameObject& source, uint32 quest)
{
    VisitMulgore(player, source);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = source.GetGUID();
    accept.QuestID = quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
}

void RewardAtMineObject(LootPlayer& player, GameObject& source, uint32 quest)
{
    VisitMulgore(player, source);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = source.GetGUID();
    reward.QuestID = quest;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
}

void HuntSaboteur(LootPlayer& player, Creature& saboteur, Unit& finisher)
{
    VisitMulgore(player, saboteur);
    if (&finisher != &player)
    {
        finisher.SetPhaseMask(player.GetPhaseMask(), false);
        finisher.NearTeleportTo(player.GetPosition());
    }
    Require(finisher.IsValidAttackTarget(&saboteur), "The original saboteur must be attackable");
    auto const damage = uint32(std::ceil(double(saboteur.GetHealth(&finisher)) * std::max(1.0f, saboteur.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&saboteur, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Tick(player, 500);
    Require(!saboteur.IsAlive(), "The actual saboteur must die");
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = saboteur.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    for (auto* loot : {&saboteur.loot, player.GetPersonalLoot(saboteur.GetGUID())})
        if (loot)
        {
            WorldPackets::Loot::LootResponse response;
            loot->BuildLootResponse(response, &player, ALL_PERMISSION);
            auto const slot = std::find_if(response.Items.begin(), response.Items.end(),
                [](auto const& item) { return item.Loot.ItemID == Pendant; });
            if (slot != response.Items.end())
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                break;
            }
        }
    player.GetSession()->DoLootRelease(saboteur.GetGUID());
    saboteur.RemoveCorpse(false);
    saboteur.Respawn();
    saboteur.Update(500);
    Require(saboteur.IsAlive(), "The original saboteur must respawn for the next kill");
}

class PrismPet : public LootPet
{
public:
    PrismPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        SetPhaseId(owner.GetPhases(), false);
        SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        m_ControlledByPlayer = true;
    }
};

void CheckPrism()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_PRISM_MIGRATION");
    LoadPrism(migration);
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& horzak = *Spawn(map, 35091, 250493);
    auto& saboteur = *Spawn(map, 35312, 98119);
    auto& radio = MineQuestgiver(map, 195431, 34821);
    auto& cabinet = MineQuestgiver(map, 195435, 34826);
    LootPlayer player(KeepSession(map, "Mountainfoot pendant hunter"), map, 361447, horzak.GetPosition());
    player.SetClass(CLASS_HUNTER);
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(22);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();

    VisitMulgore(player, horzak);
    Accept(player, horzak, PerfectPrism);
    Require(!player.IsActiveQuest(PerfectPrism), "Horzak must require Stone Cold to have been rewarded");
    AcceptAtMineObject(player, radio, Prismbreak);
    Require(!player.IsActiveQuest(Prismbreak) && !player.GetItemCount(Pendant), "The radio cannot issue its follow-up or provide a pendant early");
    HuntSaboteur(player, saboteur, player);
    Require(!player.GetItemCount(Pendant), "The quest-only pendant cannot be looted before accepting");

    // The miner delivery and both Horzak placements have their own native regression.
    player.SetRewardedQuest(StoneCold);
    VisitMulgore(player, horzak);
    Accept(player, horzak, PerfectPrism);
    Require(player.GetQuestStatus(PerfectPrism) == QUEST_STATUS_INCOMPLETE, "Horzak must offer The Perfect Prism after Stone Cold");
    RewardAtMineObject(player, radio, PerfectPrism);
    Require(!player.GetQuestRewardStatus(PerfectPrism), "The original radio must reject a turn-in without a pendant");
    VisitMulgore(player, saboteur);
    {
        PrismPet pet(player, map);
        for (uint32 kill = 0; kill < 100 && !player.GetItemCount(Pendant); ++kill)
            HuntSaboteur(player, saboteur, pet);
    }
    Require(player.GetItemCount(Pendant) == 1 && player.GetQuestStatus(PerfectPrism) == QUEST_STATUS_COMPLETE,
        "A real pet-kill loot slot must grant the required pendant and complete the objective");
    Abandon(player, PerfectPrism);
    auto const remaining = player.GetItemCount(Pendant);
    std::cout << "POINT Crystal Pendant after abandoning=" << remaining << std::endl;
    if (!migration)
    {
        Require(remaining == 1, "The starting data must reproduce the abandoned pendant");
        std::cout << "EXPECTED COUNTERFACTUAL Original The Perfect Prism leaves its pendant after abandonment\n";
        return;
    }
    Require(!remaining, "Abandoning The Perfect Prism must remove the pendant");
    VisitMulgore(player, horzak);
    Accept(player, horzak, PerfectPrism);
    Require(player.GetQuestStatus(PerfectPrism) == QUEST_STATUS_INCOMPLETE, "The new attempt must require fresh saboteur loot");
    for (uint32 kill = 0; kill < 100 && !player.GetItemCount(Pendant); ++kill)
        HuntSaboteur(player, saboteur, player);
    Require(player.GetItemCount(Pendant) == 1 && player.GetQuestStatus(PerfectPrism) == QUEST_STATUS_COMPLETE,
        "The new direct kill and loot must complete the original quest");
    RewardAtMineObject(player, cabinet, PerfectPrism);
    Require(!player.GetQuestRewardStatus(PerfectPrism) && player.GetItemCount(Pendant) == 1, "The cabinet cannot take the radio's turn-in");
    RewardAtMineObject(player, radio, PerfectPrism);
    Require(player.GetQuestRewardStatus(PerfectPrism) && !player.GetItemCount(Pendant), "The real radio must accept the gathered pendant");
    AcceptAtMineObject(player, radio, Prismbreak);
    Require(player.GetItemCount(Pendant) == 1 && player.GetQuestStatus(Prismbreak) == QUEST_STATUS_COMPLETE,
        "Accepting Prismbreak at the original radio must provide its own pendant");
    Abandon(player, Prismbreak);
    Require(!player.GetItemCount(Pendant), "The follow-up must keep its own abandon cleanup");
    AcceptAtMineObject(player, radio, Prismbreak);
    Require(player.GetItemCount(Pendant) == 1 && player.GetQuestStatus(Prismbreak) == QUEST_STATUS_COMPLETE, "The radio must reissue its own pendant on retry");
    RewardAtMineObject(player, cabinet, Prismbreak);
    Require(player.GetQuestRewardStatus(Prismbreak) && !player.GetItemCount(Pendant), "The weapons cabinet must consume the follow-up pendant");
    AcceptAtMineObject(player, cabinet, Refleshification);
    Require(player.IsActiveQuest(Refleshification) && player.GetItemCount(Drill) == 1, "The cabinet must hand off into Refleshification with the original drill");
    Abandon(player, Refleshification);
    Require(!player.GetItemCount(Drill), "Refleshification must keep its own drill cleanup");
    std::cout << "PASS Perfect Prism admission, pet and direct loot, abandon, radio handoff, cabinet reward and drill\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPrism, false); }
