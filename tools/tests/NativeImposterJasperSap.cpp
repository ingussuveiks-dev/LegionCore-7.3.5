// Native Sap on the real quest Jasper, using the released barracks actors on map 0.
#define IMPOSTER_TAOSHI_ASSIST_SUPPORT_ONLY
#include "NativeImposterTaoshiAssist.cpp"
#include "CombatAI.h"
#include "SpellAuras.h"

namespace
{
constexpr uint32 Jasper = 106000;
constexpr uint64 JasperSpawn = 11711852;
constexpr uint32 OrdinaryJasper = 1325;
constexpr uint64 OrdinaryJasperSpawn = 265957;
constexpr uint32 Sap = 6770;
Position const Upstairs{-8727.15f, 308.177f, 108.463f};
Position const Outside{-8740.07f, 371.946f, 98.f};

void CheckJasper(bool baseline, uint8 race)
{
    Map map(0, 0, 0, DIFFICULTY_NONE);
    Barracks room(map);
    auto* jasper = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Jasper, JasperSpawn));
    auto* ordinary = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, OrdinaryJasper, OrdinaryJasperSpawn));
    Require(jasper && jasper->HasPhaseId(Phase) && ordinary && ordinary->HasPhaseId(7435) && !jasper->InSamePhase(ordinary),
        "The original two Jasper Fel actors must exist in their separate phases");
    std::cout << "POINT Jasper default AI=" << jasper->GetNPCAIName() << '\n';
    Require(dynamic_cast<AggressorAI*>(jasper->AI()), "The quest actor lost its native AggressorAI");
    auto const* spell = sSpellMgr->GetSpellInfo(Sap);
    Require(spell && spell->HasAura(SPELL_AURA_MOD_STUN), "The matching native Sap must actually stun its target");

    WorldSession playerSession(0, "Jasper Sap fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession visitorSession(0, "Jasper Sap visitor", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    RolePlayer player(playerSession, map, 361475, Room, race);
    RolePlayer visitor(visitorSession, map, 361476, Room, race);
    player.UpdateZone(1519, 8361);
    visitor.UpdateZone(1519, 8361);

    ObjectGuid const caster = room.Taoshi->GetGUID();
    auto tick = [&](unsigned elapsed)
    {
        for (unsigned step = 0; step < elapsed; step += 50)
        {
            jasper->Update(50);
            ordinary->Update(50);
            room.Tick(50);
        }
    };
    auto verifyClear = [&]()
    {
        tick(1100);
        Require(!jasper->HasAura(Sap, caster) && !ordinary->HasAura(Sap),
            "The staged Sap survived without an eligible barracks witness or reached the wrong Jasper");
    };

    std::cout << "POINT barracks areas downstairs=" << player.GetAreaId() << " upstairs=" << map.GetAreaId(
        Upstairs.GetPositionX(), Upstairs.GetPositionY(), Upstairs.GetPositionZ()) << " outside=" << map.GetAreaId(
        Outside.GetPositionX(), Outside.GetPositionY(), Outside.GetPositionZ()) << '\n';
    verifyClear();
    player.Accept(true);
    player.SetPhaseId({Phase}, false);
    tick(3500);
    std::cout << "POINT entrance pair Taoshi target=" << (room.Taoshi->getVictim() == room.Romano)
        << " Romano target=" << (room.Romano->getVictim() == room.Taoshi)
        << " Taoshi evading=" << room.Taoshi->IsInEvadeMode() << " Romano evading=" << room.Romano->IsInEvadeMode() << '\n';

    if (baseline)
    {
        Require(!jasper->HasAura(Sap) && !jasper->HasUnitState(UNIT_STATE_STUNNED) &&
            room.Taoshi->getVictim() == room.Romano && room.Romano->getVictim() == room.Taoshi,
            "Expected the original working entrance duel with an unsapped Jasper");
        tick(1100);
        std::cout << "POINT subsequent baseline pair Taoshi target=" << (room.Taoshi->getVictim() == room.Romano)
            << " Romano target=" << (room.Romano->getVictim() == room.Taoshi) << '\n';
        std::cout << "COUNTERFACTUAL the eligible barracks visit left Jasper standing unsapped\n";
        return;
    }

    auto verifySap = [&](char const* step, unsigned elapsed = 1100)
    {
        tick(elapsed);
        Aura* aura = jasper->GetAura(Sap, caster);
        std::cout << "POINT Sap " << step << " own=" << (aura != nullptr) << " stun=" << jasper->HasUnitState(UNIT_STATE_STUNNED)
            << " ordinary=" << ordinary->HasAura(Sap) << " quest=" << int(player.GetQuestStatus(Imposter))
            << " phase=" << player.HasPhaseId(Phase) << " grapple=" << player.GetQuestObjectiveData(Imposter, 111189)
            << " courtyard=" << player.GetQuestObjectiveData(Imposter, 111190) << " area=" << player.GetAreaId()
            << " distance=" << jasper->GetExactDist(&player) << " LOS=" << jasper->IsWithinLOSInMap(&player)
            << " visitor quest=" << int(visitor.GetQuestStatus(Imposter)) << " visitor phase=" << visitor.HasPhaseId(Phase) << '\n';
        Require(aura && jasper->HasUnitState(UNIT_STATE_STUNNED) && jasper->IsAlive() && jasper->IsFullHealth() &&
            !ordinary->HasAura(Sap) && !ordinary->HasUnitState(UNIT_STATE_STUNNED) &&
            !player.GetQuestObjectiveData(Imposter, Credit),
            "The actual Sap, native stun, phase isolation or quest progress is incorrect");
        return aura;
    };
    verifySap("entry", 0);
    Require(room.Taoshi->getVictim() == room.Romano && room.Romano->getVictim() == room.Taoshi,
        "Sap interrupted the existing Taoshi and Romano duel");
    verifySap("continued entrance");
    std::cout << "POINT subsequent repaired pair Taoshi target=" << (room.Taoshi->getVictim() == room.Romano)
        << " Romano target=" << (room.Romano->getVictim() == room.Taoshi) << '\n';

    player.RemoveActiveQuest(Imposter);
    tick(6000);
    verifyClear();
    player.Accept(false);
    player.SetPhaseId({Phase}, false);
    verifyClear();
    player.KilledMonsterCredit(111189);
    verifyClear();
    player.KilledMonsterCredit(111190);
    player.SetPhaseId({7435}, false);
    verifyClear();
    player.SetPhaseId({Phase}, false);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
    verifyClear();
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_ROGUE);
    verifySap("prerequisites");

    player.Move(Upstairs);
    verifySap("upper floor")->SetDuration(1600);
    tick(1100);
    Require(jasper->GetAura(Sap, caster) && jasper->GetAura(Sap, caster)->GetDuration() > 2000,
        "The downstairs Sap lapsed during a witnessed upstairs visit");
    player.Move(Outside);
    verifyClear();
    Require(!jasper->HasUnitState(UNIT_STATE_STUNNED), "The owned Sap left its native stun behind after departure");

    visitor.Accept(true);
    visitor.SetPhaseId({Phase}, false);
    Require(visitor.AddAura(Sap, jasper), "The fixture could not provision independent native Sap");
    verifyClear();
    Require(jasper->HasAura(Sap, visitor.GetGUID()), "The scripted encounter deleted a different caster's Sap");
    jasper->RemoveAura(Sap, visitor.GetGUID());
    verifySap("other caster removed");
    player.Move(Room);
    visitor.RemoveActiveQuest(Imposter);
    verifySap("one witness remains");
    player.RemoveActiveQuest(Imposter);
    verifyClear();

    player.Accept(true);
    player.SetPhaseId({Phase}, false);
    verifySap("retry");
    jasper->SetPhaseId({7435}, false);
    verifyClear();
    jasper->SetPhaseId({Phase}, false);
    verifySap("Jasper phase restored");
    room.Taoshi->SetPhaseId({7435}, false);
    verifyClear();
    room.Taoshi->SetPhaseId({Phase}, false);
    verifySap("Taoshi phase restored");

    room.Reveal(player);
    tick(6500);
    Require(room.Taoshi->getVictim() == room.Boss, "Taoshi stopped assisting the revealed Detheroc");
    Require(jasper->HasAura(Sap, caster) && jasper->HasUnitState(UNIT_STATE_STUNNED),
        "The switch to the revealed Detheroc canceled Jasper's Sap");
    player.DealDamage(room.Boss, uint32(room.Boss->GetMaxHealth()), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    tick(1100);
    Require(!room.Boss->IsAlive() && player.GetQuestObjectiveData(Imposter, Credit) == 1 && jasper->HasAura(Sap, caster),
        "The real victory lost either the boss credit or Jasper's visible Sap before the Rogue left the barracks");
    player.Move(Outside);
    verifyClear();
    std::cout << "PASS Jasper native Sap, independent caster, phases, re-entry and victory for race " << unsigned(race) << '\n';
}

void CheckDalaranJasper()
{
    Map map(1220, 0, 0, DIFFICULTY_NONE);
    map.LoadGrid(-887.299f, 4489.41f);
    auto* jasper = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1220, Jasper, 273049));
    Require(jasper && !jasper->GetNPCAIName().empty() && !jasper->HasAura(Sap),
        "The other instance of Jasper's template lost its ordinary Dalaran AI");
    std::cout << "PASS Dalaran Jasper still uses " << jasper->GetNPCAIName() << '\n';
}
}

#ifndef IMPOSTER_JASPER_SAP_SUPPORT_ONLY
int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializePrivateImposterFixture(argc, argv);
        auto const* released = std::getenv("LEGION_IMPOSTER_RELEASED_SQL");
        Require(released, "The fixture needs the released Stormwind migrations");
        auto const* candidate = std::getenv("LEGION_IMPOSTER_JASPER_MIGRATION");
        bool const baseline = std::getenv("LEGION_IMPOSTER_JASPER_BASELINE") != nullptr;
        Require(baseline == !candidate, "The fixture migration must match the Jasper executable");
        auto const arthur = std::filesystem::path(released) / "2026_12_26_10_stormwind_imposter_arthur_huwe.sql";
        LoadScope(released, {candidate ? std::filesystem::path(candidate) : std::filesystem::path{},
            !baseline && std::filesystem::exists(arthur) ? arthur : std::filesystem::path{}});
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 100.f);
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
        HashMapHolder<Conversation>::SetSize(20000);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {1220, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckJasper(baseline, RACE_HUMAN);
        CheckDalaranJasper();
        if (!baseline)
        {
            CheckJasper(false, RACE_ORC);
            CheckAssist(false, RACE_HUMAN, Finisher::Player);
        }
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}
#endif
