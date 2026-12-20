#define HFC_CHAOS_TOME_SUPPORT_ONLY
#include "NativeHellfireChaosTomes.cpp"
#undef HFC_CHAOS_TOME_SUPPORT_ONLY

#include "HellfireSocrethar.h"
#include "SpellMgr.h"
#include "Vehicle.h"
#include "../../src/server/scripts/Draenor/HellfireCitadel/hellfire_citadel.h"

namespace
{
using namespace HellfireSocrethar;

bool SocretharWon(InstanceScript& script)
{
    auto const* native = sDungeonEncounterStore.LookupEntry(Encounter);
    RequireChaos(native && native->MapID == MapId, "Missing native Socrethar encounter");
    return script.GetCompletedEncounterMask() & (1u << native->Bit);
}

void Hit(Unit& attacker, Creature& target, uint32 damage)
{
    attacker.DealDamage(&target, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
}

bool Board(LootPlayer& player, Creature& construct)
{
    auto const origin = construct.GetPosition();
    for (unsigned side = 0; side < 8; ++side)
    {
        auto pos = origin;
        auto const angle = float(side) * float(M_PI) / 4.f;
        pos.m_positionX += 4.5f * std::cos(angle);
        pos.m_positionY += 4.5f * std::sin(angle);
        construct.UpdateGroundPositionZ(pos.m_positionX, pos.m_positionY, pos.m_positionZ);
        Move(player, pos);
        if (player.IsWithinLOS(construct.GetPositionX(), construct.GetPositionY(), construct.GetPositionZ()))
            break;
    }
    bool const dispatched = construct.HandleSpellClick(&player);
    for (uint32 tick = 0; tick < 40 && construct.GetVehicleKit()->GetPassenger(0) != &player; ++tick)
    {
        player.Unit::Update(100);
        construct.Unit::Update(100);
    }
    bool const aboard = player.GetVehicle() == construct.GetVehicleKit() && construct.GetVehicleKit()->GetPassenger(0) == &player;
    std::cout << "POINT binding " << player.GetName() << " dispatched " << dispatched << " aboard " << aboard
        << " empty " << construct.GetVehicleKit()->HasEmptySeat(0) << " flag "
        << construct.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) << " aura " << construct.HasAura(ControlSpell)
        << " same phase " << player.InSamePhase(&construct)
        << " seat LOS " << player.IsWithinLOS(construct.GetPositionX(), construct.GetPositionY(), construct.GetPositionZ())
        << " contact " << player.CanContact() << " distance " << player.GetDistance(&construct)
        << " world " << player.IsInWorld() << " " << construct.IsInWorld() << " height " << construct.GetCollisionHeight()
        << " floors " << player.GetPositionZ() << " " << construct.GetPositionZ() << std::endl;
    return aboard;
}

bool TakeSocretharTome(LootPlayer& player, GameObject& chest)
{
    Move(player, chest.GetPosition());
    player.SendLoot(chest.GetGUID(), LOOT_SKINNING);
    if (player.GetLootGUID() != chest.GetGUID())
        return false;
    for (auto* loot : {&chest.loot, player.GetPersonalLoot(chest.GetGUID())})
    {
        if (!loot)
            continue;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, ALL_PERMISSION);
        auto const tome = std::find_if(response.Items.begin(), response.Items.end(),
            [](auto const& item) { return item.Loot.ItemID == ChaosTome; });
        if (tome == response.Items.end())
            continue;

        auto const before = player.GetItemCount(ChaosTome);
        WorldPackets::Loot::AutoStoreLootItem request{WorldPacket(CMSG_LOOT_ITEM)};
        request.Loot.emplace_back(loot->GetGUID(), tome->LootListID);
        FillCoinBags(player);
        player.GetSession()->HandleAutostoreLootItemOpcode(request);
        RequireChaos(player.GetItemCount(ChaosTome) == before, "A full backpack must leave the rolled Tome in the original chest");
        player.DestroyItemCount(25, player.GetItemCount(25), true);
        player.GetSession()->HandleAutostoreLootItemOpcode(request);
        player.GetSession()->HandleAutostoreLootItemOpcode(request);
        RequireChaos(player.GetItemCount(ChaosTome) == before + 1, "The original chest must grant the stored Tome exactly once");
        player.GetSession()->DoLootRelease(chest.GetGUID());
        return true;
    }
    player.GetSession()->DoLootRelease(chest.GetGUID());
    return false;
}

bool CheckSocretharMode(Difficulty mode, size_t index)
{
    uint32 const character = 360950 + 5 * index;
    Map city(0, 320, 0, DIFFICULTY_NONE);
    MapInstanced host(MapId, 320);
    InstanceMap raid(MapId, 320, character * 10 + mode, mode, &host);
    auto* save = sInstanceSaveMgr->AddInstanceSave(MapId, raid.GetInstanceId(), mode, 0, {}, 0, true, true);
    RequireChaos(save, "Missing isolated Socrethar raid save");
    raid.CreateInstanceData(save);
    auto* script = raid.GetInstanceScript();
    RequireChaos(script, "The native Citadel script must load");

    Position const cityHome{-8949.f, -132.f, 83.f};
    LootPlayer pilot(KeepSession(city, "Socrethar pilot"), city, character, cityHome);
    LootPlayer ally(KeepSession(city, "Socrethar raid member"), city, character + 1, cityHome);
    LootPlayer outsider(KeepSession(city, "Socrethar visitor"), city, character + 2, cityHome);
    LootPlayer locked(KeepSession(city, "Socrethar weekly lock"), city, character + 3, cityHome);
    LootPlayer* players[]{&pilot, &ally, &outsider, &locked};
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

    auto const* placement = sObjectMgr->GetCreatureData(ConstructSpawn);
    RequireChaos(placement && placement->mapid == MapId, "Missing native Construct placement");
    auto const room = Location(*placement);
    host.LoadGrid(placement->posX, placement->posY);
    raid.LoadGrid(placement->posX, placement->posY);
    for (auto* player : players)
        Visit(*player, raid, room);
    auto* construct = pilot.FindNearestCreature(Construct, 4.f);
    RequireChaos(construct && construct->GetDBTableGUIDLow() == ConstructSpawn && construct->GetVehicleKit() &&
        construct->GetVehicleKit()->HasEmptySeat(0), "The original Construct must spawn with its original driver seat");
    construct->Update(100);
    if (!std::getenv("LEGION_HFC_SOCRETHAR_UPDATE"))
    {
        construct->SetLootRecipient(&pilot);
        construct->LowerPlayerDamageReq(construct->GetHealth());
        pilot.Kill(construct, false);
        RequireChaos(SocretharWon(*script) && !pilot.FindNearestCreature(Soul, 20.f),
            "The original Construct death must reproduce victory without the Soul");
        visit.Leave();
        std::cout << "EXPECTED COUNTERFACTUAL the stock Construct grants Socrethar victory before any Soul was fought" << std::endl;
        return false;
    }

    RequireChaos(!Board(pilot, *construct) && !SocretharWon(*script), "The hostile Construct cannot be commandeered");
    construct->SetInCombatWith(&pilot);
    RequireChaos(script->GetBossState(DATA_SOCRETHAR_ETERNAL) == IN_PROGRESS, "The real Construct must admit a raid pull");
    auto* northDoor = pilot.FindNearestGameObject(EntranceNorth, 100.f);
    auto* southDoor = pilot.FindNearestGameObject(EntranceSouth, 100.f);
    RequireChaos(northDoor && southDoor && northDoor->GetGoState() == GO_STATE_READY && southDoor->GetGoState() == GO_STATE_READY,
        "Both original room doors must close on the raid pull");
    if (mode == DIFFICULTY_MYTHIC_RAID)
    {
        script->Update(30000);
        for (unsigned tick = 0; tick < 30 && !pilot.FindNearestCreature(Soulstalker, 60.f); ++tick)
            construct->Unit::Update(100);
        auto* stalker = pilot.FindNearestCreature(Soulstalker, 60.f);
        std::cout << "POINT Mythic stalker " << bool(stalker) << " summon " << bool(stalker && stalker->ToTempSummon()) << std::endl;
        RequireChaos(stalker && stalker->ToTempSummon() && stalker->ToTempSummon()->GetSummonerGUID() == construct->GetGUID(),
            "The original Mythic summon must produce the actual Construct-owned Soulstalker");
    }
    auto const homeHealth = construct->GetHealth();
    Hit(outsider, *construct, homeHealth);
    RequireChaos(construct->GetHealth() == homeHealth && script->GetData(HellfireSocrethar::PhaseData) == Bound,
        "A visitor must not eject Socrethar from another raid's Construct");
    Hit(pilot, *construct, homeHealth);
    auto* soul = raid.GetCreature(script->GetGuidData(SoulActor));
    RequireChaos(construct->IsAlive() && soul && soul->GetEntry() == Soul && !SocretharWon(*script) &&
        script->GetGuidData(VictoryChest).IsEmpty(), "Depleting the original Construct must publish the real Soul without victory");
    RequireChaos(!Board(outsider, *construct) && Board(pilot, *construct) && !Board(ally, *construct),
        "The original binding must admit exactly one eligible player into its real seat");
    auto const firstSoul = soul->GetGUID();
    Position outside = room;
    outside.m_positionX += 180.f;
    pilot.ExitVehicle();
    Move(pilot, outside);
    Move(ally, outside);
    Move(locked, outside);
    script->Update(6000);
    RequireChaos(script->GetBossState(DATA_SOCRETHAR_ETERNAL) == NOT_STARTED && script->GetGuidData(SoulActor).IsEmpty() &&
        !SocretharWon(*script), "A visitor must not keep an abandoned phase active");
    construct->Respawn();
    Move(pilot, room);
    Move(ally, room);
    Move(locked, room);
    construct->Update(100);
    construct->SetInCombatWith(&pilot);
    Hit(pilot, *construct, construct->GetHealth());
    soul = raid.GetCreature(script->GetGuidData(SoulActor));
    RequireChaos(soul && soul->GetGUID() != firstSoul && soul->GetHealthPct() == 100.f && Board(pilot, *construct),
        "A fresh genuine pull after the wipe must spawn a different full-health Soul and reopen the seat");

    auto const soulHealth = soul->GetHealth();
    Hit(outsider, *soul, soulHealth);
    RequireChaos(soul->GetHealth() == soulHealth, "A visitor cannot damage the active Soul");
    Hit(ally, *soul, soulHealth / 4);
    RequireChaos(soul->GetHealth() < soulHealth && soul->IsAlive(), "The raid can damage the real exposed Soul");
    auto const wound = soul->GetHealthPct();
    auto const bodyHealth = construct->GetHealth();
    for (unsigned tick = 0; tick < 100; ++tick)
        soul->Update(100);
    RequireChaos(construct->GetHealth() < bodyHealth, "Native Exert Dominance must drain the actual Construct");
    for (unsigned cast = 0; construct->IsAlive() && cast < 25; ++cast)
        soul->CastSpell(construct, ExertDominance, true);
    RequireChaos(!construct->IsAlive() && !pilot.GetVehicle() && !SocretharWon(*script),
        "Real Construct depletion must eject the pilot without granting victory");
    script->Update(100);
    RequireChaos(script->GetData(HellfireSocrethar::PhaseData) == Returning, "The encounter must wait for the real Construct respawn");
    construct->Respawn();
    script->Update(100);
    RequireChaos(construct->IsAlive() && script->GetData(HellfireSocrethar::PhaseData) == Bound && !Board(pilot, *construct),
        "Repossessing the Construct must restore the hostile fight and close the seat");
    Hit(ally, *construct, construct->GetHealth());
    soul = raid.GetCreature(script->GetGuidData(SoulActor));
    RequireChaos(soul && std::abs(soul->GetHealthPct() - wound) < 1.f && Board(pilot, *construct),
        "Re-exposure must preserve the Soul's damage and permit the real seat again");

    script->Update(12000);
    RequireChaos(soul->HasAura(FelBarrier), "The actual Dominator wave must protect the exposed Soul");
    auto const previous = Difficulties[(index + 1) % Difficulties.size()];
    locked.AddPlayerLootCooldown(Construct, construct->GetGUIDLow(), TYPE_CREATURE, true, previous);
    auto const protectedHealth = soul->GetHealth();
    Hit(ally, *soul, protectedHealth);
    RequireChaos(soul->IsAlive() && soul->GetHealth() == protectedHealth && !SocretharWon(*script),
        "A live Dominator must prevent advancement through its real barrier");
    auto* dominator = pilot.FindNearestCreature(Dominator, 90.f);
    RequireChaos(dominator && dominator->ToTempSummon() && dominator->ToTempSummon()->GetSummonerGUID() == construct->GetGUID(),
        "The exposed-encounter wave must contain its actual living Dominator");
    Hit(ally, *dominator, dominator->GetHealth());
    RequireChaos(!dominator->IsAlive() && !soul->HasAura(FelBarrier), "Defeating the Dominator must remove only its real barrier");
    script->Update(18000);
    auto* ghost = pilot.FindNearestCreature(HauntingSoul, 90.f);
    RequireChaos(ghost && ghost->ToTempSummon() && ghost->ToTempSummon()->GetSummonerGUID() == construct->GetGUID(),
        "The original Soul wave must publish its living Haunting Souls in the room");
    script->Update(15000);
    auto* shadowcaller = pilot.FindNearestCreature(Shadowcaller, 90.f);
    RequireChaos(shadowcaller && shadowcaller->ToTempSummon() && shadowcaller->ToTempSummon()->GetSummonerGUID() == construct->GetGUID(),
        "The original caster wave must publish its living Shadowcaller in the room");
    {
        LootPet pet(ally, raid);
        pet.*Access(CoinPetOwner{}) = true;
        Hit(pet, *soul, soul->GetHealth());
    }
    auto* chest = raid.GetGameObject(script->GetGuidData(VictoryChest));
    RequireChaos(soul->isDead() && SocretharWon(*script) && script->GetBossState(DATA_SOCRETHAR_ETERNAL) == DONE &&
        !pilot.GetVehicle() && chest && chest->GetEntry() == Trophies && chest->GetSummonerGUID() == soul->GetGUID(),
        "The actual Soul's death must credit the raid, restore the pilot and publish the single original chest");
    RequireChaos(northDoor->GetGoState() == GO_STATE_ACTIVE && southDoor->GetGoState() == GO_STATE_ACTIVE,
        "The original room doors must reopen after the real Soul falls");
    for (unsigned tick = 0; tick < 30 && chest->getLootState() == GO_NOT_READY; ++tick)
        chest->Update(100);
    RequireChaos(chest->getLootState() == GO_READY, "The original trophies must become ready");
    RequireChaos(!TakeSocretharTome(outsider, *chest) && outsider.GetLootGUID().IsEmpty() && chest->getLootState() != GO_ACTIVATED,
        "An unrelated visitor must not open the original chest");
    RequireChaos(!TakeSocretharTome(locked, *chest) && locked.IsPlayerLootCooldown(Construct, TYPE_CREATURE, previous) &&
        !locked.IsPlayerLootCooldown(Construct, TYPE_CREATURE, mode), "An existing weekly receipt on another mode must prevent a new Tome roll");
    bool const pilotWon = TakeSocretharTome(pilot, *chest);
    bool const allyWon = TakeSocretharTome(ally, *chest);
    RequireChaos(pilot.IsPlayerLootCooldown(Construct, TYPE_CREATURE, mode) && ally.IsPlayerLootCooldown(Construct, TYPE_CREATURE, mode) &&
        !outsider.IsPlayerLootCooldown(Construct, TYPE_CREATURE, mode), "Only eligible participants must receive a weekly receipt");
    visit.Leave();
    std::cout << "PASS Socrethar actual Construct, native driver seat, wipe, Exert Dominance, preserved Soul, barrier, pet death and Tome chest in mode "
        << unsigned(mode) << ", authentic Tome pickups " << unsigned(pilotWon) + unsigned(allyWon) << std::endl;
    return pilotWon || allyWon;
}

void CheckSocrethar()
{
    LoadChaosTomes(false, false, true);
    if (!std::getenv("LEGION_HFC_SOCRETHAR_UPDATE"))
    {
        CheckSocretharMode(DIFFICULTY_NORMAL_RAID, 0);
        return;
    }
    bool foundTome = false;
    for (size_t index = 0; index < Difficulties.size(); ++index)
        foundTome = CheckSocretharMode(Difficulties[index], index) || foundTome;
    RequireChaos(foundTome, "At least one eligible raid member must actually store their Tome");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSocrethar, false); }
