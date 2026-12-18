#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "LootMgr.h"
#include "SomeLikeItHot.h"
#include <fstream>

void AddSC_molten_front_lasher();

namespace
{
using namespace SomeLikeItHot;
constexpr uint32 Avrilla = 52489;
constexpr uint32 Marks = 416;
constexpr uint64 AvrillaSpawn = 179304;
constexpr uint64 ScorpionSpawn = 179393;

void LoadLasherInputs()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(179304,179393)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=29299");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=29299");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell=98212");

    char const* migration = std::getenv("LEGION_LASHER_UPDATE");
    Require(migration, "Set the staged Crimson Lasher migration path");
    std::ifstream update(migration);
    Require(bool(update), "The staged Crimson Lasher migration is missing");
    for (std::string statement; std::getline(update, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID=29299");
    LoadBarrensQuests(query.c_str(), 1);
    auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(QuestId));
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_REPEATABLE);
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_molten_front_lasher();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellAreas();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 915700);
    sObjectMgr->LoadCreatures();
    LoadLootTemplates_Creature();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
}

Creature& SpawnLasherActor(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == MapId, "The original Molten Front spawn is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
    Require(actor, "The original Molten Front spawn did not load");
    return *actor;
}

std::vector<ObjectGuid> ScorpionPools(Creature& scorpion)
{
    std::list<Creature*> nearby;
    scorpion.GetCreatureListWithEntryInGrid(nearby, Pool, 45.0f);
    std::vector<ObjectGuid> pools;
    for (auto* pool : nearby)
        if (auto* summon = pool->ToTempSummon(); summon && summon->GetSummonerGUID() == scorpion.GetGUID() &&
            summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonPool)
            pools.push_back(summon->GetGUID());
    return pools;
}

void TickLasher(LootPlayer& owner, LootPlayer& observer, Creature& scorpion)
{
    auto& map = *owner.GetMap();
    owner.Unit::Update(100);
    observer.Unit::Update(100);
    if (scorpion.IsAlive())
        scorpion.Update(100);
    for (auto const& guid : ScorpionPools(scorpion))
        if (auto* pool = map.GetCreature(guid))
            pool->Update(100);
    if (auto* lasher = Owned(owner, Lasher))
        lasher->Update(100);
    map.MoveAllCreaturesInMoveList();
    map.RemoveAllObjectsInRemoveList();
}

void CheckLasher(uint8 race, bool companionDamage)
{
    Map map(MapId, 300 + race, 0, DIFFICULTY_NONE);
    auto& avrilla = SpawnLasherActor(map, Avrilla, AvrillaSpawn);
    auto& scorpion = SpawnLasherActor(map, Scorpion, ScorpionSpawn);
    LootPlayer player(KeepSession(map, "Crimson Lasher quest owner"), map, 2929900 + race, avrilla.GetPosition());
    LootPlayer observer(KeepSession(map, "Crimson Lasher pool target"), map, 2929920 + race, avrilla.GetPosition());
    for (auto* actor : {&player, &observer})
    {
        PrepareVisitor(*actor, race);
        actor->SetLevel(85);
        actor->SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(actor->getLevel()));
        actor->SetMaxHealth(200000);
        actor->SetHealth(200000);
        actor->UpdateZone(5733, avrilla.GetAreaId());
    }
    Accept(player, avrilla, QuestId);
    auto* lasher = Owned(player, Lasher);
    Require(lasher && lasher->HasQuestObjectScope() && !Owned(observer, Lasher), "Quest acceptance did not summon only the owner's Lasher");
    auto const first = lasher->GetGUID();

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(QuestId);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    if (auto* canceled = map.GetCreature(first))
        canceled->Update(500);
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(first) && !player.HasAura(SummonLasher), "Abandoning left the old Lasher active");
    Accept(player, avrilla, QuestId);
    lasher = Owned(player, Lasher);
    Require(lasher && lasher->GetGUID() != first, "The Lasher was not restored on a new acceptance");

    auto const approach = scorpion.GetNearPosition(12.0f, 0.0f);
    Move(player, approach);
    Move(observer, scorpion.GetNearPosition(15.0f, 0.35f));
    map.CreatureRelocation(lasher, player.GetPositionX(), player.GetPositionY(), player.GetPositionZ(), player.GetOrientation());
    map.MoveAllCreaturesInMoveList();
    LootPlayer& combatant = companionDamage ? observer : player;
    combatant.SetFacingToObject(&scorpion);
    combatant.DealDamage(&scorpion, 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    scorpion.AI()->AttackStart(&combatant);
    Require(scorpion.IsAlive() && scorpion.isInCombat(), "The real scorpion did not start combat");
    std::unordered_set<ObjectGuid> used;
    for (uint32 count = 1; count <= 6; ++count)
    {
        if (count == 6)
        {
            if (companionDamage)
            {
                LootPet pet(player, map);
                pet.SetLevel(player.getLevel());
                pet.SetEffectiveLevel(player.GetEffectiveLevel());
                pet.setFaction(player.getFaction());
                pet.SetOwnerGUID(ObjectGuid::Empty);
                player.SetMinion(&pet, true);
                pet.DealDamage(&scorpion, scorpion.GetMaxHealth() * 2, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
            }
            else
                player.DealDamage(&scorpion, scorpion.GetMaxHealth() * 2, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
            Require(!scorpion.IsAlive() && player.GetQuestObjectiveData(QuestId, Credit) == count - 1,
                "A scorpion death awarded credit before the Lasher actually drank");
        }

        for (uint32 elapsed = 0; elapsed < 40000 && player.GetQuestObjectiveData(QuestId, Credit) < int32(count); elapsed += 100)
        {
            combatant.SetFacingToObject(&scorpion);
            TickLasher(player, observer, scorpion);
            for (auto const& guid : ScorpionPools(scorpion))
                if (used.insert(guid).second)
                {
                    auto const* pool = map.GetCreature(guid);
                    auto const* companion = Owned(player, Lasher);
                    std::cout << "SITE pool count=" << count << " elapsed=" << elapsed <<
                        " ownerDist=" << player.GetExactDist(pool) << " companionDist=" << (companion ? companion->GetExactDist(pool) : -1.f) << '\n';
                }
        }
        std::cout << "SITE lasher=" << unsigned(race) << " count=" << count << " got=" << player.GetQuestObjectiveData(QuestId, Credit) <<
            " pools=" << used.size() << " scorpionVictim=" << (scorpion.getVictim() == &combatant) <<
            " playerHealth=" << player.GetHealth() << " companionHealth=" << (Owned(player, Lasher) ? Owned(player, Lasher)->GetHealth() : 0) << '\n';
        Require(player.GetQuestObjectiveData(QuestId, Credit) == int32(count) && used.size() >= count,
            "A genuine pool was lost, reused, or credited more than once");
    }
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && !observer.GetQuestObjectiveData(QuestId, Credit),
        "Six genuine drinks did not complete the active quest for its owner only");
    Move(player, avrilla.GetPosition());
    auto const marks = player.GetCurrency(Marks);
    Reward(player, avrilla, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_REWARDED && player.GetCurrency(Marks) == marks + 1,
        "Avrilla did not reward the genuine completed daily");
    Reward(player, avrilla, QuestId);
    Require(player.GetCurrency(Marks) == marks + 1 && !player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(QuestId), false),
        "The daily reward paid twice or reopened the same day");
    TickLasher(player, observer, scorpion);
    Require(!Owned(player, Lasher) && !player.HasAura(SummonLasher), "A rewarded daily left a Lasher or summon aura active");
    player.GetSession()->SetPlayer(nullptr);
    observer.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS six native pools including a real scorpion death and Avrilla's reward for race " << unsigned(race) << '\n';
}

void Check()
{
    LoadLasherInputs();
    CheckLasher(RACE_HUMAN, false);
    CheckLasher(RACE_ORC, true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, Check, false); }
