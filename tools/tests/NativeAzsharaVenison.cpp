#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 VenisonQuest = 14118;
constexpr uint32 Venison = 47038;

class VenisonPet : public LootPet
{
public:
    VenisonPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        SetPhaseId(owner.GetPhases(), false);
        SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        m_ControlledByPlayer = true;
    }
};

void LoadVenison(char const* migration)
{
    std::string const quests = "(14118,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template", "quest_template_addon"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(96919,96920)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=34821");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195431");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196 OR (Entry=35096 AND Item=47038)");
    if (migration)
    {
        auto table = WorldDatabase.Query("SHOW CREATE TABLE quest_template");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The migration requires a shadow quest table");
        std::ifstream input(migration);
        Require(bool(input), "The staged Venison migration is required");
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
    LoadMulgoreQuestTemplates(quests, 8);
    LoadMulgoreActors();
}

void HuntForVenison(LootPlayer& player, Unit& finisher, Creature& stag)
{
    VisitMulgore(player, stag);
    if (&finisher != &player)
    {
        finisher.SetPhaseMask(player.GetPhaseMask(), false);
        finisher.NearTeleportTo(player.GetPosition());
    }
    Require(finisher.IsValidAttackTarget(&stag), &finisher == &player ? "The original stag must be attackable by the hunter" :
        "The original stag must be attackable by the hunter's pet");
    auto const damage = uint32(std::ceil(double(stag.GetHealth(&finisher)) * std::max(1.0f, stag.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&stag, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Tick(player, 500);
    Require(!stag.IsAlive(), "The real player or pet strike must kill the stag");

    auto const prior = player.GetItemCount(Venison);
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = stag.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    for (auto* loot : {&stag.loot, player.GetPersonalLoot(stag.GetGUID())})
        if (loot)
        {
            WorldPackets::Loot::LootResponse response;
            loot->BuildLootResponse(response, &player, ALL_PERMISSION);
            auto const slot = std::find_if(response.Items.begin(), response.Items.end(),
                [](auto const& item) { return item.Loot.ItemID == Venison; });
            if (slot != response.Items.end())
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                Require(player.GetItemCount(Venison) > prior && player.GetItemCount(Venison) <= prior + 2,
                    "A genuine venison loot slot must deliver one or two items");
                break;
            }
        }
    player.GetSession()->DoLootRelease(stag.GetGUID());
    stag.RemoveCorpse(false);
    stag.Respawn();
    stag.Update(500);
    Require(stag.IsAlive(), "The original stag must respawn for the next attempt");
}

void CheckVenison()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_VENISON_MIGRATION");
    LoadVenison(migration);
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& agtor = *Spawn(map, 8576, 96919);
    auto& stag = *Spawn(map, 35096, 96920);
    LootPlayer player(KeepSession(map, "Venison hunter"), map, 361447, agtor.GetPosition());
    player.SetClass(CLASS_HUNTER);
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(22);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    HuntForVenison(player, player, stag);
    Require(!player.GetItemCount(Venison), "The original quest-only venison cannot drop for a hunter without the quest");
    VisitMulgore(player, agtor);
    Accept(player, agtor, VenisonQuest);
    Require(player.GetQuestStatus(VenisonQuest) == QUEST_STATUS_INCOMPLETE, "Ag'tor must offer the original quest");
    VisitMulgore(player, stag);
    {
        VenisonPet pet(player, map);
        for (uint32 attempt = 0; attempt < 30 && !player.GetItemCount(Venison); ++attempt)
            HuntForVenison(player, pet, stag);
    }
    auto const partial = player.GetItemCount(Venison);
    Require(partial >= 1 && partial <= 2 && player.GetQuestStatus(VenisonQuest) == QUEST_STATUS_INCOMPLETE,
        "A real pet kill must provide ordinary loot to the eligible hunter without finishing the quest on its own");
    Abandon(player, VenisonQuest);
    auto const remaining = player.GetItemCount(Venison);
    std::cout << "POINT Venison after abandoning with a partial stack=" << remaining << std::endl;
    if (!migration)
    {
        Require(remaining == partial, "The original data must leave the partial stack in the bag");
        std::cout << "EXPECTED COUNTERFACTUAL Original Venison for the Troops retains meat after abandonment\n";
        return;
    }
    Require(!remaining, "Abandoning Venison for the Troops must remove its partial stack");
    for (uint8 attempt = 0; attempt < 2; ++attempt)
    {
        VisitMulgore(player, agtor);
        Accept(player, agtor, VenisonQuest);
        Require(player.GetQuestStatus(VenisonQuest) == QUEST_STATUS_INCOMPLETE && !player.GetItemCount(Venison), "A retry must start with no meat");
        for (uint32 kill = 0; kill < 70 && player.GetQuestStatus(VenisonQuest) == QUEST_STATUS_INCOMPLETE; ++kill)
            HuntForVenison(player, player, stag);
        Require(player.GetQuestStatus(VenisonQuest) == QUEST_STATUS_COMPLETE && player.GetItemCount(Venison) >= 15 && player.GetItemCount(Venison) <= 16,
            "Ordinary loot must fulfill the original fifteen-item objective with at most one extra from the last drop");
        HuntForVenison(player, player, stag);
        Require(player.GetItemCount(Venison) <= 16, "Completion must stop new venison loot");
        if (!attempt)
        {
            Abandon(player, VenisonQuest);
            Require(!player.GetItemCount(Venison), "Abandoning a completed attempt must remove all its meat");
        }
    }
    VisitMulgore(player, agtor);
    Reward(player, agtor, VenisonQuest);
    Require(player.GetQuestRewardStatus(VenisonQuest) && !player.GetItemCount(Venison), "Ag'tor's original reward must consume all quest meat");
    std::cout << "PASS Venison eligibility, direct and pet kills, partial and completed abandonment, retry and Ag'tor reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckVenison, false); }
