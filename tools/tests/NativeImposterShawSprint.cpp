// Native chase, self-buff and disguise transition on the Stormwind map.
#define IMPOSTER_TAOSHI_ASSIST_SUPPORT_ONLY
#include "NativeImposterTaoshiAssist.cpp"
#include "SpellAuras.h"

namespace
{
constexpr uint32 SprintSpell = 66060;
Position const BalconyGap{-8720.7f, 317.0f, 108.42f};
Position const LowerRoom{-8720.5f, 312.f, 101.5f};

void CheckSprint(bool baseline, uint8 race)
{
    Map map(0, 0, 0, DIFFICULTY_NONE);
    Barracks room(map);
    WorldSession session(0, "Shaw chase fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    RolePlayer player(session, map, 361493, room.Boss->GetNearPosition(1.f, 0), race);
    player.UpdateZone(1519, 8361);
    player.Accept(true);
    player.SetPhaseId({Phase}, false);

    ObjectGuid const caster = room.Boss->GetGUID();
    auto aura = [&]() { return room.Boss->GetAura(SprintSpell, caster); };
    auto pullFromMelee = [&]()
    {
        player.Move(room.Boss->GetNearPosition(1.f, 0));
        Require(player.Attack(room.Boss, true), "The staged Rogue could not pull the disguise");
        room.Boss->AI()->AttackStart(&player);
        room.Tick(500);
        Require(room.Boss->getVictim() == &player && !aura(), "The disguise used Sprint while already in melee");
    };
    auto moveToGap = [&]()
    {
        float const floor = map.GetHeight(player.GetPhases(), BalconyGap.GetPositionX(), BalconyGap.GetPositionY(),
            BalconyGap.GetPositionZ() + 1.f, true, 4.f, nullptr, &player);
        player.Move({BalconyGap.GetPositionX(), BalconyGap.GetPositionY(), floor});
        PathGenerator approach(room.Boss);
        std::cout << "POINT Shaw gap floor=" << floor << " area=" << player.GetAreaId()
            << " distance=" << room.Boss->GetExactDist2d(&player) << '\n';
        Require(std::abs(floor - BalconyGap.GetPositionZ()) < .3f &&
            room.Boss->GetAreaId() == 8361 && player.GetAreaId() == 8361 && room.Boss->GetExactDist2d(&player) > 8.f &&
            room.Boss->IsWithinLOSInMap(&player) && approach.CalculatePath(player) && approach.GetPathType() == PATHFIND_NORMAL,
            "The chase fixture did not place the player on the connected upper floor");
    };
    auto observeSprint = [&]()
    {
        for (unsigned elapsed = 0; elapsed < 900 && !aura(); elapsed += 50)
            room.Tick(50);
        return aura();
    };

    Require(!aura(), "The idle disguise already has Sprint");
    pullFromMelee();
    float const normalSpeed = room.Boss->GetSpeedRate(MOVE_RUN);
    float const downstairs = map.GetHeight(player.GetPhases(), LowerRoom.GetPositionX(), LowerRoom.GetPositionY(),
        LowerRoom.GetPositionZ(), true, 5.f, nullptr, &player);
    std::cout << "POINT Shaw lower floor=" << downstairs << '\n';
    Require(downstairs > 98.f && downstairs < 103.f, "The selected point does not have a distinct lower floor");
    player.Move({LowerRoom.GetPositionX(), LowerRoom.GetPositionY(), downstairs});
    room.Tick(150);
    Require(!aura() && room.Boss->GetPositionZ() - player.GetPositionZ() > 5.f, "Sprint activated across floors");
    player.Move(room.Boss->GetNearPosition(1.f, 0));
    room.Boss->SetControlled(true, UNIT_STATE_ROOT);
    moveToGap();
    room.Tick(700);
    Require(!aura(), "A rooted disguise used Sprint before it could chase");
    room.Boss->SetControlled(false, UNIT_STATE_ROOT);
    Position const chaseStart = room.Boss->GetPosition();
    Aura* sprint = observeSprint();
    if (baseline)
    {
        Require(!sprint && room.Boss->getVictim() == &player && room.Boss->GetSpeedRate(MOVE_RUN) == normalSpeed &&
            room.Boss->GetExactDist(chaseStart) > 1.f,
            "The previous build already used Sprint in a pathable chase");
        std::cout << "COUNTERFACTUAL the disguise chased at ordinary speed without Sprint\n";
        return;
    }

    Require(sprint && sprint->GetMaxDuration() == 3000 && sprint->GetDuration() > 0 &&
        room.Boss->GetSpeedRate(MOVE_RUN) > normalSpeed * 2.f && !player.HasAura(SprintSpell),
        "The disguise failed to apply the actual three-second self-only speed increase");
    float const speedDuringSprint = room.Boss->GetSpeedRate(MOVE_RUN);
    player.Move(room.Boss->GetNearPosition(1.f, 0));
    room.Tick(3300);
    Require(!aura() && std::abs(room.Boss->GetSpeedRate(MOVE_RUN) - normalSpeed) < .02f,
        "Sprint did not expire and return the disguise to normal speed");
    room.Boss->NearTeleportTo(room.Boss->GetHomePosition());
    moveToGap();
    Require(!observeSprint(), "A second gap in the same attempt triggered Sprint again");

    player.RemoveActiveQuest(Imposter);
    player.AttackStop();
    room.Boss->AI()->EnterEvadeMode();
    room.Tick(6500);
    Require(!room.Boss->IsInEvadeMode() && !room.Boss->isInCombat() && !aura(), "The canceled attempt did not reset the disguise");
    player.Accept(true);
    player.SetPhaseId({Phase}, false);
    pullFromMelee();
    moveToGap();
    Require(observeSprint(), "A genuine new attempt did not rearm Sprint");
    player.Move(room.Boss->GetNearPosition(1.f, 0));
    player.DealDamage(room.Boss, uint32(room.Boss->GetMaxHealth()), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    room.Tick(50);
    Require(!aura() && room.Boss->HasAura(LegionAegis) && room.Boss->GetEntry() == Disguise,
        "Starting the actual reveal must remove Sprint before publishing the shield");
    room.Tick(ShieldWindup);
    room.CompleteReveal(player);
    room.Tick(4400);
    Require(room.Boss->IsAlive() && !room.Boss->HasAura(SprintSpell) && !player.GetQuestObjectiveData(Imposter, Credit),
        "The revealed Detheroc inherited Sprint or awarded early victory");
    std::cout << "PASS Shaw Sprint native speed=" << normalSpeed << " to " << speedDuringSprint
        << ", chase, reset and reveal for race " << unsigned(race) << '\n';
}
}

int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializePrivateImposterFixture(argc, argv);
        auto const* released = std::getenv("LEGION_IMPOSTER_RELEASED_SQL");
        Require(released, "The fixture needs the released Stormwind migrations");
        bool const baseline = std::getenv("LEGION_IMPOSTER_SPRINT_BASELINE") != nullptr;
        std::filesystem::path const migrations(released);
        LoadScope(migrations, {migrations / "2026_12_26_09_stormwind_imposter_jasper_sap.sql",
            migrations / "2026_12_26_10_stormwind_imposter_arthur_huwe.sql", migrations / "2026_12_26_11_stormwind_imposter_sloan.sql",
            migrations / "2026_12_26_12_stormwind_imposter_renzik.sql"});
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 100.f);
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
        HashMapHolder<Conversation>::SetSize(20000);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckSprint(baseline, RACE_HUMAN);
        if (!baseline)
        {
            CheckSprint(false, RACE_ORC);
            CheckAssist(false, RACE_ORC, Finisher::Pet);
            CheckAssist(false, RACE_HUMAN, Finisher::Guardian);
        }
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}
