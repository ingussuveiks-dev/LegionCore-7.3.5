#ifndef LEGIONCORE_NAGRAND_KAIROZDORMU_TRAIL_H
#define LEGIONCORE_NAGRAND_KAIROZDORMU_TRAIL_H

#include "CombatAI.h"
#include "nagrand_kairozdormu_crossroads.h"

namespace KairozdormuTrail
{
namespace
{
constexpr uint32 NativeBody = 86302, NativeFeignDeath = 159474, Discovery = 169363;
constexpr uint64 BodySpawn = 315880;
constexpr uint32 ConversationBunny = 84725, GhostVisual = 172157, TemporalAnomalyVisual = 171925;
constexpr uint32 BronzeDrake = 73879, GarroshVision = 86930, KairozVision = 88400, TimeLostOgre = 86279;
constexpr float ClueReach = 5.5f, CorpseReach = 12.0f;
constexpr uint32 ClueLifetime = 120000, SceneLifetime = 16000, AmbushLifetime = 90000;

std::array<Position, ClueCredits.size()> const ClueSites{{
    {3579.0f, 4853.0f, 102.847f, 4.71f},
    {3579.0f, 4708.0f, 122.709f, 4.70f},
    {3542.0f, 4585.0f, 157.503f, 4.42f},
    {3478.0f, 4387.0f, 224.658f, 4.68f},
    {3574.0f, 4208.0f, 210.639f, 5.20f}
}};

Position OnGround(Map& map, Position const& point, float xOffset, float yOffset)
{
    float const x = point.GetPositionX() + xOffset;
    float const y = point.GetPositionY() + yOffset;
    float const floor = map.GetHeight(x, y, point.GetPositionZ() + 3.0f, true, 10.0f);
    if (floor <= INVALID_HEIGHT || std::abs(floor - point.GetPositionZ()) > 4.0f)
        return point;
    return {x, y, floor, point.GetOrientation()};
}

Creature const* FindBody(Player const& player)
{
    auto const guid = ObjectGuid::Create<HighGuid::Creature>(MapId, NativeBody, BodySpawn);
    auto const* body = player.GetMap()->GetCreature(guid);
    return body && body->HasAura(NativeFeignDeath) && player.IsWithinDistInMap(body, CorpseReach) &&
        player.IsWithinLOSInMap(body) ? body : nullptr;
}

bool CanDiscover(Player& player)
{
    return CanMeetInGlade(player) && player.GetQuestStatus(DragonsTale) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(DragonsTale, BodyCredit) && FindBody(player) &&
        FindActor(player, Khadgar, Glade) && FindActor(player, Chromie, Glade);
}

void SpeakLater(Player& player, Creature const& speaker, uint32 delay, uint32 line, uint32 sound)
{
    ObjectGuid const guid = speaker.GetGUID();
    player.AddQuestDelayedEvent(DragonsTale, delay, [&player, guid, line, sound]
    {
        if (!IsPresent(player))
            return;
        auto* actor = player.GetMap()->GetCreature(guid);
        if (actor && !actor->IsQuestObjectExpired() && actor->IsInPersonnalVisibilityList(player.GetGUID()) &&
            actor->IsWithinDistInMap(&player, 45.0f))
            Speak(*actor, player, line, sound);
    });
}

TempSummon* PlaceVision(Player& player, uint32 entry, Position const& position, bool flying = false)
{
    return PlaceActor(player, entry, position,
        {flying ? ActorRole::FlyingVision : ActorRole::Vision, DragonsTale, SceneLifetime});
}

struct TrailOgreAI : AggressorAI
{
    explicit TrailOgreAI(Creature* creature) : AggressorAI(creature) { }

    void MoveInLineOfSight(Unit* target) override
    {
        if (CanEngage(target))
            AggressorAI::MoveInLineOfSight(target);
    }

    void AttackStart(Unit* target) override
    {
        if (CanEngage(target))
            AggressorAI::AttackStart(target);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*type*/) override
    {
        if (!CanEngage(attacker))
            damage = 0;
    }

private:
    bool CanEngage(Unit const* unit) const
    {
        auto const* owner = unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        auto const* summon = me->ToTempSummon();
        return owner && summon && !me->IsQuestObjectExpired() && summon->GetSummonerGUID() == owner->GetGUID();
    }
};

void StartAmbush(Player& player, Position const& point)
{
    auto* ogre = PlaceActor(player, TimeLostOgre, point, {ActorRole::Ambush, DragonsTale, AmbushLifetime});
    if (!ogre)
        return;
    auto ai = std::make_unique<TrailOgreAI>(ogre);
    if (!ogre->AIM_Initialize(ai.get()))
    {
        ogre->UnSummon();
        return;
    }

    ai.release();
    ogre->SetNoCallAssistance(true);
    ogre->SetNoSearchAssistance(true);
    ogre->SetReactState(REACT_AGGRESSIVE);
    ogre->AI()->AttackStart(&player);
}

void ShowMemory(Player& player, size_t index, Position const& point)
{
    Map& map = *player.GetMap();
    if (index == 0)
    {
        Position flyPast{point.GetPositionX() - 13.0f, point.GetPositionY() + 15.0f, point.GetPositionZ() + 12.0f, 5.3f};
        if (auto* drake = PlaceVision(player, BronzeDrake, flyPast, true))
        {
            Speak(*drake, player, 86981, 43842);
            drake->GetMotionMaster()->MovePoint(1, point.GetPositionX() + 16.0f, point.GetPositionY() - 32.0f,
                point.GetPositionZ() + 20.0f, false);
        }
        return;
    }

    uint32 const speakerEntry = (index == 1 || index == 3) ? Chromie : Khadgar;
    auto* speaker = PlaceVision(player, speakerEntry, OnGround(map, point, 5.0f, 1.5f));
    if (index == 1 || index == 2)
    {
        if (auto* memory = PlaceVision(player, GarroshVision, OnGround(map, point, 1.5f, -4.0f)))
        {
            memory->CastSpell(memory, GhostVisual, true);
            memory->SetWalk(true);
            memory->GetMotionMaster()->MovePoint(1, OnGround(map, point, -1.5f, 5.0f));
        }
        if (speaker)
            Speak(*speaker, player, index == 1 ? 86982 : 86983, index == 1 ? 43843 : 44968);
    }
    else if (index == 3)
    {
        StartAmbush(player, OnGround(map, point, 2.0f, -5.0f));
        if (speaker)
            SpeakLater(player, *speaker, 2500, 86984, 43844);
    }
    else
    {
        auto* garrosh = PlaceVision(player, GarroshVision, OnGround(map, point, 1.5f, -4.0f));
        auto* kairoz = PlaceVision(player, KairozVision, OnGround(map, point, 1.5f, -2.0f));
        if (garrosh && kairoz)
        {
            garrosh->CastSpell(garrosh, GhostVisual, true);
            kairoz->CastSpell(kairoz, GhostVisual, true);
            garrosh->SetFacingToObject(kairoz);
            kairoz->SetFacingToObject(garrosh);
            garrosh->HandleEmoteCommand(EMOTE_ONESHOT_ATTACKUNARMED_NOSOUND);
            kairoz->SetUInt32Value(UNIT_FIELD_EMOTE_STATE, EMOTE_STATE_STUN);
        }
        if (speaker)
        {
            Speak(*speaker, player, 86985, 44969);
            SpeakLater(player, *speaker, 8500, 86987, 44970);
        }
        if (auto* chromie = PlaceVision(player, Chromie, OnGround(map, point, 3.0f, 1.5f)))
            SpeakLater(player, *chromie, 2300, 86986, 43845);
    }
}

class player_nagrand_kairozdormu_trail : public PlayerScript
{
public:
    player_nagrand_kairozdormu_trail() : PlayerScript("player_nagrand_kairozdormu_trail") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        if (!IsPresent(*player) || player->GetQuestStatus(DragonsTale) != QUEST_STATUS_INCOMPLETE)
            return;

        for (size_t index = 0; index < ClueCredits.size(); ++index)
        {
            uint32 const credit = ClueCredits[index];
            if (player->GetQuestObjectiveData(DragonsTale, credit))
                continue;

            Position const& site = ClueSites[index];
            if (player->GetExactDist(&site) > ApproachRange)
                return;
            Creature* marker = FindActor(*player, credit, site);
            if (!marker)
                marker = PlaceActor(*player, credit, site, {ActorRole::Vision, DragonsTale, ClueLifetime});
            if (!marker || !marker->HasAura(TemporalAnomalyVisual) || !marker->IsWithinDistInMap(player, ClueReach) ||
                !marker->IsWithinLOSInMap(player))
                return;

            player->KilledMonsterCredit(credit);
            if (player->GetQuestObjectiveData(DragonsTale, credit))
                ShowMemory(*player, index, site);
            return;
        }

        if (auto* body = FindBody(*player); body && CanDiscover(*player))
        {
            auto const* spell = sSpellMgr->GetSpellInfo(Discovery);
            if (!spell || spell->CheckLocation(MapId, player->GetCurrentZoneID(), player->GetCurrentAreaID(), player) != SPELL_CAST_OK)
                return;
            SpellCastTargets targets;
            targets.SetCaster(player);
            targets.SetUnitTarget(player);
            targets.SetDst(body->GetPositionX(), body->GetPositionY(), body->GetPositionZ(), body->GetOrientation());
            player->CastSpell(targets, spell, nullptr, TRIGGERED_FULL_MASK);
        }
    }
};

class spell_nagrand_discover_kairozdormu : public SpellScript
{
    PrepareSpellScript(spell_nagrand_discover_kairozdormu);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        if (!player || !CanDiscover(*player))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        _receipt = player->GetQuestCancellationReceipt(DragonsTale);
        return _receipt ? SPELL_CAST_OK : SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
    }

    void CreditDiscovery(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        auto* player = GetHitPlayer();
        if (player && GetCaster() == player && _receipt && CanDiscover(*player) &&
            player->GetQuestCancellationReceipt(DragonsTale) == _receipt)
            player->KilledMonsterCredit(BodyCredit, ObjectGuid::Empty, Discovery);
    }

    void StartConversation(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        auto* player = GetCaster()->ToPlayer();
        if (!player || !CanMeetInGlade(*player) || !_receipt ||
            player->GetQuestCancellationReceipt(DragonsTale) != _receipt)
            return;
        auto const* body = FindBody(*player);
        auto* khadgar = FindActor(*player, Khadgar, Glade);
        auto* chromie = FindActor(*player, Chromie, Glade);
        if (!body || !khadgar || !chromie ||
            !PlaceActor(*player, ConversationBunny, body->GetPosition(), {ActorRole::Vision, DragonsTale, SceneLifetime}))
            return;

        SpeakLater(*player, *khadgar, 500, 86247, 44971);
        SpeakLater(*player, *chromie, 2300, 86249, 43846);
        SpeakLater(*player, *khadgar, 4700, 86248, 44972);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_nagrand_discover_kairozdormu::Check);
        OnEffectHitTarget += SpellEffectFn(spell_nagrand_discover_kairozdormu::CreditDiscovery, EFFECT_0, SPELL_EFFECT_KILL_CREDIT);
        OnEffectHit += SpellEffectFn(spell_nagrand_discover_kairozdormu::StartConversation, EFFECT_1, SPELL_EFFECT_SUMMON);
    }

    std::shared_ptr<QuestCancellationReceipt const> _receipt;
};
}

void AddSC_nagrand_kairozdormu_trail()
{
    new player_nagrand_kairozdormu_trail();
    RegisterSpellScript(spell_nagrand_discover_kairozdormu);
}
}

#endif
