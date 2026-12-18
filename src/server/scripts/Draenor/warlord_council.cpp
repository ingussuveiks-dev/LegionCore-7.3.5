#include "Creature.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"
#include "WarlordCouncil.h"

namespace
{
using WarlordCouncil::Scene;
constexpr uint32 MapId = 1116;
constexpr uint32 Azuka = 83416;
constexpr uint32 SunspringBrutalizer = 83419;
constexpr uint32 Cage = 233269;
constexpr uint32 CaptureStun = 167158;
constexpr uint32 Blackout = 167161;
constexpr uint32 Net = 167172;
constexpr uint32 Meeting = 167257;
constexpr uint32 MeetingCredit = 167265;
constexpr uint32 CaptureProps = 3048;
constexpr uint32 MeetingLength = 84000;
constexpr uint32 MeetingTimeout = 105000;
Position const Camp{3520.07f, 6476.47f, 44.02f};
Position const Cell{3524.f, 6935.f, 28.19f, 3.14159f};
Position const CageDoor{3521.5f, 6935.f, 28.19f, 3.14159f};

struct CouncilRoute
{
    uint32 Quest;
    uint32 Giver;
    uint64 GiverSpawn;
    uint32 Rescuer;
    uint64 RescuerSpawn;
    uint32 NextQuest;
};

constexpr CouncilRoute Alliance{35838, 83051, 14620009, 83053, 19616933, 35839};
constexpr CouncilRoute Horde{35844, 83052, 322107, 83054, 19616934, 35845};

CouncilRoute const& Route(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? Alliance : Horde;
}

bool Active(Player const& player, CouncilRoute const& route)
{
    return player.IsInWorld() && player.GetMapId() == MapId && player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE &&
        player.FindQuestSlot(route.Quest) < MAX_QUEST_LOG_SIZE;
}

void Speak(Creature& actor, Player const& player, uint32 text)
{
    CreatureTextEntry line{};
    line.BroadcastTextID = text;
    sCreatureTextMgr->SendText(&actor, &line, player.GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
}

void ClearCaptivity(Player& player)
{
    player.RemoveAurasDueToSpell(CaptureStun);
    player.RemoveAurasDueToSpell(Net);
    player.RemoveAurasDueToSpell(Meeting);
}

class CouncilCapture;

CouncilCapture* FindCapture(Player& player);

class CouncilCapture final : public ScriptedAI
{
public:
    CouncilCapture(Creature* actor, CouncilRoute const& route, Position const& source)
        : ScriptedAI(actor), _route(route), _source(source) { }

    void Start(Player& player)
    {
        _attempt = player.GetQuestCancellationReceipt(_route.Quest);
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_IMMUNE_TO_PC);
        me->setActive(true);
        player.Dismount();
        player.CastSpell(&player, CaptureStun, true);
        player.AddAura(Net, &player);
        Speak(*me, player, 84965);
        auto* props = sSummonPropertiesStore.LookupEntry(CaptureProps);
        for (auto dy : {-2.f, 2.f})
            if (auto* guard = player.GetMap()->SummonCreature(SunspringBrutalizer, _source.GetPositionWithOffset({4.f, dy, 0.f}),
                    props, 15000, &player, me->GetGUID(), 0, 0, player.GetGUID()))
            {
                guard->SetReactState(REACT_PASSIVE);
                guard->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                player.BindQuestObject(_route.Quest, guard);
                _guards.Summon(guard);
            }
        me->GetMotionMaster()->MovePoint(1, _source.GetPositionWithOffset({2.f, 0.f, 0.f}));
    }

    void UpdateAI(uint32 diff) override
    {
        auto* player = GetOwner();
        if (_stage == Stage::Released)
            return;
        if (!player || !Active(*player, _route) || !player->IsAlive() || !_attempt || _attempt->load())
        {
            Abort(player);
            return;
        }

        _elapsed += diff;
        switch (_stage)
        {
            case Stage::Ambush:
                if (_elapsed >= 6000)
                {
                    Speak(*me, *player, 84966);
                    GoTo(Stage::Capture);
                }
                break;
            case Stage::Capture:
                if (_elapsed >= 6000)
                {
                    player->AddAura(Blackout, player);
                    if (player->GetExactDist(_source) > 16.f || player->GetVehicle() || player->HasPendingTeleport() ||
                        !player->TeleportTo(MapId, &Cell))
                    {
                        Abort(player);
                        return;
                    }
                    _guards.DespawnAll();
                    me->SetVisible(false);
                    me->NearTeleportTo(Cell);
                    GoTo(Stage::Transfer);
                }
                break;
            case Stage::Transfer:
                if (!player->HasPendingTeleport() && player->GetExactDist(Cell) < 3.f)
                {
                    ClearCaptivity(*player);
                    if (PublishCage(*player) && player->CastSpell(player, Meeting, true) == SPELL_CAST_OK &&
                        player->HasAura(Meeting) && player->HasSceneStatus(Scene, SCENE_LAUNCH))
                        GoTo(Stage::Meeting);
                    else
                        Abort(player);
                }
                else if (_elapsed >= 16000)
                    Abort(player);
                break;
            case Stage::Meeting:
                if (_elapsed >= MeetingTimeout || !player->HasAura(Meeting) || player->GetExactDist(Cell) > 7.f ||
                    !me->GetMap()->GetGameObject(_cage))
                    Abort(player);
                break;
            case Stage::Released:
                break;
        }
    }

    void Complete(Player& player)
    {
        if (&player != GetOwner() || _stage != Stage::Meeting || !player.HasSceneStatus(Scene, SCENE_COMPLETE))
            return;
        if (_elapsed < MeetingLength ||
            !_attempt || _attempt->load() || !Active(player, _route) || !player.IsAlive() ||
            player.HasPendingTeleport() || player.GetExactDist(Cell) > 7.f || !player.HasAura(Meeting))
        {
            Abort(&player);
            return;
        }

        auto* cage = me->GetMap()->GetGameObject(_cage);
        auto* receiver = me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, _route.Rescuer, _route.RescuerSpawn));
        if (!cage || !cage->CanTargetQuestObject(&player) || !receiver || !receiver->IsAlive() ||
            receiver->IsDespawn() || !receiver->InSamePhase(&player))
        {
            Abort(&player);
            return;
        }

        if (player.CastSpell(&player, MeetingCredit, true) != SPELL_CAST_OK ||
            player.GetQuestStatus(_route.Quest) != QUEST_STATUS_COMPLETE)
        {
            Abort(&player);
            return;
        }
        GoTo(Stage::Released);
        cage->UseDoorOrButton();
        if (_route.Quest == Horde.Quest)
            Speak(*receiver, player, 85098);
        receiver->UpdateObjectVisibility();
        me->AddDelayedEvent(4000, [this] { RemoveCage(); me->DespawnOrUnsummon(); });
    }

    void Abort(Player* player)
    {
        if (_stage == Stage::Released)
            return;
        GoTo(Stage::Released);
        RemoveCage();
        _guards.DespawnAll();
        if (player)
        {
            ClearCaptivity(*player);
            player->RemoveAurasDueToSpell(Blackout);
            if (player->IsAlive() && player->GetMapId() == MapId && player->GetExactDist(Cell) < 7.f)
                player->TeleportTo(MapId, &_source);
        }
        me->DespawnOrUnsummon();
    }

private:
    enum class Stage { Ambush, Capture, Transfer, Meeting, Released };

    Player* GetOwner() const
    {
        auto* actor = me->ToTempSummon();
        auto* owner = actor ? actor->GetSummoner() : nullptr;
        return owner ? owner->ToPlayer() : nullptr;
    }

    void GoTo(Stage stage)
    {
        _stage = stage;
        _elapsed = 0;
    }

    bool PublishCage(Player& player)
    {
        auto cage = std::make_unique<GameObject>();
        auto* map = player.GetMap();
        if (!cage->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), Cage, map, player.GetPhaseMask(),
                Cell, G3D::Quat(0.f, 0.f, 1.f, 0.f), 255, GO_STATE_READY))
            return false;
        cage->SetPhaseId(player.GetPhases(), false);
        cage->SetSummonerGUID(me->GetGUID());
        cage->SetSpawnedByDefault(false);
        cage->SetRespawnTime((MeetingTimeout + 5000) / 1000);
        player.BindQuestObject(_route.Quest, cage.get());
        if (!cage->EnableQuestScopedCollision() || !map->AddToMap(cage.get()))
        {
            cage->CleanupsBeforeDelete();
            return false;
        }
        cage->SetLootState(GO_READY);
        _cage = cage.release()->GetGUID();
        return true;
    }

    void RemoveCage()
    {
        if (auto* cage = me->GetMap()->GetGameObject(_cage))
            cage->Delete();
        _cage.Clear();
    }

    CouncilRoute const& _route;
    Position const _source;
    Stage _stage = Stage::Ambush;
    uint32 _elapsed = 0;
    ObjectGuid _cage;
    SummonList _guards{me};
    std::shared_ptr<QuestCancellationReceipt const> _attempt;
};

CouncilCapture* FindCapture(Player& player)
{
    if (!player.GetMap())
        return nullptr;
    for (auto const& guid : *player.GetSummonList(Azuka))
        if (auto* actor = player.GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
            actor->HasQuestObjectScope())
            if (auto* capture = dynamic_cast<CouncilCapture*>(actor->AI()))
                return capture;
    return nullptr;
}

class npc_warlord_council_giver final : public CreatureScript
{
public:
    npc_warlord_council_giver() : CreatureScript("npc_warlord_council_giver") { }

    bool OnQuestAccept(Player* player, Creature* giver, Quest const* quest) override
    {
        if (quest->GetQuestId() == Route(*player).Quest)
            Start(*player, *giver);
        return false;
    }

    bool OnGossipHello(Player* player, Creature* giver) override
    {
        return Start(*player, *giver);
    }

private:
    static bool Start(Player& player, Creature& giver)
    {
        auto const& route = Route(player);
        if (giver.GetEntry() != route.Giver || giver.GetDBTableGUIDLow() != route.GiverSpawn || !Active(player, route) ||
            !player.IsAlive() || !player.CanContact() || player.IsSpectator() || player.HasPendingTeleport() ||
            player.GetVehicle() || player.isInFlight() || FindCapture(player) || !giver.InSamePhase(&player) ||
            !giver.IsWithinDistInMap(&player, INTERACTION_DISTANCE) || !giver.IsWithinLOSInMap(&player))
            return false;

        auto* props = sSummonPropertiesStore.LookupEntry(CaptureProps);
        if (!props)
            return false;
        Position const source = player.GetPosition();
        auto* actor = player.GetMap()->SummonCreature(Azuka, source.GetPositionWithOffset({6.f, 0.f, 0.f}),
            props, 145000, &player, giver.GetGUID(), 0, 0, player.GetGUID());
        if (!actor)
            return false;
        player.BindQuestObject(route.Quest, actor);
        auto* capture = new CouncilCapture(actor, route, source);
        actor->AIM_Initialize(capture);
        capture->Start(player);
        return true;
    }
};

struct npc_warlord_council_rescuer final : ScriptedAI
{
    explicit npc_warlord_council_rescuer(Creature* actor) : ScriptedAI(actor) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        if (!player)
            return false;
        auto const& route = Route(*player);
        return me->GetMapId() == MapId && me->GetDBTableGUIDLow() == route.RescuerSpawn &&
            (player->GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE ||
                (player->GetQuestRewardStatus(route.Quest) && !player->GetQuestRewardStatus(route.NextQuest)));
    }
};

class scene_warlord_council final : public SceneTriggerScript
{
public:
    scene_warlord_council() : SceneTriggerScript("scene_warlord_council") { }

    bool OnTrigger(Player* player, SpellScene const* scene, std::string event) override
    {
        if (scene->MiscValue == Scene)
            if (auto* capture = FindCapture(*player))
            {
                if (event == "complete")
                    capture->Complete(*player);
                else if (event == "cancel")
                    capture->Abort(player);
            }
        return false;
    }
};

class player_warlord_council final : public PlayerScript
{
public:
    player_warlord_council() : PlayerScript("player_warlord_council") { }

    void OnBeforeLogout(Player* player) override
    {
        if (auto* capture = FindCapture(*player))
            capture->Abort(player);
    }

    void OnUpdate(Player* player, uint32) override
    {
        if (player->GetMapId() != MapId)
            return;
        bool const inCell = player->GetExactDist(Cell) < 7.f && player->HasAura(Meeting);
        bool const atAmbush = player->GetExactDist(Camp) < 25.f && player->HasAura(CaptureStun) && player->HasAura(Net);
        if ((!inCell && !atAmbush) || FindCapture(*player))
            return;
        ClearCaptivity(*player);
        if (player->IsAlive() && !player->HasPendingTeleport() && player->GetExactDist(Cell) < 3.f)
            player->TeleportTo(MapId, &CageDoor);
    }
};
}

void AddSC_warlord_council()
{
    new npc_warlord_council_giver();
    new scene_warlord_council();
    new player_warlord_council();
    RegisterCreatureAI(npc_warlord_council_rescuer);
}
