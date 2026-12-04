#include "ArboretumSerpent.h"
#include "AreaTriggerAI.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "Item.h"
#include "Map.h"
#include "MoveSplineInit.h"
#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
using ArboretumSerpent::MapId;
using ArboretumSerpent::RingTraining;
using ArboretumSerpent::FlightPennants;
constexpr uint32 Hatching = 30142;
constexpr uint32 Growing = 30143;
constexpr uint32 GrowthScene = 218;
constexpr uint32 Windblade = 58420;
constexpr uint64 ArboretumWindblade = 226405;
constexpr uint32 GrowthInstructor = 58572;
constexpr uint32 SummonGrowthInstructor = 110976;
constexpr uint32 GrowthSceneTimeout = 32000;
constexpr uint32 FeedingTime = 30156;
constexpr uint32 AdultPooped = 31716;
constexpr uint32 WindwardIsle = 6012;
constexpr uint32 SaltbackMeat = 79027;
constexpr uint32 FeedingCredit = 58351;
constexpr uint32 Skythorn = 58228;
constexpr uint64 ArboretumSkythorn = 226428;
constexpr uint32 HatchInstructor = 58315;
constexpr uint32 HatchInstructorSpell = 110338;
constexpr uint32 HatchSummonProperties = 942;
constexpr uint32 CloudRingActor = 58423;
constexpr uint32 CloudRingCredit = 58426;
constexpr uint32 CloudRingField = 110669;
constexpr uint32 CloudRingVisual = 110671;
constexpr uint32 FleetWinds = 110668;
constexpr uint32 RidingSerpent = 110699;
constexpr uint32 WindbladeLaunchText = 57213;
constexpr std::array<uint32, 3> TrainingSummons{ 110733, 110734, 110735 };

struct SerpentEgg
{
    uint32 Delivery;
    uint32 Egg;
    uint32 SummonEgg;
    uint32 Hatchling;
    uint32 SummonHatchling;
    uint32 PenHatchling;
    uint32 PenAdult;
    uint32 FieldHatchling;
    uint32 SummonFieldHatchling;
};

static constexpr std::array<SerpentEgg, 3> SerpentEggs{{
    {30139, 58320, 110350, 58324, 110353, 65669, 65672, 58348, 110458},
    {30140, 58321, 110351, 58325, 110354, 65670, 65673, 58349, 110459},
    {30141, 58322, 110352, 58326, 110355, 65671, 65674, 58350, 110460}
}};

SerpentEgg const* GetDeliveredEgg(Player const& player)
{
    auto egg = std::find_if(SerpentEggs.begin(), SerpentEggs.end(), [&player](SerpentEgg const& candidate)
    {
        return player.GetQuestRewardStatus(candidate.Delivery);
    });
    if (egg == SerpentEggs.end())
        return nullptr;

    // Keep a stable colour for older logs with multiple completed deliveries.
    return &*egg;
}

bool CanWatchHatching(Player& player, Creature const& guide)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetQuestStatus(Hatching) == QUEST_STATUS_INCOMPLETE &&
        guide.IsAlive() && guide.GetMapId() == MapId && guide.GetAreaId() == 5931 &&
        guide.IsWithinDistInMap(&player, 24.0f) && player.IsWithinLOSInMap(&guide);
}

TempSummon* MakeSerpentQuestActor(Player& player, Position const& position, uint32 quest, uint32 entry, uint32 spell,
    uint32 summonProperties, uint32 lifetime)
{
    auto properties = sSummonPropertiesStore.LookupEntry(summonProperties);
    if (!properties)
        return nullptr;

    auto summon = std::make_unique<TempSummon>(properties, &player, false);
    Map* map = player.GetMap();
    if (!summon->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map,
            player.GetPhaseMask(), entry, 0, player.GetTeam(), position.GetPositionX(),
            position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    summon->SetPhaseId(player.GetPhases(), false);
    summon->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    player.BindQuestObject(quest, summon.get());
    summon->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, spell);
    summon->SetReactState(REACT_PASSIVE);
    if (quest == RingTraining)
        summon->setActive(true); // The course and the controlled vehicle span offshore grids.
    summon->SetTempSummonType(lifetime ? TEMPSUMMON_TIMED_DESPAWN : TEMPSUMMON_DEAD_DESPAWN);
    summon->InitStats(lifetime);
    if (!map->AddToMap(static_cast<Creature*>(summon.get())))
        return nullptr;

    summon->InitSummon();
    return summon.release();
}

Player* TrainingOwner(Creature const& actor)
{
    auto summon = actor.ToTempSummon();
    return summon ? ObjectAccessor::GetPlayer(actor, summon->GetSummonerGUID()) : nullptr;
}

bool CanTrain(Player& player)
{
    auto status = player.GetQuestStatus(RingTraining);
    return player.IsInWorld() && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        !player.HasPendingTeleport() && player.GetMapId() == MapId && player.GetZoneId() == 5785 &&
        (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE);
}

struct npc_arboretum_training_ring : ScriptedAI
{
    explicit npc_arboretum_training_ring(Creature* creature) : ScriptedAI(creature) { }

    void SetPennantSegment(uint8 index)
    {
        _segment = index;
        me->SetDisplayId(16946);
        DoCastSelf(CloudRingVisual, true);
        DoCastSelf(CloudRingField, true);
    }

    void Cross(Player& player)
    {
        auto mount = player.GetVehicleBase();
        auto kit = mount ? mount->GetVehicleKit() : nullptr;
        auto scope = me->GetQuestObjectScope().lock();
        auto status = player.getQuestStatus(RingTraining);
        if (_segment >= FlightPennants.size() - 1 || !scope || me->IsQuestObjectExpired() || TrainingOwner(*me) != &player ||
            !CanTrain(player) || !status || status->Status != QUEST_STATUS_INCOMPLETE ||
            !kit || kit->GetPassenger(0) != &player || !mount->ToCreature() || !mount->IsFlying() ||
            mount->GetQuestObjectScope().lock() != scope || mount->GetExactDist(me) > 8.0f)
            return;

        uint32 const segment = uint32(1) << _segment;
        if (status->SavedScriptData & segment)
            return;
        uint32 const before = status->SavedScriptData;
        int32 const previous = player.GetQuestObjectiveData(RingTraining, CloudRingCredit);
        status->SavedScriptData |= segment;
        player.KilledMonsterCredit(CloudRingCredit);
        if (player.GetQuestObjectiveData(RingTraining, CloudRingCredit) <= previous)
        {
            if (player.getQuestStatus(RingTraining) == status)
                status->SavedScriptData = before;
            return;
        }
        player.CastSpell(&player, FleetWinds, true);
        me->DespawnOrUnsummon();
    }

private:
    uint8 _segment = FlightPennants.size();
};

struct at_arboretum_training_ring : AreaTriggerAI
{
    explicit at_arboretum_training_ring(AreaTrigger* trigger) : AreaTriggerAI(trigger) { }

    void CalculateDuration(int32& duration) override
    {
        auto caster = at->GetCaster();
        if (at->GetSpellId() == CloudRingField && caster && caster->GetEntry() == CloudRingActor &&
            at->InheritQuestObjectScope(caster))
            duration = -1; // The personal ring actor owns the field until crossing or dismount.
    }

    bool CreateUnitList(std::list<Unit*>& result) override
    {
        auto caster = at->GetCaster();
        auto ring = caster ? caster->ToCreature() : nullptr;
        if (ring)
            if (auto owner = TrainingOwner(*ring))
                result.push_back(owner);
        return true;
    }

    void OnUnitEnter(Unit* unit) override
    {
        auto caster = at->GetCaster();
        auto ring = caster ? caster->ToCreature() : nullptr;
        if (at->GetSpellId() == CloudRingField && ring && ring->GetEntry() == CloudRingActor && unit->IsPlayer())
            if (auto controller = dynamic_cast<npc_arboretum_training_ring*>(ring->AI()))
                controller->Cross(*unit->ToPlayer());
    }
};

struct npc_arboretum_training_mount : ScriptedAI
{
    explicit npc_arboretum_training_mount(Creature* creature) : ScriptedAI(creature) { }

    // The trainee controls movement while this AI keeps the lesson and its rings active.
    void OnCharmed(bool /*apply*/) override { }

    void Arrive()
    {
        Position const landing(1632.73f, -2638.27f, 149.90f, 5.54f);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        me->SetCanFly(true);
        Movement::MoveSplineInit flight(*me);
        flight.MoveTo(landing, false);
        flight.SetFly();
        flight.SetSmooth();
        flight.SetUncompressed();
        _arrival = flight.Launch();
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        auto owner = TrainingOwner(*me);
        if (!apply)
        {
            if (owner && passenger == owner)
            {
                ClearRings();
                owner->RemoveAurasDueToSpell(RidingSerpent);
            }
            return;
        }
        if (seat != 0 || !owner || passenger != owner || !CanTrain(*owner) || me->IsQuestObjectExpired() || _arrival)
        {
            passenger->ExitVehicle();
            return;
        }
        owner->CastSpell(owner, RidingSerpent, true);
        if (owner->GetQuestStatus(RingTraining) == QUEST_STATUS_INCOMPLETE)
            MakeRings(*owner);
    }

    void UpdateAI(uint32 diff) override
    {
        auto owner = TrainingOwner(*me);
        if (!owner || !CanTrain(*owner) || me->IsQuestObjectExpired() ||
            (!owner->IsOnVehicle(me) && !owner->IsWithinDistInMap(me, 45.0f)))
        {
            ClearRings();
            if (owner && owner->IsOnVehicle(me))
                owner->ExitVehicle();
            me->DespawnOrUnsummon();
            return;
        }
        if (!_arrival)
            return;
        if (_arrival > diff)
        {
            _arrival -= diff;
            return;
        }
        _arrival = 0;
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    }

private:
    void ClearRings()
    {
        for (auto const& guid : _rings)
            if (auto ring = ObjectAccessor::GetCreature(*me, guid))
                ring->DespawnOrUnsummon();
        _rings.clear();
    }

    void MakeRings(Player& owner)
    {
        auto status = owner.getQuestStatus(RingTraining);
        for (uint8 index = 0; index + 1 < FlightPennants.size(); ++index)
        {
            if (status->SavedScriptData & (uint32(1) << index))
                continue;
            auto first = sObjectMgr->GetCreatureData(FlightPennants[index]);
            auto last = sObjectMgr->GetCreatureData(FlightPennants[index + 1]);
            if (!first || !last || first->mapid != MapId || last->mapid != MapId ||
                first->id != 58440 || last->id != 58440)
                continue;
            Position const start(first->posX, first->posY, first->posZ);
            Position const site((first->posX + last->posX) / 2.0f, (first->posY + last->posY) / 2.0f,
                (first->posZ + last->posZ) / 2.0f, start.GetAngle(last->posX, last->posY));
            auto ring = MakeSerpentQuestActor(owner, site, RingTraining, CloudRingActor, CloudRingField, 64, 0);
            if (ring)
                if (auto controller = dynamic_cast<npc_arboretum_training_ring*>(ring->AI()))
                {
                    _rings.push_back(ring->GetGUID());
                    controller->SetPennantSegment(index);
                }
        }
    }

    std::vector<ObjectGuid> _rings;
    uint32 _arrival = 0;
};

void CallTrainingSerpent(Player& player, Creature& instructor)
{
    if (instructor.GetDBTableGUIDLow() != ArboretumWindblade || player.GetQuestStatus(RingTraining) != QUEST_STATUS_INCOMPLETE ||
        !CanTrain(player) || player.GetVehicle() || !player.IsWithinDistInMap(&instructor, INTERACTION_DISTANCE) ||
        !player.IsWithinLOSInMap(&instructor))
        return;
    for (uint32 entry : {58441u, 58442u, 58443u})
        for (auto const& guid : *player.GetSummonList(entry))
            if (auto mount = ObjectAccessor::GetCreature(player, guid); mount && mount->IsInWorld() &&
                mount->HasQuestObjectScope() && !mount->IsQuestObjectExpired())
                return;

    auto color = GetDeliveredEgg(player);
    auto index = color ? size_t(color - SerpentEggs.data()) : 2;
    uint32 const spell = TrainingSummons[index];
    auto summonSpell = sSpellMgr->GetSpellInfo(spell);
    auto effect = summonSpell ? summonSpell->GetEffect(EFFECT_0) : nullptr;
    if (!effect || effect->Effect != SPELL_EFFECT_SUMMON)
        return;
    Position const arrival(1601.57f, -2609.71f, 150.51f, 5.54f);
    if (auto mount = MakeSerpentQuestActor(player, arrival, RingTraining, effect->MiscValue, spell, effect->MiscValueB, 0))
        if (auto controller = dynamic_cast<npc_arboretum_training_mount*>(mount->AI()))
        {
            instructor.Talk(WindbladeLaunchText, CHAT_MSG_MONSTER_SAY, 15.0f, &player);
            controller->Arrive();
        }
}

struct npc_arboretum_hatching_view : ScriptedAI
{
    explicit npc_arboretum_hatching_view(Creature* creature) : ScriptedAI(creature) { }

    void SetEgg(TempSummon const& egg, SerpentEgg const& color)
    {
        _egg = egg.GetGUID();
        _color = &color;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_color)
            return;

        auto trainer = me->ToTempSummon();
        Player* player = trainer ? ObjectAccessor::GetPlayer(*me, trainer->GetSummonerGUID()) : nullptr;
        Creature* egg = ObjectAccessor::GetCreature(*me, _egg);
        auto scope = me->GetQuestObjectScope().lock();
        if (!player || !CanWatchHatching(*player, *me) || !scope || me->IsQuestObjectExpired() ||
            !egg || egg->IsDespawn() || !egg->IsAlive() || egg->GetQuestObjectScope().lock() != scope)
        {
            if (egg)
                egg->DespawnOrUnsummon();
            _color = nullptr;
            me->DespawnOrUnsummon();
            return;
        }

        constexpr std::array<uint32, 4> DialogueTime{4000, 8000, 14000, 18000};
        constexpr std::array<uint32, 4> DialogueText{57076, 57077, 57078, 57079};
        _elapsed += diff;
        auto texts = sCreatureTextMgr->GetTextGroup(HatchInstructor, 3);
        while (_line < DialogueTime.size() && _elapsed >= DialogueTime[_line])
        {
            if (texts)
            {
                auto text = std::find_if(texts->begin(), texts->end(), [this, &DialogueText](CreatureTextEntry const& candidate)
                {
                    return candidate.BroadcastTextID == DialogueText[_line];
                });
                if (text != texts->end())
                    sCreatureTextMgr->SendText(me, &*text, player->GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
            }
            ++_line;
        }

        if (_elapsed < 19500)
            return;

        if (MakeSerpentQuestActor(*player, egg->GetPosition(), Hatching, _color->Hatchling, _color->SummonHatchling, HatchSummonProperties, 8000))
        {
            egg->DespawnOrUnsummon();
            player->KilledMonsterCredit(HatchInstructor);
        }
        else
        {
            egg->DespawnOrUnsummon();
            me->DespawnOrUnsummon();
        }
        _color = nullptr;
    }

private:
    ObjectGuid _egg;
    SerpentEgg const* _color = nullptr;
    uint32 _elapsed = 0;
    size_t _line = 0;
};

void StartHatching(Player& player, Creature& sky)
{
    if (sky.GetEntry() != Skythorn || sky.GetDBTableGUIDLow() != ArboretumSkythorn || !CanWatchHatching(player, sky))
        return;

    auto color = GetDeliveredEgg(player);
    if (!color)
        return;

    for (auto const& guid : *player.GetSummonList(HatchInstructor))
        if (auto actor = ObjectAccessor::GetCreature(player, guid); actor && actor->HasQuestObjectScope() &&
            !actor->IsQuestObjectExpired() && !actor->IsDespawn())
            return;

    auto grounded = [&sky](float distance)
    {
        Position position = sky.GetNearPosition(distance, 0.0f);
        float height = position.GetPositionZ();
        sky.UpdateGroundPositionZ(position.GetPositionX(), position.GetPositionY(), height);
        position.Relocate(position.GetPositionX(), position.GetPositionY(), height);
        return position;
    };
    Position eggPosition = grounded(7.0f);
    Position guidePosition = grounded(3.0f);
    auto egg = MakeSerpentQuestActor(player, eggPosition, Hatching, color->Egg, color->SummonEgg, HatchSummonProperties, 30000);
    if (!egg)
        return;

    auto guide = MakeSerpentQuestActor(player, guidePosition, Hatching, HatchInstructor, HatchInstructorSpell, HatchSummonProperties, 30000);
    if (guide)
        if (auto ai = dynamic_cast<npc_arboretum_hatching_view*>(guide->AI()))
        {
            ai->SetEgg(*egg, *color);
            return;
        }

    egg->DespawnOrUnsummon();
    if (guide)
        guide->DespawnOrUnsummon();
}

class npc_arboretum_skythorn : public CreatureScript
{
public:
    npc_arboretum_skythorn() : CreatureScript("npc_arboretum_skythorn") { }

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() == Hatching)
            StartHatching(*player, *creature);
        return false;
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        StartHatching(*player, *creature);
        return false;
    }
};

bool CanWatchGrowth(Player& player, Creature const& guide)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetQuestStatus(Growing) == QUEST_STATUS_INCOMPLETE && guide.IsAlive() &&
        guide.GetMapId() == MapId && guide.IsWithinDistInMap(&player, 24.f) && player.IsWithinLOSInMap(&guide);
}

Creature* FindGrowthInstructor(Player& player)
{
    for (auto const& guid : *player.GetSummonList(GrowthInstructor))
        if (auto guide = ObjectAccessor::GetCreature(player, guid); guide && guide->HasQuestObjectScope() &&
            !guide->IsDespawn() && !guide->IsQuestObjectExpired() && guide->IsAlive())
            return guide;
    return nullptr;
}

struct npc_arboretum_growth_instructor : ScriptedAI
{
    explicit npc_arboretum_growth_instructor(Creature* creature) : ScriptedAI(creature) { }

    void SetAdult(TempSummon& adult) { _adult = adult.GetGUID(); }

    Creature* GetAdult() const
    {
        return _adult.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*me, _adult);
    }

    void Stop()
    {
        if (auto adult = GetAdult())
            adult->DespawnOrUnsummon();
        _adult.Clear();
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        auto trainer = me->ToTempSummon();
        auto player = trainer ? ObjectAccessor::GetPlayer(*me, trainer->GetSummonerGUID()) : nullptr;
        auto adult = GetAdult();
        if (!player || !CanWatchGrowth(*player, *me) || !adult || adult->IsDespawn() || !adult->IsAlive())
        {
            if (player)
                player->SendSpellScene(GrowthScene, nullptr, false, player);
            Stop();
            return;
        }

        if (_wait == 0)
            return;
        if (_wait > diff)
        {
            _wait -= diff;
            return;
        }

        _wait = 0;
        sCreatureTextMgr->SendChat(me, 0, player->GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
        Movement::MoveSplineInit flight(*adult);
        flight.MoveTo(1647.79f, -2647.67f, 153.89f, false);
        flight.SetFly();
        flight.SetSmooth();
        flight.SetUncompressed();
        flight.Launch();
    }

private:
    ObjectGuid _adult;
    uint32 _wait = 2000;
};

struct npc_arboretum_windblade : ScriptedAI
{
    explicit npc_arboretum_windblade(Creature* creature) : ScriptedAI(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == RingTraining)
            CallTrainingSerpent(*player, *me);
    }

    void sGossipHello(Player* player) override
    {
        CallTrainingSerpent(*player, *me);
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        auto const& choices = player->PlayerTalkClass->GetGossipMenu();
        if (me->GetDBTableGUIDLow() != ArboretumWindblade || menu != Windblade || option != 0 ||
            choices.GetMenuId() != menu || !choices.GetItem(option) || !CanWatchGrowth(*player, *me) ||
            !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !sSpellMgr->GetSpellScene(GrowthScene))
            return;
        player->PlayerTalkClass->SendCloseGossip();
        if (FindGrowthInstructor(*player))
            return;

        auto color = GetDeliveredEgg(*player);
        auto const index = color ? uint32(color - SerpentEggs.data()) : 2;
        Position const approach(1709.67f, -2667.93f, 165.56f, 2.96f);
        player->SendSpellScene(GrowthScene, nullptr, false, player);
        auto trainer = MakeSerpentQuestActor(*player, me->GetPosition(), Growing, GrowthInstructor,
            SummonGrowthInstructor, HatchSummonProperties, GrowthSceneTimeout + 2000);
        if (!trainer)
            return;
        auto grown = MakeSerpentQuestActor(*player, approach, Growing, 58526 + index,
            110857 + index, 64, GrowthSceneTimeout + 2000);
        auto ai = dynamic_cast<npc_arboretum_growth_instructor*>(trainer->AI());
        if (!grown || !ai)
        {
            trainer->DespawnOrUnsummon();
            if (grown)
                grown->DespawnOrUnsummon();
            return;
        }
        grown->SetCanFly(true);
        ai->SetAdult(*grown);
        player->SendSpellScene(GrowthScene, nullptr, true, player);
        ObjectGuid const trainerGuid = trainer->GetGUID();
        player->AddDelayedEvent(GrowthSceneTimeout, [player, trainerGuid]
        {
            Creature* current = FindGrowthInstructor(*player);
            if (current && current->GetGUID() != trainerGuid)
                return;
            player->SendSpellScene(GrowthScene, nullptr, false, player);
            if (current)
                if (auto controller = dynamic_cast<npc_arboretum_growth_instructor*>(current->AI()))
                    controller->Stop();
        });
    }
};

class scene_arboretum_serpent_growth : public SceneTriggerScript
{
public:
    scene_arboretum_serpent_growth() : SceneTriggerScript("scene_arboretum_serpent_growth") { }

    bool OnTrigger(Player* player, SpellScene const*, std::string event) override
    {
        if (event != "complete" || !player->HasSceneStatus(GrowthScene, SCENE_COMPLETE))
            return true;
        if (Creature* trainer = FindGrowthInstructor(*player); trainer && CanWatchGrowth(*player, *trainer))
            if (auto controller = dynamic_cast<npc_arboretum_growth_instructor*>(trainer->AI()))
                if (auto adult = controller->GetAdult(); adult && adult->IsAlive() && !adult->IsDespawn() &&
                    adult->GetQuestObjectScope().lock() == trainer->GetQuestObjectScope().lock())
                {
                    player->KilledMonsterCredit(GrowthInstructor);
                    controller->Stop();
                }
        return true;
    }
};

struct npc_arboretum_pen_serpent : ScriptedAI
{
    explicit npc_arboretum_pen_serpent(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* seer) const override
    {
        if (me->GetMapId() != MapId || !ArboretumSerpent::IsPenCompanion(me->GetEntry(), me->GetDBTableGUIDLow()))
            return true;

        Player const* player = seer->ToPlayer();
        if (!player)
            return false;

        QuestStatus const adultDaily = player->GetQuestStatus(AdultPooped);
        bool const hasAdultDaily = adultDaily == QUEST_STATUS_INCOMPLETE || adultDaily == QUEST_STATUS_COMPLETE;
        if (!player->GetQuestRewardStatus(Hatching) && !hasAdultDaily)
            return false;

        // The golden pen serpent was used for characters with older, incomplete colour histories.
        auto color = GetDeliveredEgg(*player);
        if (!color)
            color = &SerpentEggs.back();
        bool const grown = player->GetQuestRewardStatus(Growing) || hasAdultDaily;
        return me->GetEntry() == (grown ? color->PenAdult : color->PenHatchling);
    }
};

class player_arboretum_pen_serpent : public PlayerScript
{
public:
    player_arboretum_pen_serpent() : PlayerScript("player_arboretum_pen_serpent") { }

    void OnQuestReward(Player* player, Quest const* quest) override
    {
        uint32 const questId = quest->GetQuestId();
        if (player->GetMapId() == MapId && (questId == Hatching || questId == Growing || questId == AdultPooped))
            player->UpdateObjectVisibility();
    }
};

bool CanFeedOnWindwardIsle(Player& player)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == MapId && player.GetAreaId() == WindwardIsle && player.GetQuestRewardStatus(Hatching) &&
        player.GetQuestStatus(FeedingTime) == QUEST_STATUS_INCOMPLETE;
}

class spell_arboretum_feeding_companion : public AuraScript
{
    PrepareAuraScript(spell_arboretum_feeding_companion);

    void RefreshCompanion(uint32 diff, AuraEffect*)
    {
        if (_refresh > diff)
        {
            _refresh -= diff;
            return;
        }
        _refresh = 1000;

        Player* player = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
        if (!player)
            return;
        Creature* actor = ObjectAccessor::GetCreature(*player, _companion);
        if (!CanFeedOnWindwardIsle(*player) || player->IsFlying() || player->GetVehicle())
        {
            if (actor)
                actor->DespawnOrUnsummon();
            return;
        }
        if (actor && actor->IsAlive() && !actor->IsDespawn() && !actor->IsQuestObjectExpired() &&
            actor->IsWithinDistInMap(player, 40.f))
            return;
        if (actor && !actor->IsDespawn())
            actor->DespawnOrUnsummon();

        auto color = GetDeliveredEgg(*player);
        if (!color)
            color = &SerpentEggs.back();
        auto summonSpell = sSpellMgr->GetSpellInfo(color->SummonFieldHatchling);
        auto summonEffect = summonSpell ? summonSpell->GetEffect(EFFECT_0) : nullptr;
        if (!summonEffect || !summonEffect->IsEffect(SPELL_EFFECT_SUMMON) || uint32(summonEffect->MiscValue) != color->FieldHatchling)
            return;

        if (TempSummon* follower = MakeSerpentQuestActor(*player, player->GetNearPosition(2.f, float(M_PI)), FeedingTime,
            color->FieldHatchling, color->SummonFieldHatchling, summonEffect->MiscValueB, 0))
        {
            _companion = follower->GetGUID();
            follower->SetCanFly(true);
            follower->GetMotionMaster()->MoveFollow(player, 2.f, float(M_PI));
        }
    }

    void RemoveCompanion(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Unit* target = GetTarget())
            if (Creature* actor = ObjectAccessor::GetCreature(*target, _companion))
                actor->DespawnOrUnsummon();
    }

    void Register() override
    {
        OnEffectUpdate += AuraEffectUpdateFn(spell_arboretum_feeding_companion::RefreshCompanion, EFFECT_1, SPELL_AURA_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_arboretum_feeding_companion::RemoveCompanion, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

    uint32 _refresh = 0;
    ObjectGuid _companion;
};

class spell_arboretum_feed_hatchling : public SpellScript
{
    PrepareSpellScript(spell_arboretum_feed_hatchling);

    bool CanFeed(Player* player, Unit* target)
    {
        Item const* meat = GetCastItem();
        auto actor = target ? target->ToTempSummon() : nullptr;
        if (!player || !actor || !meat || meat->GetEntry() != SaltbackMeat || !meat->IsInWorld() ||
            !Player::IsInventoryPos(meat->GetBagSlot(), meat->GetSlot()) || !CanFeedOnWindwardIsle(*player) ||
            !actor->IsAlive() || actor->IsDespawn() || !actor->HasQuestObjectScope() ||
            actor->GetSummonerGUID() != player->GetGUID() || !actor->CanTargetQuestObject(player) ||
            !player->IsWithinLOSInMap(actor) || !player->IsWithinDistInMap(actor, GetSpellInfo()->GetMaxRange(true, player, GetSpell())))
            return false;

        auto color = GetDeliveredEgg(*player);
        if (!color)
            color = &SerpentEggs.back();
        return actor->GetEntry() == color->FieldHatchling &&
            actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == color->SummonFieldHatchling;
    }

    SpellCastResult CheckTarget()
    {
        return CanFeed(GetCaster()->ToPlayer(), GetExplTargetUnit()) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Feed(SpellEffIndex)
    {
        Player* player = GetCaster()->ToPlayer();
        Unit* target = GetHitUnit();
        if (!CanFeed(player, target))
            return;

        uint32 const before = player->GetItemCount(SaltbackMeat, false);
        GetSpell()->TakeCastItem(true);
        if (!before || player->GetItemCount(SaltbackMeat, false) != before - 1)
            return;

        target->HandleEmoteCommand(EMOTE_ONESHOT_EAT);
        player->KilledMonsterCredit(FeedingCredit);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_arboretum_feed_hatchling::CheckTarget);
        OnEffectHitTarget += SpellEffectFn(spell_arboretum_feed_hatchling::Feed, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};
}

void AddSC_the_jade_forest()
{
    new npc_arboretum_skythorn();
    RegisterCreatureAI(npc_arboretum_hatching_view);
    RegisterCreatureAI(npc_arboretum_windblade);
    RegisterCreatureAI(npc_arboretum_training_mount);
    RegisterCreatureAI(npc_arboretum_training_ring);
    RegisterAreaTriggerAI(at_arboretum_training_ring);
    RegisterCreatureAI(npc_arboretum_growth_instructor);
    new scene_arboretum_serpent_growth();
    RegisterCreatureAI(npc_arboretum_pen_serpent);
    new player_arboretum_pen_serpent();
    RegisterAuraScript(spell_arboretum_feeding_companion);
    RegisterSpellScript(spell_arboretum_feed_hatchling);
}
