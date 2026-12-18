#define DAMPLIGHT_VISION_NATIVE_SUPPORT_ONLY
#include "NativeDamplightVision.cpp"

namespace
{
constexpr uint32 RundownQuest = 25221;
constexpr uint32 Spear = 54466;
constexpr uint32 ThrowSpear = 75342;
constexpr uint32 FleeingAttacker = 40174;
constexpr uint32 SeahorseMount = 75207;

void MoveBeside(LootPlayer& player, Creature const& creature)
{
    Position beside = creature.GetPosition();
    beside.m_positionZ += 1.f;
    Move(player, beside);
    RefreshZone(player);
}

void ThrowHuntingSpear(LootPlayer& player, Unit* target)
{
    auto* item = player.GetItemByEntry(Spear);
    Require(item, "Toshe did not put the native hunting spear in the player's bags");
    auto const* spell = sSpellMgr->GetSpellInfo(ThrowSpear);
    player.RemoveSpellCooldown(ThrowSpear);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(spell);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.itemGUID = item->GetGUID();
    use.Cast.SpellID = ThrowSpear;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(0, ThrowSpear, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    if (target)
    {
        use.Cast.Target.Flags = TARGET_FLAG_UNIT;
        use.Cast.Target.Unit = target->GetGUID();
    }
    player.GetSession()->HandleUseItemOpcode(use);
    for (uint32 elapsed = 0; elapsed < 1700; elapsed += 100)
        player.Unit::Update(100);
}

void CheckRundown()
{
    LoadDamplight(true, true);
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto& toshe = Actor(map, 39877, 161904);
    LootPlayer player(KeepSession(map, "Vashj'ir Rundown"), map, 6601991, toshe.GetPosition());
    PrepareVisitor(player, std::getenv("LEGION_DAMPLIGHT_HORDE") ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(80);
    player.SetSkill(SKILL_RIDING, 3, 225, 225);
    player.SetClientControl(&player, true);
    player.SetRewardedQuest(25164);
    Accept(player, toshe, RundownQuest);
    Require(player.IsActiveQuest(RundownQuest) && player.HasItemCount(Spear), "Toshe did not start native Rundown after the defense");

    auto& attacker = Actor(map, FleeingAttacker, 160636);
    MoveBeside(player, attacker);
    player.SetInWater(true);
    player.SetSwim(true);
    player.CastSpell(&player, SeahorseMount, true);
    std::cout << "POINT seahorse " << player.GetAreaId() << ' ' << player.GetSkillValue(SKILL_RIDING)
        << ' ' << bool(player.GetMountCapability(232)) << ' ' << player.HasAura(SeahorseMount) << ' ' << player.IsMounted() << '\n';
    Require(player.HasAura(SeahorseMount) && player.IsMounted(), "The native Vashj'ir Seahorse did not mount in the trench");
    auto const health = attacker.GetHealth();
    ThrowHuntingSpear(player, nullptr);
    std::cout << "POINT untargeted spear health=" << attacker.GetHealth() << '/' << health
        << " objective=" << player.GetQuestObjectiveData(RundownQuest, FleeingAttacker) << " mounted=" << player.IsMounted() << '\n';
    if (!std::getenv("LEGION_VASHJIR_RUNDOWN_MIGRATION"))
    {
        auto placements = WorldDatabase.Query("SELECT COUNT(*) FROM creature WHERE map=0 AND id=40174");
        auto receivers = WorldDatabase.Query("SELECT COUNT(*) FROM creature WHERE map=0 AND id=39877");
        Require(placements && placements->Fetch()[0].GetUInt32() == 10 && receivers && receivers->Fetch()[0].GetUInt32() == 1,
            "The baseline needs ten native fleeing stalkers and the cave-only questgiver");
        Require(attacker.IsAlive() && attacker.GetHealth() == health && player.IsMounted(),
            "The original spear must reproduce the denied native no-target use while mounted");
        ThrowHuntingSpear(player, &attacker);
        std::cout << "POINT explicit spear health=" << attacker.GetHealth() << '/' << health
            << " objective=" << player.GetQuestObjectiveData(RundownQuest, FleeingAttacker) << '\n';
        std::cout << "EXPECTED COUNTERFACTUAL original no-target use failed, only ten fleeing stalkers were placed, and Toshe had no coastal receiver\n";
    }
    else if (std::getenv("LEGION_VASHJIR_RUNDOWN_PARTIAL"))
    {
        auto placements = WorldDatabase.Query("SELECT COUNT(*) FROM creature WHERE map=0 AND id=40174");
        auto receivers = WorldDatabase.Query("SELECT COUNT(*) FROM creature WHERE map=0 AND id=39877");
        Require(attacker.GetHealth() < health && placements && placements->Fetch()[0].GetUInt32() == 12 &&
            receivers && receivers->Fetch()[0].GetUInt32() == 1, "The deployed partial migration no longer matches the original readback");
        std::cout << "EXPECTED COUNTERFACTUAL the deployed spell worked, but GUID collisions left twelve stalkers and no coastal receiver\n";
    }
    else
    {
        Require(attacker.GetHealth() < health && player.IsMounted(), "The native spear did not hit a nearby fleeing stalker while mounted");
        auto placements = WorldDatabase.Query("SELECT guid,areaId FROM creature WHERE map=0 AND id=40174 ORDER BY guid");
        Require(placements && placements->GetRowCount() == 28, "The pursuit does not have the full restored group of twenty-eight stalkers");
        auto coast = WorldDatabase.Query("SELECT guid FROM creature WHERE map=0 AND id=39877 AND areaId=5008 AND ABS(position_x+5825.9)<0.05 AND ABS(position_y-4097.08)<0.05");
        Require(coast && coast->GetRowCount() == 1, "The original coastal Toshe placement must be present exactly once");
        auto& receiver = Actor(map, 39877, coast->Fetch()[0].GetUInt64());
        auto const& returnPoint = receiver.GetPosition();
        std::cout << "POINT return " << map.GetZoneId(returnPoint.GetPositionX(), returnPoint.GetPositionY(), returnPoint.GetPositionZ())
            << ' ' << map.GetAreaId(returnPoint.GetPositionX(), returnPoint.GetPositionY(), returnPoint.GetPositionZ()) << '\n';
        std::vector<Creature*> targets;
        do
        {
            auto& target = Actor(map, FleeingAttacker, placements->Fetch()[0].GetUInt64());
            auto const& pos = target.GetPosition();
            uint32 const zone = map.GetZoneId(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ());
            uint32 const area = map.GetAreaId(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ());
            auto const liquid = map.getLiquidStatus(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), MAP_ALL_LIQUIDS);
            std::cout << "POINT spawn " << target.GetDBTableGUIDLow() << ' ' << zone << ' ' << area << ' ' << liquid << '\n';
            if (target.GetDBTableGUIDLow() >= 240130)
                Require(zone == 5144 && area == placements->Fetch()[1].GetUInt32() && (liquid & LIQUID_MAP_UNDER_WATER),
                    "A restored stalker did not publish at its recorded underwater area");
            targets.push_back(&target);
        } while (placements->NextRow());

        auto& mover = *targets[25];
        auto const spawn = mover.GetPosition();
        for (uint32 elapsed = 0; elapsed < 6000; elapsed += 100)
        {
            mover.Update(100);
            map.MoveAllCreaturesInMoveList();
        }
        Require(mover.GetExactDist(&spawn) > 0.1f, "The restored stalker's native movement did not start");

        auto& petTarget = *targets.back();
        player.RemoveAurasDueToSpell(SeahorseMount);
        MoveBeside(player, petTarget);
        {
            ClutchPet pet(player, map);
            auto const damage = uint32(std::ceil(double(petTarget.GetHealth(&pet)) * petTarget.GetHealthMultiplierForTarget(&pet))) + 1;
            pet.DealDamage(&petTarget, damage);
            player.Unit::Update(200);
        }
        std::cout << "POINT pet kill alive=" << petTarget.IsAlive() << " credit=" << player.GetQuestObjectiveData(RundownQuest, FleeingAttacker) << '\n';
        Require(!petTarget.IsAlive() && player.GetQuestObjectiveData(RundownQuest, FleeingAttacker) == 1,
            "Native pet kill credit did not reach its eligible owner");
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(RundownQuest);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Require(!player.IsActiveQuest(RundownQuest) && !player.GetQuestObjectiveData(RundownQuest, FleeingAttacker),
            "Native abandonment did not clear the original kill count");
        Move(player, toshe.GetPosition());
        RefreshZone(player);
        Accept(player, toshe, RundownQuest);
        Require(player.IsActiveQuest(RundownQuest) && player.HasItemCount(Spear), "Toshe did not provide the spear for a fresh attempt");

        auto& unrelated = Actor(map, 40382, 161928);
        MoveBeside(player, unrelated);
        auto const unrelatedHealth = unrelated.GetHealth();
        ThrowHuntingSpear(player, &unrelated);
        Require(unrelated.GetHealth() == unrelatedHealth, "Toshe's spear selected the wrong kind of Fathom-Stalker");
        MoveBeside(player, attacker);
        player.CastSpell(&player, SeahorseMount, true);
        Require(player.IsMounted(), "The retry did not begin from the actual seahorse mount");

        uint32 kills = 0;
        for (Creature* target : targets)
        {
            if (target->GetDBTableGUIDLow() == 160635)
                continue;
            MoveBeside(player, *target);
            for (uint32 attempt = 0; target->IsAlive() && attempt != 4; ++attempt)
                ThrowHuntingSpear(player, nullptr);
            auto const credit = player.GetQuestObjectiveData(RundownQuest, FleeingAttacker);
            std::cout << "POINT kill " << target->GetDBTableGUIDLow() << " alive=" << target->IsAlive() << " credit=" << credit << '\n';
            Require(!target->IsAlive() && credit == ++kills && player.IsMounted(),
                "A mounted no-target spear use did not finish and credit a distinct fleeing stalker");
            if (kills == 20)
                break;
        }
        Require(player.GetQuestStatus(RundownQuest) == QUEST_STATUS_COMPLETE, "Twenty actual spear kills did not complete Rundown");
        player.RemoveAurasDueToSpell(SeahorseMount);
        Move(player, receiver.GetPosition());
        RefreshZone(player);
        Reward(player, receiver, RundownQuest);
        Require(player.GetQuestRewardStatus(RundownQuest), "The historical Toshe receiver did not reward Rundown");
        Accept(player, receiver, 25222);
        Require(player.IsActiveQuest(25222), "The real Rundown reward did not unlock Silver Tide Hollow");
        std::cout << "PASS native stalker movement and pet credit, a fresh attempt, twenty seahorse spear kills, historical Toshe reward, and Silver Tide Hollow admission\n";
    }
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRundown, false); }
