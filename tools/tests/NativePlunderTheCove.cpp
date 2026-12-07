#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "Group.h"

struct CoveAreaTasks
{
    using Type = QuestAreaTaskMap QuestDataStoreMgr::*;
    friend Type Access(CoveAreaTasks);
};
template struct FixtureAccess<CoveAreaTasks, &QuestDataStoreMgr::_questAreaTaskStore>;

struct CoveKillQueue
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(CoveKillQueue);
};
template struct FixtureAccess<CoveKillQueue, &Unit::m_Functions>;

namespace
{
constexpr uint32 Legion = 1220;
constexpr uint32 Oceanus = 7348;
constexpr uint32 Plunder = 37495;
constexpr uint32 Cetacean = 37538;
constexpr uint32 CoveSkrog = 89097;
constexpr uint32 Resources = 1220;

struct CovePet : LootPet
{
    CovePet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

struct CoveParty : Group
{
    CoveParty(LootPlayer& leader, LootPlayer& partner) : Members{&leader, &partner}
    {
        for (auto player : Members)
        {
            MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<MemberSlotList&>(GetMemberSlots()).push_back(slot);
            player->SetGroup(this, 0);
        }
    }

    ~CoveParty()
    {
        for (auto player : Members)
            player->SetGroup(nullptr);
    }

    std::array<LootPlayer*, 2> Members;
};

void LoadCove(bool baseline)
{
    LoadBarrensQuests(
#include "NativePlunderTheCove.inc"
        , 2);
    Quest const* quest = sQuestDataStore->GetQuestTemplate(Plunder);
    Require(quest && quest->Type == QUEST_TYPE_TASK && quest->AreaGroupID == 4194 && !quest->IsWorld(),
        "Missing original Plunder the Cove area task");
    auto cli = sQuestV2CliTaskStore.LookupEntry(Plunder);
    Require(cli && cli->ConditionID == 39582 && cli->FiltMinLevel == 98 && cli->FiltMaxLevel == 109 &&
        cli->FiltCompletedQuest[0] == Cetacean && !cli->FiltCompletedQuest[1] && !cli->FiltCompletedQuest[2],
        "Missing native Cove admission record");
    auto& areas = sQuestDataStore->*Access(CoveAreaTasks{});
    for (uint32 area : sDB2Manager.GetAreasForGroup(quest->AreaGroupID))
        areas[area].insert(quest);
    Require(areas.count(Oceanus), "The original area group does not include Oceanus Cove");
    auto const& objectives = quest->GetObjectives();
    Require(objectives.size() == 6, "The original Cove objectives changed");
    auto credit = std::find_if(objectives.begin(), objectives.end(), [](auto const& obj)
    {
        return obj.ID == 278530 && obj.Type == QUEST_OBJECTIVE_MONSTER && obj.ObjectID == CoveSkrog;
    });
    Require(credit != objectives.end() && credit->StorageIndex == 1 && credit->Flags == 92 &&
        credit->Amount == (baseline ? 7 : 5) && credit->TaskStep == (baseline ? 15.0f : 20.0f),
        "Wrong Cove Skrog progress values");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE map=1220 AND areaId=7348 AND phaseID='' AND id=89097");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Missing game server strings");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    sObjectMgr->LoadCreatures();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    loot += " WHERE Entry IN (SELECT lootid FROM creature_template WHERE entry=89097)";
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    (LootTemplates_Reference.*Access(LoadLootTableTag{}))();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Legion,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Legion,{}}});
}

Creature& PlacedSkrog(Map& map, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == CoveSkrog && placement->areaId == Oceanus, "Missing a native Cove Skrog placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Legion, CoveSkrog, spawn));
    Require(actor && actor->IsAlive(), "The Cove Skrog did not publish");
    return *actor;
}

void CheckCove(uint8 race, bool baseline, bool withPet)
{
    Map map(Legion, 835 + race, 0, DIFFICULTY_NONE);
    auto spawns = WorldDatabase.Query("SELECT guid FROM creature WHERE id=89097 ORDER BY guid LIMIT 5");
    Require(spawns && spawns->GetRowCount() == 5, "Not enough distinct original Cove Skrogs");
    auto& first = PlacedSkrog(map, spawns->Fetch()[0].GetUInt64());
    uint32 const id = 2777450 + race * 2;
    LootPlayer player(KeepSession(map, "Cove visitor"), map, id, first.GetPosition());
    LootPlayer partner(KeepSession(map, "Cove partner"), map, id + 1, first.GetPosition());
    CoveParty party(player, partner);
    for (auto visitor : party.Members)
    {
        PrepareVisitor(*visitor, race);
        visitor->SetLevel(100);
        uint32 zone, area;
        visitor->GetZoneAndAreaId(zone, area);
        Require(area == Oceanus, "The original Skrog does not stand in Oceanus Cove");
        visitor->UpdateAreaQuestTasks(area, 0);
        Require(!visitor->IsActiveQuest(Plunder), "A visitor without the original story prerequisite started the bonus task");
        const_cast<RewardedQuestSet&>(visitor->getRewardedQuests()).insert(Cetacean);
        visitor->UpdateAreaQuestTasks(area, 0);
        Require(visitor->GetQuestStatus(Plunder) == QUEST_STATUS_INCOMPLETE, "Native Oceanus Cove admission did not start the task");
    }
    uint32 kills = 0;
    do
    {
        auto& actor = PlacedSkrog(map, spawns->Fetch()[0].GetUInt64());
        Move(player, actor.GetPosition());
        Move(partner, actor.GetPosition());
        if (withPet)
        {
            CovePet pet(player, map);
            pet.DealDamage(&actor, uint32(actor.GetHealth()));
        }
        else
            player.DealDamage(&actor, uint32(actor.GetHealth()));
        Require(!actor.IsAlive(), "The genuine lethal hit did not kill a Cove Skrog");
        ++kills;
        for (auto visitor : party.Members)
        {
            (visitor->*Access(CoveKillQueue{})).Update(100);
            if (kills < 5 || baseline)
                Require(visitor->IsActiveQuest(Plunder) && visitor->GetQuestObjectiveData(Plunder, CoveSkrog) == kills &&
                    !visitor->GetCurrency(Resources), "Native Cove death credit was lost, doubled, or paid early");
            else
            {
                Require(visitor->GetQuestRewardStatus(Plunder) && visitor->GetCurrency(Resources) == 200,
                    "Five Cove Skrogs did not award the native bonus quest");
                visitor->UpdateAreaQuestTasks(Oceanus, 0);
                Require(!visitor->IsActiveQuest(Plunder) && visitor->GetCurrency(Resources) == 200,
                    "Re-entry repeated the Cove reward");
            }
        }
    } while (spawns->NextRow());
    if (baseline)
        std::cout << "EXPECTED COUNTERFACTUAL: five Cove Skrogs left the bonus quest at 75 points" << std::endl;
    else
        std::cout << "PASS five Cove Skrogs reached 100 points and one reward for the "
            << (withPet ? "pet owner" : "player killer") << " and eligible partner" << std::endl;
}

void CheckPlunder()
{
    bool const baseline = std::getenv("COVE_BASELINE") != nullptr;
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
    LoadCove(baseline);
    CheckCove(RACE_HUMAN, baseline, false);
    CheckCove(RACE_ORC, baseline, true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPlunder, false); }
