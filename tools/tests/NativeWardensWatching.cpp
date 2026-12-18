#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectAI.h"
#include "GameObjectModel.h"
#include "Group.h"
#include "GroupMgr.h"
#include "LootMgr.h"
#include "ScriptsData.h"
#include "WardensWatching.h"
#include <fstream>
#include <thread>

void AddSC_molten_front_wardens();

struct WardenGroupGuidTag { using Type = ObjectGuid Group::*; friend Type Access(WardenGroupGuidTag); };
template struct FixtureAccess<WardenGroupGuidTag, &Group::m_guid>;

namespace
{
using namespace WardensWatching;
constexpr uint32 Marin = 52494;
constexpr uint32 Saynna = 52493;
constexpr uint32 Druid = 52872;
constexpr uint32 Marks = 416;
constexpr uint64 MarinSpawn = 183506;
constexpr uint64 SaynnaSpawn = 183461;
constexpr uint64 DruidSpawn = 183797;
constexpr uint64 OtherDruidSpawn = 183801;

void LoadWardenInputs()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(183461,183506,183797,183801)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=29192");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=29192");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=97565");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell=97561");

    char const* migration = std::getenv("LEGION_WARDEN_UPDATE");
    Require(migration, "Set the staged Warden migration path");
    std::ifstream update(migration);
    Require(bool(update), "The staged Warden migration is missing");
    for (std::string statement; std::getline(update, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID=29192");
    LoadBarrensQuests(query.c_str(), 1);
    auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(QuestId));
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_REPEATABLE);
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_molten_front_wardens();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellAreas();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 915000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 915000);
    sObjectMgr->LoadCreatures();
    LoadLootTemplates_Creature();
    LoadGameObjectModelList(sWorld->GetDataPath());
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
}

Creature& SpawnMoltenFrontActor(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == MapId, "The original Molten Front spawn is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
    Require(actor, "The original Molten Front spawn did not load");
    return *actor;
}

void TickTrap(GameObject& trap)
{
    auto const end = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    do
    {
        GameTime::UpdateGameTimers();
        trap.Update(1000);
        if (trap.getLootState() == GO_JUST_DEACTIVATED)
            return;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    } while (std::chrono::steady_clock::now() < end);
}

void CheckWarden(uint8 race, bool petHit)
{
    Map map(MapId, 309, 0, DIFFICULTY_NONE);
    Creature& giver = SpawnMoltenFrontActor(map, Marin, MarinSpawn);
    Creature& druid = SpawnMoltenFrontActor(map, Druid, DruidSpawn);
    Creature& other = SpawnMoltenFrontActor(map, Druid, OtherDruidSpawn);
    uint32 const playerId = 2919200 + race;
    LootPlayer player(KeepSession(map, "Shadow Warden owner"), map, playerId, giver.GetPosition());
    LootPlayer member(KeepSession(map, "Shadow Warden party member"), map, playerId + 20, giver.GetPosition());
    LootPlayer outsider(KeepSession(map, "Shadow Warden unrelated player"), map, playerId + 40, giver.GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(85);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.UpdateZone(5733, 5742);
    player.CastSpell(&player, SummonWarden, true);
    Require(!Owned(player, WardenEntry), "A player without the daily summoned a Warden");
    player.RemoveAurasDueToSpell(SummonWarden);
    Accept(player, giver, QuestId);
    Creature* warden = Owned(player, WardenEntry);
    Require(warden && GetOwner(warden) == &player && player.HasAura(SummonWarden), "Quest acceptance did not summon the native Shadow Warden");
    auto const firstWarden = warden->GetGUID();
    player.CastSpell(&player, SummonWarden, true);
    Require(player.GetSummonList(WardenEntry)->size() == 1, "A second cast published a duplicate companion");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(QuestId);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Advance(player, 1000);
    if (auto* canceled = map.GetCreature(firstWarden))
        canceled->Update(1000);
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(firstWarden) && !player.HasAura(SummonWarden), "Abandoning left the companion or its summon aura active");
    Accept(player, giver, QuestId);
    warden = Owned(player, WardenEntry);
    Require(warden && warden->GetGUID() != firstWarden, "Reacceptance did not publish a new scoped Warden");

    Group group;
    group.*Access(WardenGroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(playerId, 0);
    for (auto* observer : {&member, &outsider})
    {
        PrepareVisitor(*observer, race);
        observer->SetLevel(85);
        Accept(*observer, giver, QuestId);
        Require(observer->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "A test observer failed to accept the daily");
        Move(*observer, druid.GetNearPosition(observer == &member ? 9.0f : 12.0f, 0.0f));
    }
    for (auto* participant : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = participant->GetGUID();
        slot.Class = participant->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        participant->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);
    struct DetachParty
    {
        Group& Party;
        Player& Owner;
        Player& Member;
        ~DetachParty() { Owner.SetGroup(nullptr); Member.SetGroup(nullptr); sGroupMgr->RemoveGroup(&Party); }
    } detach{group, player, member};

    Move(player, druid.GetNearPosition(7.0f, 0.0f));
    map.CreatureRelocation(warden, player.GetPositionX(), player.GetPositionY(), player.GetPositionZ(), player.GetOrientation());
    map.MoveAllCreaturesInMoveList();
    druid.AI()->AttackStart(&player);
    player.SetSelection(druid.GetGUID());
    warden->AI()->UpdateAI(500);
    Require(!warden->GetGameObject(SetTrap) && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE,
        "A healthy druid was eligible for capture");

    LootPet pet(player, map);
    if (petHit)
    {
        pet.SetLevel(player.getLevel());
        pet.SetOwnerGUID(ObjectGuid::Empty);
        player.SetMinion(&pet, true);
        pet.DealDamage(&druid, druid.GetMaxHealth() * 3 / 5, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }
    else
        player.DealDamage(&druid, druid.GetMaxHealth() * 3 / 5, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(druid.IsAlive() && !druid.HealthAbovePct(CaptureHealth), "Native damage failed to weaken the druid");
    warden->AI()->UpdateAI(500);
    auto* trap = warden->GetGameObject(SetTrap);
    std::cout << "SITE armed=" << bool(trap) << " scoped=" << bool(trap && trap->HasQuestObjectScope()) <<
        " target=" << bool(trap && trap->AI()->GetGUID(0) == druid.GetGUID()) << " owner=" << bool(GetOwner(warden)) <<
        " combat=" << druid.isInCombat() << " distance=" << warden->GetExactDist(&druid) <<
        " canAttack=" << warden->IsValidAttackTarget(&druid) << " los=" << warden->IsWithinLOSInMap(&druid) <<
        " hasTap=" << druid.hasLootRecipient() << " ownTap=" << druid.isTappedBy(&player) <<
        " hostileVictim=" << (druid.getVictim() ? druid.getVictim()->GetEntry() : 0) << '\n';
    Require(trap && trap->HasQuestObjectScope() && trap->AI()->GetGUID(0) == druid.GetGUID(), "The Warden failed to publish the intended trap");
    auto const trapGuid = trap->GetGUID();

    // A second nearby creature cannot consume the bound trap.
    map.CreatureRelocation(&other, trap->GetPositionX(), trap->GetPositionY(), trap->GetPositionZ(), trap->GetOrientation());
    other.AI()->AttackStart(&player);
    trap->Use(&player);
    Require(trap->getLootState() != GO_JUST_DEACTIVATED && !player.GetQuestObjectiveData(QuestId, Credit),
        "Clicking the trap consumed it or bypassed the capture");
    Position const outside = trap->GetNearPosition(7.0f, 0.0f);
    map.CreatureRelocation(&druid, outside.GetPositionX(), outside.GetPositionY(), outside.GetPositionZ(), outside.GetOrientation());
    map.MoveAllCreaturesInMoveList();
    TickTrap(*trap);
    Require(!other.HasAura(TrapRoot) && !player.GetQuestObjectiveData(QuestId, Credit),
        "A different creature or an out-of-radius target triggered the trap");
    Unit& finalAttacker = petHit ? static_cast<Unit&>(pet) : static_cast<Unit&>(player);
    finalAttacker.DealDamage(&other, other.GetMaxHealth() * 2, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!other.IsAlive() && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE,
        "A lethal player or pet hit was credited as a live capture");

    map.CreatureRelocation(&druid, trap->GetPositionX(), trap->GetPositionY(), trap->GetPositionZ(), trap->GetOrientation());
    map.MoveAllCreaturesInMoveList();
    std::cout << "SITE crossing=" << (GetTrapVictim(*trap) == &druid) << " distance=" << trap->GetExactDist(&druid) <<
        " los=" << trap->IsWithinLOSInMap(&druid) << " phase=" << trap->InSamePhase(&druid) << " state=" << unsigned(trap->getLootState()) << '\n';
    TickTrap(*trap);
    std::cout << "SITE caught root=" << druid.HasAura(TrapRoot) << " credit=" << player.GetQuestObjectiveData(QuestId, Credit) <<
        " quest=" << unsigned(player.GetQuestStatus(QuestId)) << " state=" << unsigned(trap->getLootState()) << '\n';
    Require(druid.IsAlive() && druid.HasAura(TrapRoot) && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(QuestId, Credit) == 1, "The weakened druid crossing the actual trap did not count as a live capture");
    Require(member.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && member.GetQuestObjectiveData(QuestId, Credit) == 1 &&
        outsider.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !outsider.GetQuestObjectiveData(QuestId, Credit),
        "Capture did not share native party credit or leaked it to an unrelated player");

    Creature& receiver = race == RACE_ORC ? SpawnMoltenFrontActor(map, Saynna, SaynnaSpawn) : giver;
    Move(player, receiver.GetPosition());
    auto const marks = player.GetCurrency(Marks);
    Reward(player, receiver, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_REWARDED && player.GetCurrency(Marks) == marks + 2,
        "The original receiver did not grant the two marks");
    Reward(player, receiver, QuestId);
    Require(player.GetCurrency(Marks) == marks + 2, "The Warden reward duplicated");
    if (auto* resolved = map.GetGameObject(trapGuid))
        resolved->Update(1000);
    map.RemoveAllObjectsInRemoveList();
    member.GetSession()->SetPlayer(nullptr);
    outsider.GetSession()->SetPlayer(nullptr);
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS Shadow Warden capture, cancellation and actual reward for race " << unsigned(race) << '\n';
}

void Check()
{
    LoadWardenInputs();
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
    CheckWarden(RACE_HUMAN, false);
    CheckWarden(RACE_ORC, true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, Check, false); }
