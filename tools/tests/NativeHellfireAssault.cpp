#define HFC_CHAOS_TOME_SUPPORT_ONLY
#include "NativeHellfireChaosTomes.cpp"
#undef HFC_CHAOS_TOME_SUPPORT_ONLY

#include "HellfireAssault.h"
#include "SmartAI.h"
#include "SpellMgr.h"
#include "../../src/server/scripts/Draenor/HellfireCitadel/hellfire_citadel.h"

namespace
{
using namespace HellfireAssault;

Creature& LoadAssaultActor(InstanceMap& raid, LootPlayer& observer, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    RequireChaos(placement && placement->mapid == CitadelMap, "Missing original Assault placement");
    raid.LoadGrid(placement->posX, placement->posY);
    if (observer.GetMap() != &raid)
        Visit(observer, raid, Location(*placement));
    else
        Move(observer, Location(*placement));
    auto* actor = observer.FindNearestCreature(entry, 4.f);
    RequireChaos(actor && actor->IsAlive() && actor->GetDBTableGUIDLow() == spawn, "The original Assault actor must spawn");
    return *actor;
}

bool AssaultComplete(InstanceScript& script)
{
    auto const* encounter = sDungeonEncounterStore.LookupEntry(Encounter);
    RequireChaos(encounter && encounter->MapID == CitadelMap, "Missing native Hellfire Assault encounter");
    return script.GetCompletedEncounterMask() & (1u << encounter->Bit);
}

void TickAssaultActor(Creature& actor, uint32 milliseconds)
{
    for (uint32 elapsed = 0; elapsed < milliseconds; elapsed += 100)
        if (actor.IsAlive() && actor.IsInWorld())
            actor.Update(100);
}

void CollectMunitions(LootPlayer& runner, Creature& cannon, bool fromSiege)
{
    TickAssaultActor(cannon, 200);
    auto place = cannon.GetPosition();
    place.RelocateOffset(Position{0.f, 40.f, 0.f});
    Move(runner, place);
    Creature* powder = nullptr;
    if (fromSiege)
    {
        auto* siege = cannon.SummonCreature(90432, place, TEMPSUMMON_TIMED_DESPAWN, 12000);
        RequireChaos(siege && dynamic_cast<SmartAI*>(siege->AI()), "Missing the original siege machine");
        siege->SetLootRecipient(&runner);
        siege->LowerPlayerDamageReq(siege->GetHealth());
        runner.Kill(siege, false);
        for (uint32 tick = 0; tick < 40 && !powder; ++tick)
        {
            siege->Unit::Update(100);
            powder = runner.FindNearestCreature(90610, 15.f);
        }
        RequireChaos(!siege->IsAlive() && powder, "The native siege death must drop actual munitions");
    }
    else
        powder = cannon.SummonCreature(90610, place, TEMPSUMMON_TIMED_DESPAWN, 12000);
    RequireChaos(powder && powder->HandleSpellClick(&runner), "The original pickup must accept the player spellclick");
    for (uint32 tick = 0; tick < 40 && !runner.HasAura(Munitions); ++tick)
    {
        runner.Unit::Update(100);
        if (powder->IsInWorld())
            powder->Update(100);
    }
    RequireChaos(runner.HasAura(Munitions), "The original munitions spellclick must actually give the carry aura");
}

void SupplyCannon(LootPlayer& runner, Creature& cannon, bool fromSiege = false)
{
    CollectMunitions(runner, cannon, fromSiege);
    Move(runner, cannon.GetPosition());
    cannon.AI()->MoveInLineOfSight_Safe(&runner);
    RequireChaos(!runner.HasAura(Munitions), "The supplied cannon must consume actual carried munitions");
}

bool TakeAssaultTome(LootPlayer& player, GameObject& chest, bool fullBags = false)
{
    Move(player, chest.GetPosition());
    player.SendLoot(chest.GetGUID(), LOOT_SKINNING);
    if (player.GetLootGUID() != chest.GetGUID())
        return false;
    bool found = false;
    for (auto* loot : {&chest.loot, player.GetPersonalLoot(chest.GetGUID())})
    {
        if (!loot)
            continue;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, ALL_PERMISSION);
        auto const entry = std::find_if(response.Items.begin(), response.Items.end(),
            [](auto const& item) { return item.Loot.ItemID == ChaosTome; });
        if (entry == response.Items.end())
            continue;

        auto const before = player.GetItemCount(ChaosTome);
        WorldPackets::Loot::AutoStoreLootItem request{WorldPacket(CMSG_LOOT_ITEM)};
        request.Loot.emplace_back(loot->GetGUID(), entry->LootListID);
        if (fullBags)
        {
            FillCoinBags(player);
            player.GetSession()->HandleAutostoreLootItemOpcode(request);
            RequireChaos(player.GetItemCount(ChaosTome) == before, "A full backpack must leave the rolled Tome in the chest");
            player.DestroyItemCount(25, player.GetItemCount(25), true);
        }
        player.GetSession()->HandleAutostoreLootItemOpcode(request);
        player.GetSession()->HandleAutostoreLootItemOpcode(request);
        RequireChaos(player.GetItemCount(ChaosTome) == before + 1, "The native storage packet must grant this Tome exactly once");
        found = true;
        break;
    }
    player.GetSession()->DoLootRelease(chest.GetGUID());
    return found;
}

bool CheckAssaultMode(Difficulty mode, size_t index)
{
    uint32 const character = 360850 + 5 * index;
    Map city(0, 320, 0, DIFFICULTY_NONE);
    MapInstanced host(CitadelMap, 320);
    InstanceMap raid(CitadelMap, 320, character * 10 + mode, mode, &host);
    auto* save = sInstanceSaveMgr->AddInstanceSave(CitadelMap, raid.GetInstanceId(), mode, 0, {}, 0, true, true);
    RequireChaos(save, "Missing isolated Assault instance save");
    raid.CreateInstanceData(save);
    auto* script = raid.GetInstanceScript();
    RequireChaos(script, "Missing original Citadel instance script");

    Position const cityHome{-8949.f, -132.f, 83.f};
    LootPlayer runner(KeepSession(city, "Hellfire Assault"), city, character, cityHome);
    LootPlayer ally(KeepSession(city, "Assault raid member"), city, character + 1, cityHome);
    LootPlayer outsider(KeepSession(city, "Assault visitor"), city, character + 2, cityHome);
    LootPlayer saved(KeepSession(city, "Raid member with weekly lock"), city, character + 3, cityHome);
    LootPlayer* players[]{&runner, &ally, &outsider, &saved};
    Group party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(character, 0);
    sGroupMgr->AddGroup(&party);
    auto detach = Trinity::make_unique_ptr_with_deleter(&party, [&players](Group* group)
    {
        for (auto* player : players)
        {
            player->SetGroup(nullptr, 0);
            if (player->GetMapRef().isValid())
                player->GetMapRef().unlink();
            player->GetSession()->SetPlayer(nullptr);
        }
        sGroupMgr->RemoveGroup(group);
    });
    party.ConvertToRaid(false);
    party.SetLootMethod(GROUP_LOOT);
    for (auto* player : players)
    {
        PrepareHighmaul(*player, RACE_HUMAN);
        player->AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(ChaosQuest), nullptr);
        if (player == &outsider)
            continue;
        player->SetGroup(&party, 0);
        Group::MemberSlot slot;
        slot.Guid = player->GetGUID();
        slot.Class = player->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
    }
    RaidVisit visit{raid, city, cityHome, players};

    auto& commander = LoadAssaultActor(raid, runner, MarTak, MarTakSpawn);
    auto& gate = LoadAssaultActor(raid, runner, Gate, GateSpawn);
    Move(runner, commander.GetPosition());
    if (!std::getenv("LEGION_HFC_ASSAULT_UPDATE"))
    {
        RequireChaos(!dynamic_cast<SmartAI*>(commander.AI()) && !dynamic_cast<SmartAI*>(gate.AI()),
            "The original stock templates must lack both encounter AI bindings");
        commander.SetLootRecipient(&runner);
        commander.LowerPlayerDamageReq(commander.GetHealth());
        runner.Kill(&commander, false);
        RequireChaos(AssaultComplete(*script) && gate.IsAlive() && script->GetGuidData(VictoryChest).IsEmpty(),
            "Stock commander death must mark victory with the fortified gate still intact");
        visit.Leave();
        std::cout << "EXPECTED COUNTERFACTUAL commander death credits Hellfire Assault while the real gate is alive" << std::endl;
        return false;
    }

    auto& east = LoadAssaultActor(raid, runner, Cannon, EastCannon);
    auto& west = LoadAssaultActor(raid, runner, Cannon, WestCannon);
    RequireChaos(dynamic_cast<SmartAI*>(east.AI()) && dynamic_cast<SmartAI*>(west.AI()) &&
        dynamic_cast<SmartAI*>(gate.AI()) && dynamic_cast<SmartAI*>(commander.AI()),
        "Both real cannons, the gate, and the commander must run their authored events");
    Move(runner, gate.GetPosition());
    auto* door = runner.FindNearestGameObject(Door, 8.f);
    RequireChaos(door && door->GetDBTableGUIDLow() == DoorSpawn && door->GetGoState() == GO_STATE_READY,
        "The original reinforced door must be closed before a breach");
    Move(runner, commander.GetPosition());
    commander.SetInCombatWith(&runner);
    Visit(ally, raid, east.GetPosition());
    Visit(outsider, raid, east.GetPosition());
    Visit(saved, raid, west.GetPosition());
    auto const previousMode = Difficulties[(index + 1) % Difficulties.size()];
    saved.AddPlayerLootCooldown(MarTak, gate.GetGUIDLow(), TYPE_CREATURE, true, previousMode);
    RequireChaos(script->GetBossState(DATA_HELLFIRE_ASSAULT) == IN_PROGRESS && !AssaultComplete(*script),
        "The actual commander pull must start the encounter without granting victory");
    auto const health = gate.GetHealth();
    runner.DealDamage(&gate, health, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    RequireChaos(gate.GetHealth() == health && !AssaultComplete(*script), "Direct player damage cannot breach the gate");
    {
        LootPet pet(runner, raid);
        pet.*Access(CoinPetOwner{}) = true;
        pet.DealDamage(&gate, health, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        RequireChaos(gate.GetHealth() == health && !AssaultComplete(*script), "A pet cannot substitute for a loaded cannon");
    }
    CollectMunitions(outsider, east, false);
    Move(outsider, east.GetPosition());
    east.AI()->MoveInLineOfSight_Safe(&outsider);
    RequireChaos(outsider.HasAura(Munitions) && !east.GetPower(POWER_ENERGY), "An unrelated visitor cannot fuel the raid's cannon");
    SupplyCannon(runner, east, true);
    TickAssaultActor(east, 28000);
    std::cout << "POINT first magazine health " << gate.GetHealth() << " of " << health
        << " energy " << east.GetPower(POWER_ENERGY) << std::endl;
    RequireChaos(gate.GetHealth() <= health - 4 * (health / 100) && !east.GetPower(POWER_ENERGY) &&
        gate.IsAlive() && !AssaultComplete(*script),
        "A fully loaded cannon must discharge all four rounds without premature victory");

    Position const outside{3750.f, -630.f, 31.f};
    Move(runner, outside);
    Move(ally, outside);
    Move(saved, outside);
    script->Update(6000);
    RequireChaos(gate.GetHealth() == health && !outsider.HasAura(Munitions) && script->GetBossState(DATA_HELLFIRE_ASSAULT) == NOT_STARTED,
        "A wipe must clear carried munitions and reset the real gate even if an unrelated visitor remains");
    TickAssaultActor(commander, 8000);
    RequireChaos(!commander.HasUnitState(UNIT_STATE_EVADE) && !commander.isInCombat(),
        "The original commander must complete his native home movement after the wipe");
    Move(runner, commander.GetPosition());
    Move(ally, east.GetPosition());
    Move(saved, west.GetPosition());
    commander.SetInCombatWith(&runner);
    RequireChaos(script->GetBossState(DATA_HELLFIRE_ASSAULT) == IN_PROGRESS, "The actual commander must admit a fresh attempt");
    uint32 loads = 0;
    for (; gate.IsAlive() && loads < 28; ++loads)
    {
        auto& cannon = loads % 2 ? west : east;
        SupplyCannon(loads % 2 ? ally : runner, cannon);
        TickAssaultActor(cannon, 28000);
    }
    std::cout << "POINT gate breached after " << loads << " authentic magazines" << std::endl;
    RequireChaos(!gate.IsAlive() && AssaultComplete(*script) && script->GetBossState(DATA_HELLFIRE_ASSAULT) == DONE,
        "The actual native final cannon round must breach the real gate and award the encounter");
    auto* chest = raid.GetGameObject(script->GetGuidData(VictoryChest));
    RequireChaos(chest && chest->GetEntry() == Trophies && chest->GetSummonerGUID() == gate.GetGUID(),
        "Exactly the original gate must publish the trophies chest");
    RequireChaos(door->GetGoState() == GO_STATE_ACTIVE, "The original reinforced door must open after the actual breach");
    TickAssaultActor(commander, 6500);
    RequireChaos(!commander.IsAlive() && script->GetGuidData(VictoryChest) == chest->GetGUID() && AssaultComplete(*script),
        "The original retreat cleanup must leave the single earned chest and the recorded victory");
    for (uint32 tick = 0; tick < 30 && chest->getLootState() == GO_NOT_READY; ++tick)
        chest->Update(100);
    RequireChaos(chest->getLootState() == GO_READY, "The native chest must become ready before opening");
    RequireChaos(!TakeAssaultTome(outsider, *chest) && outsider.GetLootGUID().IsEmpty() && chest->getLootState() != GO_ACTIVATED,
        "The visitor cannot open or consume the raid's unopened chest");
    RequireChaos(!TakeAssaultTome(saved, *chest) && saved.IsPlayerLootCooldown(MarTak, TYPE_CREATURE, previousMode) &&
        !saved.IsPlayerLootCooldown(MarTak, TYPE_CREATURE, mode), "An existing weekly receipt on another difficulty must block a second Tome roll");
    bool const runnerWon = TakeAssaultTome(runner, *chest, true);
    bool const allyWon = TakeAssaultTome(ally, *chest, true);
    RequireChaos(runner.IsPlayerLootCooldown(MarTak, TYPE_CREATURE, mode) && ally.IsPlayerLootCooldown(MarTak, TYPE_CREATURE, mode) &&
        !outsider.IsPlayerLootCooldown(MarTak, TYPE_CREATURE, mode), "Only actual raid participants receive this weekly roll");
    visit.Leave();
    std::cout << "PASS Hellfire Assault original pull, siege munitions, cannon delivery, wipe, lethal breach and trophies in mode "
        << unsigned(mode) << ", authentic Tome pickups " << unsigned(runnerWon) + unsigned(allyWon) << std::endl;
    return runnerWon || allyWon;
}

void CheckHellfireAssault()
{
    LoadChaosTomes(false, true);
    if (!std::getenv("LEGION_HFC_ASSAULT_UPDATE"))
    {
        CheckAssaultMode(DIFFICULTY_NORMAL_RAID, 0);
        return;
    }

    bool foundTome = false;
    for (size_t index = 0; index < Difficulties.size(); ++index)
        foundTome = CheckAssaultMode(Difficulties[index], index) || foundTome;
    RequireChaos(foundTome, "At least one eligible player must actually loot a Tome across the four tested modes");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHellfireAssault, false); }
