#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY

#include "CreatureAIRegistry.h"
#include "NPCPackets.h"
#include "ScriptSystem.h"
#include "ScriptedEscortAI.h"
#include "ScriptedGossip.h"
#include "SmartScriptMgr.h"
#include "wailing_caverns.h"
#include <Windows.h>

void AddSC_instance_wailing_caverns();
void AddSC_wailing_caverns();

namespace
{
LONG WINAPI NaralexTrace(EXCEPTION_POINTERS* error)
{
    std::cerr << "POINT native exception " << std::hex << error->ExceptionRecord->ExceptionCode
              << " RVA=" << error->ContextRecord->Rip - reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))
              << " address=" << error->ExceptionRecord->ExceptionInformation[1] << std::dec << std::endl;
    return EXCEPTION_EXECUTE_HANDLER;
}

constexpr uint32 Caverns = 43, Muyoh = 3678, Mutanus = 3654;
constexpr uint32 MuyohSpawn = 201636, StaticMutanusSpawn = 201783;
constexpr uint32 ChooseEscort = GOSSIP_ACTION_INFO_DEF + 1;
constexpr uint32 FirstRuntimeSpawn = 202000;
constexpr uint32 RitualWaves[] = {3636, 5755, 5762, 5763};

struct Fanglord
{
    uint32 Entry;
    uint32 Spawn;
    uint32 State;
};

constexpr Fanglord Fanglords[] = {
    {3669, 201670, TYPE_LORD_COBRAHN},
    {3670, 201671, TYPE_LORD_PYTHAS},
    {3671, 201673, TYPE_LADY_ANACONDRA},
    {3673, 201669, TYPE_LORD_SERPENTIS},
};

void LoadNaralex()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=43 AND guid IN(201635,201636,201669,201670,201671,201673,201783)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(3654,3669,3670,3671,3673)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE script_waypoint SELECT * FROM legion_world.script_waypoint WHERE entry=3678");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3636,3654,3669,3670,3671,3673,5755,5762,5763)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadInstanceTemplate();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    sScriptSystemMgr->LoadScriptTexts();
    sScriptSystemMgr->LoadScriptWaypoints();
    sSmartScriptMgr->LoadSmartAIFromDB();
    LootIdSet used;
    LootTemplates_Creature.LoadAndCollectLootIds(used);
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);
    AIRegistry::Initialize();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_wailing_caverns();
    AddSC_wailing_caverns();
    sScriptMgr->SwapScriptContext(true);

    ObjectAccessor::SetGuidSize(HighGuid::Player, 361299);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 203000);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(FirstRuntimeSpawn);
    HashMapHolder<Pet>::SetSize(400);
    sObjectMgr->LoadCreatures();
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe({{Caverns, {}}});
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Caverns, {}}});
}

Creature* FindActor(InstanceMap& map, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "The original Wailing Caverns placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto const nextGuid = sObjectMgr->GetGenerator<HighGuid::Creature>()->GetNextAfterMaxUsed();
    for (auto live = uint64(FirstRuntimeSpawn); live < nextGuid; ++live)
        if (auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, live)))
            if (creature->GetDBTableGUIDLow() == spawn)
                return creature;
    return nullptr;
}

std::optional<uint32> OpenMuyoh(LootPlayer& player, Creature& muyoh)
{
    Move(player, muyoh.GetNearPosition(2.f, 0.f));
    WorldPackets::NPC::Hello talk{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    talk.Unit = muyoh.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(talk);
    for (auto const& [index, item] : player.PlayerTalkClass->GetGossipMenu().GetMenuItems())
        if (item.Action == ChooseEscort)
            return index;
    return std::nullopt;
}

void LandLethalHit(LootPlayer& player, Creature& victim, Unit& finisher)
{
    Move(player, victim.GetNearPosition(2.f, 0.f));
    if (&finisher != &player)
        finisher.Relocate(player.GetPosition());
    double const health = double(victim.GetHealth(&finisher));
    uint32 const damage = uint32(std::ceil(health * std::max(1.0f, victim.GetHealthMultiplierForTarget(&finisher)))) + 1;
    Require(finisher.DealDamage(&victim, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) > 0 && !victim.IsAlive(),
        "The dungeon creature did not die from real damage");
}

Creature* FollowMuyoh(LootPlayer& player, Creature& muyoh, InstanceScript& instance, bool stopAtFirstWave = false)
{
    std::set<uint32> waves;
    for (uint32 tick = 0; tick < 8500; ++tick)
    {
        if (tick % 20 == 0)
            Move(player, muyoh.GetNearPosition(2.f, 0.f));
        muyoh.Update(100);
        instance.instance->MoveAllCreaturesInMoveList();
        player.Unit::Update(100);
        for (auto entry : RitualWaves)
        {
            std::list<Creature*> enemies;
            muyoh.GetCreatureListWithEntryInGrid(enemies, entry, 90.f);
            for (auto* enemy : enemies)
                if (auto* summon = enemy->ToTempSummon(); summon && summon->GetSummonerGUID() == muyoh.GetGUID() && summon->IsAlive())
                {
                    if (stopAtFirstWave)
                        return summon;
                    waves.insert(entry);
                    LandLethalHit(player, *summon, player);
                }
        }
        if (instance.GetData(TYPE_MUTANUS_THE_DEVOURER) == IN_PROGRESS)
        {
            Require(waves.size() == std::size(RitualWaves), "The authored escort and ritual waves must occur before Mutanus");
            std::list<Creature*> bosses;
            muyoh.GetCreatureListWithEntryInGrid(bosses, Mutanus, 95.f);
            Require(bosses.size() == 1, "The ritual must publish exactly one Mutanus");
            auto* boss = bosses.front()->ToTempSummon();
            Require(boss && boss->IsAlive() && boss->GetSummonerGUID() == muyoh.GetGUID(), "The final boss must belong to this escort attempt");
            return boss;
        }
    }
    std::cout << "POINT escort stopped position=" << muyoh.GetPositionX() << ',' << muyoh.GetPositionY()
              << " waves=" << waves.size() << " parts=" << instance.GetData(TYPE_NARALEX_PART1) << ','
              << instance.GetData(TYPE_NARALEX_PART2) << ',' << instance.GetData(TYPE_NARALEX_PART3) << std::endl;
    return nullptr;
}

void BeginEscort(LootPlayer& player, Creature& muyoh, InstanceScript& instance)
{
    auto selection = OpenMuyoh(player, muyoh);
    Require(selection.has_value(), "Four real Fanglord deaths must offer the escort");
    WorldPackets::NPC::GossipSelectOption choose{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    choose.GossipUnit = muyoh.GetGUID();
    choose.GossipIndex = *selection;
    choose.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    player.GetSession()->HandleGossipSelectOption(choose);
    if (instance.GetData(TYPE_NARALEX_EVENT) != IN_PROGRESS)
    {
        auto* escort = dynamic_cast<npc_escortAI*>(muyoh.AI());
        std::cout << "POINT escort admission state=" << instance.GetData(TYPE_NARALEX_EVENT)
                  << " owner alive=" << player.IsAlive() << " NPC combat=" << muyoh.isInCombat()
                  << " NPC escorting=" << (escort && escort->IsEscorted())
                  << " gossip=" << muyoh.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP)
                  << " distance=" << player.GetDistance(&muyoh) << std::endl;
    }
    Require(instance.GetData(TYPE_NARALEX_EVENT) == IN_PROGRESS, "The native Muyoh gossip selection must start the escort");
    Require(!OpenMuyoh(player, muyoh), "Muyoh must withhold duplicate offers during an active escort");
}

void CheckNaralex()
{
    SetUnhandledExceptionFilter(NaralexTrace);
    LoadNaralex();
    MapInstanced parent(Caverns, 320);
    InstanceMap dungeon(Caverns, 320, 361260, DIFFICULTY_NORMAL, &parent);
    dungeon.CreateInstanceData(nullptr);
    auto* instance = dungeon.GetInstanceScript();
    Require(instance, "The original Wailing Caverns instance script did not load");
    std::cout << "POINT Wailing Caverns instance initialized" << std::endl;
    auto* muyoh = FindActor(dungeon, Muyoh, MuyohSpawn);
    Require(muyoh && muyoh->IsAlive(), "The original Muyoh did not spawn");
    std::cout << "POINT original Muyoh published" << std::endl;
    LootPlayer player(KeepSession(dungeon, "Muyoh Wailing Caverns escort"), dungeon, 361230, muyoh->GetPosition());
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(20);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(20));
    player.GetSession()->SetServerControlledPlayer();
    std::cout << "POINT prepared Wailing Caverns visitor" << std::endl;
    Require(!OpenMuyoh(player, *muyoh), "Muyoh must withhold the escort before the four Fanglords die");
    std::cout << "POINT initial Muyoh gossip opened" << std::endl;

    for (auto const& fang : Fanglords)
    {
        std::cout << "POINT loading Wailing Caverns Fanglord " << fang.Entry << std::endl;
        auto* creature = FindActor(dungeon, fang.Entry, fang.Spawn);
        Require(creature && creature->IsAlive(), "An original Fanglord did not spawn");
        if (fang.State == TYPE_LORD_SERPENTIS)
        {
            Move(player, creature->GetNearPosition(2.f, 0.f));
            LootPet pet(player, dungeon);
            pet.*Access(CoinPetOwner{}) = true;
            pet.setFaction(player.getFaction());
            pet.SetLevel(player.getLevel());
            LandLethalHit(player, *creature, pet);
        }
        else
            LandLethalHit(player, *creature, player);
        if (fang.State != TYPE_LORD_SERPENTIS)
            Require(!OpenMuyoh(player, *muyoh), "Muyoh must withhold the escort with living Fanglords");
    }

    if (!std::getenv("LEGION_NARALEX_FIXED"))
    {
        Require(!OpenMuyoh(player, *muyoh) && instance->GetData(TYPE_LORD_SERPENTIS) != DONE,
            "The stock run did not reproduce Muyoh's missing escort offer");
        auto* staticMutanus = FindActor(dungeon, Mutanus, StaticMutanusSpawn);
        Require(staticMutanus && staticMutanus->IsAlive(), "The stock run did not reproduce the prematurely placed Mutanus");
        std::cout << "EXPECTED COUNTERFACTUAL Muyoh missed four real Fanglord deaths and Mutanus existed before the ritual\n";
        return;
    }

    Require(!FindActor(dungeon, Mutanus, StaticMutanusSpawn), "Mutanus must not be published before the escort");
    BeginEscort(player, *muyoh, *instance);
    auto* ambusher = FollowMuyoh(player, *muyoh, *instance, true);
    Require(ambusher, "Muyoh must encounter the first original ambush");
    auto const ambusherGuid = ambusher->GetGUID();
    uint32 const defeat = uint32(std::ceil(double(muyoh->GetHealth(ambusher)) *
        std::max(1.0f, muyoh->GetHealthMultiplierForTarget(ambusher)))) + 1;
    Require(ambusher->DealDamage(muyoh, defeat, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) > 0 && !muyoh->IsAlive(),
        "The real ambush must be able to defeat Muyoh");
    dungeon.RemoveAllObjectsInRemoveList();
    Require(instance->GetData(TYPE_NARALEX_EVENT) == FAIL && !dungeon.GetCreature(ambusherGuid) && !player.HasAchieved(630),
        "Muyoh's defeat must clean up his ambush without assigning completion");
    muyoh->Respawn(true, 0);
    muyoh->Respawn();
    auto* escort = dynamic_cast<npc_escortAI*>(muyoh->AI());
    Require(escort, "Muyoh must retain the original escort AI after respawn");
    for (uint32 tick = 0; tick < 30 && escort->IsEscorted(); ++tick)
        muyoh->Update(100);
    dungeon.MoveAllCreaturesInMoveList();
    Require(muyoh->IsAlive() && !escort->IsEscorted(), "Muyoh's original respawn must allow the escort to be retried");
    BeginEscort(player, *muyoh, *instance);
    auto* mutanus = FollowMuyoh(player, *muyoh, *instance);
    Require(mutanus, "The original waypoint route and ritual did not reach Mutanus");
    Require(instance->GetData(TYPE_NARALEX_EVENT) == IN_PROGRESS, "Publishing Mutanus must leave the ritual in progress");
    {
        Move(player, mutanus->GetNearPosition(2.f, 0.f));
        LootPet pet(player, dungeon);
        pet.*Access(CoinPetOwner{}) = true;
        pet.setFaction(player.getFaction());
        pet.SetLevel(player.getLevel());
        LandLethalHit(player, *mutanus, pet);
    }
    Require(instance->GetData(TYPE_MUTANUS_THE_DEVOURER) == DONE, "The real pet finisher must finish the one owned Mutanus encounter");
    for (uint32 tick = 0; tick < 600 && instance->GetData(TYPE_NARALEX_EVENT) != DONE; ++tick)
    {
        muyoh->Update(100);
        if (auto* naralex = dungeon.GetCreature(instance->GetGuidData(DATA_NARALEX)))
            naralex->Update(100);
        dungeon.MoveAllCreaturesInMoveList();
    }
    Require(instance->GetData(TYPE_NARALEX_EVENT) == DONE, "The existing ritual outro must end after the real boss death");
    Require(muyoh->GetDisplayId() == 20857 && muyoh->GetExactDist(144.375443f, 281.045837f, -82.477135f) < 3.f,
        "Muyoh must use his crow display and reach the original exit before disappearing");
    Require(player.HasAchieved(630), "The completed Wailing Caverns ritual must award its original achievement");
    Require(!OpenMuyoh(player, *muyoh), "A completed instance must never offer another escort");
    std::string const completed = instance->GetSaveData();
    instance->Load(completed.c_str());
    Require(instance->GetData(TYPE_MUTANUS_THE_DEVOURER) == DONE && !OpenMuyoh(player, *muyoh), "Loading the completed instance must preserve the ritual result");
    std::cout << "PASS fanglords, gossip, actual escort defeat and retry, original waypoints and four waves, pet finisher, achievement and outro" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckNaralex, false); }
