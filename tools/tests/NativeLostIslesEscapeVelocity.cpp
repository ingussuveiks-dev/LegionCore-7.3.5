#define LOST_ISLES_LUMBER_YARD_SUPPORT_ONLY
#include "NativeLostIslesLumberYardLoot.cpp"
#undef LOST_ISLES_LUMBER_YARD_SUPPORT_ONLY

#include "SpellPackets.h"

namespace
{
constexpr uint32 EscapeVelocity = 25214, RocketItem = 52561, Captive = 39456, RocketAura = 73948;
constexpr uint32 CageSpawns[] = {242919, 242926, 242929, 242930, 242932, 242934, 242935, 242936};

void ClickCage(LootPlayer& player, Creature& captive)
{
    VisitMulgore(player, captive);
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = captive.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    Advance(player, 200);
}

void CheckEscapeVelocity()
{
    LoadLumberYardLoot(true);
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& hobart = *Spawn(map, 38120, 242892);
    LootPlayer player(KeepSession(map, "Lost Isles Escape Velocity"), map, 361410, hobart.GetPosition());
    PrepareGoblin(player);
    player.SetRewardedQuest(25184);
    player.SetRewardedQuest(25213);
    auto& first = *Spawn(map, Captive, CageSpawns[0]);
    ClickCage(player, first);
    Require(first.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) && !first.HasAura(RocketAura),
        "Clicking a real cage before acceptance must leave it available");
    VisitMulgore(player, hobart);
    Accept(player, hobart, EscapeVelocity);
    Require(player.GetQuestStatus(EscapeVelocity) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(RocketItem, 1),
        "Hobart must start the original quest and provide the real rocket item");

    for (uint32 i = 0; i < std::size(CageSpawns); ++i)
    {
        auto& prisoner = *Spawn(map, Captive, CageSpawns[i]);
        ClickCage(player, prisoner);
        Require(player.GetQuestObjectiveData(EscapeVelocity, Captive) == int32(i + 1) &&
            prisoner.HasAura(RocketAura) && !prisoner.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK),
            "The original cage click must start the rocket and credit the matching captive");
        if (i == 0)
        {
            ClickCage(player, prisoner);
            Require(player.GetQuestObjectiveData(EscapeVelocity, Captive) == 1, "Repeated click must not credit the same cage");
        }
    }

    ObjectGuid const firstGuid = first.GetGUID();
    float const originalZ = first.GetPositionZ();
    for (uint32 elapsed = 0; elapsed < 60000; elapsed += 100)
    {
        player.Unit::Update(100);
        auto* flying = map.GetCreature(firstGuid);
        if (!flying || flying->IsDespawn())
            break;
        flying->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
        if (elapsed == 9000)
        {
            Require(map.GetCreature(firstGuid) && flying->GetPositionZ() > originalZ + 10.f,
                "The first real cage must rise vertically after its rocket ignition");
            std::cout << "POINT Captive launch height after 9 seconds " << flying->GetPositionZ() - originalZ << std::endl;
        }
    }
    auto* departed = map.GetCreature(firstGuid);
    Require(departed && departed->IsDespawn() && !departed->IsAlive() && !departed->HasAura(RocketAura),
        "The original static cage must become an inactive spawn at the end of its genuine launch");
    VisitMulgore(player, hobart);
    Reward(player, hobart, EscapeVelocity);
    Require(player.GetQuestRewardStatus(EscapeVelocity), "Hobart must reward all eight original captive launches");
    departed->Respawn(true, 0);
    departed->Respawn();
    departed->Update(2000);
    Require(departed->IsAlive() && !departed->IsDespawn() && departed->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK),
        "The static cage's native respawn must restore ordinary interaction");
    ClickCage(player, *departed);
    Require(!departed->HasAura(RocketAura) && departed->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK),
        "A visitor who already earned the reward must leave the respawn available");
    std::cout << "PASS Escape Velocity original starting item, eight cage interactions, launch, cleanup and Hobart reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckEscapeVelocity, false); }
