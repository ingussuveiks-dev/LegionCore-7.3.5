// Isolated native fixture for the phased actors at the SI:7 entrance.
#define IMPOSTER_DETHEROC_NATIVE_SUPPORT_ONLY
#include "NativeImposterDetheroc.cpp"
#include "PathGenerator.h"

void AddSC_stormwind_imposter_entrance_duel();

namespace
{
constexpr uint32 TaoshiEntry = 111321;
constexpr uint32 RomanoEntry = 111322;
constexpr uint64 TaoshiGuid = 11711849;
constexpr uint64 RomanoGuid = 11712101;
constexpr uint64 TrainerGuid = 265949;
constexpr uint64 JasperGuid = 11711852;
Position const Room{-8701.2f, 335.1f, 102.03f};

void LoadEntranceData(char const* migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowTable("creature_template", "entry IN(111321,111322,13283,106000)");
    ShadowTable("creature", "guid IN(11711849,11711852,265949)");
    ShadowTable("creature_action", "entry IN(111321,111322)");
    ShadowTable("creature_template_addon", "entry IN(111321,111322,13283,106000)");
    ShadowTable("creature_addon", "guid IN(11711849,11711852,11712101,265949)");
    ShadowTable("waypoint_data", "id IN(11711849,11712101,111321,111322,265949)");
    if (migration)
        for (unsigned repeat = 0; repeat < 2; ++repeat)
        {
            std::ifstream input(migration);
            Require(bool(input), "The staged entrance migration is missing");
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    if (migration)
        AddSC_stormwind_imposter_entrance_duel();
    sScriptMgr->SwapScriptContext(true);

    DisableMgr::LoadDisables();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadQuests();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadCreatureActionData();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureAddons();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
}

void CheckEntrance(Map& map, bool migrated)
{
    map.LoadGrid(Room.GetPositionX(), Room.GetPositionY());
    auto* taoshi = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, TaoshiEntry, TaoshiGuid));
    auto* romano = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, RomanoEntry, RomanoGuid));
    auto* trainer = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, 13283, TrainerGuid));
    auto* jasper = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, 106000, JasperGuid));
    Require(taoshi && trainer && jasper && trainer->HasPhaseId(7435) && !trainer->HasPhaseId(Phase),
        "Expected the original Taoshi, Jasper and separately phased trainer");

    auto const* taoshiActions = sObjectMgr->GetCreatureActionData(TaoshiEntry);
    auto const* romanoActions = sObjectMgr->GetCreatureActionData(RomanoEntry);
    Require(taoshiActions && taoshiActions->size() == 1 && taoshiActions->front().target == RomanoEntry &&
        romanoActions && romanoActions->size() == 1 && romanoActions->front().target == TaoshiEntry,
        "The original creature_action pairing changed");
    if (!migrated)
    {
        Require(!romano && !taoshi->getVictim(), "The baseline must be missing Taoshi's entrance opponent");
        std::cout << "COUNTERFACTUAL the native entrance pairing has no phased Romano to fight\n";
        return;
    }

    Require(romano && romano->HasPhaseId(Phase) && !romano->InSamePhase(trainer) &&
        romano->GetScriptName() == "npc_stormwind_imposter_entrance_duel" &&
        taoshi->GetScriptName() == romano->GetScriptName(), "The phased actors did not bind the same entrance script");
    float const floor = map.GetHeight(romano->GetPhases(), romano->GetPositionX(), romano->GetPositionY(),
        romano->GetPositionZ() + 1.f, true, 5.f, nullptr, romano);
    Require(std::abs(floor - romano->GetPositionZ()) < 0.3f && taoshi->IsWithinLOSInMap(romano) &&
        taoshi->GetExactDist(romano) < 11.f, "The original trainer station is inaccessible from Taoshi");
    PathGenerator approach(romano);
    Require(approach.CalculatePath(*taoshi) && approach.GetPathType() == PATHFIND_NORMAL,
        "The native mesh cannot route Romano to Taoshi");
    std::cout << "POINT Romano floor=" << floor << " path=" << approach.GetTotalLength() << '\n';

    uint64 const taoshiHealth = taoshi->GetHealth();
    uint64 const romanoHealth = romano->GetHealth();
    auto tick = [&](unsigned steps)
    {
        for (unsigned step = 0; step < steps; ++step)
        {
            taoshi->Update(100);
            romano->Update(100);
            map.MoveAllCreaturesInMoveList();
        }
    };
    auto checkIdle = [&]()
    {
        tick(60);
        Require(!taoshi->getVictim() && !romano->getVictim() && !taoshi->isInCombat() && !romano->isInCombat(),
            "The entrance duel stayed active without an eligible witness");
        Require(taoshi->GetExactDist(taoshi->GetHomePosition()) < 0.5f &&
            romano->GetExactDist(romano->GetHomePosition()) < 0.5f, "The actors did not return to their own stations");
    };
    checkIdle();

    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        WorldSession session(0, "SI:7 entrance duel", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
        RolePlayer visitor(session, map, 361467 + race, Room, race);
        visitor.UpdateZone(1519, 8361);
        visitor.SetPhaseId({Phase}, false);
        visitor.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        Require(visitor.IsWithinLOSInMap(taoshi), "The fixture witness cannot see Taoshi from the entrance room");
        checkIdle();
        visitor.Accept(true);

        visitor.SetPhaseId({7435}, false);
        Require(visitor.canSeeOrDetect(trainer) && !visitor.canSeeOrDetect(romano), "The ordinary trainer leaked into the quest phase");
        checkIdle();
        visitor.SetPhaseId({Phase}, false);
        visitor.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        checkIdle();
        visitor.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_ROGUE);

        tick(120);
        Require(taoshi->getVictim() == romano && romano->getVictim() == taoshi &&
            taoshi->isInCombat() && romano->isInCombat() && taoshi->IsWithinMeleeRange(romano),
            "The actual phased pair did not meet and trade melee swings");
        taoshi->AI()->AttackStart(&visitor);
        romano->AI()->AttackStart(jasper);
        Require(taoshi->getVictim() == romano && romano->getVictim() == taoshi &&
            !visitor.IsValidAttackTarget(romano) && !visitor.IsValidAttackTarget(taoshi) && !visitor.isInCombat(),
            "The native fight was redirected onto the player or Jasper");
        Require(visitor.DealDamage(romano, uint32(romanoHealth), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) == 0,
            "A lethal player hit interrupted the scene");
        {
            DungeonPet pet(visitor, map);
            pet.SetPhaseId({Phase}, false);
            pet.*Access(InnPetControlTag{}) = true;
            Require(pet.DealDamage(taoshi, uint32(taoshiHealth), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) == 0,
                "A lethal pet hit interrupted the scene");
        }
        Require(taoshi->GetHealth() == taoshiHealth && romano->GetHealth() == romanoHealth &&
            !visitor.GetQuestObjectiveData(Imposter, Credit), "Sparring changed actor health or advanced the quest");

        visitor.RemoveActiveQuest(Imposter);
        checkIdle();
        visitor.Accept(true);
        tick(120);
        Require(romano->getVictim() == taoshi, "Fresh acceptance did not rearm the entrance duel");
        visitor.KilledMonsterCredit(Credit);
        checkIdle();
        std::cout << "PASS entrance duel, native approach, phase, actor scope, abandonment and victory for race " << unsigned(race) << '\n';
    }
}
}

int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializePrivateImposterFixture(argc, argv);
        auto const* migration = std::getenv("LEGION_IMPOSTER_ENTRANCE_MIGRATION");
        LoadEntranceData(migration);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        Map map(0, 0, 0, DIFFICULTY_NONE);
        CheckEntrance(map, migration != nullptr);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}
