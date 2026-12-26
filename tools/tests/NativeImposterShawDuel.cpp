// Native opening duel, actual first strike and the transition between floors.
#define IMPOSTER_TAOSHI_ASSIST_SUPPORT_ONLY
#include "NativeImposterTaoshiAssist.cpp"

namespace
{
void CheckShawDuel(bool openingBaseline, bool assistBaseline, uint8 race)
{
    Map map(0, 0, 0, DIFFICULTY_NONE);
    Barracks room(map);
    Creature* boss = room.Boss;
    Creature* shaw = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, 111313, ShawSpawn));
    Require(shaw && shaw->IsAlive() && boss->IsWithinMeleeRange(shaw) && boss->IsWithinLOSInMap(shaw),
        "The original upper-floor Shaw pair must be loaded and within melee range");
    WorldSession session(0, "Opening Shaw duel fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    Position const upper = boss->GetNearPosition(1.f, 0);
    Position const shawOrigin = shaw->GetHomePosition();
    RolePlayer player(session, map, 361494, upper, race);
    player.UpdateZone(1519, 8361);
    auto tick = [&](unsigned duration)
    {
        for (unsigned elapsed = 0; elapsed < duration; elapsed += 50)
        {
            room.Tick(50);
            shaw->Update(50);
        }
    };
    auto idle = [&]()
    {
        return !boss->getVictim() && !boss->isInCombat() && !shaw->getVictim() && !shaw->isInCombat();
    };
    auto staged = [&]()
    {
        return boss->getVictim() == shaw && shaw->getVictim() == boss && boss->isInCombat() && shaw->isInCombat() &&
            shaw->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC) && boss->IsFullHealth() && shaw->IsFullHealth() &&
            !boss->hasLootRecipient() && !shaw->hasLootRecipient() && !player.isInCombat() &&
            !player.GetQuestObjectiveData(Imposter, Credit);
    };

    tick(1000);
    Require(idle(), "A player without the quest started the upper-floor duel");
    player.Accept(false);
    tick(1000);
    Require(idle(), "Missing courtyard and grapple credit started the duel");
    player.KilledMonsterCredit(111189);
    player.KilledMonsterCredit(111190);
    player.SetPhaseId({7435}, false);
    tick(1000);
    Require(idle(), "A foreign phase started the duel");
    player.SetPhaseId({Phase}, false);
    Position lower = upper;
    lower.RelocateOffset({0.f, 0.f, -7.f, 0.f});
    player.Move(lower);
    tick(1000);
    Require(idle(), "A witness directly below started the upper-floor duel");
    player.Move(upper);
    boss->AI()->MoveInLineOfSight_Safe(&player);
    tick(2500);
    if (openingBaseline)
    {
        Require(boss->getVictim() != shaw && shaw->getVictim() != boss,
            "The pinned build already started the reciprocal Shaw duel");
        std::cout << "COUNTERFACTUAL the Shaw pair never dueled before the player's first hit\n";
        return;
    }

    Require(staged(), "The real Shaw and the disguise did not exchange safe native melee attacks");
    boss->setAttackTimer(BASE_ATTACK, 0);
    shaw->setAttackTimer(BASE_ATTACK, 0);
    tick(50);
    Require(staged() && boss->getAttackTimer(BASE_ATTACK) && shaw->getAttackTimer(BASE_ATTACK),
        "The opening pair selected each other without doing native melee swings");
    player.RemoveActiveQuest(Imposter);
    tick(1000);
    Require(idle(), "The scene outlived its last eligible witness");
    player.Accept(true);
    player.SetPhaseId({Phase}, false);
    shaw->SetPhaseId({7435}, false);
    tick(1000);
    Require(idle(), "The disguise staged an attack on a Shaw outside phase 7434");
    shaw->SetPhaseId({Phase}, false);
    tick(1500);
    Require(staged(), "The scene did not resume when its exact partner returned");

    if (race == RACE_HUMAN)
    {
        Require(player.Attack(boss, true), "The Rogue could not issue an ordinary melee attack");
        Require(player.DealDamage(boss, 100, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) &&
            boss->getVictim() == &player && boss->GetLootRecipient() == &player && shaw->getVictim() == boss,
            "The player did not take over while the real Shaw was still able to swing");
    }
    uint32 hit = 0;
    if (race == RACE_ORC)
    {
        DungeonGuardian guardian(player, map);
        guardian.SetPhaseId({Phase}, false);
        guardian.*Access(InnPetControlTag{}) = true;
        hit = guardian.DealDamage(boss, uint32(boss->GetMaxHealth()), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Require(boss->getVictim() == &guardian, "The disguised Shaw did not switch to the actual controlled attacker");
        boss->AI()->AttackStart(&player);
    }
    else
        hit = player.DealDamage(boss, uint32(boss->GetMaxHealth()), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(hit && boss->GetLootRecipient() == &player && shaw->getVictim() == boss &&
        boss->GetHealth() == boss->CountPctFromMaxHealth(70) && !player.GetQuestObjectiveData(Imposter, Credit),
        "The real hit did not take over the native fight at the reveal threshold with the original tap");
    tick(50);
    Require(boss->HasAura(LegionAegis) && !shaw->getVictim() && !shaw->isInCombat() &&
        shaw->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC),
        "The shield sequence left the original Shaw engaged in the upstairs duel");
    tick(ShieldWindup);
    room.CompleteReveal(player);
    Require(shaw->GetPositionZ() < upper.GetPositionZ() - 5.f && shaw->IsAlive(),
        "The real Shaw did not follow the original lower-floor reveal");
    if (assistBaseline)
    {
        tick(3000);
        Require(shaw->getVictim() != boss && !shaw->isInCombat() && boss->GetLootRecipient() == &player,
            "The pinned build already sent the real Shaw into the lower-floor fight");
        std::cout << "COUNTERFACTUAL the real Shaw arrived downstairs without continuing the duel\n";
        return;
    }

    shaw->setAttackTimer(BASE_ATTACK, 0);
    tick(50);
    Require(shaw->getVictim() == boss && shaw->isInCombat() && shaw->getAttackTimer(BASE_ATTACK) &&
        shaw->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC) && boss->getVictim() == &player &&
        boss->GetLootRecipient() == &player && boss->getThreatManager().getThreat(shaw) == 0.f &&
        !player.GetQuestObjectiveData(Imposter, Credit),
        "The real Shaw did not swing downstairs while keeping the player in control of the fight");
    uint32 const maximum = uint32(boss->GetMaxHealth());
    uint64 const health = boss->GetHealth();
    Require(shaw->DealDamage(boss, maximum, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) == 0 &&
        boss->GetHealth() == health && boss->DealDamage(shaw, uint32(shaw->GetMaxHealth()), nullptr, DIRECT_DAMAGE,
            SPELL_SCHOOL_MASK_NORMAL, nullptr, false) == 0 && shaw->IsFullHealth(),
        "The real Shaw's performance could kill him or defeat Detheroc");

    player.RemoveActiveQuest(Imposter);
    player.AttackStop();
    tick(7500);
    Require(idle() && boss->GetEntry() == Disguise && boss->IsFullHealth() &&
        shaw->GetExactDist(shawOrigin) < 0.75f && shaw->GetHomePosition().GetExactDist(shawOrigin) < 0.75f,
        "Abandonment failed to reset both actors to their original upper-floor spawn");
    player.Move(upper);
    // The fixture only ticks creatures. Clear the player's old combat timer
    // before observing a new attempt on the same actor.
    player.ClearInCombat();
    player.Accept(true);
    player.SetPhaseId({Phase}, false);
    tick(1500);
    Require(staged(), "The opening did not rearm on a new quest attempt");

    if (race == RACE_ORC)
        shaw->SetPhaseId({7435}, false);
    room.Reveal(player);
    tick(50);
    if (race == RACE_ORC)
        Require(!shaw->getVictim() && shaw->GetExactDist(shawOrigin) < 0.75f,
            "A phased-out Shaw joined the lower-floor fight");
    else
        Require(shaw->getVictim() == boss, "The real Shaw did not join the actual retry");

    if (race == RACE_ORC)
    {
        DungeonPet pet(player, map);
        pet.SetPhaseId({Phase}, false);
        pet.*Access(InnPetControlTag{}) = true;
        pet.DealDamage(boss, maximum, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }
    else
        player.DealDamage(boss, maximum, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!boss->IsAlive() && player.GetQuestObjectiveData(Imposter, Credit) == 1 && !shaw->getVictim() &&
        !shaw->isInCombat() && shaw->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP),
        "The real kill did not preserve credit, release Shaw and leave his gossip flag available");
    if (race == RACE_HUMAN)
        Require(shaw->GetPositionZ() < upper.GetPositionZ() - 5.f, "Victory sent the real Shaw back upstairs");
    std::cout << "PASS Shaw duel native melee, lower-floor assist, guarded witnesses, victory and retry for race "
        << unsigned(race) << '\n';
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
        bool const openingBaseline = std::getenv("LEGION_IMPOSTER_DUEL_BASELINE") != nullptr;
        bool const assistBaseline = std::getenv("LEGION_IMPOSTER_SHAW_ASSIST_BASELINE") != nullptr;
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
        CheckShawDuel(openingBaseline, assistBaseline, RACE_HUMAN);
        if (!openingBaseline && !assistBaseline)
        {
            CheckShawDuel(false, false, RACE_ORC);
            CheckAssist(false, RACE_ORC, Finisher::Pet);
            CheckAssist(false, RACE_HUMAN, Finisher::Guardian);
        }
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return status;
}
