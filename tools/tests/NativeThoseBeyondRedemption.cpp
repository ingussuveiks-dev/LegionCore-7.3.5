#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "DB2LoadInfo.h"
#include "Group.h"

struct ZarkhenarAreaTasks
{
    using Type = QuestAreaTaskMap QuestDataStoreMgr::*;
    friend Type Access(ZarkhenarAreaTasks);
};
template struct FixtureAccess<ZarkhenarAreaTasks, &QuestDataStoreMgr::_questAreaTaskStore>;

struct ZarkhenarKillQueue
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(ZarkhenarKillQueue);
};
template struct FixtureAccess<ZarkhenarKillQueue, &Unit::m_Functions>;

namespace
{
constexpr uint32 Legion = 1220;
constexpr uint32 Zarkhenar = 7361;
constexpr uint32 Redemption = 37963;
constexpr uint32 WorldRedemption = 42018;
constexpr uint32 Resources = 1220;
constexpr uint32 LeySiphon = 239910;

struct Credit
{
    uint32 Objective, Entry, OriginalAmount, NativeAmount;
    float OriginalWeight, NativeWeight;
};

constexpr Credit Weights[] = {
    {277214, 90467, 50, 34, 2.0f, 3.0f},
    {277215, 90468, 25, 13, 4.0f, 8.0f},
    {277216, 90469, 14, 10, 7.5f, 10.0f},
    {277523, 239910, 40, 34, 2.5f, 3.0f}
};

struct Target
{
    uint32 Creature, Credit, Count;
};

constexpr Target Route[] = {
    {90267, 90469, 1},
    {90389, 90468, 1},
    {90390, 90468, 1},
    {109826, 90467, 21},
    {90616, 90467, 3},
    {89393, 91094, 3}
};

class RedemptionPet : public LootPet
{
public:
    RedemptionPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

class RedemptionParty : public Group
{
public:
    RedemptionParty(LootPlayer& player, LootPlayer& partner) : Members{&player, &partner}
    {
        for (auto member : Members)
        {
            MemberSlot slot;
            slot.Guid = member->GetGUID();
            slot.Class = member->getClass();
            const_cast<MemberSlotList&>(GetMemberSlots()).push_back(slot);
            member->SetGroup(this, 0);
        }
    }

    ~RedemptionParty()
    {
        for (auto member : Members)
            member->SetGroup(nullptr);
    }

    std::array<LootPlayer*, 2> Members;
};

std::vector<uint32> LoadZarkhenar(bool baseline)
{
    auto task = sQuestV2CliTaskStore.LookupEntry(Redemption);
    Require(task && task->FiltMinLevel == 98 && task->FiltMaxLevel == 109, "Missing original area task admission");
    std::vector<uint32> prerequisites;
    std::string quests = " WHERE ID IN(37963,42018";
    for (uint32 prerequisite : task->FiltCompletedQuest)
        if (prerequisite)
        {
            prerequisites.push_back(prerequisite);
            quests += ',' + std::to_string(prerequisite);
        }
    quests += ") ORDER BY ID";
    std::string const query =
#include "NativeThoseBeyondRedemption.inc"
        + quests;
    LoadBarrensQuests(query.c_str(), 2 + prerequisites.size());
    auto quest = sQuestDataStore->GetQuestTemplate(Redemption);
    auto world = sQuestDataStore->GetQuestTemplate(WorldRedemption);
    Require(quest && quest->Type == QUEST_TYPE_TASK && quest->AreaGroupID == 4238 && !quest->IsWorld() &&
        world && world->IsWorld(), "Missing separate bonus and world tasks");
    auto& areas = sQuestDataStore->*Access(ZarkhenarAreaTasks{});
    for (uint32 area : sDB2Manager.GetAreasForGroup(quest->AreaGroupID))
        areas[area].insert(quest);
    Require(areas.count(Zarkhenar), "Missing Ley-Ruins area membership");

    DB2Storage<QuestObjectiveEntry> objectives("QuestObjective.db2", QuestObjectiveLoadInfo::Instance());
    Require(objectives.Load(sConfigMgr->GetStringDefault("DataDir", ".") + "/dbc/enUS/", 0),
        "Cannot load original QuestObjective.db2");
    for (auto const& weight : Weights)
    {
        auto native = objectives.LookupEntry(weight.Objective);
        auto const& rows = quest->GetObjectives();
        auto row = std::find_if(rows.begin(), rows.end(), [&weight](auto const& objective)
        {
            return objective.ID == weight.Objective;
        });
        Require(native && native->QuestID == Redemption && native->ObjectID == int32(weight.Entry) &&
            native->Amount == int32(weight.NativeAmount) && row != rows.end() && row->Flags == 92 &&
            row->Type == native->Type && row->ObjectID == native->ObjectID &&
            row->Amount == int32(baseline ? weight.OriginalAmount : weight.NativeAmount) &&
            row->TaskStep == (baseline ? weight.OriginalWeight : weight.NativeWeight), "Unexpected Redemption progress row");
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE map=1220 AND areaId=7361 AND phaseID='' AND id IN(90267,90389,90390,109826,90616,89393)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=239910");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject "
        "WHERE map=1220 AND areaId=7361 AND phaseID='' AND id=239910");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Missing game server strings");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 150000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    loot += " WHERE Entry IN (SELECT lootid FROM creature_template WHERE entry IN (SELECT DISTINCT id FROM creature))";
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    (LootTemplates_Reference.*Access(LoadLootTableTag{}))();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Legion,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Legion,{}}});
    return prerequisites;
}

Creature& PlacedEnemy(Map& map, uint64 spawn, Target const& target)
{
    auto spot = sObjectMgr->GetCreatureData(spawn);
    Require(spot && spot->id == target.Creature && spot->areaId == Zarkhenar, "Missing original Ley-Ruins placement");
    map.LoadGrid(spot->posX, spot->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Legion, target.Creature, spawn));
    Require(actor && actor->IsAlive() && actor->GetCreatureTemplate()->KillCredit[0] == target.Credit,
        "The original creature or its credit proxy did not load");
    return *actor;
}

void CheckRoute(uint8 race, bool withPet, bool baseline, std::vector<uint32> const& prerequisites)
{
    Map map(Legion, 945 + race, 0, DIFFICULTY_NONE);
    auto& first = PlacedEnemy(map, 266932, Route[0]);
    uint32 const id = 2777510 + race * 2;
    LootPlayer player(KeepSession(map, "Ley-Ruins visitor"), map, id, first.GetPosition());
    LootPlayer partner(KeepSession(map, "Ley-Ruins partner"), map, id + 1, first.GetPosition());
    RedemptionParty party(player, partner);
    for (auto member : party.Members)
    {
        PrepareVisitor(*member, race);
        member->SetLevel(110);
        member->UpdateAreaQuestTasks(Zarkhenar, 0);
        Require(!member->IsActiveQuest(Redemption), "An overlevelled visitor started the bonus task");
        member->SetLevel(100);
        if (!prerequisites.empty())
        {
            member->UpdateAreaQuestTasks(Zarkhenar, 0);
            Require(!member->IsActiveQuest(Redemption), "The original story prerequisite was ignored");
        }
        for (uint32 prerequisite : prerequisites)
            const_cast<RewardedQuestSet&>(member->getRewardedQuests()).insert(prerequisite);
        member->UpdateAreaQuestTasks(Zarkhenar, 0);
        Require(member->IsActiveQuest(Redemption), "Entering the Ley-Ruins did not start the bonus task");
    }

    std::map<uint32, uint32> creditCounts;
    unsigned kills = 0;
    for (auto const& target : Route)
    {
        auto spawns = WorldDatabase.PQuery("SELECT guid FROM creature WHERE id=%u ORDER BY guid LIMIT %u", target.Creature, target.Count);
        Require(spawns && spawns->GetRowCount() == target.Count, "Missing distinct residents for the Ley-Ruins route");
        do
        {
            auto& actor = PlacedEnemy(map, spawns->Fetch()[0].GetUInt64(), target);
            Move(player, actor.GetPosition());
            Move(partner, actor.GetPosition());
            uint32 zone, area;
            player.GetZoneAndAreaId(zone, area);
            Require(area == Zarkhenar, "The original placement is outside the actual Ley-Ruins geometry");
            if (withPet)
            {
                RedemptionPet pet(player, map);
                pet.DealDamage(&actor, uint32(actor.GetHealth()));
            }
            else
                player.DealDamage(&actor, uint32(actor.GetHealth()));
            Require(!actor.IsAlive(), "The real lethal hit did not kill a Ley-Ruins enemy");
            ++kills;
            ++creditCounts[target.Credit];
            for (auto member : party.Members)
            {
                (member->*Access(ZarkhenarKillQueue{})).Update(100);
                if (kills < 30 || baseline)
                    Require(member->IsActiveQuest(Redemption) && !member->GetCurrency(Resources) &&
                        member->GetQuestObjectiveData(Redemption, target.Credit) == creditCounts[target.Credit],
                        "A native proxy death lost, duplicated, or prematurely paid progress");
                else
                {
                    Require(member->GetQuestRewardStatus(Redemption) && member->GetCurrency(Resources) == 200,
                        "The native proxy route did not pay the bonus reward");
                    member->UpdateAreaQuestTasks(Zarkhenar, 0);
                    Require(!member->IsActiveQuest(Redemption) && member->GetCurrency(Resources) == 200,
                        "Re-entering the Ley-Ruins repeated its reward");
                }
            }
        } while (spawns->NextRow());
    }
    Require(kills == 30, "The fixed route must exercise 30 distinct residents");
    if (baseline)
        std::cout << "EXPECTED COUNTERFACTUAL: 30 original proxy kills gave 65.75 points and no reward" << std::endl;
    else
        std::cout << "PASS 30 original proxy kills gave 100.25 points and one reward to both players" << std::endl;
}

void CheckLeySiphon(std::vector<uint32> const& prerequisites)
{
    constexpr uint64 spawn = 108658;
    Map map(Legion, 962, 0, DIFFICULTY_NONE);
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == LeySiphon && placement->areaId == Zarkhenar, "Missing original Ley Siphon placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto siphon = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Legion, LeySiphon, spawn));
    Require(siphon && siphon->GetGoType() == GAMEOBJECT_TYPE_GOOBER, "The original Ley Siphon did not publish");
    LootPlayer player(KeepSession(map, "Ley Siphon visitor"), map, 2777516, siphon->GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(100);
    for (uint32 prerequisite : prerequisites)
        const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(prerequisite);
    player.UpdateAreaQuestTasks(Zarkhenar, 0);
    Require(player.IsActiveQuest(Redemption), "The Ley Siphon visitor did not start the bonus task");
    siphon->Update(5000);
    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = siphon->GetGUID();
    player.GetSession()->HandleGameObjectUse(packet);
    Require(player.GetQuestObjectiveData(Redemption, LeySiphon) == 1,
        "Using the original Ley Siphon did not advance its quest objective");
    std::cout << "PASS original Ley Siphon placement, native use packet and objective credit" << std::endl;
}

void CheckRedemption()
{
    bool const baseline = std::getenv("REDEMPTION_BASELINE") != nullptr;
    auto prerequisites = LoadZarkhenar(baseline);
    CheckRoute(RACE_HUMAN, false, baseline, prerequisites);
    CheckRoute(RACE_ORC, true, baseline, prerequisites);
    CheckLeySiphon(prerequisites);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRedemption, false); }
