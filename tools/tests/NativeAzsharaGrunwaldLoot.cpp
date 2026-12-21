#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 MeetSlinky = 14462, Assassination = 14464, Head = 49540;

class GrunwaldPet : public LootPet
{
public:
    GrunwaldPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        SetPhaseId(owner.GetPhases(), false);
        m_ControlledByPlayer = true;
    }
};

void LoadGrunwald(char const* migration)
{
    std::string const quests = "(14462,14464,24497,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template", "quest_template_addon"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(97991,98011,98549)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=34712");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195676");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(14462,14464)) OR (SourceTypeOrReferenceId=1 AND SourceGroup=36680)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,36680)");
    if (migration)
    {
        auto table = WorldDatabase.Query("SHOW CREATE TABLE quest_template");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The migration requires a shadow quest table");
        std::ifstream input(migration);
        Require(bool(input), "The staged Grunwald migration is required");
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
    LoadMulgoreQuestTemplates(quests, 10);
    LoadMulgoreActors();
}

void DefeatGrunwald(Creature& captain, LootPlayer& player, Unit& finisher)
{
    Require(finisher.IsValidAttackTarget(&captain), "Grunwald must be attackable by Horde or its pet");
    auto const damage = uint32(std::ceil(double(captain.GetHealth(&finisher)) *
        std::max(1.0f, captain.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&captain, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Tick(player, 500);
    Require(!captain.IsAlive(), "Grunwald must die to the real final blow");
}

void RespawnGrunwald(Creature& captain)
{
    captain.RemoveCorpse(false);
    captain.Respawn();
    captain.Update(500);
    Require(captain.IsAlive(), "The original Grunwald must respawn for the next attempt");
}

bool LootGrunwaldHead(LootPlayer& player, Creature& captain)
{
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = captain.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    bool found = false;
    for (auto* loot : {&captain.loot, player.GetPersonalLoot(captain.GetGUID())})
        if (loot)
        {
            WorldPackets::Loot::LootResponse response;
            loot->BuildLootResponse(response, &player, ALL_PERMISSION);
            auto const slot = std::find_if(response.Items.begin(), response.Items.end(),
                [](auto const& item) { return item.Loot.ItemID == Head; });
            if (slot != response.Items.end())
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                found = true;
                break;
            }
        }
    player.GetSession()->DoLootRelease(captain.GetGUID());
    return found;
}

void CheckGrunwaldLoot()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_GRUNWALD_MIGRATION");
    LoadGrunwald(migration);
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& chawg = *Spawn(map, 36730, 98549);
    auto& slinky = *Spawn(map, 36729, 98011);
    auto& captain = *Spawn(map, 36680, 97991);
    LootPlayer player(KeepSession(map, "Grunwald quest holder"), map, 361447, chawg.GetPosition());
    LootPlayer bystander(KeepSession(map, "Grunwald passerby"), map, 361448, chawg.GetPosition());
    for (auto* actor : {&player, &bystander})
    {
        actor->SetClass(CLASS_HUNTER);
        PrepareVisitor(*actor, RACE_GOBLIN);
        actor->SetLevel(22);
        actor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        actor->GetSession()->SetServerControlledPlayer();
    }
    VisitMulgore(player, slinky);
    Accept(player, slinky, Assassination);
    Require(!player.IsActiveQuest(Assassination), "Slinky must wait for the real introduction");
    // Chawg's actual arrival reward is covered by the Valormok arrival probe.
    player.SetRewardedQuest(24497);
    VisitMulgore(player, chawg);
    Accept(player, chawg, MeetSlinky);
    Require(player.GetQuestStatus(MeetSlinky) == QUEST_STATUS_COMPLETE, "Chawg must send the player on the original Slinky introduction");
    VisitMulgore(player, slinky);
    Reward(player, slinky, MeetSlinky);
    Require(player.GetQuestRewardStatus(MeetSlinky), "Slinky must accept the original introduction");
    Accept(player, slinky, Assassination);
    Require(player.GetQuestStatus(Assassination) == QUEST_STATUS_INCOMPLETE, "Slinky must issue the original assassination quest");

    // This probe isolates the corpse and handoff from the missing tower sequence.
    VisitMulgore(bystander, captain);
    DefeatGrunwald(captain, bystander, bystander);
    Require(!LootGrunwaldHead(bystander, captain) && !bystander.GetItemCount(Head), "A killer without the quest must get no head");
    RespawnGrunwald(captain);
    VisitMulgore(player, captain);
    {
        GrunwaldPet pet(player, map);
        DefeatGrunwald(captain, player, pet);
    }
    Require(player.GetQuestStatus(Assassination) == QUEST_STATUS_INCOMPLETE, "Grunwald's death must leave the head for the ordinary loot handler");
    Require(!LootGrunwaldHead(bystander, captain) && LootGrunwaldHead(player, captain) && player.GetItemCount(Head) == 1 &&
        player.GetQuestStatus(Assassination) == QUEST_STATUS_COMPLETE, "Only the eligible owner should loot one head from the real pet kill");

    Abandon(player, Assassination);
    auto const remaining = player.GetItemCount(Head);
    std::cout << "POINT Grunwald head after abandonment=" << remaining << std::endl;
    if (!migration)
    {
        Require(remaining == 1, "The original data must leave the head behind after abandonment");
        std::cout << "EXPECTED COUNTERFACTUAL The original assassination keeps the looted head after abandonment\n";
        return;
    }
    Require(remaining == 0, "Abandoning Lightning Strike Assassination must remove the old head");
    VisitMulgore(player, slinky);
    Accept(player, slinky, Assassination);
    Require(player.GetQuestStatus(Assassination) == QUEST_STATUS_INCOMPLETE, "A retry must require a new head");
    RespawnGrunwald(captain);
    VisitMulgore(player, captain);
    DefeatGrunwald(captain, player, player);
    Require(LootGrunwaldHead(player, captain) && player.GetItemCount(Head) == 1 && player.GetQuestStatus(Assassination) == QUEST_STATUS_COMPLETE,
        "A real direct kill must also allow the ordinary callback to collect a head");
    VisitMulgore(player, chawg);
    Reward(player, chawg, Assassination);
    Require(player.GetQuestRewardStatus(Assassination) && !player.GetItemCount(Head), "Chawg's original reward must consume the new head");
    std::cout << "PASS Grunwald head eligibility, direct and pet loot, abandonment, retry and Chawg reward\n";
}
}

#ifndef AZSHARA_GRUNWALD_LOOT_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckGrunwaldLoot, false); }
#endif
