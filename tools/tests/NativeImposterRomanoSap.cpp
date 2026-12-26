// Native Sap from the entrance duel through the revealed Detheroc and Shaw's exit.
#define IMPOSTER_JASPER_SAP_SUPPORT_ONLY
#include "NativeImposterJasperSap.cpp"

namespace
{
constexpr uint32 OrdinaryRomano = 13283;
constexpr uint64 OrdinaryRomanoGuid = 265949;
constexpr uint32 RomanoSapVisual = 210539;

void CheckRomano(bool baseline, uint8 race)
{
    Map map(0, 0, 0, DIFFICULTY_NONE);
    Barracks room(map);
    auto* ordinary = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, OrdinaryRomano, OrdinaryRomanoGuid));
    Require(ordinary && ordinary->HasPhaseId(7435) && !ordinary->InSamePhase(room.Romano) &&
        ordinary->GetScriptName() == "npc_rogue_trainer" && !ordinary->HasAura(RomanoSapVisual),
        "The regular trainer must retain his phase and original script");
    WorldSession playerSession(0, "Romano encounter fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession memberSession(0, "Romano encounter member", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    RolePlayer player(playerSession, map, 361491, Room, race);
    RolePlayer member(memberSession, map, 361492, Room, race);
    player.UpdateZone(1519, 8361);
    member.UpdateZone(1519, 8361);
    player.Accept(true);
    player.SetPhaseId({Phase}, false);

    ObjectGuid const caster = room.Taoshi->GetGUID();
    room.Tick(3000);
    Require(room.Taoshi->getVictim() == room.Romano && room.Romano->getVictim() == room.Taoshi &&
        !room.Romano->HasAura(RomanoSapVisual) && !room.Romano->HasUnitState(UNIT_STATE_STUNNED),
        "Romano must fight Taoshi before the disguise breaks");
    room.BeginReveal(player);
    Require(!room.Romano->HasAura(RomanoSapVisual), "Romano received Sap before the native lower room arrival");
    room.CompleteReveal(player);
    room.VerifyAssistance(player);
    if (baseline)
    {
        Require(!room.Romano->HasAura(RomanoSapVisual, caster) && !room.Romano->HasUnitState(UNIT_STATE_STUNNED),
            "The previous build already left Romano incapacitated");
        std::cout << "COUNTERFACTUAL Taoshi assisted without leaving Romano sapped\n";
        return;
    }

    auto checkSap = [&]()
    {
        auto* aura = room.Romano->GetAura(RomanoSapVisual, caster);
        Require(aura && aura->GetDuration() == -1 && room.Romano->HasUnitState(UNIT_STATE_STUNNED) &&
            !room.Romano->getVictim() && !room.Romano->isInCombat() && room.Romano->IsAlive() && !ordinary->HasAura(RomanoSapVisual),
            "Taoshi must stun only her real opponent and end their duel");
    };
    Require(!player.GetQuestObjectiveData(Imposter, Credit), "Romano's Sap awarded premature credit");
    checkSap();
    room.Romano->RemoveAura(RomanoSapVisual, caster);
    Position const stoppedAt = room.Romano->GetPosition();
    room.Tick(1100);
    checkSap();
    Require(room.Romano->GetExactDist(stoppedAt) < .25f, "The incapacitated actor slid away during the fight");

    if (race == RACE_HUMAN)
    {
        room.Romano->RemoveAura(RomanoSapVisual, caster);
        Require(member.AddAura(Sap, room.Romano), "Could not install an independent native Sap in the fixture");
        room.Tick(1100);
        Require(!room.Romano->HasAura(RomanoSapVisual, caster) && room.Romano->HasAura(Sap, member.GetGUID()),
            "Taoshi overwrote another caster's Sap");
        player.RemoveActiveQuest(Imposter);
        room.Tick(6500);
        room.VerifyHome();
        Require(!room.Romano->HasAura(RomanoSapVisual, caster) && room.Romano->HasAura(Sap, member.GetGUID()) &&
            room.Romano->HasUnitState(UNIT_STATE_STUNNED),
            "Abandonment removed an unrelated caster's Sap");
        room.Romano->RemoveAura(Sap, member.GetGUID());
        player.Move(Room);
        player.Accept(true);
        player.SetPhaseId({Phase}, false);
        room.Tick(3500);
        Require(!room.Romano->HasAura(RomanoSapVisual), "The new attempt retained the failed attempt's Sap");
        room.Reveal(player);
        room.VerifyAssistance(player);
        checkSap();
    }

    member.Move(room.Boss->GetNearPosition(2.f, 0));
    member.Accept(true);
    member.SetPhaseId({Phase}, false);
    ScopedParty party({&player, &member});
    player.DealDamage(room.Boss, uint32(room.Boss->GetMaxHealth()), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    room.Tick(25000);
    room.VerifyHome();
    Require(!room.Boss->IsAlive() && player.GetQuestObjectiveData(Imposter, Credit) == 1 &&
        member.GetQuestObjectiveData(Imposter, Credit) == 1, "The native fight lost its player and eligible-group credit");
    checkSap();
    player.Move(Outside);
    room.Tick(1100);
    checkSap();
    member.Move(Outside);
    room.Tick(1100);
    Require(!room.Romano->HasAura(RomanoSapVisual, caster) && !room.Romano->HasUnitState(UNIT_STATE_STUNNED),
        "The last visitor left the barracks without clearing only Taoshi's Sap");
    std::cout << "PASS Romano native Sap, actual Taoshi, retry and exit for race " << unsigned(race) << '\n';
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
        bool const baseline = std::getenv("LEGION_IMPOSTER_ROMANO_BASELINE") != nullptr;
        std::filesystem::path const migrations(released);
        LoadScope(migrations, {migrations / "2026_12_26_09_stormwind_imposter_jasper_sap.sql",
            migrations / "2026_12_26_10_stormwind_imposter_arthur_huwe.sql", migrations / "2026_12_26_11_stormwind_imposter_sloan.sql",
            migrations / "2026_12_26_12_stormwind_imposter_renzik.sql"});
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 100.f);
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
        HashMapHolder<Conversation>::SetSize(20000);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {1220, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        auto const* nativeSap = sSpellMgr->GetSpellInfo(Sap);
        Require(nativeSap, "The existing Jasper Sap is missing from the native spell catalog");
        std::cout << "POINT combat Sap single target=" << nativeSap->IsSingleTarget(nullptr, nullptr) << '\n';
        CheckRomano(baseline, RACE_HUMAN);
        if (!baseline)
        {
            CheckRomano(false, RACE_ORC);
            CheckJasper(false, RACE_HUMAN);
            CheckAssist(false, RACE_ORC, Finisher::Pet);
            CheckAssist(false, RACE_HUMAN, Finisher::Guardian);
        }
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}
