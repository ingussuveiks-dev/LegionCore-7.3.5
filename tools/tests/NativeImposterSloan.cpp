// Native world loader and actor behavior for the phased SI:7 vendor.
#define IMPOSTER_DETHEROC_NATIVE_SUPPORT_ONLY
#include "NativeImposterDetheroc.cpp"
#include "PathGenerator.h"

namespace
{
constexpr uint32 Sloan = 1326;
constexpr uint64 VendorSpawn = 265972;
constexpr uint64 ImposterSloanSpawn = 11712103;
constexpr uint32 DraenorSloan = 86442;
constexpr uint64 DraenorSpawn = 378799;
constexpr uint32 CosmeticSap = 210539;
constexpr uint32 CombatSap = 6770;
Position const Station{-8724.66f, 310.767f, 99.5283f};

void CheckBarracksSloan(bool baseline, uint8 race)
{
    Map map(0, 0, 0, DIFFICULTY_NONE);
    map.LoadGrid(Station.GetPositionX(), Station.GetPositionY());
    auto* vendor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Sloan, VendorSpawn));
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Sloan, ImposterSloanSpawn));
    Require(vendor && vendor->HasPhaseId(7435) && vendor->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_VENDOR) &&
        vendor->getFaction() == 12 && !vendor->GetNPCAIName().empty() && !vendor->HasAura(CosmeticSap),
        "Ordinary phase 7435 must keep the original Sloan vendor");
    if (baseline)
    {
        Require(!actor, "The previous deployment already has phased Sloan");
        std::cout << "COUNTERFACTUAL the Sloan vendor is absent from the quest phase\n";
        return;
    }

    Require(actor && actor->HasPhaseId(Phase) && !actor->InSamePhase(vendor) && actor->GetExactDist(vendor) < .05f &&
        actor->GetDisplayId() == vendor->GetDisplayId() && actor->GetReactState() == REACT_PASSIVE &&
        actor->GetScriptName() == "npc_stormwind_imposter_sloan" && actor->getFaction() == 2789 &&
        !actor->GetUInt32Value(UNIT_FIELD_NPC_FLAGS) && !actor->GetUInt32Value(UNIT_FIELD_NPC_FLAGS2),
        "The phased scene must use the existing Sloan model without the vendor services");
    float const floor = map.GetHeight(actor->GetPhases(), Station.GetPositionX(), Station.GetPositionY(),
        Station.GetPositionZ() + 1.f, true, 5.f, nullptr, actor);
    float const visitorFloor = map.GetHeight(actor->GetPhases(), -8720.5f, 312.f, 101.5f, true, 5.f, nullptr, actor);
    Position const approach{-8720.5f, 312.f, visitorFloor};
    Require(std::abs(floor - Station.GetPositionZ()) < .3f && std::abs(visitorFloor - floor) < 1.f,
        "The vendor station and nearest approach must sit on the lower room floor");
    WorldSession session(0, "Sloan fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    RolePlayer player(session, map, 361489, approach, race);
    player.UpdateZone(1519, 8361);
    player.SetPhaseId({7435}, false);
    Require(player.InSamePhase(vendor) && !player.InSamePhase(actor), "Ordinary players would see the story actor");
    player.Accept(true);
    player.SetPhaseId({Phase}, false);
    PathGenerator route(&player);
    Require(player.InSamePhase(actor) && !player.InSamePhase(vendor) && player.IsWithinLOSInMap(actor) &&
        route.CalculatePath(*actor) && route.GetPathType() == PATHFIND_NORMAL,
        "The lower room must admit the phased quest visitor with an unobstructed approach");
    Require(!player.IsValidAttackTarget(actor) &&
        !player.GetNPCIfCanInteractWith(actor->GetGUID(), UNIT_NPC_FLAG_VENDOR | UNIT_NPC_FLAG_GOSSIP),
        "A quest visitor must not attack or trade with the incapacitated actor");

    auto checkVisual = [&]()
    {
        Aura const* sap = actor->GetAura(CosmeticSap, actor->GetGUID());
        Require(sap && sap->GetDuration() == -1 && !actor->HasAura(CombatSap) && !actor->getVictim() &&
            !actor->isInCombat() && !player.GetQuestObjectiveData(Imposter, Credit),
            "Sloan's indefinite visual must neither engage a player nor grant progression");
    };
    checkVisual();
    actor->AI()->MoveInLineOfSight_Safe(&player);
    actor->Update(65000);
    checkVisual();
    player.RemoveActiveQuest(Imposter);
    player.SetPhaseId({7435}, false);
    Require(!player.InSamePhase(actor), "Abandoning the quest still exposes phased Sloan");
    player.Accept(true);
    player.SetPhaseId({Phase}, false);
    Require(player.InSamePhase(actor), "The next accepted attempt lost the actor");
    checkVisual();
    std::cout << "PASS Sloan native Sap visual, lower floor=" << floor << ", approach length=" << route.GetTotalLength()
        << ", race=" << unsigned(race) << '\n';
}

void CheckTaladorSloan()
{
    Map map(1116, 0, 0, DIFFICULTY_NONE);
    map.LoadGrid(3602.43f, 1682.88f);
    auto* sloan = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, DraenorSloan, DraenorSpawn));
    Require(sloan && sloan->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER) && !sloan->HasAura(CosmeticSap),
        "Talador Sloan lost her original interaction");
    std::cout << "PASS Talador Sloan unchanged\n";
}
}

int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializePrivateImposterFixture(argc, argv);
        auto const* released = std::getenv("LEGION_IMPOSTER_RELEASED_SQL");
        auto const* candidate = std::getenv("LEGION_IMPOSTER_SLOAN_MIGRATION");
        Require(released, "The fixture needs the released Stormwind migrations");
        std::filesystem::path const migrations(released);
        LoadScope(migrations, {migrations / "2026_12_26_09_stormwind_imposter_jasper_sap.sql",
            migrations / "2026_12_26_10_stormwind_imposter_arthur_huwe.sql",
            candidate ? std::filesystem::path(candidate) : std::filesystem::path{}});
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
        HashMapHolder<Conversation>::SetSize(20000);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {1116, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckBarracksSloan(!candidate, RACE_HUMAN);
        if (candidate)
            CheckBarracksSloan(false, RACE_ORC);
        CheckTaladorSloan();
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}
