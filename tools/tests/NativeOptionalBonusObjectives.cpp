#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "Group.h"
#include "GameObjectPackets.h"
#include "DraenorWarPlanning.h"

struct OptionalObjectiveKillQueue
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(OptionalObjectiveKillQueue);
};
template struct FixtureAccess<OptionalObjectiveKillQueue, &Unit::m_Functions>;

namespace
{
constexpr uint32 HarborMap = 1116, Legion = 1220;
constexpr uint32 HarborCache = 234433, AcademyRecords = 240566, Academy = 37466;
constexpr uint32 Echoes = 39576, VaultCredit = 96588, Deathwarder = 104733;
constexpr uint32 OrderResources = 1220, ApexisCrystals = 823;
constexpr uint32 VisitorGuid = 301, PartnerGuid = 302;

class ResearchPet : public LootPet
{
public:
    ResearchPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

class ResearchParty : public Group
{
public:
    ResearchParty(LootPlayer& player, LootPlayer& partner) : Members{&player, &partner}
    {
        for (auto* member : Members)
        {
            MemberSlot slot;
            slot.Guid = member->GetGUID();
            slot.Class = member->getClass();
            const_cast<MemberSlotList&>(GetMemberSlots()).push_back(slot);
            member->SetGroup(this, 0);
        }
    }

    ~ResearchParty()
    {
        for (auto* member : Members)
            member->SetGroup(nullptr);
    }

private:
    std::array<LootPlayer*, 2> Members;
};

struct Placement
{
    uint32 Guid, Entry, MapId, Area;
};

constexpr Placement Props[] = {
    {25312700, HarborCache, HarborMap, 7418},
    {25312701, HarborCache, HarborMap, 7420},
    {25312702, HarborCache, HarborMap, 7420},
    {25312703, HarborCache, HarborMap, 7420},
    {25312710, AcademyRecords, Legion, 7366},
    {25312711, AcademyRecords, Legion, 7366},
    {25312712, AcademyRecords, Legion, 7366},
    {25312713, AcademyRecords, Legion, 7366},
    {25312720, 243948, Legion, 7806},
    {25312721, 243950, Legion, 7806},
};

void LoadOptionalObjectives()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid BETWEEN 25312700 AND 25312721");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=25312730");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    LoadBarrensQuests(
        "SELECT "
        "ID, QuestType, QuestLevel, QuestPackageID, MinLevel, QuestSortID, QuestInfoID, SuggestedGroupNum, RewardNextQuest, RewardXPDifficulty, RewardXPMultiplier, RewardMoney, RewardMoneyDifficulty, "
        "RewardMoneyMultiplier, RewardBonusMoney, RewardDisplaySpell1, RewardDisplaySpell2, RewardDisplaySpell3, RewardSpell, RewardHonor, RewardKillHonor, `RewardArtifactXP`, `RewardArtifactXPMultiplier`, RewardArtifactCategoryID, "
        "StartItem, Flags, FlagsEx, RewardItem1, RewardAmount1, RewardItem2, RewardAmount2, RewardItem3, RewardAmount3, RewardItem4, RewardAmount4, "
        "ItemDrop1, ItemDropQuantity1, ItemDrop2, ItemDropQuantity2, ItemDrop3, ItemDropQuantity3, ItemDrop4, ItemDropQuantity4, "
        "RewardChoiceItemID1, RewardChoiceItemQuantity1, RewardChoiceItemDisplayID1, RewardChoiceItemID2, RewardChoiceItemQuantity2, RewardChoiceItemDisplayID2, RewardChoiceItemID3, RewardChoiceItemQuantity3, RewardChoiceItemDisplayID3, "
        "RewardChoiceItemID4, RewardChoiceItemQuantity4, RewardChoiceItemDisplayID4, RewardChoiceItemID5, RewardChoiceItemQuantity5, RewardChoiceItemDisplayID5, RewardChoiceItemID6, RewardChoiceItemQuantity6, RewardChoiceItemDisplayID6, "
        "POIContinent, POIx, POIy, POIPriority, RewardTitle, RewardArenaPoints, RewardSkillLineID, RewardNumSkillUps, PortraitGiver, PortraitTurnIn, "
        "RewardFactionID1, RewardFactionValue1, RewardFactionOverride1, FactionCapIn1, RewardFactionID2, RewardFactionValue2, RewardFactionOverride2, FactionCapIn2, RewardFactionID3, RewardFactionValue3, RewardFactionOverride3, FactionCapIn3, RewardFactionID4, RewardFactionValue4, RewardFactionOverride4, FactionCapIn4, RewardFactionID5, RewardFactionValue5, RewardFactionOverride5, FactionCapIn5, RewardFactionFlags, "
        "RewardCurrencyID1, RewardCurrencyQty1, RewardCurrencyID2, RewardCurrencyQty2, RewardCurrencyID3, RewardCurrencyQty3, RewardCurrencyID4, RewardCurrencyQty4, "
        "AcceptedSoundKitID, CompleteSoundKitID, AreaGroupID, TimeAllowed, AllowableRaces, QuestRewardID, Expansion, "
        "LogTitle, LogDescription, QuestDescription, AreaDescription, QuestCompletionLog, PortraitGiverText, PortraitGiverName, PortraitTurnInText, PortraitTurnInName, "
        "QuestMaxScalingLevel, "
        "StartScript, CompleteScript, VerifiedBuild"
        " FROM quest_template" " WHERE ID IN(36338,36649,36667,36808,37466,37635,37636,39576) ORDER BY ID", 8);
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadCreatures();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25312730);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, Props[9].Guid);
    ObjectAccessor::SetGuidSize(HighGuid::Player, PartnerGuid);
    std::unordered_map<uint32, std::vector<uint32>> maps{{HarborMap, {}}, {Legion, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

bool CheckFloor(Map& map, uint32 guid, uint32 intendedArea, float x, float y, float z)
{
    map.LoadGrid(x, y);
    float const floor = map.GetHeight(x, y, z + 1.5f, true, 6.0f);
    uint32 const area = map.GetAreaId(x, y, floor + 0.3f);
    std::cout << "SITE " << guid << ' ' << x << ' ' << y << " z=" << z << " floor=" << floor
        << " area=" << area << " expected=" << intendedArea << '\n';
    return std::abs(floor - z) < 0.75f && area == intendedArea;
}

void CheckPlacements()
{
    Map harbor(HarborMap, 751, 0, DIFFICULTY_NONE);
    Map legion(Legion, 752, 0, DIFFICULTY_NONE);
    bool valid = true;
    for (Placement const& prop : Props)
    {
        auto data = sObjectMgr->GetGOData(prop.Guid);
        Require(data && data->id == prop.Entry && data->mapid == prop.MapId && data->areaId == prop.Area,
            "The bonus object placement did not load from the database");
        valid = CheckFloor(prop.MapId == HarborMap ? harbor : legion, prop.Guid, prop.Area,
            data->posX, data->posY, data->posZ) && valid;
    }

    auto spawn = sObjectMgr->GetCreatureData(25312730);
    Require(spawn && spawn->id == Deathwarder && spawn->mapid == Legion, "Missing the separate Deathwarder placement");
    valid = CheckFloor(legion, 25312730, 7806, spawn->posX, spawn->posY, spawn->posZ) && valid;
    Require(valid, "One or more bonus objective props are on the wrong surface or in the wrong area");
    std::cout << "PASS ten persisted objects and one Deathwarder on the correct native surfaces\n";
}

GameObject& LoadProp(Map& map, Placement const& placement)
{
    auto data = sObjectMgr->GetGOData(placement.Guid);
    map.LoadGrid(data->posX, data->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(placement.MapId, placement.Entry, placement.Guid));
    Require(object && object->GetDBTableGUIDLow() == placement.Guid, "Bonus objective object was not visible in its loaded grid");
    object->Update(5000);
    Require(object->getLootState() == GO_READY, "Bonus objective object was not ready");
    return *object;
}

void Prepare(NativePlayer& player, uint8 race)
{
    player.GetMotionMaster()->Initialize();
    player.SetRace(race);
    player.setFactionForRace(race);
    player.InitDisplayIds();
    player.SetLevel(100);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.SetMaxHealth(100000);
    player.SetHealth(100000);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

QuestObjective const& FindObjective(Quest const& quest, uint32 entry)
{
    for (auto const& objective : quest.GetObjectives())
        if (uint32(objective.ObjectID) == entry)
            return objective;
    throw std::runtime_error("Missing native bonus sub-objective");
}

void Flush(Player& player)
{
    (player.*Access(OptionalObjectiveKillQueue{})).Update(300);
}

void Click(Player& player, GameObject const& object)
{
    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = object.GetGUID();
    player.GetSession()->HandleGameObjectUse(packet);
    Flush(player);
}

void CheckObjectRoute(Placement const& first, Placement const& last, uint32 questId, uint8 race, bool baseline)
{
    Map map(first.MapId, 760 + questId, 0, DIFFICULTY_NONE);
    auto& object = LoadProp(map, first);
    auto& finalObject = LoadProp(map, last);
    Position const site = object.GetPosition();
    NativePlayer player(KeepSession(map, "Optional bonus objective"), map, VisitorGuid, site);
    Prepare(player, race);

    Quest const* quest = sQuestDataStore->GetQuestTemplate(questId);
    Require(quest, "Optional quest template is missing");
    auto const& objective = FindObjective(*quest, first.Entry);
    int32 const weight = first.Entry == HarborCache ? 5 : 6;
    Require(objective.Type == QUEST_OBJECTIVE_GAMEOBJECT && objective.TaskStep == weight &&
        objective.Amount == (first.Entry == HarborCache ? 20 : 17), "Optional objective weight or type changed");
    if (!baseline)
    {
        Click(player, object);
        Require(!player.GetQuestObjectiveData(questId, first.Entry), "Object credited a visitor without the quest");
        Require(object.getLootState() == GO_READY, "An ineligible visitor consumed the object");
    }

    if (auto const* assault = DraenorWarPlanning::ByTask(questId))
    {
        auto const order = assault->Order[DraenorWarPlanning::Faction(player)];
        player.AddQuest(sQuestDataStore->GetQuestTemplate(order), nullptr);
        Require(DraenorWarPlanning::CanBeginTask(player, *assault, questId), "The Harbor task lacks its faction order");
    }
    player.AddQuest(quest, nullptr);
    Require(player.IsActiveQuest(questId), "Could not accept the bonus quest");
    Move(player, Position(site.GetPositionX() + 38.0f, site.GetPositionY(), site.GetPositionZ()));
    Click(player, object);
    if (baseline)
    {
        Require(player.GetQuestObjectiveData(questId, first.Entry) == 1, "The original distant interaction did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL distant packet consumed and credited active objective " << questId << '\n';
        return;
    }
    Require(!player.GetQuestObjectiveData(questId, first.Entry) && object.getLootState() == GO_READY,
        "Distant packet credited or consumed a bonus object");
    Move(player, site);
    Click(player, object);
    Require(player.GetQuestObjectiveData(questId, first.Entry) == 1 && object.getLootState() == GO_ACTIVATED,
        "The near packet did not grant one native object credit");
    Click(player, object);
    Require(player.GetQuestObjectiveData(questId, first.Entry) == 1, "Repeated packet doubled the object credit");

    auto const& combat = FindObjective(*quest, first.Entry == HarborCache ? 85000 : 91287);
    // Supply the other combat contribution, then let a fresh real object cross the reward threshold.
    player.SetQuestObjectiveData(quest, &combat, 100 - 2 * weight);
    uint32 const currency = first.Entry == HarborCache ? ApexisCrystals : OrderResources;
    auto const before = player.GetCurrency(currency);
    Move(player, finalObject.GetPosition());
    Click(player, finalObject);
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_REWARDED && player.FindQuestSlot(questId) == MAX_QUEST_LOG_SIZE,
        "Real object credit did not lead to the normal automatic reward");
    uint32 const reward = questId == Academy ? 200 : (questId == 37635 || questId == 37636) ? 800 : 0;
    Click(player, finalObject);
    Require(player.GetCurrency(currency) == before + reward, "Wrong or repeated reward for the bonus objective");
    std::cout << "PASS near/far/duplicate, native object credit and automatic reward for " << questId << '\n';
}

void CheckVault(uint8 race, bool usePet)
{
    Map map(Legion, 780 + race, 0, DIFFICULTY_NONE);
    auto& orb = LoadProp(map, Props[8]);
    auto& claw = LoadProp(map, Props[9]);
    auto const* placement = sObjectMgr->GetCreatureData(25312730);
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Legion, Deathwarder, 25312730));
    Require(actor && actor->IsAlive(), "The older Deathwarder failed to publish");

    LootPlayer player(KeepSession(map, "Vault bonus objective"), map, VisitorGuid, orb.GetPosition());
    LootPlayer partner(KeepSession(map, "Vault bonus partner"), map, PartnerGuid, actor->GetPosition());
    Prepare(player, race);
    Prepare(partner, race);
    Quest const* quest = sQuestDataStore->GetQuestTemplate(Echoes);
    Require(quest, "Echoes of Deathwing is missing");
    player.AddQuest(quest, nullptr);
    partner.AddQuest(quest, nullptr);
    ResearchParty party(player, partner);
    Require(player.IsActiveQuest(Echoes) && player.IsValidAttackTarget(actor) &&
        actor->GetMaxHealth() > 1 && actor->GetLevelForTarget(&player) == 100,
        "The real quest enemy is not attackable or does not scale");

    for (GameObject* prop : {&orb, &claw})
    {
        Move(player, prop->GetPosition());
        Require(player.CastSpell(prop, 6477, false) == SPELL_CAST_OK, "The native Vault lock could not open");
        for (uint32 elapsed = 0; elapsed < 6000; elapsed += 100)
            player.Unit::Update(100);
        Flush(player);
        Require(prop->getLootState() == GO_ACTIVATED, "The real research prop did not open");
        Click(player, *prop);
    }
    Require(player.GetQuestObjectiveData(Echoes, VaultCredit) == 2 && !partner.GetQuestObjectiveData(Echoes, VaultCredit),
        "Vault research credit was lost, repeated, or shared with a group member");

    auto const& combat = FindObjective(*quest, 98957);
    player.SetQuestObjectiveData(quest, &combat, 6);
    Move(player, actor->GetPosition());
    if (usePet)
    {
        ResearchPet pet(player, map);
        Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "The test pet did not resolve to its owner");
        pet.DealDamage(actor, 1000000000);
    }
    else
        player.DealDamage(actor, 1000000000);
    Flush(player);
    Flush(partner);
    Require(!actor->IsAlive() && player.GetQuestRewardStatus(Echoes) && player.GetCurrency(OrderResources) == 200,
        "The actual 104733 death did not finish and reward Echoes");
    Require(partner.GetQuestObjectiveData(Echoes, Deathwarder) == 1 && !partner.GetCurrency(OrderResources),
        "Deathwarder did not award one native group credit without a premature reward");
    std::cout << "PASS both research props and an actual 104733 death rewarded Echoes for "
        << (usePet ? "the pet owner" : "the player killer") << '\n';
}

void CheckOptionalObjectives()
{
    LoadOptionalObjectives();
    CheckPlacements();
    if (std::getenv("OPTIONAL_OBJECTIVES_GEOMETRY"))
        return;
    bool const baseline = std::getenv("OPTIONAL_OBJECTIVES_BASELINE") != nullptr;
    CheckObjectRoute(Props[0], Props[1], 36338, RACE_ORC, baseline);
    if (baseline)
        return;
    CheckObjectRoute(Props[0], Props[1], 36808, RACE_HUMAN, false);
    CheckObjectRoute(Props[2], Props[3], 37635, RACE_HUMAN, false);
    CheckObjectRoute(Props[2], Props[3], 37636, RACE_ORC, false);
    CheckObjectRoute(Props[4], Props[5], Academy, RACE_HUMAN, false);
    CheckObjectRoute(Props[6], Props[7], Academy, RACE_ORC, false);
    CheckVault(RACE_HUMAN, false);
    CheckVault(RACE_ORC, true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckOptionalObjectives, false); }
