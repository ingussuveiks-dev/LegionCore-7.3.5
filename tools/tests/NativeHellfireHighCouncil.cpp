#define HFC_CHAOS_TOME_SUPPORT_ONLY
#include "NativeHellfireChaosTomes.cpp"
#undef HFC_CHAOS_TOME_SUPPORT_ONLY

#include "HellfireHighCouncil.h"
#include "SmartAI.h"

namespace
{
using namespace HellfireHighCouncil;

bool EncounterComplete(InstanceMap& raid)
{
    auto const* native = sDungeonEncounterStore.LookupEntry(Encounter);
    RequireChaos(native && native->MapID == CitadelMap, "The original High Council encounter must exist");
    return (raid.GetInstanceScript()->GetCompletedEncounterMask() & (1u << native->Bit)) != 0;
}

Creature& LoadGurtogg(InstanceMap& raid, LootPlayer& observer)
{
    auto const* location = sObjectMgr->GetCreatureData(GurtoggSpawn);
    RequireChaos(location && location->mapid == CitadelMap, "Missing native Gurtogg placement");
    raid.LoadGrid(location->posX, location->posY);
    Visit(observer, raid, Location(*location));
    auto* gurtogg = observer.FindNearestCreature(Gurtogg, 10.f);
    RequireChaos(gurtogg && gurtogg->IsAlive() && gurtogg->GetDBTableGUIDLow() == GurtoggSpawn, "The real Gurtogg must spawn in the encounter");
    return *gurtogg;
}

std::pair<Creature*, Creature*> FindCouncilSummons(Creature& gurtogg)
{
    RequireChaos(gurtogg.IsAIEnabled && dynamic_cast<SmartAI*>(gurtogg.AI()), "The original Gurtogg must run its loaded SmartAI");
    for (uint32 tick = 0; tick < 10; ++tick)
    {
        gurtogg.AI()->UpdateAI(100);
        auto* dia = gurtogg.FindNearestCreature(Dia, 30.f);
        auto* blade = gurtogg.FindNearestCreature(Jubeithos, 30.f);
        if (dia && blade)
            return {dia, blade};
    }
    auto const* native = sObjectMgr->GetSummonGroup(Gurtogg, SUMMONER_TYPE_CREATURE, 0);
    std::cout << "POINT Gurtogg SmartAI boss " << gurtogg.GetBossId() << " in combat " << gurtogg.isInCombat()
        << " native summon group size " << (native ? native->size() : 0) << std::endl;
    return {};
}

void KillMember(LootPlayer& leader, InstanceMap& raid, Creature& boss, bool petKill)
{
    RequireChaos(boss.IsAlive(), "Expected a living councilor");
    boss.SetLootRecipient(&leader);
    boss.LowerPlayerDamageReq(boss.GetHealth());
    if (petKill)
    {
        LootPet pet(leader, raid);
        pet.*Access(CoinPetOwner{}) = true;
        RequireChaos(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &leader, "Missing pet owner");
        pet.Kill(&boss, false);
    }
    else
        leader.Kill(&boss, false);
    RequireChaos(!boss.IsAlive(), "The native kill must leave the actual corpse");
}

void CheckCouncilBaseline()
{
    constexpr Difficulty mode = DIFFICULTY_NORMAL_RAID;
    Map city(0, 320, 0, DIFFICULTY_NONE);
    MapInstanced host(CitadelMap, 320);
    InstanceMap raid(CitadelMap, 320, 3606750 + mode, mode, &host);
    auto* save = sInstanceSaveMgr->AddInstanceSave(CitadelMap, raid.GetInstanceId(), mode, 0, {}, 0, true, true);
    RequireChaos(save, "Missing isolated baseline instance");
    raid.CreateInstanceData(save);
    RequireChaos(raid.GetInstanceScript(), "Missing High Council script");
    Position const cityHome{-8949.f, -132.f, 83.f};
    LootPlayer leader(KeepSession(city, "Council baseline"), city, 360675, cityHome);
    PrepareHighmaul(leader, RACE_HUMAN);
    leader.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(ChaosQuest), nullptr);
    LootPlayer* players[]{&leader};
    RaidVisit visit{raid, city, cityHome, players};
    auto& gurtogg = LoadGurtogg(raid, leader);
    auto [dia, blade] = FindCouncilSummons(gurtogg);
    RequireChaos(dia && blade && gurtogg.GetBossId() == 4, "Stock SmartAI must summon both living councilors");
    KillMember(leader, raid, gurtogg, false);
    RequireChaos(EncounterComplete(raid) && dia->IsAlive() && blade->IsAlive() && !ContainsQuestLoot(leader, gurtogg, ChaosTome),
        "Stock Gurtogg death should mark the entire encounter prematurely and leave no Tome");
    visit.Leave();
    if (leader.GetMapRef().isValid())
        leader.GetMapRef().unlink();
    leader.GetSession()->SetPlayer(nullptr);
    std::cout << "EXPECTED COUNTERFACTUAL Gurtogg's first death completes the stock Council with both other councilors alive" << std::endl;
}

bool CheckCouncilOrder(std::array<uint32, 3> const& order, size_t index)
{
    Difficulty const mode = Difficulties[index % Difficulties.size()];
    uint32 const character = 360680 + 4 * index;
    Map city(0, 320, 0, DIFFICULTY_NONE);
    MapInstanced host(CitadelMap, 320);
    InstanceMap raid(CitadelMap, 320, character * 10 + mode, mode, &host);
    auto* save = sInstanceSaveMgr->AddInstanceSave(CitadelMap, raid.GetInstanceId(), mode, 0, {}, 0, true, true);
    RequireChaos(save, "Missing isolated Council instance");
    raid.CreateInstanceData(save);
    auto* council = raid.GetInstanceScript();
    RequireChaos(council && raid.GetLootDifficulty() == mode, "Missing native High Council raid mode or script");
    Position const cityHome{-8949.f, -132.f, 83.f};
    LootPlayer leader(KeepSession(city, "Council leader"), city, character, cityHome);
    LootPlayer member(KeepSession(city, "Council group member"), city, character + 1, cityHome);
    LootPlayer outsider(KeepSession(city, "Council outsider"), city, character + 2, cityHome);
    LootPlayer* players[]{&leader, &member, &outsider};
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
    party.SetLootMethod(index % 2 ? GROUP_LOOT : PERSONAL_LOOT);
    for (auto* player : players)
    {
        PrepareHighmaul(*player, index % 2 ? RACE_ORC : RACE_HUMAN);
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
    auto& gurtogg = LoadGurtogg(raid, leader);
    Visit(member, raid, gurtogg.GetPosition());
    Visit(outsider, raid, gurtogg.GetPosition());
    auto [dia, blade] = FindCouncilSummons(gurtogg);
    RequireChaos(dia && blade && gurtogg.GetBossId() == 0, "Controller must use the original two spawned councilors and instance state");
    for (auto* summon : {dia, blade})
        RequireChaos(summon->ToTempSummon() && summon->ToTempSummon()->GetSummonerGUID() == gurtogg.GetGUID(),
            "The original summon group must belong to this Gurtogg");
    Position const doorway{3734.06f, -338.611f, 55.651f};
    raid.LoadGrid(doorway.GetPositionX(), doorway.GetPositionY());
    Move(leader, doorway);
    auto* door = leader.FindNearestGameObject(Entrance, 10.f);
    RequireChaos(door && door->GetDBTableGUIDLow() == 145635 && door->GetGoState() == GO_STATE_ACTIVE,
        "The real room entrance must be open before a pull");
    Move(leader, gurtogg.GetPosition());
    gurtogg.SetInCombatWith(&leader);
    RequireChaos(door->GetGoState() == GO_STATE_READY, "Actual combat must close the room entrance");

    if (index == 0)
    {
        auto* foreign = leader.SummonCreature(Jubeithos, leader.GetPosition(), TEMPSUMMON_MANUAL_DESPAWN);
        RequireChaos(foreign, "Missing foreign copy for the councilor identity guard");
        KillMember(leader, raid, *foreign, false);
        RequireChaos(!EncounterComplete(raid) && !ContainsQuestLoot(leader, *foreign, ChaosTome) &&
            !leader.IsPlayerLootCooldown(Controller, TYPE_CREATURE, mode), "A foreign councilor copy must not count");
        foreign->DespawnOrUnsummon();

        auto const oldDia = dia->GetGUID(), oldBlade = blade->GetGUID();
        KillMember(leader, raid, gurtogg, false);
        RequireChaos(door->GetGoState() == GO_STATE_READY && !EncounterComplete(raid),
            "An early death of the summoner must leave the room closed");
        leader.CombatStop();
        dia->AI()->EnterEvadeMode();
        blade->AI()->EnterEvadeMode();
        council->Update(1100);
        RequireChaos(door->GetGoState() == GO_STATE_ACTIVE && !EncounterComplete(raid),
            "A real evade after Gurtogg dies must reopen the room and clear the incomplete attempt");
        raid.RemoveAllObjectsInRemoveList();
        uint32 const updateStep = std::max(1000u, sWorld->getIntConfig(CONFIG_INTERVAL_OBJECT_UPDATE) + 1);
        for (auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(8);
            !gurtogg.IsAlive() && std::chrono::steady_clock::now() < deadline;)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            GameTime::UpdateGameTimers();
            gurtogg.Update(updateStep);
        }
        if (!gurtogg.IsAlive())
            std::cerr << "Gurtogg respawn " << gurtogg.GetRespawnTime() << " now " << GameTime::GetGameTime()
                << " update interval " << updateStep << " update pending " << gurtogg.m_isUpdate.load()
                << " AI permits respawn " << (gurtogg.AI() && gurtogg.AI()->CanRespawn()) << std::endl;
        RequireChaos(gurtogg.IsAlive(), "The real Gurtogg must respawn after the encounter evades");
        std::tie(dia, blade) = FindCouncilSummons(gurtogg);
        RequireChaos(dia && blade && dia->GetGUID() != oldDia && blade->GetGUID() != oldBlade,
            "The reset must replace the two original summons");
        gurtogg.SetInCombatWith(&leader);
        RequireChaos(door->GetGoState() == GO_STATE_READY, "The fresh pull must close the room again");
    }

    Creature* final = nullptr;
    for (size_t step = 0; step < order.size(); ++step)
    {
        auto* boss = order[step] == Gurtogg ? &gurtogg : order[step] == Dia ? dia : blade;
        bool const last = step == order.size() - 1;
        KillMember(leader, raid, *boss, last && index % 2);
        RequireChaos(EncounterComplete(raid) == last, "Only the third real death may record the encounter");
        auto const* binding = leader.GetBoundInstance(CitadelMap, mode);
        RequireChaos((binding && binding->perm) == (last && mode != DIFFICULTY_LFR_RAID),
            "Native permanent raid binding must follow the actual third death outside Raid Finder");
        RequireChaos(door->GetGoState() == (last ? GO_STATE_ACTIVE : GO_STATE_READY),
            "The Council entrance must reopen only after the actual fight");
        RequireChaos(!ContainsQuestLoot(outsider, *boss, ChaosTome) && !outsider.IsPlayerLootCooldown(Controller, TYPE_CREATURE, mode),
            "The outsider must not share the quest roll");
        for (auto* eligible : {&leader, &member})
        {
            RequireChaos(eligible->IsPlayerLootCooldown(Controller, TYPE_CREATURE, mode) == last,
                "Only the final member may consume the Council weekly receipt");
            if (!last)
                RequireChaos(!ContainsQuestLoot(*eligible, *boss, ChaosTome), "An early corpse must not offer a Tome");
        }
        if (last)
            final = boss;
    }
    RequireChaos(final && council->GetGuidData(VictorySource) == final->GetGUID(), "The credited corpse must be the actual third councilor");
    bool const leaderLoot = ContainsQuestLoot(leader, *final, ChaosTome, true);
    bool const memberLoot = ContainsQuestLoot(member, *final, ChaosTome, true);
    RequireChaos(leader.GetItemCount(ChaosTome) == uint32(leaderLoot) && member.GetItemCount(ChaosTome) == uint32(memberLoot),
        "The Tome must be collected once through the real corpse");
    visit.Leave();
    if (index == 0)
    {
        constexpr auto repeatMode = DIFFICULTY_HEROIC_RAID;
        InstanceMap repeat(CitadelMap, 320, character * 10 + repeatMode, repeatMode, &host);
        auto* repeatSave = sInstanceSaveMgr->AddInstanceSave(CitadelMap, repeat.GetInstanceId(), repeatMode, 0, {}, 0, true, true);
        RequireChaos(repeatSave, "Missing separate heroic instance");
        repeat.CreateInstanceData(repeatSave);
        RaidVisit nextVisit{repeat, city, cityHome, players};
        auto& nextGurtogg = LoadGurtogg(repeat, leader);
        Visit(member, repeat, nextGurtogg.GetPosition());
        auto const [nextDia, nextBlade] = FindCouncilSummons(nextGurtogg);
        RequireChaos(nextDia && nextBlade, "Missing original Council in heroic mode");
        for (auto* boss : {&nextGurtogg, nextDia, nextBlade})
            KillMember(leader, repeat, *boss, false);
        RequireChaos(EncounterComplete(repeat) && !ContainsQuestLoot(leader, *nextBlade, ChaosTome) &&
            !ContainsQuestLoot(member, *nextBlade, ChaosTome) && !leader.IsPlayerLootCooldown(Controller, TYPE_CREATURE, repeatMode) &&
            leader.IsPlayerLootCooldown(Controller, TYPE_CREATURE, mode), "A different raid difficulty must not generate a second weekly Council Tome roll");
        nextVisit.Leave();
        std::cout << "PASS Council foreign copy, evade after Gurtogg dies, fresh full attempt, and cross-difficulty weekly lock" << std::endl;
    }
    std::cout << "PASS Council three authentic deaths " << order[0] << ' ' << order[1] << ' ' << order[2]
        << " and final quest loot in mode " << unsigned(mode) << std::endl;
    return leaderLoot || memberLoot;
}

void CheckHighCouncil()
{
    LoadChaosTomes(true);
    if (!std::getenv("LEGION_HFC_COUNCIL_UPDATE"))
    {
        CheckCouncilBaseline();
        return;
    }
    auto order = Members;
    std::sort(order.begin(), order.end());
    bool foundTome = false;
    size_t index = 0;
    do
        foundTome = CheckCouncilOrder(order, index++) || foundTome;
    while (std::next_permutation(order.begin(), order.end()));
    RequireChaos(index == 6 && foundTome, "All six orders must run and produce real, eligible quest loot");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHighCouncil, false); }
