#include "Creature.h"
#include "CreatureTextMgr.h"
#include "GameObject.h"
#include "GossipData.h"
#include "Item.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <algorithm>
#include <array>
#include <unordered_map>

namespace
{
constexpr uint32 EasternKingdoms = 0, TwilightHighlands = 4922, CommanderMenu = 12090;
constexpr uint32 EscortCredit = 46121, EscortProperties = 3053, ChogallProperties = 3054, Backhand = 86032;
constexpr uint32 PublicChogall = 46163;
constexpr uint64 PublicChogallSpawn = 192315;
constexpr uint32 EscortLifetime = 15 * MINUTE * IN_MILLISECONDS;
Position const Encounter{-4348.72f, -4335.31f, 328.06f, 3.84129f};

struct CitadelRoute
{
    uint32 Quest;
    uint32 Team;
    uint32 Commander;
    uint64 Spawn;
    uint32 Leader;
    uint32 Scout;
    uint32 Chogall;
};

constexpr std::array<CitadelRoute, 2> Routes{{
    {27502, ALLIANCE, 46076, 388430, 46114, 46113, 46137},
    {27503, HORDE, 46117, 153757, 46119, 46118, 46163},
}};

bool NeedsEscort(Player& player, CitadelRoute const& route)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == EasternKingdoms && player.GetZoneId() == TwilightHighlands && player.GetTeam() == route.Team &&
        player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.FindQuestSlot(route.Quest) < MAX_QUEST_LOG_SIZE;
}

TempSummon* MakePrivateActor(Player& player, CitadelRoute const& route, uint32 entry, uint32 propertiesId, Position const& position)
{
    auto properties = sSummonPropertiesStore.LookupEntry(propertiesId);
    if (!properties)
        return nullptr;
    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    Map* map = player.GetMap();
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(), entry, 0,
            player.GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    actor->SetHomePosition(position);
    actor->SetPhaseId(player.GetPhases(), false);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    player.BindQuestObject(route.Quest, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;
    actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    actor->SetReactState(REACT_PASSIVE);
    actor->setActive(entry == route.Leader);
    actor->InitStats(EscortLifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    auto published = actor.release();
    published->InitSummon();
    return published;
}

struct npc_twilight_citadel_chogall : ScriptedAI
{
    explicit npc_twilight_citadel_chogall(Creature* creature) : ScriptedAI(creature) { }

    void HideForEncounter(Player& viewer, Creature const& appearance)
    {
        _appearances[viewer.GetGUID()] = appearance.GetGUID();
        me->AddToHideList(viewer.GetGUID());
        viewer.UpdateVisibilityOf(me);
    }

    void UpdateLifecycle(uint32 /*diff*/) override
    {
        for (auto it = _appearances.begin(); it != _appearances.end();)
        {
            Creature* appearance = me->GetMap()->GetCreature(it->second);
            if (appearance && !appearance->IsDespawn() && !appearance->IsQuestObjectExpired())
            {
                ++it;
                continue;
            }
            me->RemoveFromHideList(it->first);
            if (auto viewer = ObjectAccessor::GetPlayer(*me, it->first))
                viewer->UpdateVisibilityOf(me);
            it = _appearances.erase(it);
        }
    }

private:
    std::unordered_map<ObjectGuid, ObjectGuid> _appearances;
};

struct npc_twilight_citadel_escort_leader : ScriptedAI
{
    explicit npc_twilight_citadel_escort_leader(Creature* creature) : ScriptedAI(creature) { }

    void Start(Player& owner, CitadelRoute const& route, std::array<Creature*, 2> const& scouts)
    {
        _route = &route;
        _owner = owner.GetGUID();
        _members = {scouts[0]->GetGUID(), scouts[1]->GetGUID(), me->GetGUID()};
        sCreatureTextMgr->SendChat(me, 0, _owner, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        scouts[0]->GetMotionMaster()->MoveFollow(&owner, 5.0f, 2.45f);
        scouts[1]->GetMotionMaster()->MoveFollow(&owner, 5.0f, 3.83f);
        me->GetMotionMaster()->MoveFollow(&owner, 3.0f, float(M_PI));
    }

    void UpdateLifecycle(uint32 diff) override
    {
        if (!_route || _finished)
            return;
        Player* owner = ObjectAccessor::GetPlayer(*me, _owner);
        if (!owner || !NeedsEscort(*owner, *_route) || me->IsQuestObjectExpired() ||
            !owner->InSamePhase(me) || !owner->IsWithinDistInMap(me, 95.0f))
        {
            Finish(0ms);
            return;
        }

        if (_delay > diff)
        {
            _delay -= diff;
            return;
        }

        if (!_chogall)
        {
            if (owner->IsFlying() || owner->isInFlight() || owner->IsFalling() || owner->GetExactDist(&Encounter) > 31.0f ||
                !owner->IsWithinDistInMap(me, 16.0f) || !owner->IsWithinLOSInMap(me))
                return;

            for (auto const& guid : _members)
            {
                Creature* member = me->GetMap()->GetCreature(guid);
                if (!member || !member->IsAlive() || member->IsDespawn())
                {
                    Finish(0ms);
                    return;
                }
                if (!member->IsWithinDistInMap(owner, 24.0f))
                    return;
                if (!member->IsWithinLOS(Encounter.GetPositionX(), Encounter.GetPositionY(), Encounter.GetPositionZ()))
                    return;
            }

            auto chogall = MakePrivateActor(*owner, *_route, _route->Chogall, ChogallProperties, Encounter);
            if (!chogall)
            {
                Finish(0ms);
                return;
            }
            _chogall = chogall->GetGUID();
            if (auto publicActor = me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, PublicChogall, PublicChogallSpawn)))
                if (auto publicAI = dynamic_cast<npc_twilight_citadel_chogall*>(publicActor->AI()))
                    publicAI->HideForEncounter(*owner, *chogall);

            for (auto const& guid : _members)
                if (auto member = me->GetMap()->GetCreature(guid))
                {
                    member->GetMotionMaster()->Clear();
                    member->StopMoving();
                    member->SetFacingToObject(chogall);
                }
            sCreatureTextMgr->SendChat(me, 1, _owner, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            _delay = 1800;
            return;
        }

        Creature* chogall = me->GetMap()->GetCreature(_chogall);
        if (!chogall || !chogall->IsAlive() || !owner->IsWithinDistInMap(chogall, 55.0f))
        {
            Finish(0ms);
            return;
        }

        if (_dialogue == 0)
        {
            sCreatureTextMgr->SendChat(me, 2, _owner, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            sCreatureTextMgr->SendChat(chogall, 0, _owner, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            ++_dialogue;
            _delay = 9500;
            return;
        }

        if (_dialogue == 1)
        {
            sCreatureTextMgr->SendChat(me, 3, _owner, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            sCreatureTextMgr->SendChat(chogall, 1, _owner, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
            ++_dialogue;
            _delay = 1400;
            return;
        }

        if (_defeated < _members.size())
        {
            Creature* member = me->GetMap()->GetCreature(_members[_defeated]);
            if (!member || !member->IsAlive() || _attempts++ >= 9)
            {
                Finish(0ms);
                return;
            }

            chogall->CastSpell(member, Backhand, true);
            if (!member->IsAlive())
                ++_defeated;
            _delay = 950;
            return;
        }

        sCreatureTextMgr->SendChat(chogall, 2, _owner, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
        owner->KilledMonsterCredit(EscortCredit);
        Finish(6500ms);
    }

private:
    void Finish(Milliseconds delay)
    {
        _finished = true;
        for (auto const& guid : _members)
            if (auto actor = me->GetMap()->GetCreature(guid))
                actor->DespawnOrUnsummon(delay);
        if (auto chogall = me->GetMap()->GetCreature(_chogall))
            chogall->DespawnOrUnsummon(delay);
    }

    CitadelRoute const* _route = nullptr;
    ObjectGuid _owner;
    ObjectGuid _chogall;
    std::array<ObjectGuid, 3> _members;
    uint32 _delay = 0;
    uint8 _attempts = 0;
    std::size_t _defeated = 0;
    uint8 _dialogue = 0;
    bool _finished = false;
};

struct npc_twilight_citadel_commander : ScriptedAI
{
    explicit npc_twilight_citadel_commander(Creature* creature) : ScriptedAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        auto route = std::find_if(Routes.begin(), Routes.end(), [this](CitadelRoute const& entry)
        {
            return entry.Commander == me->GetEntry() && entry.Spawn == me->GetDBTableGUIDLow();
        });
        if (route == Routes.end() || !player || menu != CommanderMenu || option != 0 || !NeedsEscort(*player, *route) ||
            player->IsFlying() || player->isInFlight() || !player->canSeeOrDetect(me) ||
            !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(me))
            return;

        if (auto active = _leaders.find(player->GetGUID()); active != _leaders.end())
            if (auto actor = me->GetMap()->GetCreature(active->second); actor && !actor->IsQuestObjectExpired() && !actor->IsDespawn())
                return;

        auto leader = MakePrivateActor(*player, *route, route->Leader, EscortProperties, me->GetPosition());
        if (!leader)
            return;
        auto ai = dynamic_cast<npc_twilight_citadel_escort_leader*>(leader->AI());
        std::array<Creature*, 2> scouts{};
        if (ai)
        {
            Position pos = me->GetPosition();
            pos.m_positionY += 1.0f;
            scouts[0] = MakePrivateActor(*player, *route, route->Scout, EscortProperties, pos);
            pos.m_positionY -= 2.0f;
            scouts[1] = MakePrivateActor(*player, *route, route->Scout, EscortProperties, pos);
        }
        if (!scouts[0] || !scouts[1])
        {
            for (auto scout : scouts)
                if (scout)
                    scout->DespawnOrUnsummon();
            leader->DespawnOrUnsummon();
            return;
        }

        _leaders[player->GetGUID()] = leader->GetGUID();
        ai->Start(*player, *route, scouts);
        if (!player->GetQuestObjectiveData(route->Quest, route->Commander))
            player->KilledMonsterCredit(route->Commander);
        player->PlayerTalkClass->SendCloseGossip();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_cleanup > diff)
        {
            _cleanup -= diff;
            return;
        }
        _cleanup = 5000;
        for (auto it = _leaders.begin(); it != _leaders.end();)
            if (auto actor = me->GetMap()->GetCreature(it->second); !actor || actor->IsDespawn() || actor->IsQuestObjectExpired())
                it = _leaders.erase(it);
            else
                ++it;
    }

private:
    std::unordered_map<ObjectGuid, ObjectGuid> _leaders;
    uint32 _cleanup = 5000;
};

class spell_twilight_citadel_backhand : public SpellScript
{
    PrepareSpellScript(spell_twilight_citadel_backhand);

    void DefeatSquadMember()
    {
        auto chogall = GetCaster()->ToTempSummon();
        auto unit = GetHitUnit();
        auto member = unit ? unit->ToTempSummon() : nullptr;
        if (!chogall || !member || !member->IsAlive() || !chogall->HasQuestObjectScope() || chogall->IsQuestObjectExpired() ||
            member->IsQuestObjectExpired() ||
            member->GetQuestObjectScope().lock() != chogall->GetQuestObjectScope().lock() ||
            member->GetSummonerGUID() != chogall->GetSummonerGUID())
            return;

        for (CitadelRoute const& route : Routes)
            if (chogall->GetEntry() == route.Chogall && (member->GetEntry() == route.Leader || member->GetEntry() == route.Scout))
            {
                chogall->Kill(member, false, GetSpellInfo());
                return;
            }
    }

    void Register() override { AfterHit += SpellHitFn(spell_twilight_citadel_backhand::DefeatSquadMember); }
};

class spell_twilight_attack_signal : public SpellScript
{
    PrepareSpellScript(spell_twilight_attack_signal);

    SpellCastResult CheckSignal()
    {
        Item const* signal = GetCastItem();
        return signal && signal->GetEntry() == 61511 && signal->GetOwnerGUID() == GetCaster()->GetGUID()
            ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void LightFirework(SpellEffIndex index)
    {
        // Effect 0 publishes the original personal firework. The force-cast
        // target spell 85757 is absent from Legion's spell catalog.
        auto* firework = GetCaster()->GetGameObject(GetSpellInfo()->Id);
        if (!firework || firework->GetEntry() != 205829 || !firework->IsInWorld() ||
            firework->GetOwnerGUID() != GetCaster()->GetGUID())
        {
            PreventHitDefaultEffect(index);
            return;
        }

        if (!sSpellMgr->GetSpellInfo(85757))
        {
            if (firework->getLootState() == GO_NOT_READY)
                firework->SetLootState(GO_READY);
            firework->UseDoorOrButton(2, false, GetCaster());
        }
    }

    void SkipMissingTrigger(SpellEffIndex index)
    {
        if (!sSpellMgr->GetSpellInfo(85757))
            PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_twilight_attack_signal::CheckSignal);
        OnEffectHitTarget += SpellEffectFn(spell_twilight_attack_signal::LightFirework, EFFECT_1, SPELL_EFFECT_KILL_CREDIT);
        OnEffectHitTarget += SpellEffectFn(spell_twilight_attack_signal::SkipMissingTrigger, EFFECT_2, SPELL_EFFECT_FORCE_CAST);
    }
};
}

void AddSC_twilight_attack_signal()
{
    RegisterSpellScript(spell_twilight_attack_signal);
}

void AddSC_twilight_citadel_escort()
{
    RegisterCreatureAI(npc_twilight_citadel_commander);
    RegisterCreatureAI(npc_twilight_citadel_escort_leader);
    RegisterCreatureAI(npc_twilight_citadel_chogall);
    RegisterSpellScript(spell_twilight_citadel_backhand);
    AddSC_twilight_attack_signal();
}
