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
constexpr uint32 Slavemaster = 90109;
constexpr uint32 Resources = 1220;
constexpr uint32 BurnRack = 181199;
constexpr uint32 NativeOpening = 8386;
constexpr uint32 PrincesPlunder = 241908;
constexpr uint32 TreasureCredit = 112018;
constexpr uint32 LootedTreasure = 223095;
constexpr uint32 TreasureOpening = 6478;

struct WeaponRack
{
    uint32 Entry, Count;
};

constexpr WeaponRack Racks[] = {{241909, 8}, {245862, 4}};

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
        "WHERE map=1220 AND areaId=7348 AND phaseID='' AND id IN(89097,90109)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template "
        "WHERE entry IN(241908,241909,245862)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject "
        "WHERE map=1220 AND areaId=7348 AND phaseID='' AND id IN(241908,241909,245862)");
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
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 150000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    loot += " WHERE Entry IN (SELECT lootid FROM creature_template WHERE entry IN(89097,90109))";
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

GameObject& PlacedRack(Map& map, uint64 spawn, uint32 entry)
{
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry && placement->areaId == Oceanus, "Missing a native weapon rack placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto rack = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Legion, entry, spawn));
    Require(rack && rack->GetGoType() == GAMEOBJECT_TYPE_GOOBER && rack->GetGOInfo()->goober.spell == BurnRack,
        "The original weapon rack did not publish");
    rack->Update(5000);
    return *rack;
}

void UseObject(LootPlayer& player, GameObject const& object)
{
    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = object.GetGUID();
    player.GetSession()->HandleGameObjectUse(packet);
    (player.*Access(CoveKillQueue{})).Update(100);
}

void CheckRacks(bool baseline)
{
    Map map(Legion, 899, 0, DIFFICULTY_NONE);
    auto& first = PlacedRack(map, 109267, Racks[0].Entry);
    LootPlayer player(KeepSession(map, "Cove rack visitor"), map, 2777456, first.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(100);
    UseObject(player, first);
    if (!baseline)
        Require(first.getLootState() == GO_READY, "An ineligible visitor consumed a weapon rack");

    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Cetacean);
    player.UpdateAreaQuestTasks(Oceanus, 0);
    Require(player.IsActiveQuest(Plunder), "Original Cove admission did not admit the rack visitor");
    auto& second = PlacedRack(map, 109263, Racks[1].Entry);
    Move(player, Position(second.GetPositionX() + 40, second.GetPositionY(), second.GetPositionZ()));
    UseObject(player, second);
    if (baseline)
    {
        Require(player.GetQuestObjectiveData(Plunder, Racks[1].Entry) == 1, "The original unrestricted weapon use was not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: an out-of-range visitor advanced the weapon rack objective" << std::endl;
        return;
    }
    Require(!player.GetQuestObjectiveData(Plunder, Racks[1].Entry) && second.getLootState() == GO_READY,
        "An out-of-range visitor consumed a rack or gained credit");

    for (auto const& expected : Racks)
    {
        auto spawns = WorldDatabase.PQuery("SELECT guid FROM gameobject WHERE id=%u ORDER BY guid", expected.Entry);
        Require(spawns && spawns->GetRowCount() == expected.Count, "Missing an original Cove rack");
        uint32 count = 0;
        do
        {
            auto& rack = PlacedRack(map, spawns->Fetch()[0].GetUInt64(), expected.Entry);
            Move(player, rack.GetPosition());
            if (!count)
            {
                Require(player.CastSpell(&rack, NativeOpening, false) == SPELL_CAST_OK,
                    "The original lock did not accept its opening spell");
                Advance(player, 6000);
            }
            else
                UseObject(player, rack);
            Require(player.GetQuestObjectiveData(Plunder, expected.Entry) == ++count, "Using a distinct rack did not award native credit");
            UseObject(player, rack);
            Require(player.GetQuestObjectiveData(Plunder, expected.Entry) == count, "Using an active rack twice repeated credit");
        } while (spawns->NextRow());
    }
    Require(player.IsActiveQuest(Plunder) && !player.GetCurrency(Resources), "Twelve racks paid the bonus prematurely");
    auto spawns = WorldDatabase.Query("SELECT guid FROM creature WHERE id=89097 ORDER BY guid LIMIT 2");
    Require(spawns && spawns->GetRowCount() == 2, "Missing two Cove Skrogs for the mixed route");
    do
    {
        auto& actor = PlacedSkrog(map, spawns->Fetch()[0].GetUInt64());
        Move(player, actor.GetPosition());
        player.DealDamage(&actor, uint32(actor.GetHealth()));
        (player.*Access(CoveKillQueue{})).Update(100);
        Require(!actor.IsAlive(), "The real lethal hit did not kill a Cove Skrog");
    } while (spawns->NextRow());
    Require(player.GetQuestRewardStatus(Plunder) && player.GetCurrency(Resources) == 200,
        "Twelve original weapons and two real kills did not complete the task");
    std::cout << "PASS both weapon rack templates, 12 original placements, one use per activation and a mixed route reward" << std::endl;
}

GameObject& PlaceTreasure(Map& map, uint64 spawn, bool baseline = false)
{
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == PrincesPlunder, "Missing the Prince's Plunder placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto chest = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Legion, PrincesPlunder, spawn));
    Require(chest && chest->GetGoType() == GAMEOBJECT_TYPE_GOOBER && chest->GetGOInfo()->displayId == 10313 &&
        chest->GetGOInfo()->GetLockId() == 43 && chest->GetGOInfo()->goober.spell == (baseline ? 0u : LootedTreasure),
        "The Cove treasure lost its authored identity or spell binding");
    Require(chest->GetAreaId() == Oceanus, "The treasure is outside the task's area");
    chest->Update(5000);
    return *chest;
}

void CheckTreasure(bool baseline)
{
    Map map(Legion, 898, 0, DIFFICULTY_NONE);
    auto& chest = PlaceTreasure(map, 109264, baseline);

    LootPlayer visitor(KeepSession(map, "Cove treasure visitor"), map, 2777458, chest.GetPosition());
    LootPlayer partner(KeepSession(map, "Cove treasure partner"), map, 2777459, chest.GetPosition());
    CoveParty party(visitor, partner);
    for (auto player : party.Members)
    {
        PrepareVisitor(*player, RACE_HUMAN);
        player->SetLevel(100);
    }
    if (!baseline)
    {
        UseObject(visitor, chest);
        Require(chest.getLootState() == GO_READY, "An ineligible visitor consumed the treasure");
    }
    for (auto player : party.Members)
    {
        const_cast<RewardedQuestSet&>(player->getRewardedQuests()).insert(Cetacean);
        player->UpdateAreaQuestTasks(Oceanus, 0);
        Require(player->GetQuestStatus(Plunder) == QUEST_STATUS_INCOMPLETE, "Missing active treasure task");
    }
    if (!baseline)
    {
        Move(visitor, Position(chest.GetPositionX() + 40, chest.GetPositionY(), chest.GetPositionZ()));
        UseObject(visitor, chest);
        Require(chest.getLootState() == GO_READY && !visitor.GetQuestObjectiveData(Plunder, TreasureCredit),
            "An out-of-range visitor consumed the treasure or gained progress");
        Move(visitor, chest.GetPosition());
    }
    Require(visitor.CastSpell(&chest, TreasureOpening, false) == SPELL_CAST_OK,
        "The original treasure lock did not accept its opening spell");
    Advance(visitor, 6000);
    (visitor.*Access(CoveKillQueue{})).Update(100);
    Require(chest.getLootState() == GO_ACTIVATED, "The native spell did not open the treasure");
    Require(visitor.GetQuestObjectiveData(Plunder, TreasureCredit) == (baseline ? 0 : 1), "Wrong native treasure progress");
    UseObject(visitor, chest);
    Require(visitor.GetQuestObjectiveData(Plunder, TreasureCredit) == (baseline ? 0 : 1) &&
        !partner.GetQuestObjectiveData(Plunder, TreasureCredit) && !visitor.GetCurrency(Resources),
        "The treasure awarded repeated, group, or premature progress");
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL: the original Prince's Plunder opening awarded no quest credit" << std::endl;
        return;
    }
    std::cout << "PASS Prince's Plunder used the original lock and credited only its eligible opener once" << std::endl;

    for (auto const& expected : Racks)
    {
        auto racks = WorldDatabase.PQuery("SELECT guid FROM gameobject WHERE id=%u ORDER BY guid", expected.Entry);
        Require(racks && racks->GetRowCount() == expected.Count, "Missing original racks for the treasure route");
        do
        {
            auto& rack = PlacedRack(map, racks->Fetch()[0].GetUInt64(), expected.Entry);
            Move(visitor, rack.GetPosition());
            UseObject(visitor, rack);
        } while (racks->NextRow());
    }
    auto treasures = WorldDatabase.Query("SELECT guid FROM gameobject WHERE id=241908 AND guid<>109264 ORDER BY guid LIMIT 9");
    Require(treasures && treasures->GetRowCount() == 9, "Missing original treasures for the mixed route");
    uint32 treasureCount = 1;
    do
    {
        Require(visitor.GetQuestStatus(Plunder) == QUEST_STATUS_INCOMPLETE && !visitor.GetCurrency(Resources),
            "The mixed treasure route paid before the tenth chest");
        auto& next = PlaceTreasure(map, treasures->Fetch()[0].GetUInt64());
        Move(visitor, next.GetPosition());
        UseObject(visitor, next);
        UseObject(visitor, next);
        if (++treasureCount < 10)
            Require(visitor.GetQuestObjectiveData(Plunder, TreasureCredit) == treasureCount,
                "A distinct original treasure did not give one credit");
    } while (treasures->NextRow());
    Require(visitor.GetQuestRewardStatus(Plunder) && visitor.GetCurrency(Resources) == 200 && !partner.GetCurrency(Resources),
        "Ten treasures and twelve racks did not finish the mixed route with one native reward");
    std::cout << "PASS ten original treasures and twelve racks finished the mixed route with exactly one reward" << std::endl;
}

void CheckMixedSourceGroup(bool aliasBaseline)
{
    Map map(Legion, 897, 0, DIFFICULTY_NONE);
    auto& chest = PlaceTreasure(map, 109264);

    LootPlayer visitor(KeepSession(map, "Cove mixed visitor"), map, 2777460, chest.GetPosition());
    LootPlayer partner(KeepSession(map, "Cove mixed partner"), map, 2777461, chest.GetPosition());
    CoveParty party(visitor, partner);
    for (auto player : party.Members)
    {
        PrepareVisitor(*player, RACE_HUMAN);
        player->SetLevel(100);
        const_cast<RewardedQuestSet&>(player->getRewardedQuests()).insert(Cetacean);
        player->UpdateAreaQuestTasks(Oceanus, 0);
        Require(player->GetQuestStatus(Plunder) == QUEST_STATUS_INCOMPLETE, "Missing the mixed route task");
    }
    Require(visitor.CastSpell(&chest, TreasureOpening, false) == SPELL_CAST_OK, "The treasure lock rejected its opening spell");
    Advance(visitor, 6000);
    (visitor.*Access(CoveKillQueue{})).Update(100);
    Require(visitor.GetQuestObjectiveData(Plunder, TreasureCredit) == 1 &&
        !partner.GetQuestObjectiveData(Plunder, TreasureCredit), "The treasure did not give one personal credit");

    auto racks = WorldDatabase.Query("SELECT guid FROM gameobject WHERE id=241909 ORDER BY guid LIMIT 3");
    Require(racks && racks->GetRowCount() == 3, "Missing three racks for the mixed route");
    do
    {
        auto& rack = PlacedRack(map, racks->Fetch()[0].GetUInt64(), Racks[0].Entry);
        Move(visitor, rack.GetPosition());
        UseObject(visitor, rack);
    } while (racks->NextRow());
    Require(visitor.GetQuestObjectiveData(Plunder, Racks[0].Entry) == 3, "Missing three native rack credits");

    auto skrogs = WorldDatabase.Query("SELECT guid FROM creature WHERE id=89097 ORDER BY guid LIMIT 4");
    Require(skrogs && skrogs->GetRowCount() == 4, "Missing four Skrogs for the mixed route");
    int32 kills = 0;
    do
    {
        auto& actor = PlacedSkrog(map, skrogs->Fetch()[0].GetUInt64());
        Move(visitor, actor.GetPosition());
        Move(partner, actor.GetPosition());
        visitor.DealDamage(&actor, uint32(actor.GetHealth()));
        (visitor.*Access(CoveKillQueue{})).Update(100);
        (partner.*Access(CoveKillQueue{})).Update(100);
        ++kills;
        Require(!actor.IsAlive() && partner.GetQuestObjectiveData(Plunder, CoveSkrog) == kills &&
            partner.GetQuestObjectiveData(Plunder, Slavemaster) == (aliasBaseline ? kills : 0), "Wrong group credit from a Skrog kill");
        if (!aliasBaseline || kills < 4)
            Require(visitor.GetQuestObjectiveData(Plunder, CoveSkrog) == kills &&
                visitor.GetQuestObjectiveData(Plunder, Slavemaster) == (aliasBaseline ? kills : 0), "Wrong opener credit from a Skrog kill");
    } while (skrogs->NextRow());
    if (aliasBaseline)
    {
        Require(visitor.GetQuestRewardStatus(Plunder) && visitor.GetCurrency(Resources) == 200,
            "The old alias did not reproduce the premature reward");
        std::cout << "EXPECTED COUNTERFACTUAL: four Skrogs also counted as four Slavemasters and paid early" << std::endl;
        return;
    }
    Require(visitor.GetQuestStatus(Plunder) == QUEST_STATUS_INCOMPLETE && !visitor.GetCurrency(Resources),
        "The mixed route paid before its last four points");
    auto& second = PlaceTreasure(map, 109265);
    Move(visitor, second.GetPosition());
    UseObject(visitor, second);
    UseObject(visitor, second);
    Require(visitor.GetQuestRewardStatus(Plunder) && visitor.GetCurrency(Resources) == 200 && !partner.GetCurrency(Resources),
        "The second treasure did not finish the mixed route with one personal reward");

    auto spawns = WorldDatabase.Query("SELECT guid FROM creature WHERE id=90109 ORDER BY guid LIMIT 1");
    Require(bool(spawns), "Missing an original Hatecoil Slavemaster placement");
    auto spawn = spawns->Fetch()[0].GetUInt64();
    auto position = sObjectMgr->GetCreatureData(spawn);
    Require(position, "Missing Hatecoil Slavemaster position");
    map.LoadGrid(position->posX, position->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Legion, Slavemaster, spawn));
    Require(actor && actor->IsAlive(), "The original Slavemaster did not publish");
    Move(visitor, actor->GetPosition());
    Move(partner, actor->GetPosition());
    visitor.DealDamage(actor, uint32(actor->GetHealth()));
    (partner.*Access(CoveKillQueue{})).Update(100);
    Require(!actor->IsAlive() && partner.GetQuestObjectiveData(Plunder, Slavemaster) == 1 &&
        partner.GetQuestObjectiveData(Plunder, CoveSkrog) == 4 && !partner.GetCurrency(Resources),
        "A real Slavemaster no longer awards its own group credit");
    std::cout << "PASS the 99-point mixed route paid once after the next treasure, and only the real Slavemaster gave its group credit" << std::endl;
}

void CheckPlunder()
{
    bool const baseline = std::getenv("COVE_BASELINE") != nullptr;
    bool const rackBaseline = std::getenv("COVE_RACK_BASELINE") != nullptr;
    bool const chestBaseline = std::getenv("COVE_CHEST_BASELINE") != nullptr;
    bool const aliasBaseline = std::getenv("COVE_ALIAS_BASELINE") != nullptr;
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
    LoadCove(baseline);
    if (!baseline)
    {
        CheckRacks(rackBaseline);
        if (!rackBaseline)
        {
            CheckTreasure(chestBaseline);
            if (!chestBaseline)
                CheckMixedSourceGroup(aliasBaseline);
        }
    }
    CheckCove(RACE_HUMAN, baseline, false);
    CheckCove(RACE_ORC, baseline, true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPlunder, false); }
