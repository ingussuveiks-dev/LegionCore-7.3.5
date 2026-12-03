#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "GameObjectPackets.h"
#include "ScenePackets.h"
#include "ScriptsData.h"
#include "SpellPackets.h"
#include "WorldbreakerTurret.h"
#include <thread>

void AddSC_wod_dark_portal();
struct GunnerySceneTag { using Type = std::unordered_map<uint32, uint32> Player::*; friend Type Access(GunnerySceneTag); };
template struct FixtureAccess<GunnerySceneTag, &Player::m_sceneInstanceID>;

namespace
{
using namespace WorldbreakerTurret;
constexpr uint32 Scene = 689;
constexpr uint32 Foothold = 35747, Thaelin = 80521, ThaelinSpawn = 259443;

void LoadGunnery()
{
    LoadBarrensQuests(
#include "NativeWorldbreakerGunnery.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=259443");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=34445");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=34445");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=80521");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(105955,105957)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(231261,232538)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell IN (161523,161527,164042)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue=689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue=689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_linked_spell AS SELECT * FROM legion_world.spell_linked_spell WHERE spell_trigger=161523");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(161198,161500,164042)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_dark_portal();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellScene();
    sSpellMgr->LoadSpellLinked();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300100);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 110000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

uint32 Instance(Player const& player)
{
    uint32 instance = 0;
    for (auto const& pair : player.*Access(GunnerySceneTag{}))
        if (pair.second == Scene)
            instance = std::max(instance, pair.first);
    return instance;
}

void Trigger(Player& player, uint32 instance, char const* event)
{
    WorldPackets::Scene::SceneTriggerEvent packet{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
    packet.SceneInstanceID = instance;
    packet.Event = event;
    player.GetSession()->HandleSceneTriggerEvent(packet);
}

void WalkTo(Player& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

GameObject* FindGun(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetGOData(guid);
    Require(spawn && spawn->id == entry, "An original Iron Worldbreaker gameobject is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, entry, guid));
    Require(object && object->isSpawned(), "An original Iron Worldbreaker gameobject did not load");
    object->Update(10000);
    return object;
}

void UseControl(Player& player, GameObject& gun, bool report = false)
{
    if (report)
    {
        WorldPackets::GameObject::GameObjReportUse packet{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
        packet.Guid = gun.GetGUID();
        player.GetSession()->HandleGameobjectReportUse(packet);
        return;
    }

    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = gun.GetGUID();
    player.GetSession()->HandleGameObjectUse(packet);
}

void Fire(LootPlayer& player, uint32 spell)
{
    player.RemoveSpellCooldown(spell);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(spell));
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = spell;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, spell,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    Position const target(4033.4f, -2021.76f, 35.0f, 0.0f);
    packet.Cast.Target.Flags = TARGET_FLAG_DEST_LOCATION;
    packet.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, target};
    player.GetSession()->HandleCastSpellOpcode(packet);
    Tick(player, 1500);
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
}

void CheckGunnery()
{
    LoadGunnery();
    bool const baseline = sConfigMgr->GetBoolDefault("NativeWorldbreakerGunnery.Baseline", false);
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto turret = FindGun(map, Turret, TurretSpawn);
    auto cannon = FindGun(map, Cannon, CannonSpawn);
    auto offer = sObjectMgr->GetCreatureData(ThaelinSpawn);
    Require(offer && offer->id == Thaelin, "The original Thaelin is missing");
    map.LoadGrid(offer->posX, offer->posY);
    auto thaelin = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Thaelin, ThaelinSpawn));
    Require(thaelin && thaelin->IsAlive(), "Thaelin's top-deck actor did not load");
    LootPlayer player(KeepSession(map, "Iron Worldbreaker gunnery probe"), map, 694, thaelin->GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(90);
    player.SetPhaseId({3604,3712,3752}, false);
    WalkTo(player, thaelin->GetPosition());
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Foothold);
    Accept(player, *thaelin, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Thaelin did not give the gunnery quest");
    player.UpdateZone(7025, DeckArea);
    Tick(player, 1000);
    if (baseline)
    {
        Require(!Instance(player) && !player.HasAura(Gallery), "The original contradictory masks unexpectedly published the gallery");
        std::cout << "EXPECTED COUNTERFACTUAL: the original data suppress the native gunnery gallery\n";
        return;
    }

    auto instance = Instance(player);
    Require(instance && !player.GetQuestObjectiveData(QuestId, EnterCredit), "The gallery did not start separately from turret entry");
    Trigger(player, instance, "Instructions");
    Trigger(player, instance, "Credit");
    Require(!player.GetQuestObjectiveData(QuestId, GalleryCredit), "The gallery credited a participant who did not mount the turret");
    WalkTo(player, cannon->GetPosition());
    UseControl(player, *cannon);
    Tick(player, 2000);
    Require(!player.GetQuestObjectiveData(QuestId, Cannon), "The main cannon advanced the quest before the gunnery objective");

    WalkTo(player, turret->GetPosition());
    UseControl(player, *turret, true);
    Tick(player, 400);
    if (!UsingTurret(player))
        std::cerr << "SEATING area=" << player.GetAreaId() << " cachedArea=" << player.GetCurrentAreaID()
            << " ready=" << int(turret->getLootState()) << " deck=" << OnDeck(player) << " canUse=" << CanUse(*turret, player)
            << " contact=" << player.CanContact() << " scene=" << player.HasAura(Gallery)
            << " seated=" << player.HasAura(Seated) << " entry=" << player.GetQuestObjectiveData(QuestId, EnterCredit)
            << " turretScript=" << sObjectMgr->GetScriptName(turret->GetScriptId()) << '\n';
    Require(UsingTurret(player) && player.GetQuestObjectiveData(QuestId, EnterCredit) == 1, "The original side turret did not apply native seating");
    Require(player.HasActiveSpell(161198) && player.HasActiveSpell(161500) && player.HasActiveSpell(161529),
        "The seating aura did not admit the original temporary controls");
    instance = Instance(player);
    Trigger(player, instance, "Credit");
    Require(!player.GetQuestObjectiveData(QuestId, GalleryCredit), "Client scenes could credit before a native shot");
    for (uint32 spell : {161198u, 161500u})
    {
        Fire(player, spell);
        uint32 const before = player.GetQuestObjectiveData(QuestId, GalleryCredit);
        for (uint32 attempt = 0; attempt < 125; ++attempt)
            Trigger(player, instance, "Credit");
        Require(player.GetQuestObjectiveData(QuestId, GalleryCredit) == std::min(before + 120, RequiredHits),
            "The native shot did not admit its bounded set of client actors");
        if (spell == 161198)
        {
            Trigger(player, instance, "CancelGame");
            Tick(player, 400);
            Require(!player.HasAura(Seated) && !player.HasActiveSpell(161198), "Leaving the turret retained its controls");
            UseControl(player, *turret);
            Tick(player, 400);
            Require(UsingTurret(player), "The original turret could not be used again after leaving");
            Trigger(player, instance, "Credit");
            Require(player.GetQuestObjectiveData(QuestId, GalleryCredit) == 120, "Remounting reused a retired shot");
        }
    }

    Trigger(player, instance, "CancelGame");
    Tick(player, 500);
    Require(!player.HasAura(Seated) && !player.HasActiveSpell(161500) && !player.HasActiveSpell(161529) &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Quitting retained temporary controls or skipped the main cannon");
    WalkTo(player, cannon->GetPosition());
    UseControl(player, *cannon);
    Tick(player, 3000);
    Require(player.GetQuestObjectiveData(QuestId, Cannon) == 1 && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "The original main cannon did not complete the gunnery quest after the native lock opening");
    WalkTo(player, thaelin->GetPosition());
    Reward(player, *thaelin, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "The original deck Thaelin did not reward A Taste of Iron");
    std::cout << "PASS native Worldbreaker gallery, real turret, guarded shot credits, exit and main cannon lock through reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckGunnery);
}
