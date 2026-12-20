#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "SpellPackets.h"

void AddSC_lost_isle();

namespace
{
constexpr uint32 LostIsles = 648, WildRide = 25184, ShredderShutdown = 25200, FootbombUniform = 25201;
constexpr uint32 ChipHeart = 25202, ChipKill = 25203, SlavePits = 25213, EscapeVelocity = 25214;
constexpr uint32 CandyHeart = 25243, CandyKill = 25244, FinalConfrontation = 25251, CapturedGoblin = 39456;
constexpr uint32 LifecycleCage = 243031;
constexpr Material Chip{39363, 343713, 52531, 1};
constexpr Material Candy{39426, 242941, 52559, 1};
constexpr uint32 Cages[][8] = {
    {242919, 242926, 242929, 242930, 242932, 242934, 242935, 242936},
    {242937, 242940, 242942, 242943, 242944, 242948, 242949, 242953},
};

class BranchPet : public LootPet
{
public:
    BranchPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
    }
};

void ApplyFixtureMigration(char const* path)
{
    if (!path || !*path)
        return;
    std::ifstream input(path);
    Require(bool(input), "The Lost Isles fixture migration is not readable");
    for (std::string statement; std::getline(input, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
}

void LoadCandyBranches()
{
    std::string const quests = "(14245,24864,24958,25110,25184,25200,25201,25202,25203,25204,25207,25213,25214,25243,25244,25251,25265)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN "
        "(242695,242696,242898,242892,343713,242941,242919,242926,242929,242930,242932,242934,242935,242936,"
        "242937,242940,242942,242943,242944,242948,242949,242953,243031)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(39363,39426)");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=4720) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR (SourceTypeOrReferenceId=18 AND SourceGroup=39456) OR "
        "(SourceTypeOrReferenceId=1 AND SourceEntry IN(52531,52559))").c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(73568,73607,73756)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID=39456");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=39456 OR spell_id=71917");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names");
    for (auto const* name : {"conditions", "creature_template", "spell_area", "spell_script_names", "quest_template_addon"})
    {
        auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The branch fixture requires isolated data before any mutations");
    }
    // Load the other deployed Lost Isles bindings into the older disposable snapshot.
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=43 WHERE area=4720 AND spell=73756 AND quest_start=25184 AND quest_end=25265 AND quest_end_status=74");
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='',ScriptName='npc_surrender_ace' WHERE entry=38455 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='',ScriptName='npc_surrender_hatchling' WHERE entry=38457 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_lost_isles_mine_cart_offer',AIName='' WHERE entry=39341 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_lost_isles_mine_cart' WHERE entry=39329 AND ScriptName=''");
    WorldDatabase.DirectExecute("INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
        "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ScriptName,Comment) VALUES"
        "(18,38412,71917,0,0,9,0,24864,0,0,0,'condition_pool_pony_hatchling_owner','Naga Hatchling: real lure owner')");
    WorldDatabase.DirectExecute("INSERT INTO spell_script_names (spell_id,ScriptName) SELECT 73746,'spell_lost_isles_summon_mine_cart' "
        "WHERE NOT EXISTS (SELECT 1 FROM legion_world.spell_script_names WHERE spell_id=73746 AND ScriptName='spell_lost_isles_summon_mine_cart')");
    WorldDatabase.DirectExecute("INSERT INTO spell_script_names (spell_id,ScriptName) SELECT 73755,'spell_lost_isles_mine_cart_exit' "
        "WHERE NOT EXISTS (SELECT 1 FROM legion_world.spell_script_names WHERE spell_id=73755 AND ScriptName='spell_lost_isles_mine_cart_exit')");
    ApplyFixtureMigration(std::getenv("LEGION_LOST_ISLES_GREELY_MIGRATION"));
    ApplyFixtureMigration(std::getenv("LEGION_LOST_ISLES_BRANCH_MIGRATION"));
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 17);
    for (uint32 id : {ShredderShutdown, FootbombUniform, ChipHeart, ChipKill, EscapeVelocity, CandyHeart, CandyKill})
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(id);
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
    }
    sObjectMgr->LoadNPCSpellClickSpells();
    LoadMulgoreActors();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellAreas();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_lost_isle();
    sScriptMgr->SwapScriptContext(true);
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});
}

void PrepareBranchPlayer(LootPlayer& player, uint8 gender)
{
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetGender(gender);
    player.SetLevel(10);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    player.SetRewardedQuest(WildRide);
}

void ClickCage(LootPlayer& player, Creature& cage)
{
    VisitMulgore(player, cage);
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = cage.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
    Tick(player, 200);
}

void TryQuest(LootPlayer& player, Creature& giver, uint32 quest, bool shouldStart)
{
    VisitMulgore(player, giver);
    Require(giver.InSamePhase(&player), "The original quest actor must share the player's phase");
    Accept(player, giver, quest);
    Require(player.IsActiveQuest(quest) == shouldStart,
        ("Unexpected admission for quest " + std::to_string(quest) + " gender " + std::to_string(player.getGender())).c_str());
}

bool WatchCageAscent(Map& map, Creature& cage)
{
    ObjectGuid const guid = cage.GetGUID();
    float const start = cage.GetPositionZ();
    float maxHeight = start;
    for (uint32 elapsed = 0; elapsed < 60000; elapsed += 100)
    {
        auto* flying = map.GetCreature(guid);
        if (!flying || flying->IsDespawn())
            break;
        flying->Update(100);
        map.MoveAllCreaturesInMoveList();
        maxHeight = std::max(maxHeight, flying->GetPositionZ());
        map.RemoveAllObjectsInRemoveList();
    }
    auto* spent = map.GetCreature(guid);
    std::cout << "POINT Cage starts at " << start << " reaches " << maxHeight << " despawned=" << (!spent || spent->IsDespawn()) << std::endl;
    return maxHeight > start + 5.0f && spent && spent->IsDespawn();
}

void CheckBaseline(Map& map, Creature& sassy, Creature& hobart, Creature& izzy)
{
    LootPlayer player(KeepSession(map, "Lost Isles original branches"), map, 361410, sassy.GetPosition());
    PrepareBranchPlayer(player, GENDER_MALE);
    player.SetRewardedQuest(ShredderShutdown);
    player.SetRewardedQuest(FootbombUniform);
    TryQuest(player, izzy, ChipHeart, true);
    Abandon(player, ChipHeart);
    player.SetRewardedQuest(SlavePits);
    TryQuest(player, sassy, CandyKill, true);
    Abandon(player, CandyKill);
    player.SetRewardedQuest(CandyHeart);
    TryQuest(player, hobart, EscapeVelocity, true);
    auto& cage = *Spawn(map, CapturedGoblin, Cages[0][0]);
    ClickCage(player, cage);
    ClickCage(player, cage);
    Require(player.GetQuestObjectiveData(EscapeVelocity, CapturedGoblin) == 2,
        "The original cage must reproduce duplicate credit before its launch");
    WatchCageAscent(map, cage);
    Abandon(player, EscapeVelocity);
    player.SetRewardedQuest(EscapeVelocity);
    TryQuest(player, sassy, FinalConfrontation, false);
    player.SetRewardedQuest(CandyKill);
    TryQuest(player, sassy, FinalConfrontation, true);
    std::cout << "EXPECTED COUNTERFACTUAL wrong Chip and Candy offers, duplicate cage credit and both Candy rewards required" << std::endl;
}

void KillBranchTarget(LootPlayer& player, Map& map, Material const& target, bool petFinisher)
{
    auto const* placement = sObjectMgr->GetCreatureData(target.Spawn);
    Require(placement && placement->id == target.CreatureEntry, "The original branch target must have its matching placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), target.CreatureEntry, target.Spawn));
    Require(actor, "The original branch target must load");
    auto& creature = *actor;
    VisitMulgore(player, creature);
    Require(creature.InSamePhase(&player), "The original target must share the player's phase");
    if (!creature.IsAlive())
    {
        creature.Respawn(true, 0);
        creature.Respawn();
        creature.Update(2000);
    }
    auto kill = [&](Unit& unit)
    {
        double const health = double(creature.GetHealth(&unit));
        uint32 const damage = uint32(std::ceil(health * std::max(1.0f, creature.GetHealthMultiplierForTarget(&unit)))) + 1;
        unit.DealDamage(&creature, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    };
    if (petFinisher)
    {
        BranchPet pet(player, map);
        pet.SetPhaseMask(player.GetPhaseMask(), false);
        pet.NearTeleportTo(player.GetPosition());
        kill(pet);
    }
    else
        kill(player);
    Require(!creature.IsAlive(), "The one-hit kill must reach native creature death");
    Advance(player, 200);
}

void CheckChipBranch(LootPlayer& player, Map& map, Creature& ace, Creature& izzy, bool male)
{
    uint32 const correct = male ? ChipKill : ChipHeart;
    auto& actor = male ? ace : izzy;
    player.SetRewardedQuest(ShredderShutdown);
    TryQuest(player, actor, correct, false);
    player.SetRewardedQuest(FootbombUniform);
    TryQuest(player, male ? izzy : ace, male ? ChipHeart : ChipKill, false);
    TryQuest(player, actor, correct, true);
    if (male)
        KillBranchTarget(player, map, Chip, false);
    else
        LootMaterial(player, map, Chip, 1);
    Require(player.GetQuestStatus(correct) == QUEST_STATUS_COMPLETE, "The original Chip objective must complete");
    VisitMulgore(player, actor);
    Reward(player, actor, correct);
    Require(player.GetQuestRewardStatus(correct) && !player.GetItemCount(Chip.Item), "The original Chip giver must reward the right branch");
    player.SetGender(male ? GENDER_FEMALE : GENDER_MALE);
    TryQuest(player, male ? izzy : ace, male ? ChipHeart : ChipKill, false);
    player.SetGender(male ? GENDER_MALE : GENDER_FEMALE);
}

void CheckCandyBranch(LootPlayer& player, Map& map, Creature& sassy, bool male)
{
    uint32 const correct = male ? CandyHeart : CandyKill;
    TryQuest(player, sassy, male ? CandyKill : CandyHeart, false);
    TryQuest(player, sassy, correct, true);
    if (male)
        LootMaterial(player, map, Candy, 1);
    else
        KillBranchTarget(player, map, Candy, true);
    Require(player.GetQuestStatus(correct) == QUEST_STATUS_COMPLETE, "The original Candy objective must complete");
    TryQuest(player, sassy, FinalConfrontation, false);
    // An accepted quest can still be returned after the character changes appearance.
    player.SetGender(male ? GENDER_FEMALE : GENDER_MALE);
    VisitMulgore(player, sassy);
    Require(player.CanRewardQuest(sQuestDataStore->GetQuestTemplate(correct), false), "An already accepted branch must remain rewardable after appearance changes");
    Reward(player, sassy, correct);
    Require(player.GetQuestRewardStatus(correct) && !player.GetItemCount(Candy.Item), "Sassy must reward the genuinely completed Candy branch");
    TryQuest(player, sassy, male ? CandyKill : CandyHeart, false);
}

void CheckRescue(LootPlayer& player, Map& map, Creature& sassy, Creature& hobart, std::span<uint32 const> cages)
{
    auto& first = *Spawn(map, CapturedGoblin, cages.front());
    ClickCage(player, first);
    Require(first.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK), "A visitor without Escape Velocity must leave the cage available");
    TryQuest(player, hobart, EscapeVelocity, true);
    Require(player.GetItemCount(52561) == 1, "Hobart must supply the original Single-Stage Booster Rockets");
    for (std::size_t i = 0; i < cages.size(); ++i)
    {
        auto& cage = *Spawn(map, CapturedGoblin, cages[i]);
        ClickCage(player, cage);
        Require(player.GetQuestObjectiveData(EscapeVelocity, CapturedGoblin) == i + 1, "Each genuine cage click must add one credit");
        ClickCage(player, cage);
        Require(player.GetQuestObjectiveData(EscapeVelocity, CapturedGoblin) == i + 1, "A second click on the same cage must never add credit");
    }
    Require(player.GetQuestStatus(EscapeVelocity) == QUEST_STATUS_COMPLETE, "Eight genuine cages must complete Escape Velocity");
    TryQuest(player, sassy, FinalConfrontation, false);
    VisitMulgore(player, hobart);
    Reward(player, hobart, EscapeVelocity);
    Require(player.GetQuestRewardStatus(EscapeVelocity) && !player.GetItemCount(52561), "Hobart must reward the real rescue and take the starter rockets");
}

void CheckCageLifecycle(Map& map, Creature& hobart)
{
    auto& cage = *Spawn(map, CapturedGoblin, LifecycleCage);
    float const homeZ = cage.GetPositionZ();
    bool const homeFlying = cage.IsFlying();
    LootPlayer first(KeepSession(map, "Lost Isles first rescuer"), map, 361412, hobart.GetPosition());
    LootPlayer second(KeepSession(map, "Lost Isles second rescuer"), map, 361413, hobart.GetPosition());
    PrepareBranchPlayer(first, GENDER_MALE);
    PrepareBranchPlayer(second, GENDER_FEMALE);
    first.SetRewardedQuest(SlavePits);
    second.SetRewardedQuest(SlavePits);
    TryQuest(first, hobart, EscapeVelocity, true);
    TryQuest(second, hobart, EscapeVelocity, true);
    ClickCage(first, cage);
    ClickCage(second, cage);
    Require(first.GetQuestObjectiveData(EscapeVelocity, CapturedGoblin) == 1 &&
        !second.GetQuestObjectiveData(EscapeVelocity, CapturedGoblin), "Two eligible players must share just one actual use of a cage");

    ObjectGuid const guid = cage.GetGUID();
    Require(WatchCageAscent(map, cage), "The original rocket must lift the cage and despawn it at the end of the movement");
    auto* spent = map.GetCreature(guid);
    spent->Respawn();
    spent->Update(100);
    map.MoveAllCreaturesInMoveList();
    std::cout << "POINT Cage respawn alive=" << spent->IsAlive() << " clickable="
        << spent->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) << " z=" << spent->GetPositionZ() << std::endl;
    Require(spent->IsAlive() && spent->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) &&
        spent->IsFlying() == homeFlying && std::abs(spent->GetPositionZ() - homeZ) < 1.f, "A genuine respawn must restore the original clickable cage");
    // The test advances the creature spline without advancing the session's wall-clock cooldowns.
    second.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(73947));
    second.RemoveSpellCooldown(73947);
    ClickCage(second, *spent);
    Require(second.GetQuestObjectiveData(EscapeVelocity, CapturedGoblin) == 1, "The next spawn must accept its own legitimate launch");
    std::cout << "PASS Escape Velocity two eligible players, one cage and native rocket ascent and cleanup" << std::endl;
}

void CheckCandyBranches()
{
    LoadCandyBranches();
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& sassy = *Spawn(map, 38387, 242898);
    auto& hobart = *Spawn(map, 38120, 242892);
    auto& ace = *Spawn(map, 38441, 242695);
    auto& izzy = *Spawn(map, 38647, 242696);
    if (std::getenv("LEGION_LOST_ISLES_BRANCH_BASELINE"))
    {
        CheckBaseline(map, sassy, hobart, izzy);
        return;
    }
    CheckCageLifecycle(map, hobart);
    if (!std::getenv("LEGION_LOST_ISLES_BRANCH_MIGRATION"))
        return;
    for (uint32 i = 0; i < std::size(Cages); ++i)
    {
        bool const male = i == 0;
        LootPlayer player(KeepSession(map, "Lost Isles Candy branch"), map, 361410 + i, sassy.GetPosition());
        PrepareBranchPlayer(player, male ? GENDER_MALE : GENDER_FEMALE);
        CheckChipBranch(player, map, ace, izzy, male);
        TryQuest(player, sassy, male ? CandyHeart : CandyKill, false);
        TryQuest(player, hobart, EscapeVelocity, false);
        player.SetRewardedQuest(SlavePits);
        TryQuest(player, sassy, FinalConfrontation, false);
        if (male)
            CheckCandyBranch(player, map, sassy, male);
        CheckRescue(player, map, sassy, hobart, Cages[i]);
        TryQuest(player, sassy, FinalConfrontation, male);
        if (!male)
        {
            CheckCandyBranch(player, map, sassy, male);
            TryQuest(player, sassy, FinalConfrontation, true);
        }
        Require(!player.GetQuestObjectiveData(FinalConfrontation, 39592) && !player.GetQuestObjectiveData(FinalConfrontation, 39582),
            "The original final encounter objectives must start empty");
        std::cout << "PASS original " << (male ? "male" : "female") << " Chip and Candy branches, cage rewards and final offer" << std::endl;
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCandyBranches, false); }
