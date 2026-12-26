// Native spawn addon, upper floor and phase checks for Renzik in The Imposter.
#define IMPOSTER_DETHEROC_NATIVE_SUPPORT_ONLY
#include "NativeImposterDetheroc.cpp"
#include "PathGenerator.h"

namespace
{
constexpr uint32 OrdinaryRenzik = 6946;
constexpr uint64 OrdinarySpawn = 265996;
constexpr uint32 LegionRenzik = 106040;
constexpr uint64 DalaranSpawn = 273028;
constexpr uint64 BarracksSpawn = 11712104;
constexpr uint32 CosmeticSap = 210539;
constexpr uint32 DalaranAura = 9032;
constexpr uint32 ProtectedFlags = UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC;
Position const Station{-8730.58f, 305.215f, 108.462f};
Position const Balcony{-8726.8f, 306.6f, 108.463f};

void CheckBarracksRenzik(bool baseline, uint8 race)
{
    Map map(0, 0, 0, DIFFICULTY_NONE);
    map.LoadGrid(Station.GetPositionX(), Station.GetPositionY());
    auto* ordinary = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, OrdinaryRenzik, OrdinarySpawn));
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, LegionRenzik, BarracksSpawn));
    Require(ordinary && ordinary->HasPhaseId(7435) && ordinary->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER) &&
        !ordinary->HasAura(CosmeticSap), "The ordinary Renzik lost his Stormwind questgiver behavior");
    if (baseline)
    {
        Require(!actor, "The previously deployed data already has phased Renzik");
        std::cout << "COUNTERFACTUAL Renzik is absent from the quest phase\n";
        return;
    }

    Require(actor && actor->HasPhaseId(Phase) && !actor->InSamePhase(ordinary) && actor->GetExactDist(ordinary) < .05f &&
        actor->GetDisplayId() == ordinary->GetDisplayId() && !actor->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER) &&
        (actor->GetUInt32Value(UNIT_FIELD_FLAGS) & ProtectedFlags) == ProtectedFlags,
        "The existing upstairs station must contain the protected Legion actor in the quest phase");
    auto* addon = actor->GetCreatureAddon();
    Require(addon && addon == sObjectMgr->GetCreatureAddon(BarracksSpawn) && addon->auras.size() == 1 &&
        addon->auras.front() == CosmeticSap && !actor->HasAura(DalaranAura) && actor->IsStandState(),
        "The spawn must load only its standing Sap addon");
    WorldSession session(0, "Renzik balcony fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    RolePlayer player(session, map, 361490, Balcony, race);
    player.UpdateZone(1519, 8361);
    player.SetPhaseId({7435}, false);
    Require(player.InSamePhase(ordinary) && !player.InSamePhase(actor), "Ordinary phase can see quest Renzik");
    player.Accept(true);
    player.SetPhaseId({Phase}, false);
    float const floor = map.GetHeight(actor->GetPhases(), Station.GetPositionX(), Station.GetPositionY(),
        Station.GetPositionZ() + 1.f, true, 4.f, nullptr, actor);
    float const balconyFloor = map.GetHeight(player.GetPhases(), Balcony.GetPositionX(), Balcony.GetPositionY(),
        Balcony.GetPositionZ() + 1.f, true, 4.f, nullptr, &player);
    auto* disguisedShaw = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Disguise, UpperSpawn));
    auto* realShaw = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, 111313, ShawSpawn));
    PathGenerator route(&player);
    Require(std::abs(floor - Station.GetPositionZ()) < .3f && std::abs(balconyFloor - Balcony.GetPositionZ()) < .3f &&
        player.InSamePhase(actor) && !player.InSamePhase(ordinary) && player.IsWithinLOSInMap(actor) &&
        route.CalculatePath(*actor) && route.GetPathType() == PATHFIND_NORMAL && disguisedShaw && realShaw &&
        actor->IsWithinDistInMap(disguisedShaw, 8.f) && actor->IsWithinDistInMap(realShaw, 8.f),
        "Renzik must be reachable on the upper floor beside the two existing Shaw actors");
    auto const& waypoints = route.GetPath();
    G3D::Vector3 const start(Balcony.GetPositionX(), Balcony.GetPositionY(), Balcony.GetPositionZ());
    G3D::Vector3 const destination(Station.GetPositionX(), Station.GetPositionY(), Station.GetPositionZ());
    Require(waypoints.size() >= 2 && (waypoints.front() - start).length() < .5f &&
        (waypoints.back() - destination).length() < .5f, "The native walking path did not connect both positions");
    float approachLength = 0.f;
    for (std::size_t step = 1; step < waypoints.size(); ++step)
        approachLength += (waypoints[step] - waypoints[step - 1]).length();
    Require(!player.IsValidAttackTarget(actor) && !actor->canStartAttack(&player, true),
        "Neither Renzik nor the visitor should be able to start combat against the other");
    auto checkVisual = [&]()
    {
        auto* sap = actor->GetAura(CosmeticSap, actor->GetGUID());
        Require(sap && sap->GetDuration() == -1 && !actor->getVictim() && !actor->isInCombat(),
            "The native spawn addon did not preserve the indefinite Sap presentation");
    };
    checkVisual();
    actor->AI()->MoveInLineOfSight_Safe(&player);
    actor->Update(65000);
    checkVisual();
    Require(!player.GetQuestObjectiveData(Imposter, Credit), "Approaching Renzik must not award Detheroc credit");
    player.KilledMonsterCredit(Credit);
    checkVisual();
    player.RemoveActiveQuest(Imposter);
    player.SetPhaseId({7435}, false);
    Require(!player.InSamePhase(actor), "Abandoning left Renzik in the ordinary phase");
    player.Accept(true);
    player.SetPhaseId({Phase}, false);
    Require(player.InSamePhase(actor), "A fresh attempt lost phased Renzik");
    checkVisual();
    std::cout << "PASS Renzik native Sap, upper floor=" << floor << ", approach length=" << approachLength
        << ", race=" << unsigned(race) << '\n';
}

void CheckDalaranRenzik()
{
    Map map(1220, 0, 0, DIFFICULTY_NONE);
    map.LoadGrid(-900.903f, 4539.89f);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1220, LegionRenzik, DalaranSpawn));
    Require(actor && actor->IsSitState() && !actor->HasAura(CosmeticSap) && !actor->GetNPCAIName().empty(),
        "Dalaran Renzik lost the original seated behavior");
    auto* addon = actor->GetCreatureAddon();
    Require(addon && addon == sObjectMgr->GetCreatureTemplateAddon(LegionRenzik) && addon->auras.size() == 1 &&
        addon->auras.front() == DalaranAura, "The Dalaran aura configuration changed");
    std::cout << "PASS Dalaran Renzik retains " << actor->GetNPCAIName() << " and seated addon\n";
}
}

int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializePrivateImposterFixture(argc, argv);
        auto const* released = std::getenv("LEGION_IMPOSTER_RELEASED_SQL");
        auto const* candidate = std::getenv("LEGION_IMPOSTER_RENZIK_MIGRATION");
        Require(released, "The fixture needs the released Stormwind migrations");
        std::filesystem::path const migrations(released);
        LoadScope(migrations, {migrations / "2026_12_26_09_stormwind_imposter_jasper_sap.sql",
            migrations / "2026_12_26_10_stormwind_imposter_arthur_huwe.sql", migrations / "2026_12_26_11_stormwind_imposter_sloan.sql",
            candidate ? std::filesystem::path(candidate) : std::filesystem::path{}});
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
        HashMapHolder<Conversation>::SetSize(20000);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {1220, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckBarracksRenzik(!candidate, RACE_HUMAN);
        if (candidate)
            CheckBarracksRenzik(false, RACE_ORC);
        CheckDalaranRenzik();
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}
