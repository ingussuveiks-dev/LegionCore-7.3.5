#define LEGION_VASHJIR_SUPPLY_FIXTURE_ONLY
#include "NativeVashjirRescueSupplies.cpp"
#undef LEGION_VASHJIR_SUPPLY_FIXTURE_ONLY
#include "ConditionMgr.h"
#include "DynamicTree.h"
#include "GameObjectAI.h"
#include "GameObjectPackets.h"
#include "Group.h"
#include "ModelIgnoreFlags.h"
#include "ScriptsData.h"
#include "SpellPackets.h"

void AddSC_vashjir_prisoners();

namespace
{
struct PrisonerRoute
{
    uint32 Quest;
    uint32 Key;
    uint32 Cage;
    uint32 Prisoner;
    uint64 FirstCage;
    uint64 FirstPrisoner;
};

constexpr PrisonerRoute AlliancePrisoners{26144, 57102, 203705, 42225, 240195, 159718};
constexpr PrisonerRoute HordePrisoners{26149, 57118, 203709, 42234, 240211, 159725};
constexpr uint32 Opening = 3365;

void LoadPrisoners(char const* migration)
{
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=0 AND zoneId=5145 AND areaId=4971 AND id IN(41652,41657,42225,42234)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id IN(203705,203709) OR guid BETWEEN 240195 AND 240223");
    WorldDatabase.DirectExecute("ALTER TABLE gameobject ADD PRIMARY KEY (guid)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(41652,41657)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE item_template_addon SELECT * FROM legion_world.item_template_addon WHERE Id IN(57102,57118)");
    WorldDatabase.DirectExecute("ALTER TABLE item_template_addon ADD PRIMARY KEY (Id)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE 1=0");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=1 AND SourceEntry IN(57102,57118)");
    if (migration)
    {
        for (auto const* table : {"creature", "creature_template", "gameobject", "gameobject_template", "item_template_addon", "spell_script_names", "conditions"})
        {
            auto shadow = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
            Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
                "The Prisoners migration must only write to connection-local tables");
        }
        ApplyRescueMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(26144,26149)");
    LoadBarrensQuests(query.c_str(), 2);

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 450000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 300000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    if (migration)
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_vashjir_prisoners();
        sScriptMgr->SwapScriptContext(true);
        sObjectMgr->LoadGameobjects();
    }
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    Require(loaded.count(41652) && loaded.count(41657), "The original cage key loot sources are absent");
    loaded.clear();
    LootTemplates_Reference.LoadAndCollectLootIds(loaded);
    if (WorldDatabase.Query("SELECT COUNT(*) FROM conditions")->Fetch()[0].GetUInt64())
        sConditionMgr->LoadConditions();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

GameObject& CageAt(Map& map, PrisonerRoute const& route, uint32 index)
{
    uint64 const guid = route.FirstCage + index;
    auto const* placement = sObjectMgr->GetGOData(guid);
    Require(placement && placement->id == route.Cage, "An original faction cage has no loaded placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* cage = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, route.Cage, guid));
    Require(cage && cage->isSpawned() && cage->GetAreaId() == 4971 &&
        cage->GetGOInfo()->GetLockId() == 1690 && cage->GetGOInfo()->goober.questID == route.Quest,
        "The original faction cage did not publish with its exact lock and quest");
    for (uint32 tick = 0; tick < 10 && cage->getLootState() == GO_NOT_READY; ++tick)
        cage->Update(1000);
    Require(cage->getLootState() != GO_NOT_READY, "The loaded cage never entered the normal ready state");
    return *cage;
}

bool HasClearApproach(LootPlayer const& player, GameObject const& cage)
{
    DynamicTreeCallback filter;
    filter.filter = [&cage](GameObject const* obstruction) { return obstruction != &cage; };
    auto const target = cage.GetHitSpherePointFor(player.GetPosition());
    return cage.GetMap()->isInLineOfSight(player.GetPositionX(), player.GetPositionY(), player.GetPositionZ() + 2.0f,
        target.GetPositionX(), target.GetPositionY(), target.GetPositionZ() + 2.0f,
        player.GetPhases(), VMAP::ModelIgnoreFlags::Nothing, &filter, &player);
}

void MoveToCage(LootPlayer& player, GameObject& cage, float distance = 2.5f)
{
    for (uint32 step = 0; step < 8; ++step)
    {
        float const angle = cage.GetOrientation() + float(step) * float(M_PI / 4.0);
        auto position = cage.GetPosition();
        position.m_positionX += distance * std::cos(angle);
        position.m_positionY += distance * std::sin(angle);
        position.m_positionZ += 0.4f;
        Move(player, position);
        if (distance > 5.0f || HasClearApproach(player, cage))
            return;
    }
    throw std::runtime_error("The real cage is surrounded by other collision at the tested approaches");
}

void BeginOpening(LootPlayer& player, GameObject& cage, bool directUse)
{
    // The test advances spell events without waiting for wall-clock spell cooldowns.
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Opening));
    if (directUse)
    {
        WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
        use.Guid = cage.GetGUID();
        player.GetSession()->HandleGameObjectUse(use);
        return;
    }
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = Opening;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(0, Opening,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
    packet.Cast.Target.Unit = cage.GetGUID();
    player.GetSession()->HandleCastSpellOpcode(packet);
}

void FinishOpening(LootPlayer& player, GameObject& cage, uint32 elapsed = 2600, Creature* captive = nullptr)
{
    for (uint32 tick = 0; tick < elapsed; tick += 100)
    {
        player.Unit::Update(100);
        if (captive)
            captive->Update(100);
        cage.Update(100);
    }
}

void TakeKey(LootPlayer& player, Unit& killer, Creature& source, PrisonerRoute const& route, bool baseline)
{
    for (uint32 attempt = 0; attempt < 90; ++attempt)
        if (KillAndTake(player, killer, source, route.Key, baseline ? route.Quest : 0))
            return;
    throw std::runtime_error("The original eligible corpse did not deliver the key in 90 trials");
}

void CheckGroupCredit(LootPlayer& player, Creature& source, GameObject& cage, Creature& captive, PrisonerRoute const& route)
{
    auto& map = *player.GetMap();
    LootPlayer nearby(KeepSession(map, "Vashj'ir nearby rescuer"), map, 6601997, source.GetPosition());
    LootPlayer distant(KeepSession(map, "Vashj'ir distant rescuer"), map, 6601999, source.GetPosition());
    for (LootPlayer* member : {&nearby, &distant})
    {
        PrepareVisitor(*member, player.getRace());
        member->SetLevel(82);
        TakeKey(*member, *member, source, route, false);
        Require(member->IsActiveQuest(route.Quest), "The group witness did not earn the original rescue quest");
    }

    auto removeGroup = [&player, &nearby, &distant](Group* group)
    {
        for (auto* member : {&player, &nearby, &distant})
            member->SetGroup(nullptr);
        delete group;
    };
    std::unique_ptr<Group, decltype(removeGroup)> group(new Group(), removeGroup);
    for (auto* member : {&player, &nearby, &distant})
        member->SetGroup(group.get(), 0);
    MoveToCage(nearby, cage);
    MoveToCage(distant, cage, 180.0f);
    MoveToCage(player, cage);
    std::cout << "POINT group radius=" << sWorld->getFloatConfig(CONFIG_GROUP_XP_DISTANCE)
        << " opener=" << player.IsAtGroupRewardDistance(&captive)
        << " nearby=" << nearby.IsAtGroupRewardDistance(&captive)
        << " distant=" << distant.IsAtGroupRewardDistance(&captive)
        << " ready=" << cage.getLootState() << " alive=" << captive.IsAlive() << '\n';
    BeginOpening(player, cage, true);
    FinishOpening(player, cage, 2600, &captive);
    std::cout << "POINT group state=" << cage.GetGoState() << " opener=" << player.GetQuestObjectiveData(route.Quest, route.Prisoner)
        << " nearby=" << nearby.GetQuestObjectiveData(route.Quest, route.Prisoner)
        << " distant=" << distant.GetQuestObjectiveData(route.Quest, route.Prisoner) << '\n';
    Require(cage.GetGoState() == GO_STATE_ACTIVE && player.GetQuestObjectiveData(route.Quest, route.Prisoner) == 1 &&
        nearby.GetQuestObjectiveData(route.Quest, route.Prisoner) == 1 && !distant.GetQuestObjectiveData(route.Quest, route.Prisoner),
        "A real rescue did not use the native group reward radius");
    group.reset();
    nearby.GetSession()->SetPlayer(nullptr);
    distant.GetSession()->SetPlayer(nullptr);
}

void RescueAndReward(LootPlayer& player, Creature& source, PrisonerRoute const& route, PrisonerRoute const& other)
{
    auto& map = *player.GetMap();
    auto& cage = CageAt(map, route, 0);
    auto& captive = Actor(map, route.Prisoner, route.FirstPrisoner);
    Require(captive.IsAlive() && captive.HasReactState(REACT_PASSIVE) && player.InSamePhase(&captive) &&
        cage.IsWithinDistInMap(&captive, 1.0f),
        "The original paired living captive is missing or phased out");
    Item* key = player.GetItemByEntry(route.Key);
    Require(key && key->GetTemplate()->GetStartQuestID() == route.Quest && player.GetItemCount(route.Key) == 1,
        "Acceptance consumed or duplicated the genuine Twilight Cage Key");

    auto& otherCage = CageAt(map, other, 0);
    MoveToCage(player, otherCage);
    BeginOpening(player, otherCage, false);
    FinishOpening(player, otherCage);
    Require(otherCage.GetGoState() == GO_STATE_READY, "A foreign faction cage opened");

    MoveToCage(player, cage, 20.0f);
    BeginOpening(player, cage, true);
    FinishOpening(player, cage);
    Require(cage.GetGoState() == GO_STATE_READY, "An out-of-range cage opened");

    MoveToCage(player, cage);
    std::cout << "POINT opening distance=" << player.GetDistance(&cage)
        << " limit=" << cage.GetInteractionDistance() << " los=" << player.IsWithinLOSInMap(&cage)
        << " receipt=" << bool(player.GetQuestCancellationReceipt(route.Quest))
        << " attack=" << player.isInCombat() << " generic_cast_time=" << sSpellMgr->GetSpellInfo(Opening)->CalcCastTime(&player)
        << " cage_ai=" << typeid(*cage.AI()).name() << '\n';
    BeginOpening(player, cage, false);
    Require(cage.GetGoState() == GO_STATE_READY && player.GetCurrentSpell(CURRENT_GENERIC_SPELL),
        "The native opening packet did not start a timed cast at the real cage");
    player.InterruptSpell(CURRENT_GENERIC_SPELL);
    FinishOpening(player, cage);
    Require(cage.GetGoState() == GO_STATE_READY && player.GetQuestObjectiveData(route.Quest, route.Prisoner) == 0,
        "An interrupted opening released the captive");

    player.DestroyItem(key->GetBagSlot(), key->GetSlot(), true);
    BeginOpening(player, cage, true);
    FinishOpening(player, cage);
    Require(cage.GetGoState() == GO_STATE_READY, "The accepted quest opened a cage without its carried key");
    TakeKey(player, player, source, route, false);
    CheckGroupCredit(player, source, cage, captive, route);
    BeginOpening(player, cage, false);
    FinishOpening(player, cage, 2600, &captive);
    Require(player.GetQuestObjectiveData(route.Quest, route.Prisoner) == 1, "The occupied opening credited twice");

    Abandon(player, route.Quest, route.Key, false);
    TakeKey(player, player, source, route, false);
    Require(player.GetQuestObjectiveData(route.Quest, route.Prisoner) == 0, "A new attempt inherited the old rescue");
    MoveToCage(player, cage);
    BeginOpening(player, cage, true);
    FinishOpening(player, cage, 2600, &captive);
    Require(player.GetQuestObjectiveData(route.Quest, route.Prisoner) == 0, "A new attempt consumed the already-open cage");

    Require(!captive.IsAlive() && cage.GetGoState() == GO_STATE_ACTIVE, "The released captive did not leave the cage");
    captive.Respawn(true, 0);
    captive.Respawn(false, 0);
    cage.Update(1500);
    Require(captive.IsAlive() && cage.GetGoState() == GO_STATE_READY, "The original captive's respawn did not reset the shared cage");

    for (uint32 index = 0; index < 5; ++index)
    {
        auto& next = CageAt(map, route, index);
        MoveToCage(player, next);
        BeginOpening(player, next, index % 2 == 0);
        std::cout << "POINT cast cage=" << next.GetDBTableGUIDLow() << " pending=" << bool(player.GetCurrentSpell(CURRENT_GENERIC_SPELL))
            << " queued=" << bool(player.GetSpellInQueue()) << " approach=" << HasClearApproach(player, next)
            << " ready=" << next.getLootState() << " key=" << player.HasItemCount(route.Key) << '\n';
        FinishOpening(player, next);
        std::cout << "POINT cage=" << next.GetDBTableGUIDLow() << " state=" << next.GetGoState()
            << " credits=" << player.GetQuestObjectiveData(route.Quest, route.Prisoner) << '\n';
        Require(next.GetGoState() == GO_STATE_ACTIVE && player.GetQuestObjectiveData(route.Quest, route.Prisoner) == index + 1,
            "A distinct faction cage did not credit its real captive exactly once");
    }
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && player.GetItemCount(route.Key) == 1,
        "The five real rescues did not complete Prisoners with the original carried key");
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = route.Quest;
    reward.QuestGiverGUID = player.GetGUID();
    reward.ItemChoiceID = quest->RewardChoiceItemId[0];
    if (!reward.ItemChoiceID && quest->PackageID)
    {
        if (auto rewards = sDB2Manager.GetQuestPackageItems(quest->PackageID))
            for (auto item : *rewards)
                if (player.CanSelectQuestPackageItem(item))
                {
                    reward.ItemChoiceID = item->ItemID;
                    break;
                }
        if (!reward.ItemChoiceID)
            if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
                reward.ItemChoiceID = fallback->front()->ItemID;
    }
    Require(reward.ItemChoiceID, "The original class-filtered Prisoners reward is missing");
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.HasItemCount(route.Key) &&
        (!reward.ItemChoiceID || player.HasItemCount(reward.ItemChoiceID)),
        "The native remote reward failed to consume the key and grant the chosen reward");
    std::cout << "PASS timed opening, interrupted and foreign attempts, real key replacement, group credit, abandon/reaccept, captive respawn, five rescues and remote reward\n";
}

void CheckPrisoners()
{
    auto const* migration = std::getenv("LEGION_VASHJIR_PRISONERS_MIGRATION");
    LoadPrisoners(migration);
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    auto const& route = horde ? HordePrisoners : AlliancePrisoners;
    auto const& other = horde ? AlliancePrisoners : HordePrisoners;
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto source = WorldDatabase.Query("SELECT guid FROM creature WHERE map=0 AND areaId=4971 AND id=41652 ORDER BY guid LIMIT 1");
    Require(bool(source), "No original Twilight Champion placement exists");
    auto& champion = Actor(map, 41652, source->Fetch()[0].GetUInt64());
    LootPlayer player(KeepSession(map, "Vashj'ir prisoner rescuer"), map, 6601998, champion.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);
    CollectionPet pet(player, map);
    pet.Relocate(champion.GetPosition());
    TakeKey(player, pet, champion, route, !migration);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && !player.IsActiveQuest(other.Quest) &&
        player.GetQuestObjectiveData(route.Quest, route.Prisoner) == 0,
        "Looting the key did not start its incomplete faction quest");
    std::cout << "PASS original Twilight Champion pet kill, genuine key loot and native faction quest acceptance\n";

    auto placement = WorldDatabase.Query(("SELECT COUNT(*) FROM gameobject WHERE map=0 AND areaId=4971 AND id=" + std::to_string(route.Cage)).c_str());
    Require(bool(placement), "The cage placement query failed");
    if (!migration)
    {
        Require(placement->Fetch()[0].GetUInt64() == 0 && !sObjectMgr->GetGOData(route.FirstCage) &&
            !player.HasItemCount(route.Key),
            "The original missing cage and consumed key did not both reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL original world has no faction cage and acceptance consumes the real key\n";
    }
    else
    {
        Require(placement->Fetch()[0].GetUInt64() == (horde ? 13 : 16), "The full set of faction cages was not restored");
        RescueAndReward(player, champion, route, other);
    }
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPrisoners, false); }
