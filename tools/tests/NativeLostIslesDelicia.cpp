#define LOST_ISLES_SOULSTONE_SUPPORT_ONLY
#include "NativeLostIslesSoulstone.cpp"
#undef LOST_ISLES_SOULSTONE_SUPPORT_ONLY

namespace
{
constexpr uint32 Delicia = 39195;

struct Encounter
{
    uint32 Boss;
    uint32 Companion;
};

constexpr Encounter MinePairs[] = {{242607, 242608}, {242657, 242656}};

void HitCreature(Unit& attacker, Creature& target, uint32 damage)
{
    attacker.DealDamage(&target, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
}

void CheckDelicia()
{
    LoadKeysAndCola(LostIslesFixture::Soulstone);
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    auto& assistant = *Spawn(map, 38124, 242591);
    LootPlayer player(KeepSession(map, "Lost Isles Blastshadow encounter"), map, 361410, assistant.GetPosition());
    PrepareQuestVisitor(player);
    auto& greely = FindGreely(player, map);
    VisitMulgore(player, greely);
    Accept(player, greely, SoulstoneQuest);
    Require(player.IsActiveQuest(SoulstoneQuest), "The original personal Greely must offer the soulstone quest");

    bool const companionFirst = std::getenv("LEGION_LOST_ISLES_DELICIA_COMPANION_FIRST");
    bool const singleBlow = std::getenv("LEGION_LOST_ISLES_DELICIA_ONE_HIT");
    auto const& pair = MinePairs[companionFirst ? 1 : 0];
    auto const& other = MinePairs[companionFirst ? 0 : 1];
    auto& boss = *Spawn(map, Blastshadow, pair.Boss);
    auto& companion = *Spawn(map, Delicia, pair.Companion);
    auto& otherBoss = *Spawn(map, Blastshadow, other.Boss);
    auto& otherCompanion = *Spawn(map, Delicia, other.Companion);
    auto& first = companionFirst ? companion : boss;
    auto& follower = companionFirst ? boss : companion;
    VisitMulgore(player, first);
    Require(player.IsValidAttackTarget(&boss) && player.IsValidAttackTarget(&companion),
        "Both actors of the original encounter must be valid hostile targets");

    bool joined = false;
    if (!singleBlow)
    {
        first.AI()->AttackStart(&player);
        HitCreature(player, first, 1);
        joined = follower.getVictim() == &player;
        std::cout << "POINT Blastshadow and Delicia combat boss=" << (boss.getVictim() == &player)
            << " companion=" << (companion.getVictim() == &player) << std::endl;
        Require(first.IsAlive() && first.getVictim() == &player, "The selected actor must enter combat through its actual AI");
        Require(!otherBoss.isInCombat() && !otherCompanion.isInCombat(), "Engaging one pair must leave the other pair alone");
    }

    uint32 companionCorpseExpiry = 0;
    if (companionFirst)
    {
        LootMaterial(player, map, {Delicia, pair.Companion, SoulstoneItem, 1}, 1);
        Require(companion.getDeathState() == CORPSE && boss.IsAlive(),
            "Killing and looting Delicia first must leave Blastshadow alive");
        companionCorpseExpiry = companion.GetRemoveCorpseDelay();
        VisitMulgore(player, boss);
        UseSoulstone(player, boss);
        Require(player.GetItemCount(SoulstoneItem) == 1 && player.GetQuestStatus(SoulstoneQuest) == QUEST_STATUS_INCOMPLETE,
            "Looting Delicia's original soulstone must still require the death of Blastshadow");
    }

    SoulstonePet pet(player, map);
    KillBlastshadow(player, boss, companionFirst ? static_cast<Unit&>(player) : pet);
    std::cout << "POINT Delicia after native boss death state=" << companion.getDeathState() << std::endl;
    Require(otherBoss.IsAlive() && otherCompanion.IsAlive(), "The other placed encounter must not be killed");
    if (std::getenv("LEGION_LOST_ISLES_DELICIA_BASELINE"))
    {
        Require(!joined && companion.IsAlive(), "The unmodified encounter must reproduce the independent live companion");
        std::cout << "EXPECTED COUNTERFACTUAL Delicia does not join Blastshadow or die with him" << std::endl;
        return;
    }

    Require((singleBlow || joined) && companion.getDeathState() == CORPSE && companion.IsInWorld(),
        "The correct pair must share combat and leave both corpses after Blastshadow dies");
    if (companionFirst)
        Require(companion.GetRemoveCorpseDelay() == companionCorpseExpiry, "Blastshadow's death must leave the already dead Delicia corpse in place");
    else
        Require(!companion.hasLootRecipient(), "The boss's death must not assign an undamaged Delicia a player tap");
    if (!companionFirst)
        TakeSoulstone(player, map, 101762);
    VisitMulgore(player, boss);
    UseSoulstone(player, boss);
    Require(player.GetQuestStatus(SoulstoneQuest) == QUEST_STATUS_COMPLETE && !player.GetItemCount(SoulstoneItem),
        "The quest must still require spending the actual soulstone on Blastshadow's corpse");
    VisitMulgore(player, greely);
    Reward(player, greely, SoulstoneQuest);
    Require(player.GetQuestRewardStatus(SoulstoneQuest), "Greely must receive the genuine soulstone quest");
    std::cout << "PASS exact combat pair, " << (companionFirst ? "player" : "pet")
        << " final blow, paired corpse and original soulstone turn-in" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDelicia, false); }
