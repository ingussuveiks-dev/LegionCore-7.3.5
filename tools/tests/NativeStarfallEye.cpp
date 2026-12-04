#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "DisableMgr.h"
#include "GameObjectPackets.h"
#include "MovementPackets.h"
#include "ScenePackets.h"
#include "ScriptsData.h"
#include "SpellAuras.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"

void AddSC_wod_shadowmoon_valley();
struct StarfallScenes { using Type = std::unordered_map<uint32, uint32> Player::*; friend Type Access(StarfallScenes); };
template struct FixtureAccess<StarfallScenes, &Player::m_sceneInstanceID>;

namespace
{
constexpr uint32 Breadcrumb = 33359, Capture = 33062, Stones = 33115, Portents = 33112;
constexpr uint32 Eye = 72783, CaptureActor = 72806, Outpost = 77184;

void LoadStarfall()
{
    DisableMgr::LoadDisables();
    LoadBarrensQuests(
#include "NativeStarfallEye.inc"
        , 5);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(308102,351746,400829,400830)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_addon AS SELECT * FROM legion_world.creature_addon WHERE guid IN(400830)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(33359,33062,33115,33112,33066)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(33359,33062,33115,33112,33066)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(118296,118316,118354)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(222690,227271,227272)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=13 AND SourceEntry=148719) OR (SourceTypeOrReferenceId=15 AND SourceGroup=15802)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue IN(276,501,502)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue IN(276,501,502)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(146419,146420)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_shadowmoon_valley();
    sScriptMgr->SwapScriptContext(true);
    if (sConfigMgr->GetBoolDefault("NativeStarfallEye.Portents", false))
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptDataStore->ValidateSpellScripts();
    }
    sSpellMgr->LoadSpellScene();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400831);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 118355);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureAddons();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadNPCText();
    sQuestDataStore->LoadPointsOfInterest();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameObjectForQuests();
    if (!sConfigMgr->GetBoolDefault("NativeStarfallEye.Baseline", false))
        sConditionMgr->LoadConditions();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1116,{}},{1158,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1116,{}},{1158,{}}});
}

Creature& Actor(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry && spawn->mapid == map.GetId(), "Original Starfall placement absent");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(actor && actor->IsAlive(), "The Starfall actor failed to load");
    return *actor;
}

void CheckStones(LootPlayer& player, Map& valley, Creature& khadgar)
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeStarfallEye.StonesBaseline", false);
    Accept(player, khadgar, Portents);
    Require(player.GetQuestStatus(Portents) == QUEST_STATUS_NONE, "Ominous Portents skipped the stones");
    for (auto const& [entry, guid, opening] : std::array<std::tuple<uint32, uint64, uint32>, 3>{{
            {227272, 118354, 3365}, {222690, 118316, 3365}, {227271, 118296, 8386}}})
    {
        auto spawn = sObjectMgr->GetGOData(guid);
        Require(spawn && spawn->id == entry, "The original Shrouding Stone placement is missing");
        valley.LoadGrid(spawn->posX, spawn->posY);
        auto stone = valley.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(valley.GetId(), entry, guid));
        Require(stone && stone->isSpawned() && stone->GetGOInfo()->goober.questID == Stones, "The shrouding stone failed to load");
        if (!baseline)
        {
            WorldPackets::GameObject::GameObjectUse distantUse{WorldPacket(CMSG_GAME_OBJ_USE)};
            distantUse.Guid = stone->GetGUID();
            player.GetSession()->HandleGameObjectUse(distantUse);
            Require(!player.GetQuestObjectiveData(Stones, entry), "A distant native gameobject packet granted credit");
        }
        player.CastSpell(stone, opening, false);
        Tick(player, 4000);
        if (baseline)
        {
            Require(player.GetQuestObjectiveData(Stones, entry) == 1, "The original distant use did not reproduce");
            std::cout << "EXPECTED COUNTERFACTUAL: the original lock use credited a stone from outside interaction range\n";
            return;
        }
        Require(!player.GetQuestObjectiveData(Stones, entry), "A distant shrouding stone granted credit");
        Move(player, stone->GetPosition());
        stone->Update(5000);
        player.SetPhaseMask(2, false);
        player.CastSpell(stone, opening, false);
        Tick(player, 4000);
        Require(!player.GetQuestObjectiveData(Stones, entry), "A stone outside the player's phase granted credit");
        player.SetPhaseMask(1, false);
        auto const result = player.CastSpell(stone, opening, false);
        Tick(player, 4000);
        if (player.GetQuestObjectiveData(Stones, entry) != 1)
            std::cerr << "Stone=" << entry << " opening=" << opening << " result=" << result
                      << " LOS=" << player.IsWithinLOSInMap(stone) << " state=" << stone->GetGoState() << '\n';
        Require(player.GetQuestObjectiveData(Stones, entry) == 1, "The native stone lock did not complete its own objective");
        if (player.GetKnockBackTime())
        {
            WorldPackets::Movement::ClientPlayerMovement land{WorldPacket(CMSG_MOVE_FALL_LAND)};
            land.movementInfo.Guid = player.GetGUID();
            land.movementInfo.Pos = player.GetPosition();
            player.GetSession()->HandleMovementOpcodes(land);
            Require(!player.GetKnockBackTime(), "The stone's original knockback did not accept a landing");
        }
        player.CastSpell(stone, opening, false);
        Tick(player, 4000);
        Require(player.GetQuestObjectiveData(Stones, entry) == 1, "A repeated stone use changed its objective counter");
    }

    Require(player.GetQuestStatus(Stones) == QUEST_STATUS_COMPLETE, "The three original uses did not complete Shrouding Stones");
    Move(player, khadgar.GetPosition());
    Reward(player, khadgar, Stones);
    Accept(player, khadgar, Portents);
    Require(player.GetQuestRewardStatus(Stones) && player.GetQuestStatus(Portents) == QUEST_STATUS_INCOMPLETE,
        "Khadgar did not reward the stones and offer Ominous Portents");
    std::cout << "PASS three native Shrouding Stones locks, gameobject objective receipts and Khadgar reward\n";
}

void CheckPortents(LootPlayer& player, Map& valley, Creature& khadgar)
{
    constexpr uint32 Water = 146419, Scripture = 146420, Scene = 276;
    if (sConfigMgr->GetBoolDefault("NativeStarfallEye.PortentsBaseline", false))
    {
        Require(!sObjectMgr->GetCreatureData(400830) && !sObjectMgr->GetCreatureTemplate(72906)->VehicleId,
            "The original captive or control failure did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL: Ominous Portents has neither its captive nor a usable compulsion vehicle\n";
        return;
    }

    auto& captive = Actor(valley, 72871, 400830);
    auto const& site = captive.GetPosition();
    float const floor = valley.GetHeight(site.GetPositionX(), site.GetPositionY(), site.GetPositionZ() + 3.0f, true, 6.0f);
    if (std::abs(floor - site.GetPositionZ()) > 1.0f)
        std::cerr << "Native captive floor=" << floor << '\n';
    Require(std::abs(floor - site.GetPositionZ()) < 1.0f, "The original captive is not at usable terrain");
    Move(player, captive.GetNearPosition(2.0f, 0.0f));
    auto launch = [&](LootPlayer& visitor, uint32 option)
    {
        WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        hello.Unit = captive.GetGUID();
        visitor.GetSession()->HandleGossipHelloOpcode(hello);
        WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
        select.GossipUnit = captive.GetGUID();
        select.GossipID = 15802;
        select.GossipIndex = option;
        visitor.GetSession()->HandleGossipSelectOption(select);
    };
    Require(player.CastSpell(&player, Water, true) != SPELL_CAST_OK, "The water was accepted outside the compulsion vehicle");
    launch(player, 1);
    Require(!Owned(player, 72906), "An unissued gossip option started the compulsion");
    LootPlayer visitor(KeepSession(valley, "Starfall compulsion observer"), valley, 8296, captive.GetNearPosition(2.0f, 0.0f));
    PrepareVisitor(visitor, RACE_HUMAN);
    visitor.SetLevel(94);
    launch(visitor, 0);
    Require(!Owned(visitor, 72906), "A visitor without the quest opened a compulsion");

    auto board = [&](Creature& driver)
    {
        for (uint8 tick = 0; tick < 15 && player.GetVehicleBase() != &driver; ++tick)
        {
            driver.Update(100);
            Tick(player, 100);
        }
        Require(player.GetVehicleBase() == &driver && driver.GetVehicleKit()->GetPassenger(0) == &player &&
            player.GetUnitBeingMoved() == &driver && driver.GetCharmerOrOwner() == &player,
            "The original interrogation spell did not board the controlling seat");
    };
    launch(player, 0);
    auto vehicle = Owned(player, 72906);
    auto eye = Owned(player, 72971);
    Require(vehicle && eye && vehicle->GetQuestObjectScope().lock() == eye->GetQuestObjectScope().lock() &&
        vehicle->GetVehicleKit() && vehicle->GetVehicleKit()->GetVehicleInfo()->ID == 3000,
        "The original gossip did not prepare a private driver and eye");
    Require(!visitor.canSeeOrDetect(vehicle) && !visitor.canSeeOrDetect(eye), "Another player could see the private ritual");
    board(*vehicle);
    Require(vehicle->CastSpell(vehicle, Scripture, false) != SPELL_CAST_OK &&
        !player.GetQuestObjectiveData(Portents, 72907), "Scripture skipped its native water prerequisite");

    uint32 casts = 0;
    auto act = [&](uint32 spell)
    {
        auto spellInfo = sSpellMgr->GetSpellInfo(spell);
        for (uint8 wait = 0; wait < 40 &&
            (player.GetGlobalCooldownMgr().HasGlobalCooldown(spellInfo) || player.HasSpellCooldown(spell)); ++wait)
        {
            Sleep(250);
            GameTime::UpdateGameTimers();
        }
        WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
        packet.Cast.SpellID = spell;
        packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(valley.GetId(), spell,
            sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
        packet.Cast.Target.Flags = TARGET_FLAG_DEST_LOCATION;
        packet.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, vehicle->GetPosition()};
        player.GetSession()->HandleCastSpellOpcode(packet);
        ++casts;
        for (uint8 tick = 0; tick < 25; ++tick)
        {
            vehicle->Update(100);
            Tick(player, 100);
        }
        std::cout << "CASE Portents cast=" << spell << " index=" << casts << " stacks="
                  << (player.GetAura(146435) ? uint32(player.GetAura(146435)->GetStackAmount()) : 0)
                  << " ready=" << player.HasAura(146439) << " blocked=" << player.HasAura(146192)
                  << " charmer=" << (vehicle->GetCharmerOrOwner() == &player) << " seat="
                  << (vehicle->GetVehicleKit()->GetPassenger(0) == &player) << '\n';
    };

    act(Water);
    Require(player.HasAura(146435), "The first compulsion did not accumulate a water receipt");
    player.ExitVehicle();
    vehicle->Update(100);
    Tick(player, 1000);
    Require(!Owned(player, 72906) && !Owned(player, 72971) && !player.HasAura(146435) &&
        !player.GetQuestObjectiveData(Portents, 72907), "Leaving the vehicle retained a partial compulsion");
    Move(player, captive.GetNearPosition(2.0f, 0.0f));
    launch(player, 0);
    vehicle = Owned(player, 72906);
    eye = Owned(player, 72971);
    Require(vehicle && eye, "The original captive did not permit a fresh compulsion");
    board(*vehicle);

    for (uint8 i = 0; i < 5; ++i)
    {
        for (uint8 water = 1; water <= 3; ++water)
        {
            act(Water);
            Require(player.HasAura(146439) == (water == 3), "Three native water uses did not enable scripture exactly once");
            if (water < 3)
                Require(player.GetAura(146435) && player.GetAura(146435)->GetStackAmount() == water,
                    "A native water cast did not record its stack");
        }
        act(Scripture);
        Require(!player.HasAura(146439) && !player.GetQuestObjectiveData(Portents, 72907),
            "An unfinished vision advanced Ominous Portents");
        Require(player.HasSceneStatus(Scene, SCENE_LAUNCH) == (i == 4), "The original vision opened at the wrong ritual step");
    }

    uint32 instance = 0;
    for (auto const& [id, misc] : player.*Access(StarfallScenes{}))
        if (misc == Scene)
            instance = std::max(instance, id);
    Require(instance && !player.GetVehicle(), "The ritual did not restore the player mover and publish the native scene");
    WorldPackets::Scene::SceneTriggerEvent forged{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
    forged.SceneInstanceID = instance;
    forged.Event = "complete";
    player.GetSession()->HandleSceneTriggerEvent(forged);
    Require(!player.GetQuestObjectiveData(Portents, 72907), "An arbitrary scene trigger completed the quest");
    WorldPackets::Scene::SceneInstance complete{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
    complete.SceneInstanceID = instance;
    player.GetSession()->HandleScenePlaybackComplete(complete);
    player.GetSession()->HandleScenePlaybackComplete(complete);
    Require(player.GetQuestStatus(Portents) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Portents, 72907) == 1 &&
        !player.HasAura(148754), "The native terminal scene did not grant one compulsion receipt and clean its phase");

    Move(player, khadgar.GetPosition());
    Reward(player, khadgar, Portents);
    Accept(player, khadgar, 33066);
    Require(player.GetQuestRewardStatus(Portents) && player.GetQuestStatus(33066) == QUEST_STATUS_INCOMPLETE,
        "The original Khadgar did not reward Ominous Portents and offer Soul Shards of Summoning");
    std::cout << "PASS original captive gossip, private vehicle, three waters per scripture, five verses, native scene terminal, and Khadgar reward\n";
}

void CheckStarfall()
{
    LoadStarfall();
    Map valley(1116, 412, 0, DIFFICULTY_NONE);
    auto& eye = Actor(valley, Eye, 308102);
    bool const baseline = sConfigMgr->GetBoolDefault("NativeStarfallEye.Baseline", false);
    if (baseline)
    {
        Require(DisableMgr::IsDisabledFor(DISABLE_TYPE_QUEST, Breadcrumb, nullptr) && !sObjectMgr->GetCreatureData(400829) &&
            !eye.GetScriptId(), "Original disabled breadcrumb, missing receiver or capture failure was not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: disabled original 33359, no Khadgar, and the original eye has no capture controller\n";
        return;
    }

    InstanceMap garrison(1158, 411, 0, DIFFICULTY_NORMAL, nullptr);
    auto& giver = Actor(garrison, 80645, 351746);
    auto& khadgar = Actor(valley, Outpost, 400829);
    auto const& k = khadgar.GetPosition();
    float const floor = valley.GetHeight(k.GetPositionX(), k.GetPositionY(), k.GetPositionZ() + 3.0f, true, 6.0f);
    if (std::abs(floor - k.GetPositionZ()) > 1.0f)
        std::cerr << "Native Starfall ground=" << floor << " at the original Khadgar quest marker\n";
    Require(std::abs(floor - k.GetPositionZ()) < 1.0f, "Khadgar did not stand at usable Starfall terrain");
    LootPlayer player(KeepSession(garrison, "Lunarfall's original envoy"), garrison, 8291, giver.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(94);
    Accept(player, giver, Breadcrumb);
    Require(player.GetQuestStatus(Breadcrumb) == QUEST_STATUS_COMPLETE, "Cordana did not give the original travel quest");
    garrison.RemovePlayerFromMap(&player, false);
    player.ResetMap();
    player.SetMap(&valley);
    player.GetSession()->SetMap(&valley);
    player.Relocate(khadgar.GetPosition());
    Require(valley.AddPlayerToMap(&player, false), "The test player failed to enter Starfall");
    Accept(player, khadgar, Capture);
    Require(player.GetQuestStatus(Capture) == QUEST_STATUS_NONE, "Khadgar skipped the travel turn-in");
    Reward(player, khadgar, Breadcrumb);
    Accept(player, khadgar, Capture);
    Require(player.GetQuestRewardStatus(Breadcrumb) && player.GetQuestStatus(Capture) == QUEST_STATUS_INCOMPLETE,
        "The original Khadgar did not reward the breadcrumb and offer the capture");
    auto cordana = Owned(player, 72789);
    Require(cordana && cordana->HasQuestObjectScope() && cordana->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == 146048,
        "The original Starfall Outpost Cordana did not appear for the owner");
    Accept(player, khadgar, Stones);
    Require(player.GetQuestStatus(Stones) == QUEST_STATUS_NONE, "The next quest skipped the capture");

    auto sceneCount = [&](uint32 misc) {
        auto const& instances = player.*Access(StarfallScenes{});
        return std::count_if(instances.begin(), instances.end(), [misc](auto const& scene) { return scene.second == misc; });
    };
    for (auto const& [position, misc] : std::array<std::pair<Position, uint32>, 2>{{
            {{1807.8976f, 571.6233f, 33.7304f}, 501}, {{1883.0591f, 686.7656f, 63.8205f}, 502}}})
    {
        Move(player, position);
        uint32 zone, area;
        player.GetZoneAndAreaId(zone, area);
        player.UpdateZone(zone, area);
        sScriptMgr->OnUpdate(&player, 100);
        if (sceneCount(misc) != 1)
            std::cerr << "Scene=" << misc << " zone=" << zone << " area=" << area << " distance=" << player.GetExactDist(position)
                << " quest=" << player.GetQuestStatus(Capture) << " aura=" << player.HasAura(misc == 501 ? 146109 : 146129) << '\n';
        Require(sceneCount(misc) == 1, "A native route scene did not play at its authored anchor");
        sScriptMgr->OnUpdate(&player, 100);
        Require(sceneCount(misc) == 1, "Standing at the trigger duplicated the route scene");
    }
    Require(!player.GetQuestObjectiveData(Capture, Eye), "The approach scenes granted capture credit");

    Group group;
    LootPlayer member(KeepSession(valley, "Nearby Starfall party member"), valley, 8293, khadgar.GetPosition());
    LootPlayer away(KeepSession(valley, "Separated Starfall party member"), valley, 8294, khadgar.GetPosition());
    LootPlayer outsider(KeepSession(valley, "Ungrouped Starfall claimant"), valley, 8295, khadgar.GetPosition());
    for (auto visitor : {&member, &away, &outsider})
    {
        PrepareVisitor(*visitor, RACE_HUMAN);
        visitor->SetLevel(94);
        const_cast<RewardedQuestSet&>(visitor->getRewardedQuests()).insert(Breadcrumb);
        Accept(*visitor, khadgar, Capture);
        Require(visitor->GetQuestStatus(Capture) == QUEST_STATUS_INCOMPLETE, "An otherwise eligible player missed the capture offer");
    }

    Move(player, eye.GetPosition());
    LootPlayer stranger(KeepSession(valley, "Unrelated Watcher's Den visitor"), valley, 8292, eye.GetPosition());
    PrepareVisitor(stranger, RACE_HUMAN);
    stranger.SetLevel(94);
    uint64 const eyeHealth = eye.GetHealth();
    stranger.DealDamage(&eye, uint32(eyeHealth));
    eye.AI()->UpdateAI(10);
    Require(eye.GetHealth() == eyeHealth && eye.IsAlive(), "A player without the quest could interfere");

    player.DealDamage(&eye, uint32(eyeHealth));
    Require(eye.IsAlive() && !player.GetQuestObjectiveData(Capture, Eye), "A one-hit attack killed or credited the eye early");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(Capture);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Move(player, khadgar.GetPosition());
    Accept(player, khadgar, Capture);
    Move(player, eye.GetPosition());
    eye.AI()->UpdateAI(10);
    Require(!player.GetQuestObjectiveData(Capture, Eye) && !eye.HasAura(148719), "A replaced quest received the prior attempt's chain");
    eye.ClearUnitState(UNIT_STATE_EVADE);

    Move(member, eye.GetPosition());
    Move(outsider, eye.GetPosition());
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(33062, 0);
    for (auto visitor : {&player, &member, &away})
    {
        Group::MemberSlot slot;
        slot.Guid = visitor->GetGUID();
        slot.Class = visitor->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        visitor->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);
    auto unlinkGroup = [&](Group* linkedGroup)
    {
        for (auto visitor : {&player, &member, &away})
            visitor->SetGroup(nullptr);
        sGroupMgr->RemoveGroup(linkedGroup);
    };
    auto groupLink = std::unique_ptr<Group, decltype(unlinkGroup)>(&group, unlinkGroup);

    auto const attacker = sConfigMgr->GetStringDefault("NativeStarfallEye.Attacker", "guardian");
    if (attacker == "pet")
    {
        LootPet pet(player, valley);
        pet.DealDamage(&eye, uint32(eyeHealth));
    }
    else if (attacker == "player")
        player.DealDamage(&eye, uint32(eyeHealth));
    else
    {
        Guardian guardian(nullptr, &player, false);
        auto const pos = player.GetPosition();
        Require(guardian.Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), &valley, 1, CaptureActor, 0, player.GetTeam(),
            pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation()), "Cannot create native guardian");
        guardian.SetOwnerGUID(player.GetGUID());
        guardian.DealDamage(&eye, uint32(eyeHealth));
    }
    Require(!player.GetQuestObjectiveData(Capture, Eye), "Damage granted credit before the chain landed");

    eye.AI()->UpdateAI(10);
    for (uint8 tick = 0; tick < 10 && !eye.HasAura(146234); ++tick)
    {
        std::list<Creature*> actors;
        eye.GetCreatureListWithEntryInGrid(actors, CaptureActor, 10.0f);
        for (Creature* cordana : actors)
            cordana->Update(100);
        eye.Update(100);
    }
    if (!eye.HasAura(146234))
        std::cerr << "Eye health=" << eye.GetHealth() << " chain=" << eye.HasAura(148719) << " alive=" << eye.IsAlive()
                  << " captor status=" << player.GetQuestStatus(Capture) << " distance=" << player.GetExactDist(&eye)
                  << " detection=" << player.canSeeOrDetect(&eye) << " LOS=" << player.IsWithinLOSInMap(&eye) << '\n';
    Require(eye.IsAlive() && eye.HasAura(148719) && eye.HasAura(146234) && player.GetQuestObjectiveData(Capture, Eye) == 1 &&
        player.GetQuestStatus(Capture) == QUEST_STATUS_COMPLETE, "Native Cordana chain did not complete the player's objective");
    if (member.GetQuestObjectiveData(Capture, Eye) != 1 || away.GetQuestObjectiveData(Capture, Eye) ||
        outsider.GetQuestObjectiveData(Capture, Eye))
        std::cerr << "Capture group credits=" << member.GetQuestObjectiveData(Capture, Eye) << ','
                  << away.GetQuestObjectiveData(Capture, Eye) << ',' << outsider.GetQuestObjectiveData(Capture, Eye)
                  << " distances=" << eye.GetDistance(&member) << ',' << eye.GetDistance(&away) << '\n';
    Require(member.GetQuestObjectiveData(Capture, Eye) == 1 && !away.GetQuestObjectiveData(Capture, Eye) &&
        !outsider.GetQuestObjectiveData(Capture, Eye), "Capture did not respect native near-group eligibility");
    groupLink.reset();
    eye.AI()->UpdateAI(1000);
    Require(player.GetQuestObjectiveData(Capture, Eye) == 1 && !stranger.GetQuestObjectiveData(Capture, Eye), "Capture credited twice or leaked");
    Move(player, khadgar.GetPosition());
    Reward(player, khadgar, Capture);
    Accept(player, khadgar, Stones);
    Require(player.GetQuestRewardStatus(Capture) && player.GetQuestStatus(Stones) == QUEST_STATUS_INCOMPLETE,
        "Khadgar did not turn in the capture and open the next quest");

    std::cout << "PASS original Starfall breadcrumb, outpost Cordana, native approach scenes, abandonment, " << attacker
        << " capture with both chain auras, group eligibility, and next offer\n";
    CheckStones(player, valley, khadgar);
    if (sConfigMgr->GetBoolDefault("NativeStarfallEye.Portents", false) ||
        sConfigMgr->GetBoolDefault("NativeStarfallEye.PortentsBaseline", false))
        CheckPortents(player, valley, khadgar);
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckStarfall);
}
