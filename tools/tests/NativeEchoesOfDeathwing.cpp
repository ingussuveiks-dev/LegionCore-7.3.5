#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "Group.h"

struct VaultAreaTasks
{
    using Type = QuestAreaTaskMap QuestDataStoreMgr::*;
    friend Type Access(VaultAreaTasks);
};
template struct FixtureAccess<VaultAreaTasks, &QuestDataStoreMgr::_questAreaTaskStore>;

struct VaultKillQueue
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(VaultKillQueue);
};
template struct FixtureAccess<VaultKillQueue, &Unit::m_Functions>;

namespace
{
constexpr uint32 Legion = 1220;
constexpr uint32 Vault = 7806;
constexpr uint32 Echoes = 39576;
constexpr uint32 PathOfHuln = 39575;
constexpr uint32 Resources = 1220;

struct Target
{
    uint32 Entry, Kills, Objective, OriginalAmount, RepairedAmount;
    float OriginalWeight, RepairedWeight;
};

constexpr Target Route[] = {
    {96021, 1, 284611, 12, 7, 9.0f, 15.0f},
    {108014, 2, 279812, 17, 10, 6.0f, 10.0f},
    {96287, 4, 279813, 40, 20, 2.5f, 5.0f},
    {108009, 6, 279814, 100, 40, 1.0f, 2.5f},
    {98957, 3, 280407, 20, 10, 5.0f, 10.0f}
};

class VaultPet : public LootPet
{
public:
    VaultPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

class VaultParty : public Group
{
public:
    VaultParty(LootPlayer& leader, LootPlayer& partner) : Members{&leader, &partner}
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

    ~VaultParty()
    {
        for (auto player : Members)
            player->SetGroup(nullptr);
    }

private:
    std::array<LootPlayer*, 2> Members;
};

void LoadVault(bool baseline)
{
    LoadBarrensQuests(
#include "NativeEchoesOfDeathwing.inc"
        , 2);
    Quest const* quest = sQuestDataStore->GetQuestTemplate(Echoes);
    Require(quest && quest->Type == QUEST_TYPE_TASK && quest->AreaGroupID == 4401 && !quest->IsWorld(),
        "Missing original area task");
    auto cli = sQuestV2CliTaskStore.LookupEntry(Echoes);
    Require(cli && cli->ConditionID == 38892 && cli->FiltMinLevel == 98 && cli->FiltMaxLevel == 109 &&
        cli->FiltCompletedQuest[0] == PathOfHuln && !cli->FiltCompletedQuest[1] && !cli->FiltCompletedQuest[2],
        "Missing native Vault admission record");
    auto& areas = sQuestDataStore->*Access(VaultAreaTasks{});
    for (uint32 area : sDB2Manager.GetAreasForGroup(quest->AreaGroupID))
        areas[area].insert(quest);
    Require(areas.count(Vault), "The original area group does not include Neltharion's Vault");

    auto verify = [quest, baseline](Target const& target)
    {
        auto const& objectives = quest->GetObjectives();
        auto objective = std::find_if(objectives.begin(), objectives.end(), [&target](auto const& obj)
        {
            return obj.ID == target.Objective;
        });
        Require(objective != objectives.end() && objective->Type == QUEST_OBJECTIVE_MONSTER &&
            uint32(objective->ObjectID) == target.Entry && objective->Flags == 92 &&
            uint32(objective->Amount) == (baseline ? target.OriginalAmount : target.RepairedAmount) &&
            objective->TaskStep == (baseline ? target.OriginalWeight : target.RepairedWeight),
            "Wrong retained or restored progress values");
    };
    for (auto const& target : Route)
        verify(target);
    verify({96588, 0, 279818, 15, 7, 7.0f, 15.0f});
    verify({104733, 0, 282758, 20, 10, 5.0f, 10.0f});

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE map=1220 AND areaId=7806 AND phaseID='' AND id IN(96021,108014,96287,108009,98957)");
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
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 15000000);
    sObjectMgr->LoadCreatures();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    loot += " WHERE Entry IN (SELECT lootid FROM creature_template WHERE entry IN (SELECT DISTINCT id FROM creature))";
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    (LootTemplates_Reference.*Access(LoadLootTableTag{}))();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Legion,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Legion,{}}});
}

Creature& PlacedEnemy(Map& map, uint64 spawn, uint32 entry)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->areaId == Vault, "Missing original encounter placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Legion, entry, spawn));
    Require(actor && actor->IsAlive(), "The original Vault encounter did not publish");
    return *actor;
}

void CheckRoute(uint8 race, bool baseline, bool withPet)
{
    Map map(Legion, 770 + race, 0, DIFFICULTY_NONE);
    auto first = WorldDatabase.Query("SELECT guid FROM creature WHERE id=96021 ORDER BY guid LIMIT 1");
    Require(bool(first), "Missing King Azureback");
    auto& king = PlacedEnemy(map, first->Fetch()[0].GetUInt64(), Route[0].Entry);
    uint32 const id = 2777400 + race * 2;
    LootPlayer player(KeepSession(map, "Vault visitor"), map, id, king.GetPosition());
    LootPlayer partner(KeepSession(map, "Vault partner"), map, id + 1, king.GetPosition());
    for (auto visitor : {&player, &partner})
    {
        PrepareVisitor(*visitor, race);
        visitor->SetLevel(100);
        uint32 zone, area;
        visitor->GetZoneAndAreaId(zone, area);
        Require(area == Vault, "The original spawn does not lie in the native Vault area");
        visitor->UpdateAreaQuestTasks(area, 0);
        Require(!visitor->IsActiveQuest(Echoes), "A visitor without the original story prerequisite started the bonus task");
        const_cast<RewardedQuestSet&>(visitor->getRewardedQuests()).insert(PathOfHuln);
        visitor->SetLevel(110);
        visitor->UpdateAreaQuestTasks(area, 0);
        Require(!visitor->IsActiveQuest(Echoes), "An overlevelled visitor started the bonus task");
        visitor->SetLevel(100);
        visitor->UpdateAreaQuestTasks(area, 0);
        Require(visitor->GetQuestStatus(Echoes) == QUEST_STATUS_INCOMPLETE, "Entering the Vault did not start its bonus task");
    }
    VaultParty party(player, partner);
    float progress = 0;
    for (auto const& target : Route)
    {
        auto spawns = WorldDatabase.PQuery("SELECT guid FROM creature WHERE id=%u ORDER BY guid LIMIT %u", target.Entry, target.Kills);
        Require(spawns && spawns->GetRowCount() == target.Kills, "Not enough distinct original enemies for the Vault route");
        uint32 count = 0;
        do
        {
            auto& actor = PlacedEnemy(map, spawns->Fetch()[0].GetUInt64(), target.Entry);
            Move(player, actor.GetPosition());
            Move(partner, actor.GetPosition());
            if (withPet)
            {
                VaultPet pet(player, map);
                pet.DealDamage(&actor, uint32(actor.GetHealth()));
            }
            else
                player.DealDamage(&actor, uint32(actor.GetHealth()));
            Require(!actor.IsAlive(), "The genuine lethal hit did not kill a Vault enemy");
            progress += baseline ? target.OriginalWeight : target.RepairedWeight;
            ++count;
            for (auto visitor : {&player, &partner})
            {
                (visitor->*Access(VaultKillQueue{})).Update(100);
                if (progress < 100.0f)
                {
                    Require(visitor->IsActiveQuest(Echoes) && visitor->GetQuestObjectiveData(Echoes, target.Entry) == count &&
                        !visitor->GetCurrency(Resources), "Native death credit was lost, doubled, or paid early");
                    if (target.Entry == Route[0].Entry)
                    {
                        visitor->UpdateAreaQuestTasks(0, Vault);
                        Require(visitor->FindQuestSlot(Echoes) == MAX_QUEST_LOG_SIZE, "Leaving the Vault did not clear the tracked slot");
                        visitor->UpdateAreaQuestTasks(Vault, 0);
                        Require(visitor->GetQuestObjectiveData(Echoes, target.Entry) == count, "Re-entering the Vault lost progress");
                    }
                }
                else
                    Require(visitor->GetQuestRewardStatus(Echoes) && visitor->FindQuestSlot(Echoes) == MAX_QUEST_LOG_SIZE &&
                        visitor->GetCurrency(Resources) == 200, "The native 100-point route did not give one reward");
            }
        } while (spawns->NextRow());
    }
    if (baseline)
    {
        Require(progress == 52.0f && !player.GetQuestRewardStatus(Echoes) && !partner.GetQuestRewardStatus(Echoes),
            "The original underweighted combat did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL: the 16 placed enemies only reached 52 points\n";
        return;
    }
    Require(progress == 100.0f, "The expected weights did not sum to exactly 100");
    player.UpdateAreaQuestTasks(Vault, 0);
    Require(!player.IsActiveQuest(Echoes) && player.GetCurrency(Resources) == 200, "Re-entry repeated the reward");
    std::cout << "PASS 16 placed Vault enemies, 100 points and a single reward for the "
        << (withPet ? "pet owner" : "player killer") << " and eligible partner\n";
}

void CheckVault()
{
    bool const baseline = std::getenv("ECHOES_BASELINE") != nullptr;
    LoadVault(baseline);
    CheckRoute(RACE_HUMAN, baseline, false);
    CheckRoute(RACE_ORC, baseline, true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckVault, false); }
