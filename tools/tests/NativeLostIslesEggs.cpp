#define LOST_ISLES_TOOL_CRATES_NATIVE_SUPPORT_ONLY
#include "NativeLostIslesToolCrates.cpp"
#undef LOST_ISLES_TOOL_CRATES_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "SmartScriptMgr.h"

void AddSC_lost_isle();

namespace
{
constexpr uint32 TradingUp = 24741, BiggestEgg = 24744, CluckerEggs = 50232, RaptorEgg = 50239, MegaEgg = 50261;
constexpr uint32 CluckerSpell = 56576, Clucker = 38195, Trap = 201972, RaptorLoot = 201974, MegaLoot = 201977;

struct TrapPlacement
{
    uint32 TrapSpawn;
    uint32 RaptorSpawn;
};

constexpr TrapPlacement TrapPlacements[] = {{101298, 240850}, {101299, 240843}, {101300, 240859},
    {101304, 240860}, {101305, 240969}, {101306, 240947}};

class EggHuntPet : public LootPet
{
public:
    EggHuntPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
    }
};

void LoadEggs()
{
    std::string const quests = "(14245,24671,24741,24744,24816,24864,24868,24958,25213)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(240798,240808,240929,240944,240850,240843,240859,240860,240969,240947)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(101298,101299,101300,101304,101305,101306)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(201972,201974,201977)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(201974,201977)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,38187)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4720) OR (SourceTypeOrReferenceId=13 AND SourceEntry=56576) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(24741,24744))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell=68750");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(38122,38187,38224)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(38120,38122)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE spell_id=71917");
    auto table = WorldDatabase.Query("SHOW CREATE TABLE spell_area");
    Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The egg probe requires an isolated phase table");
    // Load the deployed coastal phase and other registered Lost Isles bindings into the older disposable snapshot.
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=43 WHERE spell=68750 AND area=4720 AND quest_start=14245 AND quest_end=24868 AND quest_end_status=64");
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='',ScriptName='npc_surrender_ace' WHERE entry=38455 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='',ScriptName='npc_surrender_hatchling' WHERE entry=38457 AND ScriptName=''");
    WorldDatabase.DirectExecute("INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
        "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ScriptName,Comment) VALUES"
        "(18,38412,71917,0,0,9,0,24864,0,0,0,'condition_pool_pony_hatchling_owner','Naga Hatchling - active quest and actual lure owner'),"
        "(18,44578,71917,0,0,9,0,24864,0,0,0,'condition_pool_pony_hatchling_owner','Naga Hatchling - active quest and actual lure owner'),"
        "(18,44579,71917,0,0,9,0,24864,0,0,0,'condition_pool_pony_hatchling_owner','Naga Hatchling - active quest and actual lure owner'),"
        "(18,44580,71917,0,0,9,0,24864,0,0,0,'condition_pool_pony_hatchling_owner','Naga Hatchling - active quest and actual lure owner')");
    if (auto const* migration = std::getenv("LEGION_LOST_ISLES_EGGS_MIGRATION"))
    {
        auto scripts = WorldDatabase.Query("SHOW CREATE TABLE smart_scripts");
        Require(scripts && scripts->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The egg migration must use an isolated SmartAI table");
        std::ifstream input(migration);
        Require(bool(input), "The staged egg lifetime migration must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 9);
    sObjectMgr->LoadNPCSpellClickSpells();
    // The summon spell's condition resolves the trap template during condition loading.
    sObjectMgr->LoadGameObjectTemplate();
    LoadMulgoreActors();
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    sSpellMgr->LoadSpellAreas();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_lost_isle();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->GetGenerator<HighGuid::GameObject>()->Set(130000);
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});
}

void VisitEggGiver(LootPlayer& player, Creature& giver)
{
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    player.SetRewardedQuest(14245);
    VisitMulgore(player, giver);
    Require(player.HasAura(68750) && giver.InSamePhase(&player), "The deployed coast phase must expose the egg quest giver");
}

GameObject& SpawnRaptorEgg(LootPlayer& player, TrapPlacement const& placement)
{
    Map& map = *player.GetMap();
    auto const* data = sObjectMgr->GetGOData(placement.TrapSpawn);
    Require(data && data->id == Trap, "The original raptor trap must load");
    map.LoadGrid(data->posX, data->posY);
    auto* trap = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(LostIsles, Trap, placement.TrapSpawn));
    auto* raptor = Spawn(map, 38187, placement.RaptorSpawn);
    Require(trap && raptor->IsAlive(), "The selected trap must have its original raptor");
    VisitMulgore(player, *trap);
    Require(trap->InSamePhase(&player), "The original trap must be in the player's coast phase");
    auto const* item = player.GetItemByEntry(CluckerEggs);
    Require(item, "The original reusable egg must be carried");
    player.RemoveSpellCooldown(CluckerSpell);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(CluckerSpell));
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = CluckerSpell;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(LostIsles, CluckerSpell, trap->GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 4000);
    auto* lure = player.FindNearestCreature(Clucker, 15.f);
    Require(lure && lure->ToTempSummon() && lure->ToTempSummon()->GetSummonerGUID() == player.GetGUID(),
        "The native item cast must place the player's real lure beside the trap");
    // Deliver the raptor's hit through the ordinary damage pipeline without depending on path timing.
    raptor->DealDamage(lure, 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    auto* loot = trap->FindNearestGameObject(RaptorLoot, 5.f);
    Require(loot && loot->GetSummonerGUID() == trap->GetGUID(), "The raptor hit must publish the original loot egg from this trap");
    return *loot;
}

GameObject& SpawnBiggestEgg(LootPlayer& player, uint32 spawn, Unit* finisher = nullptr)
{
    auto& chicken = *Spawn(*player.GetMap(), 38224, spawn);
    VisitMulgore(player, chicken);
    Require(chicken.InSamePhase(&player), "The original Mechachicken must be available in the coast phase");
    Unit& killer = finisher ? *finisher : player;
    if (finisher)
    {
        finisher->SetPhaseMask(player.GetPhaseMask(), false);
        finisher->NearTeleportTo(player.GetPosition());
    }
    uint32 const damage = uint32(std::ceil(double(chicken.GetHealth(&killer)) * std::max(1.0f, chicken.GetHealthMultiplierForTarget(&killer)))) + 1;
    killer.DealDamage(&chicken, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!chicken.IsAlive(), "The original Mechachicken must die from the native final blow");
    auto* loot = chicken.FindNearestGameObject(MegaLoot, 10.f);
    Require(loot && loot->GetSummonerGUID() == chicken.GetGUID(), "The death SmartAI must publish the original Biggest Egg");
    return *loot;
}

void CheckTradingUp(Map& map, bool baseline)
{
    auto& bamm = *Spawn(map, 38122, 240798);
    LootPlayer player(KeepSession(map, "Lost Isles Trading Up"), map, 361410, bamm.GetPosition());
    VisitEggGiver(player, bamm);
    Accept(player, bamm, TradingUp);
    Require(!player.IsActiveQuest(TradingUp), "Bamm must require the original prerequisite");
    player.SetRewardedQuest(24671);
    Accept(player, bamm, TradingUp);
    Require(player.IsActiveQuest(TradingUp) && player.GetItemCount(CluckerEggs) == 1, "Bamm must provide the original reusable egg");
    LootQuestChestItem(player, SpawnRaptorEgg(player, TrapPlacements[0]), RaptorEgg);
    Abandon(player, TradingUp);
    Require(!player.GetItemCount(CluckerEggs), "Abandonment must remove the provided lure");
    Require(player.GetItemCount(RaptorEgg) == (baseline ? 1u : 0u), "The actual raptor egg must follow quest abandonment");
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL Quest 24741 retains a raptor egg after abandonment" << std::endl;
        return;
    }
    VisitMulgore(player, bamm);
    Accept(player, bamm, TradingUp);
    for (auto const& placement : std::span(TrapPlacements).subspan(1))
        LootQuestChestItem(player, SpawnRaptorEgg(player, placement), RaptorEgg);
    Require(player.GetQuestStatus(TradingUp) == QUEST_STATUS_COMPLETE, "Five eggs from the traps must complete Trading Up");
    VisitMulgore(player, bamm);
    Reward(player, bamm, TradingUp);
    Require(player.GetQuestRewardStatus(TradingUp) && !player.GetItemCount(RaptorEgg) && !player.GetItemCount(CluckerEggs),
        "Bamm must consume the five raptor eggs and the provided lure");
    std::cout << "PASS Quest 24741 native item spell, trap damage, loot, abandonment, reacceptance and reward" << std::endl;
}

void CheckBiggestEgg(Map& map, bool baseline)
{
    auto& hobart = *Spawn(map, 38120, 240808);
    LootPlayer player(KeepSession(map, "Lost Isles Biggest Egg"), map, 361411, hobart.GetPosition());
    VisitEggGiver(player, hobart);
    Accept(player, hobart, BiggestEgg);
    Require(!player.IsActiveQuest(BiggestEgg), "Hobart must require Trading Up");
    player.SetRewardedQuest(TradingUp);
    Accept(player, hobart, BiggestEgg);
    Require(player.IsActiveQuest(BiggestEgg), "Hobart must offer the original quest");
    LootQuestChestItem(player, SpawnBiggestEgg(player, 240929), MegaEgg);
    Require(player.GetQuestStatus(BiggestEgg) == QUEST_STATUS_COMPLETE, "The actual Biggest Egg must complete the original objective");
    Abandon(player, BiggestEgg);
    Require(player.GetItemCount(MegaEgg) == (baseline ? 1u : 0u), "The actual Biggest Egg must follow quest abandonment");
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL Quest 24744 retains the Biggest Egg after abandonment" << std::endl;
        return;
    }
    VisitMulgore(player, hobart);
    Accept(player, hobart, BiggestEgg);
    EggHuntPet pet(player, map);
    Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "The final blow must originate from the quest player's pet");
    LootQuestChestItem(player, SpawnBiggestEgg(player, 240944, &pet), MegaEgg);
    VisitMulgore(player, hobart);
    Reward(player, hobart, BiggestEgg);
    Require(player.GetQuestRewardStatus(BiggestEgg) && !player.GetItemCount(MegaEgg), "Hobart must take the actual Biggest Egg and reward the quest");
    std::cout << "PASS Quest 24744 native death spawns, including a pet final blow, quest abandonment and reward" << std::endl;
}

void CheckEggExpiry(Map& map, bool baseline)
{
    auto& bamm = *Spawn(map, 38122, 240798);
    auto& hobart = *Spawn(map, 38120, 240808);
    LootPlayer trapper(KeepSession(map, "Lost Isles trap egg lifetime"), map, 361410, bamm.GetPosition());
    LootPlayer hunter(KeepSession(map, "Lost Isles chicken egg lifetime"), map, 361411, hobart.GetPosition());
    VisitEggGiver(trapper, bamm);
    VisitEggGiver(hunter, hobart);
    trapper.SetRewardedQuest(24671);
    hunter.SetRewardedQuest(TradingUp);
    Accept(trapper, bamm, TradingUp);
    Accept(hunter, hobart, BiggestEgg);
    Require(trapper.IsActiveQuest(TradingUp) && hunter.IsActiveQuest(BiggestEgg), "Both original egg quests must be active");

    GameTime::UpdateGameTimers();
    auto& raptorEgg = SpawnRaptorEgg(trapper, TrapPlacements[0]);
    auto& biggestEgg = SpawnBiggestEgg(hunter, 240929);
    uint32 const expectedLifetime = baseline ? 30000u : 30u;
    auto const start = GameTime::GetGameTime();
    for (auto* egg : {&raptorEgg, &biggestEgg})
    {
        egg->Update(10000);
        Require(egg->getLootState() == GO_READY && egg->isSpawned(), "The unclaimed egg must first be available as ordinary loot");
        Require(egg->GetRespawnDelay() == expectedLifetime && egg->GetRespawnTime() == start + expectedLifetime,
            "The unclaimed egg must use the exact game-object lifetime in seconds");
    }
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL both original eggs have 30000-second deadlines" << std::endl;
        return;
    }

    std::this_thread::sleep_for(std::chrono::seconds(expectedLifetime + 1));
    GameTime::UpdateGameTimers();
    for (auto* egg : {&raptorEgg, &biggestEgg})
    {
        egg->Update(10000);
        egg->Update(10000);
        Require(egg->IsPreDelete(), "The native GO lifecycle must remove the unclaimed egg after its deadline");
    }
    Require(!trapper.GetItemCount(RaptorEgg) && !hunter.GetItemCount(MegaEgg), "Expiry must never award egg loot");
    std::cout << "PASS both original unclaimed eggs expire after their 30-second GO deadlines" << std::endl;
}

void CheckEggs()
{
    LoadEggs();
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto const* baseline = std::getenv("LEGION_LOST_ISLES_EGGS_BASELINE");
    bool const expectedBaseline = baseline && std::string_view(baseline) == "1";
    auto const* route = std::getenv("LEGION_LOST_ISLES_EGGS_CASE");
    if (route && std::string_view(route) == "expiry")
    {
        CheckEggExpiry(map, expectedBaseline);
        return;
    }
    if (!route || std::string_view(route) == "raptor")
        CheckTradingUp(map, expectedBaseline);
    if (!route || std::string_view(route) == "chicken")
        CheckBiggestEgg(map, expectedBaseline);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckEggs, false); }
