#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GarrisonBurningBlade.h"
#include "MapInstanced.h"

void AddSC_garrison_where_there_is_smoke();

namespace
{
using namespace GarrisonBurningBlade;

struct Route
{
    uint32 map, player, previous, starter, receiver, quest;
    uint64 starterSpawn, receiverSpawn;
    uint8 race;
    std::array<uint32, 3> guards;
    std::array<uint64, 3> guardSpawns;
};

constexpr std::array<Route, 4> Routes{{
    {1159, 361611, 36160, 84684, 84511, 36161, 25394018, 25394019, RACE_HUMAN, {84352,84354,84355}, {25394024,25394025,25394026}},
    {1331, 361612, 36160, 84684, 84511, 36161, 25394020, 25394021, RACE_HUMAN, {84352,84354,84355}, {25394027,25394028,25394029}},
    {1153, 362421, 36261, 79740, 79740, 36242, 261244, 261244, RACE_ORC, {84738,84741,84742}, {25394033,25394034,25394035}},
    {1330, 362422, 36261, 79740, 79740, 36242, 347859, 347859, RACE_ORC, {84738,84741,84742}, {25394036,25394037,25394038}}
}};

void LoadSmokeRoutes()
{
    LoadBarrensQuests(
#include "NativeGarrisonSmoke.inc"
        , 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid BETWEEN 25394018 AND 25394041 OR guid IN(261244,347859)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(36161,36242,36162,36248)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(36161,36242,36162,36248)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(36161,36162,36242,36248)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings could not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    if (!std::getenv("GARRISON_SMOKE_BASELINE"))
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_garrison_where_there_is_smoke();
        sScriptMgr->SwapScriptContext(true);
        sConditionMgr->LoadConditions();
    }
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    std::unordered_map<uint32, std::vector<uint32>> maps{{1158, {}}, {1159, {}}, {1331, {}}, {1152, {}}, {1153, {}}, {1330, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

Position SpawnPoint(uint64 guid)
{
    auto const* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement, "Missing native actor placement");
    return Position(placement->posX, placement->posY, placement->posZ, placement->orientation);
}

Creature& FindActor(Player& player, uint32 entry, uint64 spawn)
{
    std::list<Creature*> actors;
    player.GetCreatureListWithEntryInGrid(actors, entry, 10.f);
    Require(actors.size() == 1 && actors.front()->GetDBTableGUIDLow() == spawn, "Wrong spawned story actor");
    return *actors.front();
}

void Defeat(Unit& attacker, Creature& enemy)
{
    enemy.LowerPlayerDamageReq(enemy.GetMaxHealth());
    auto const damage = uint32(std::ceil(enemy.GetHealth() * enemy.GetHealthMultiplierForTarget(&attacker)));
    attacker.DealDamage(&enemy, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!enemy.IsAlive(), "The actual damage did not kill a Burning Blade guard");
}

void CheckSmokeRoute(Route const& route)
{
    MapInstanced parent(route.map, 0);
    InstanceMap map(route.map, 0, route.player, DIFFICULTY_NORMAL, &parent);
    Position const town = SpawnPoint(route.starterSpawn);
    Group group;
    LootPlayer owner(KeepSession(map, "Garrison owner"), map, route.player, town);
    LootPlayer guest(KeepSession(map, "Garrison guest"), map, route.player + 20, town);
    struct DetachPlayers
    {
        LootPlayer& owner;
        LootPlayer& guest;
        ~DetachPlayers()
        {
            for (auto* player : {&owner, &guest})
            {
                player->SetGroup(nullptr);
                player->GetSession()->SetPlayer(nullptr);
            }
        }
    } detach{owner, guest};
    for (auto* player : {&owner, &guest})
    {
        PrepareVisitor(*player, route.race);
        player->SetLevel(100);
    }
    auto& starter = FindActor(owner, route.starter, route.starterSpawn);
    auto& receiver = FindActor(owner, route.receiver, route.receiverSpawn);
    Quest const* quest = sQuestDataStore->GetQuestTemplate(route.quest);
    if (route.quest == LunarfallSmoke)
    {
        Require(!owner.canSeeOrDetect(&starter) && !owner.canSeeOrDetect(&receiver), "Thorn appeared before the rose quest");
        Accept(owner, starter, route.quest);
        Require(owner.GetQuestStatus(route.quest) == QUEST_STATUS_NONE, "Alliance accepted before the prerequisite");
    }
    else
        Require(!owner.CanTakeQuest(quest, false), "Horde accepted before the prerequisite");
    owner.SetRewardedQuest(route.previous);
    guest.SetRewardedQuest(route.previous);
    if (route.quest == LunarfallSmoke)
    {
        Require(owner.canSeeOrDetect(&starter) && !owner.canSeeOrDetect(&receiver), "The starter did not appear at the proper stage");
        Accept(guest, starter, route.quest);
        Require(guest.GetQuestStatus(route.quest) == QUEST_STATUS_NONE, "A visitor accepted at the owner's Thorn");
    }
    Accept(owner, starter, route.quest);
    Require(owner.GetQuestStatus(route.quest) == QUEST_STATUS_INCOMPLETE, "The battle could not start through the original NPC");
    guest.AddQuestAndCheckCompletion(quest, &starter);
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(route.player, 0);
    for (auto* member : {&owner, &guest})
    {
        member->SetGroup(&group, 0);
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
    }
    for (std::size_t index = 0; index < route.guards.size(); ++index)
    {
        Position const battlefield = SpawnPoint(route.guardSpawns[index]);
        Move(owner, battlefield);
        Move(guest, battlefield);
        auto& guard = FindActor(owner, route.guards[index], route.guardSpawns[index]);
        Require(guard.GetHealth() > 1 && owner.canSeeOrDetect(&guard) && !guest.canSeeOrDetect(&guard),
            "The guard was unscaled or visible to an active visitor");
        uint64 const health = guard.GetHealth();
        guest.DealDamage(&guard, 1);
        Require(guard.GetHealth() == health && !guard.IsValidAttackTarget(&guest) && !guest.IsValidAttackTarget(&guard),
            "The owner's battle interacted with a nearby visitor");
        guard.AI()->MoveInLineOfSight_Safe(&owner);
        Require(guard.getVictim() == &owner && guard.isInCombat(), "The native actor did not start its real combat");
        owner.DealDamage(&guard, 1);
        guard.AI()->UpdateAI(4000);
        if (index == 0)
        {
            for (unsigned step = 0; step < 300 && !guard.HasAura(166722); ++step)
                guard.Unit::Update(10);
            Require(guard.HasAura(166722), "Rag'sla did not cast the native Molten Weapon opener");
        }
        if (index == 2)
        {
            LootPet pet(owner, map);
            Defeat(pet, guard);
        }
        else
            Defeat(owner, guard);
        Tick(owner, 300);
        Tick(guest, 300);
        Require(owner.GetQuestObjectiveData(route.quest, route.guards[index]) == 1 &&
            !guest.GetQuestObjectiveData(route.quest, route.guards[index]), "The real kill did not credit only the Frostwall or Lunarfall owner");
        if (index < 2)
            Require(owner.GetQuestStatus(route.quest) == QUEST_STATUS_INCOMPLETE, "The battle ended before the final guard");
    }
    Require(owner.GetQuestStatus(route.quest) == QUEST_STATUS_COMPLETE && guest.GetQuestStatus(route.quest) == QUEST_STATUS_INCOMPLETE,
        "The battle did not complete only after all three actual guards");
    Move(owner, town);
    if (route.quest == LunarfallSmoke)
        Require(owner.canSeeOrDetect(&receiver) && !owner.canSeeOrDetect(&starter), "Thorn did not transition to the reward stage");
    Reward(owner, receiver, route.quest);
    Require(owner.GetQuestRewardStatus(route.quest), "The original quest receiver refused the completed battle");
}

void CheckGarrisonSmoke()
{
    LoadSmokeRoutes();
    if (std::getenv("GARRISON_SMOKE_BASELINE"))
    {
        for (auto const& route : Routes)
            for (auto guid : route.guardSpawns)
                Require(!sObjectMgr->GetCreatureData(guid), "The original data already contained the restored route");
        std::cout << "EXPECTED COUNTERFACTUAL: both quests lack their three authored combat targets\n";
        return;
    }
    for (auto const& route : Routes)
        CheckSmokeRoute(route);
    std::cout << "PASS both faction battles and both released ranks, native guard combat, player and pet kills, private group credit and original turn-in\n";
}
}

#ifndef GARRISON_SMOKE_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckGarrisonSmoke, false);
}
#endif
