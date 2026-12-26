// The original entrance pair and native Detheroc transition on the Stormwind map.
#define IMPOSTER_DETHEROC_NATIVE_SUPPORT_ONLY
#include "NativeImposterDetheroc.cpp"
#include "Conversation.h"
#include "PathGenerator.h"

namespace
{
constexpr uint32 EntranceTaoshi = 111321;
constexpr uint32 EntranceRomano = 111322;
constexpr uint64 EntranceTaoshiGuid = 11711849;
constexpr uint64 EntranceRomanoGuid = 11712101;
Position const Room{-8701.2f, 335.1f, 102.03f};

struct Barracks
{
    explicit Barracks(Map& map)
    {
        map.LoadGrid(Room.GetPositionX(), Room.GetPositionY());
        map.LoadGrid(-8729.74f, 309.946f);
        map.LoadGrid(-8702.96f, 314.622f);
        Boss = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Disguise, UpperSpawn));
        Taoshi = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, EntranceTaoshi, EntranceTaoshiGuid));
        Romano = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, EntranceRomano, EntranceRomanoGuid));
        Require(Boss && Taoshi && Romano && Boss->IsAlive(), "The three released Stormwind actors did not load");
    }

    void Tick(uint32 duration)
    {
        for (uint32 elapsed = 0; elapsed < duration; elapsed += 50)
        {
            if (Boss->IsAlive())
            {
                Boss->Unit::Update(50);
                Boss->AI()->UpdateAI(50);
            }
            Taoshi->Update(50);
            Romano->Update(50);
            Boss->GetMap()->MoveAllCreaturesInMoveList();
        }
    }

    void BeginReveal(RolePlayer& player)
    {
        player.Move(Boss->GetNearPosition(1.f, 0));
        Require(player.Attack(Boss, true), "The active Rogue could not pull the disguise");
        Boss->AI()->AttackStart(&player);
        player.DealDamage(Boss, uint32(Boss->GetMaxHealth()), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Tick(50);
        Require(Boss->HasAura(LegionAegis) && Taoshi->getVictim() != Boss, "Taoshi joined the shield windup");
        Tick(ShieldWindup);
        Require(Boss->HasAura(DemonicTeleport) && Boss->GetEntry() == Disguise && Taoshi->getVictim() != Boss,
            "Taoshi joined during the upstairs reveal aura");
    }

    void Reveal(RolePlayer& player)
    {
        BeginReveal(player);
        CompleteReveal(player);
    }

    void CompleteReveal(RolePlayer& player)
    {
        for (unsigned elapsed = 0; elapsed < ArrivalCheckWait && Boss->GetEntry() != Revealed; elapsed += 50)
            Tick(50);
        auto const* landing = sSpellMgr->GetSpellTargetPosition(Transport);
        Require(landing && Boss->GetEntry() == Revealed && !Boss->HasAura(LegionAegis) &&
            Boss->GetExactDist(landing->target_X, landing->target_Y, landing->target_Z) < 0.75f &&
            Boss->GetLootRecipient() == &player && !player.GetQuestObjectiveData(Imposter, Credit),
            "Expected the actual lower-floor arrival with the player's tap and no victory");
        player.Move(Boss->GetNearPosition(1.f, 0));
    }

    void VerifyAssistance(RolePlayer& player)
    {
        PathGenerator path(Taoshi);
        Require(path.CalculatePath(*Boss) && path.GetPathType() == PATHFIND_NORMAL,
            "Taoshi's original station has no native route to the boss");
        uint64 const before = Boss->GetHealth();
        for (unsigned elapsed = 0; elapsed < 8000 && Boss->GetHealth() == before; elapsed += 50)
            Tick(50);
        std::cout << "POINT assist route=" << path.GetTotalLength() << " range=" << Taoshi->GetExactDist(Boss)
            << " damage=" << before - Boss->GetHealth() << '\n';
        Require(Taoshi->getVictim() == Boss && Taoshi->IsWithinMeleeRange(Boss) && Taoshi->IsWithinLOSInMap(Boss) &&
            Boss->GetHealth() < before && Boss->getVictim() == &player && Boss->GetLootRecipient() == &player &&
            Boss->getThreatManager().getThreat(Taoshi) == 0.f && !Romano->isInCombat() &&
            !player.GetQuestObjectiveData(Imposter, Credit),
            "Taoshi did not land a native swing while preserving player threat, tap and progression");
        uint32 const maximum = uint32(Boss->GetMaxHealth());
        uint32 const limit = uint32(Boss->CountPctFromMaxHealth(1));
        Require(Taoshi->DealDamage(Boss, maximum, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) == limit,
            "Taoshi's scaled assistance exceeded its per-hit health cap");
        Tick(50);
    }

    void VerifyHome()
    {
        Require(!Taoshi->getVictim() && !Taoshi->isInCombat() &&
            Taoshi->GetExactDist(Taoshi->GetHomePosition()) < 0.75f,
            "Taoshi did not clear the old fight and return to her station");
    }

    Creature* Boss = nullptr;
    Creature* Taoshi = nullptr;
    Creature* Romano = nullptr;
};

void CheckAssist(bool baseline, uint8 race, Finisher finisher)
{
    Map map(0, 0, 0, DIFFICULTY_NONE);
    Barracks room(map);
    WorldSession playerSession(0, "Taoshi assist fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession memberSession(0, "Taoshi assist member", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    RolePlayer player(playerSession, map, 361471, Room, race);
    RolePlayer member(memberSession, map, 361472, Room, race);
    player.UpdateZone(1519, 8361);
    player.Accept(true);
    player.SetPhaseId({Phase}, false);
    member.SetPhaseId({Phase}, false);
    room.Tick(3000);
    std::cout << "POINT entrance quest=" << int(player.GetQuestStatus(Imposter)) << " phase=" << player.HasPhaseId(Phase)
        << " Taoshi target=" << (room.Taoshi->getVictim() == room.Romano)
        << " Romano target=" << (room.Romano->getVictim() == room.Taoshi) << '\n';
    Require(room.Taoshi->getVictim() == room.Romano && room.Romano->getVictim() == room.Taoshi,
        "The original entrance pair did not fight before Detheroc engaged");

    if (!baseline && finisher == Finisher::Player)
    {
        room.BeginReveal(player);
        room.Boss->AddUnitState(UNIT_STATE_IN_FLIGHT);
        bool refusedNativeTransfer = false;
        for (unsigned elapsed = 0; elapsed < 2000; elapsed += 50)
        {
            room.Tick(50);
            refusedNativeTransfer |= room.Boss->HasAura(Transport);
        }
        Require(refusedNativeTransfer && room.Boss->GetEntry() == Disguise && room.Taoshi->getVictim() != room.Boss,
            "Refused native transport incorrectly started Taoshi's assist");
        player.RemoveActiveQuest(Imposter);
        room.Boss->ClearUnitState(UNIT_STATE_IN_FLIGHT);
        room.Tick(6000);
        Require(room.Boss->IsFullHealth() && !room.Boss->isInCombat(), "The refused attempt stayed in combat after cancellation");
        room.VerifyHome();
        player.Accept(true);
        player.SetPhaseId({Phase}, false);
        std::cout << "PASS refused native transport kept Taoshi at the entrance and allowed retry\n";
    }

    room.Reveal(player);
    if (baseline)
    {
        room.Tick(7000);
        Require(room.Taoshi->getVictim() != room.Boss && !player.GetQuestObjectiveData(Imposter, Credit),
            "The previous build already sent the entrance Taoshi to Detheroc");
        std::cout << "COUNTERFACTUAL Taoshi never joined the revealed Detheroc\n";
        return;
    }

    room.VerifyAssistance(player);
    if (finisher == Finisher::Player)
    {
        player.RemoveActiveQuest(Imposter);
        room.Tick(12000);
        room.VerifyHome();
        Require(room.Boss->GetEntry() == Disguise && room.Boss->IsFullHealth(), "The abandoned encounter did not reset");

        player.Accept(true);
        player.SetPhaseId({Phase}, false);
        room.Taoshi->SetPhaseId({7435}, false);
        room.Reveal(player);
        room.Tick(1500);
        Require(room.Taoshi->getVictim() != room.Boss && room.Boss->isInCombat() && room.Boss->GetLootRecipient() == &player,
            "A phased-out Taoshi joined or blocked the real fight");
        room.Taoshi->SetPhaseId({Phase}, false);
        room.VerifyAssistance(player);
        std::cout << "PASS abandonment, real retry and bounded late arrival after Taoshi was out of phase\n";
    }

    member.Move(room.Boss->GetNearPosition(2.f, 0));
    member.Accept(true);
    member.SetPhaseId({Phase}, false);
    ScopedParty party({&player, &member});
    uint64 const floor = room.Boss->CountPctFromMaxHealth(5) + 1;
    room.Boss->SetHealth(floor + 1);
    uint32 const maximum = uint32(room.Boss->GetMaxHealth());
    room.Taoshi->DealDamage(room.Boss, maximum, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(room.Boss->GetHealth() == floor && room.Boss->GetLootRecipient() == &player &&
        !player.GetQuestObjectiveData(Imposter, Credit), "Taoshi crossed the finale boundary or stole the tap");
    Require(room.Taoshi->DealDamage(room.Boss, maximum, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) == 0,
        "Taoshi could finish Detheroc after reaching the assistance floor");
    player.DealDamage(room.Boss, uint32(floor / 4), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    room.Tick(500);
    Conversation* finale = nullptr;
    auto countFinales = [&]()
    {
        unsigned count = 0;
        for (uint32 low = 0; low < 20000; ++low)
            if (auto* conversation = HashMapHolder<Conversation>::FindLow(low);
                conversation && conversation->GetMap() == &map && conversation->GetEntry() == 3183)
            {
                finale = conversation;
                ++count;
            }
        return count;
    };
    unsigned const earlyFinales = countFinales();
    auto const* taoshiSpeaker = finale ? finale->GetCreature(1) : nullptr;
    Require(taoshiSpeaker && taoshiSpeaker->GuidLow == room.Taoshi->GetGUID().GetLowPart() &&
        taoshiSpeaker->GuidHight == room.Taoshi->GetGUID().GetHighPart(),
        "Crossing the finale threshold did not publish the real Taoshi as its speaker");

    if (finisher == Finisher::Pet)
    {
        DungeonPet pet(member, map);
        pet.SetPhaseId({Phase}, false);
        pet.*Access(InnPetControlTag{}) = true;
        pet.DealDamage(room.Boss, maximum, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }
    else if (finisher == Finisher::Guardian)
    {
        DungeonGuardian guardian(member, map);
        guardian.SetPhaseId({Phase}, false);
        guardian.*Access(InnPetControlTag{}) = true;
        guardian.DealDamage(room.Boss, maximum, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }
    else
        player.DealDamage(room.Boss, maximum, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);

    Require(!room.Boss->IsAlive() && !room.Taoshi->getVictim() && !room.Taoshi->isInCombat() &&
        player.GetQuestObjectiveData(Imposter, Credit) == 1 && member.GetQuestObjectiveData(Imposter, Credit) == 1,
        "The ordinary finishing blow did not award native group credit and end Taoshi's attacks");
    Require(countFinales() == earlyFinales, "The finishing blow replayed the already-published native finale");
    Position const dialoguePosition = room.Taoshi->GetPosition();
    room.Tick(10000);
    Require(room.Taoshi->GetExactDist(dialoguePosition) < 0.75f, "Taoshi left during the authored finale dialogue window");
    room.Boss->AI()->JustDied(&player);
    room.Tick(15000);
    room.VerifyHome();
    Require(player.GetQuestObjectiveData(Imposter, Credit) == 1, "A repeated death duplicated quest credit");
    finale->Remove();
    map.RemoveAllObjectsInRemoveList();
    std::cout << "PASS Taoshi assist, native victory and return home for race " << unsigned(race)
        << " finisher=" << int(finisher) << '\n';
}
}

#ifndef IMPOSTER_TAOSHI_ASSIST_SUPPORT_ONLY
int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializePrivateImposterFixture(argc, argv);
        auto const* released = std::getenv("LEGION_IMPOSTER_RELEASED_SQL");
        Require(released, "The fixture needs the released Stormwind migrations");
        bool const baseline = std::getenv("LEGION_IMPOSTER_TAOSHI_BASELINE") != nullptr;
        auto const jasper = std::filesystem::path(released) / "2026_12_26_09_stormwind_imposter_jasper_sap.sql";
        auto const arthur = std::filesystem::path(released) / "2026_12_26_10_stormwind_imposter_arthur_huwe.sql";
        LoadScope(released, {!baseline && std::filesystem::exists(jasper) ? jasper : std::filesystem::path{},
            !baseline && std::filesystem::exists(arthur) ? arthur : std::filesystem::path{}});
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 100.f);
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
        HashMapHolder<Conversation>::SetSize(20000);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckAssist(baseline, RACE_HUMAN, Finisher::Player);
        if (!baseline)
        {
            CheckAssist(false, RACE_ORC, Finisher::Pet);
            CheckAssist(false, RACE_HUMAN, Finisher::Guardian);
            CheckDefeat(RACE_HUMAN, Finisher::Player);
        }
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}
#endif
