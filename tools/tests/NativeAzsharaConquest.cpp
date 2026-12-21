#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 Bombing = 24430, Conquest = 24439, Ashenvale = 24463;
constexpr uint32 Head = 49674;

class ConquestPet : public LootPet
{
public:
    ConquestPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        SetPhaseId(owner.GetPhases(), false);
        m_ControlledByPlayer = true;
    }
};

void LoadConquest(char const* migration)
{
    std::string const quests = "(24430,24439,24463,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* table : {"quest_template", "quest_template_addon"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + table + " SELECT * FROM legion_world." + table + " WHERE ID IN" + quests).c_str());
    for (auto const* table : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + table + " SELECT * FROM legion_world." + table + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(97961,98549,98559,98560,112158)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=34712");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195676");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(16,331)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup IN(16,331)) "
        "OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(24430,24439,24463)) "
        "OR (SourceTypeOrReferenceId=1 AND SourceGroup=36884)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,36884)");
    if (migration)
    {
        for (auto const* name : {"quest_template", "quest_template_addon"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Only isolated quests may be migrated");
        }
        std::ifstream input(migration);
        Require(bool(input), "The staged Conquest migration is required");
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

void Defeat(Creature& commander, LootPlayer& player, Unit& finisher)
{
    Require(finisher.IsValidAttackTarget(&commander), "The real commander must be attackable by Horde or its pet");
    auto const damage = uint32(std::ceil(double(commander.GetHealth(&finisher)) *
        std::max(1.0f, commander.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&commander, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Tick(player, 500);
    Require(!commander.IsAlive(), "The real commander must die from the final blow");
}

void ResetCommander(Creature& commander)
{
    commander.RemoveCorpse(false);
    commander.Respawn();
    commander.Update(500);
    Require(commander.IsAlive(), "The original commander must be available on a second attempt");
}

bool LootHead(LootPlayer& player, Creature& commander)
{
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = commander.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    bool found = false;
    for (auto* loot : {&commander.loot, player.GetPersonalLoot(commander.GetGUID())})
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
    player.GetSession()->DoLootRelease(commander.GetGUID());
    return found;
}

void CheckConquest()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_CONQUEST_MIGRATION");
    LoadConquest(migration);
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& chawg = *Spawn(map, 36730, 98549);
    auto& kroum = *Spawn(map, 36728, 98559);
    auto& hackel = *Spawn(map, 36903, 98560);
    auto& commander = *Spawn(map, 36884, 97961);
    LootPlayer player(KeepSession(map, "Conquest quest holder"), map, 361441, chawg.GetPosition());
    LootPlayer passerby(KeepSession(map, "Conquest passerby"), map, 361442, chawg.GetPosition());
    for (auto* actor : {&player, &passerby})
    {
        actor->SetClass(CLASS_HUNTER);
        PrepareVisitor(*actor, RACE_GOBLIN);
        actor->SetLevel(22);
        actor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        actor->GetSession()->SetServerControlledPlayer();
    }
    LootPlayer alliance(KeepSession(map, "Conquest Alliance visitor"), map, 361443, chawg.GetPosition());
    alliance.SetClass(CLASS_HUNTER);
    PrepareVisitor(alliance, RACE_NIGHTELF);
    alliance.SetLevel(22);
    alliance.GetSession()->SetServerControlledPlayer();

    VisitMulgore(player, chawg);
    Accept(player, chawg, Conquest);
    auto const earlyConquest = player.IsActiveQuest(Conquest);
    if (earlyConquest)
        Abandon(player, Conquest);
    VisitMulgore(player, kroum);
    Accept(player, kroum, Ashenvale);
    auto const earlyAshenvale = player.IsActiveQuest(Ashenvale);
    if (earlyAshenvale)
        Abandon(player, Ashenvale);
    std::cout << "POINT early Conquest=" << earlyConquest << " early Ashenvale=" << earlyAshenvale << std::endl;
    Require(earlyConquest == !migration && earlyAshenvale == !migration, "The repaired offer must require its original predecessor");

    VisitMulgore(passerby, commander);
    Defeat(commander, passerby, passerby);
    Require(!LootHead(passerby, commander) && !passerby.GetItemCount(Head), "A killer without the quest cannot collect the head");
    ResetCommander(commander);

    // Exercise Hackel's genuine reward handler with the two completed flight objectives.
    VisitMulgore(player, hackel);
    Accept(player, hackel, Bombing);
    auto const* bombing = sQuestDataStore->GetQuestTemplate(Bombing);
    Require(player.IsActiveQuest(Bombing) && bombing, "Hackel must start the original bombing quest");
    for (auto const& objective : bombing->GetObjectives())
        player.SetQuestObjectiveData(bombing, &objective, objective.Amount);
    Require(player.CanCompleteQuest(Bombing), "The six throwers and command center must satisfy the original bombing quest");
    player.CompleteQuest(Bombing);
    VisitMulgore(player, chawg);
    Accept(player, chawg, Conquest);
    Require(player.IsActiveQuest(Conquest) == !migration, "An unrewarded bombing quest must not unlock Chawg's offer");
    if (player.IsActiveQuest(Conquest))
        Abandon(player, Conquest);
    VisitMulgore(player, hackel);
    Reward(player, hackel, Bombing);
    Require(player.GetQuestRewardStatus(Bombing), "Hackel's real reward must unlock the Conquest");
    alliance.SetRewardedQuest(Bombing);
    VisitMulgore(alliance, chawg);
    Accept(alliance, chawg, Conquest);
    Require(!alliance.IsActiveQuest(Conquest), "Chawg must retain the original faction admission");
    VisitMulgore(player, chawg);
    Accept(player, chawg, Conquest);
    Require(player.GetQuestStatus(Conquest) == QUEST_STATUS_INCOMPLETE, "Chawg must give the original Conquest quest without its objective");

    VisitMulgore(player, commander);
    VisitMulgore(passerby, commander);
    {
        ConquestPet pet(player, map);
        Defeat(commander, player, pet);
    }
    Require(player.GetQuestStatus(Conquest) == QUEST_STATUS_INCOMPLETE, "The death itself must leave the head to be looted");
    Require(!LootHead(passerby, commander) && LootHead(player, commander) && player.GetItemCount(Head) == 1 &&
        player.GetQuestStatus(Conquest) == QUEST_STATUS_COMPLETE, "Only the quest owner must collect the genuine pet-kill loot");

    Abandon(player, Conquest);
    auto const afterAbandon = player.GetItemCount(Head);
    std::cout << "POINT after abandonment head=" << afterAbandon << " commander SmartAI=" << (commander.GetCreatureTemplate()->AIName == "SmartAI") << std::endl;
    if (!migration)
    {
        Require(afterAbandon == 1, "The original data must leave the head behind");
        std::cout << "EXPECTED COUNTERFACTUAL original Conquest offered early and kept the head after abandonment" << std::endl;
        return;
    }
    Require(!afterAbandon, "Cancelling the quest must remove the old head");

    VisitMulgore(player, chawg);
    Accept(player, chawg, Conquest);
    Require(player.GetQuestStatus(Conquest) == QUEST_STATUS_INCOMPLETE, "A new attempt must require fresh loot");
    ResetCommander(commander);
    VisitMulgore(player, commander);
    Defeat(commander, player, player);
    Require(LootHead(player, commander) && player.GetQuestStatus(Conquest) == QUEST_STATUS_COMPLETE, "A genuine direct kill must also yield the new head");
    VisitMulgore(player, kroum);
    Accept(player, kroum, Ashenvale);
    Require(!player.IsActiveQuest(Ashenvale), "Kroum must wait for Chawg's actual reward");
    VisitMulgore(player, chawg);
    Reward(player, chawg, Conquest);
    Require(player.GetQuestRewardStatus(Conquest) && !player.HasItemCount(Head), "Chawg's original reward must consume the head");
    VisitMulgore(player, kroum);
    Accept(player, kroum, Ashenvale);
    Require(player.GetQuestStatus(Ashenvale) == QUEST_STATUS_COMPLETE, "Kroum must now offer the real delivery to Ashenvale");
    auto& kulg = *Spawn(map, 34195, 112158);
    VisitMulgore(player, kulg);
    Reward(player, kulg, Ashenvale);
    Require(player.GetQuestRewardStatus(Ashenvale), "Kulg must accept and reward the original Ashenvale handoff");
    std::cout << "PASS Conquest admission, direct and pet loot, abandonment and both original rewards" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckConquest, false); }
