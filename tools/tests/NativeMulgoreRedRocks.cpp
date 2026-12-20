#define MULGORE_CARAVAN_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCaravan.cpp"
#undef MULGORE_CARAVAN_NATIVE_SUPPORT_ONLY

namespace
{
constexpr uint32 Courage = 14456, Honor = 14460, Burial = 833;
constexpr Material Bracers = {36708, 169580, 49535, 7};
constexpr Material Claw = {36712, 169801, 50473, 1};
constexpr uint32 Interlopers[] = {260836, 260837, 260838, 260839, 260840, 260841, 260842, 260843};

void LoadRedRocks()
{
    std::string const quests = "(833,14456,14458,14459,14460,14461,24861,46089,48066,48067,48079,49756)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(169368,169374,169580,169801,258051) OR guid BETWEEN 260836 AND 260843");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup IN(215,1638)) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(833,14456,14460))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(215,1638)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3232,36708,36712)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 12);
    LoadMulgoreActors();
}

void GatherRite(LootPlayer& player, Map& map, Creature& giver, Creature& receiver, uint32 quest, Material const& material, bool fixed)
{
    VisitMulgore(player, giver);
    Accept(player, giver, quest);
    Require(player.IsActiveQuest(quest), "Adana must admit the original rite after its prerequisites");
    LootMaterial(player, map, material, 1);
    Abandon(player, quest);
    Require(player.GetItemCount(material.Item) == (fixed ? 0u : 1u), "Abandonment must follow the expected policy for native quest loot");
    if (!fixed)
        player.DestroyItemCount(material.Item, 1, true);

    VisitMulgore(player, giver);
    Accept(player, giver, quest);
    LootMaterial(player, map, material, material.Count);
    VisitMulgore(player, receiver);
    Reward(player, receiver, quest);
    Require(player.GetQuestRewardStatus(quest) && !player.GetItemCount(material.Item), "The rightful rite receiver must take the entire item objective");
    std::cout << (fixed ? "PASS repaired rite abandonment and reward " : "EXPECTED COUNTERFACTUAL retained rite material ") << quest << std::endl;
}

void CheckRedRocks()
{
    LoadRedRocks();
    Map map(1, 320, 0, DIFFICULTY_NONE);
    auto* adana = Spawn(map, 36694, 169368);
    auto* chief = Spawn(map, 2981, 169374);
    auto* raintotem = Spawn(map, 3233, 258051);
    LootPlayer player(KeepSession(map, "Mulgore Red Rocks"), map, 361413, adana->GetPosition());
    PrepareVisitor(player, RACE_TAUREN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();

    VisitMulgore(player, *adana);
    Accept(player, *adana, Courage);
    Accept(player, *adana, Honor);
    Require(!player.IsActiveQuest(Courage) && !player.IsActiveQuest(Honor), "The Brambleblade rites require their existing route receipts");
    bool const fixed = std::getenv("LEGION_MULGORE_RED_ROCKS_FIXED") != nullptr;
    player.SetRewardedQuest(14458);
    GatherRite(player, map, *adana, *adana, Courage, Bracers, fixed);
    player.SetRewardedQuest(14459);
    player.SetRewardedQuest(14461);
    GatherRite(player, map, *adana, *chief, Honor, Claw, fixed);

    VisitMulgore(player, *raintotem);
    Accept(player, *raintotem, Burial);
    Require(player.IsActiveQuest(Burial), "Lorekeeper Raintotem must offer the original burial quest");
    std::span<uint32 const> interlopers(Interlopers);
    HuntVentureCompany(player, map, player, 3232, interlopers.first(7));
    Require(player.GetQuestStatus(Burial) == QUEST_STATUS_INCOMPLETE && player.GetQuestObjectiveData(Burial, 3232) == 7,
        "Seven interlopers must leave the burial quest one short");
    CaravanPet pet(player, map);
    HuntVentureCompany(player, map, pet, 3232, interlopers.last(1));
    Require(player.GetQuestStatus(Burial) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Burial, 3232) == 8,
        "The eighth death must count once for the pet owner");
    VisitMulgore(player, *raintotem);
    Reward(player, *raintotem, Burial);
    Require(player.GetQuestRewardStatus(Burial), "Raintotem must reward the eight genuine defeats");
    std::cout << "PASS Sacred Burial through the original NPC, eight defeats and a pet finishing blow" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRedRocks, false); }
