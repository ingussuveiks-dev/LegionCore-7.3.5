#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "MoveSpline.h"
#include "MovementPackets.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

void AddSC_uldum_fusion_core();

namespace
{
constexpr uint32 Uldum = 1, Wibson = 27778, Gnomebliteration = 27779, FusionConsole = 46750;
constexpr uint32 Orb = 46372, Gnome = 46384, Credit = 46394;

void LoadFusionCore()
{
    LoadBarrensQuests(
#include "NativeUldumFusionCore.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=118574");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=27779");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=27779");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=46750");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(86418,86419)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_summon_groups AS SELECT * FROM legion_world.creature_summon_groups WHERE summonerId=46372");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=18 AND SourceGroup=46750) OR (SourceTypeOrReferenceId=13 AND SourceEntry=86419)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadTempSummons();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913800);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Uldum,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Uldum,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_uldum_fusion_core();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

void Click(LootPlayer& player, Creature& console)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = console.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

Creature* DrivenBy(LootPlayer& player)
{
    auto vehicle = player.GetVehicleBase();
    auto orb = vehicle ? vehicle->ToTempSummon() : nullptr;
    if (orb && orb->GetEntry() == Orb && orb->GetSummonerGUID() == player.GetGUID() &&
        orb->GetVehicleKit() && orb->GetVehicleKit()->GetPassenger(0) == &player)
        return orb;
    return nullptr;
}

void Tick(LootPlayer& player, Map& map, uint32 millis)
{
    for (uint32 elapsed = 0; elapsed < millis; elapsed += 100)
    {
        player.Unit::Update(100);
        std::list<Creature*> orbs;
        GetCreatureListWithEntryInGrid(orbs, &player, Orb, 700.0f);
        for (auto actor : orbs)
        {
            auto orb = actor->ToTempSummon();
            if (!orb || orb->GetSummonerGUID() != player.GetGUID())
                continue;
            orb->Update(100);
            std::list<Creature*> targets;
            orb->GetCreatureListWithEntryInGrid(targets, Gnome, 90.0f);
            for (auto target : targets)
                if (auto gnome = target->ToTempSummon(); gnome && gnome->GetSummonerGUID() == player.GetGUID())
                    gnome->Update(100);
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
        if (player.IsBeingTeleportedNear())
        {
            WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
            ack.MoverGUID = player.GetGUID();
            player.GetSession()->HandleMoveTeleportAck(ack);
        }
    }
}

Creature* FindAvailableGnome(Creature& orb, LootPlayer& player)
{
    std::list<Creature*> targets;
    orb.GetCreatureListWithEntryInGrid(targets, Gnome, 70.0f);
    for (auto target : targets)
        if (auto gnome = target->ToTempSummon(); gnome && gnome->GetSummonerGUID() == player.GetGUID() &&
            gnome->IsAlive() && !gnome->IsDespawn() && !gnome->GetVehicle())
            return gnome;
    return nullptr;
}

void CheckFusionCore()
{
    LoadFusionCore();
    Map map(Uldum, 338, 0, DIFFICULTY_NONE);
    auto data = sObjectMgr->GetCreatureData(118574);
    Require(data && data->id == FusionConsole, "The original Fusion Core placement is missing");
    map.LoadGrid(data->posX, data->posY);
    auto console = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Uldum, FusionConsole, 118574));
    Require(console && console->IsAlive(), "The original Fusion Core did not load");

    LootPlayer player(KeepSession(map, "Fusion Core driver"), map, 800, console->GetPosition());
    LootPlayer observer(KeepSession(map, "Fusion Core observer"), map, 801, console->GetPosition());
    bool const horde = sConfigMgr->GetBoolDefault("NativeUldumFusionCore.Horde", false);
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    PrepareVisitor(observer, horde ? RACE_HUMAN : RACE_ORC);
    player.SetLevel(85);
    observer.SetLevel(85);
    Click(observer, *console);
    Tick(observer, map, 500);
    Require(!DrivenBy(observer), "A player without the quest launched a Flame Core");

    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Wibson);
    Accept(player, *console, Gnomebliteration);
    Tick(player, map, 1000);
    auto orb = DrivenBy(player);
    Require(orb && orb->HasQuestObjectScope() && !player.GetQuestObjectiveData(Gnomebliteration, Credit),
        "Accepting did not board the original scoped driver seat or granted credit in the air");
    Tick(player, map, 9000);
    if (DrivenBy(player) == orb && !orb->HasAura(86420))
        std::cerr << "Fusion Core launch position " << orb->GetPositionX() << ' ' << orb->GetPositionY() << ' ' << orb->GetPositionZ()
            << ", spline finished=" << orb->movespline->Finalized() << '\n';
    Require(DrivenBy(player) == orb && orb->HasAura(86420), "The authored launch did not reach the ground and arm the native trample aura");

    auto victim = FindAvailableGnome(*orb, player);
    Require(victim != nullptr, "The private Crazed Gnome field did not load after landing");
    Move(observer, victim->GetPosition());
    Require(!observer.canSeeOrDetect(victim), "An unrelated player saw the private Crazed Gnome");
    uint32 const before = player.GetQuestObjectiveData(Gnomebliteration, Credit);
    map.CreatureRelocation(orb, victim->GetPositionX(), victim->GetPositionY(), victim->GetPositionZ(), victim->GetOrientation());
    Tick(player, map, 600);
    uint32 const after = player.GetQuestObjectiveData(Gnomebliteration, Credit);
    if (after == before)
    {
        std::cerr << "Trample fixture distance=" << orb->GetExactDist(victim) << " scope=" <<
            (orb->GetQuestObjectScope().lock() == victim->GetQuestObjectScope().lock()) << " lineOfSight=" <<
            orb->IsWithinLOSInMap(victim) << " gnomeVehicle=" << (victim->GetVehicleBase() == orb) << '\n';
        std::cerr << "Trample direct cast at physical contact returned " << unsigned(orb->CastSpell(victim, 86419, true)) << '\n';
        Tick(player, map, 700);
        std::cerr << "Trample counter after direct cast=" << player.GetQuestObjectiveData(Gnomebliteration, Credit) << '\n';
    }
    Require(after > before && !observer.GetQuestObjectiveData(Gnomebliteration, Credit), "The real contact aura failed to credit the driver or credited the observer");
    uint32 const settled = after;
    Tick(player, map, 1500);
    Require(player.GetQuestObjectiveData(Gnomebliteration, Credit) == settled, "A captured gnome repeatedly credited the driver");

    ObjectGuid oldOrb = orb->GetGUID();
    player.ExitVehicle();
    Tick(player, map, 600);
    Require(!DrivenBy(player) && player.IsWithinDistInMap(console, 6.0f) && !map.GetCreature(oldOrb) &&
        player.GetQuestObjectiveData(Gnomebliteration, Credit) == settled, "Exiting left an old orb, failed to return, or lost accepted progress");
    Click(player, *console);
    Tick(player, map, 10000);
    orb = DrivenBy(player);
    Require(orb && orb->GetGUID() != oldOrb && orb->HasAura(86420), "The original Fusion Core could not launch an interrupted attempt again");

    sScriptMgr->OnPlayerBeforeLogout(&player);
    Require(!DrivenBy(player) && player.IsBeingTeleportedNear() && player.GetTeleportDest().GetExactDist(
        console->GetPositionX(), console->GetPositionY(), console->GetPositionZ()) < 2.0f,
        "Logout did not prepare a safe return before character persistence");
    Tick(player, map, 600);
    Require(player.IsWithinDistInMap(console, 6.0f) && player.GetQuestObjectiveData(Gnomebliteration, Credit) >= settled,
        "The saved return lost valid earlier progress");
    Click(player, *console);
    Tick(player, map, 10000);
    Require(DrivenBy(player) != nullptr, "A returned driver could not start a fresh accepted ride");

    auto spawnPoints = sObjectMgr->GetSummonGroup(Orb, SUMMONER_TYPE_CREATURE, 0);
    Require(spawnPoints && spawnPoints->size() == 329, "The authored Uldum field did not load");
    std::size_t next = 0;
    for (uint32 stroke = 0; stroke < 3200 && player.GetQuestStatus(Gnomebliteration) == QUEST_STATUS_INCOMPLETE; ++stroke)
    {
        orb = DrivenBy(player);
        Require(orb != nullptr, "The real orb expired before the authored field could give all 1000 credits");
        victim = FindAvailableGnome(*orb, player);
        Position const& contact = victim ? victim->GetPosition() : spawnPoints->at(next++ % spawnPoints->size()).pos;
        map.CreatureRelocation(orb, contact.GetPositionX(), contact.GetPositionY(), contact.GetPositionZ(), contact.GetOrientation());
        Tick(player, map, victim ? 300 : 800);
    }
    Tick(player, map, 1000);
    Require(player.GetQuestStatus(Gnomebliteration) == QUEST_STATUS_COMPLETE && !DrivenBy(player) &&
        player.GetQuestObjectiveData(Gnomebliteration, Credit) == 1000 && player.IsWithinDistInMap(console, 6.0f),
        "The final physical capture failed to end the ride and return the player to the real receiver");
    Reward(player, *console, Gnomebliteration);
    Require(player.GetQuestRewardStatus(Gnomebliteration), "The real Fusion Core failed to reward the completed quest");
    std::cout << "PASS native Gnomebliteration boarding, landing, 1000 personal captures, exit/retry, and reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckFusionCore, false);
}
