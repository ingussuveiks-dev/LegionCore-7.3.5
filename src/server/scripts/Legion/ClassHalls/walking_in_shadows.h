#pragma once

#include <unordered_set>

#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuras.h"

namespace WalkingInShadows
{
constexpr uint32 QuestId = 43687, Legion = 1220, Acherus = 7679, KrasusLanding = 7505;
constexpr uint32 Aludane = 96813, AludaneSpawn = 272469, Maxwell = 112508, Grimwing = 112511;
constexpr uint32 DarkShard = 112510, CorruptedHeart = 112578, ShardItem = 139624;
constexpr uint32 Arrive = 112490, Aid = 112509, Leave = 112579;
constexpr uint32 FlyIn = 223962, FlyOut = 224109, Gaze = 223974, Place = 223976, Take = 224108;
constexpr uint32 PersonalSummonProperties = 161;
constexpr uint32 VisitMenu = 21508;
constexpr uint32 Ready = 1u << 0, Placed = 1u << 1, Channelled = 1u << 2;
constexpr uint32 ChannelMask = 15u << 3;
Position const Entry{-1447.f, 1160.f, 275.32f, 4.2f};
Position const Exit{-1439.f, 1167.f, 275.30f, 4.17f};
Position const Ritual{-1507.f, 1052.f, 260.5f, 3.2f};
Position const Focus{-1505.f, 1049.f, 260.55f, 1.4f};

struct Horseman
{
    uint32 Entry;
    Position Location;
    uint32 Channel;
};

std::array<Horseman, 4> const Horsemen{{
    {112506, {-1508.3f, 1044.4f, 260.52f, 1.0f}, 224099},
    {112504, {-1503.5f, 1043.2f, 260.52f, 1.66f}, 224100},
    {112505, {-1500.4f, 1046.0f, 260.50f, 2.45f}, 224101},
    {112507, {-1510.4f, 1048.3f, 260.51f, 0.1f}, 224104}
}};

constexpr std::array<uint32, 8> StoryActors{Maxwell, Grimwing, DarkShard, CorruptedHeart, 112504, 112505, 112506, 112507};

bool Eligible(Player& player)
{
    auto const status = player.GetQuestStatus(QuestId);
    return player.getClass() == CLASS_PALADIN && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        player.FindQuestSlot(QuestId) < MAX_QUEST_LOG_SIZE &&
        (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE);
}

bool InHall(Player const& player)
{
    return player.IsInWorld() && player.GetMapId() == Legion && player.GetAreaId() == Acherus && !player.isInFlight() &&
        !player.HasPendingTeleport();
}

bool Has(Player const& player, uint32 objective)
{
    return player.GetQuestObjectiveData(QuestId, objective) != 0;
}

uint32 State(Player& player)
{
    auto const* status = player.getQuestStatus(QuestId);
    return status ? status->SavedScriptData : 0;
}

void Remember(Player& player, uint32 state)
{
    if (auto* status = player.getQuestStatus(QuestId); status && status->SavedScriptData != state)
    {
        status->SavedScriptData = state;
        player.SetQuestStatus(QuestId, status->Status);
    }
}

Player* Owner(Creature* actor)
{
    auto* summon = actor ? actor->ToTempSummon() : nullptr;
    auto* summoner = summon && actor->HasQuestObjectScope() ? summon->GetSummoner() : nullptr;
    auto* player = summoner ? summoner->ToPlayer() : nullptr;
    return player && Eligible(*player) && InHall(*player) && Has(*player, Arrive) && actor->CanTargetQuestObject(player) &&
        !actor->IsDespawn() ? player : nullptr;
}

bool Near(Player& player, Creature* actor, float distance = INTERACTION_DISTANCE)
{
    return actor && Owner(actor) == &player && actor->IsAlive() && player.InSamePhase(actor) &&
        player.IsWithinDistInMap(actor, distance) && player.IsWithinLOSInMap(actor);
}

Creature* Actor(Player& player, uint32 entry)
{
    if (!InHall(player))
        return nullptr;
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* actor = player.GetMap()->GetCreature(guid); actor && Owner(actor) == &player)
            return actor;
    return nullptr;
}

Creature* Publish(Player& player, uint32 entry, Position const& position)
{
    if (auto* existing = Actor(player, entry))
        return existing;
    auto const* properties = sSummonPropertiesStore.LookupEntry(PersonalSummonProperties);
    auto* actor = properties ? player.GetMap()->SummonCreature(entry, position, properties, 15 * MINUTE * IN_MILLISECONDS,
        &player, ObjectGuid::Empty, 0, 0, player.GetGUID()) : nullptr;
    if (actor)
    {
        player.BindQuestObject(QuestId, actor);
        actor->SetReactState(REACT_PASSIVE);
    }
    return actor;
}

void ClearVisit(Player& player)
{
    for (auto entry : StoryActors)
    {
        GuidList const actors = *player.GetSummonList(entry);
        for (auto const& guid : actors)
            if (auto* actor = player.GetMap()->GetCreature(guid); actor && actor->HasQuestObjectScope() &&
                actor->ToTempSummon() && actor->ToTempSummon()->GetSummonerGUID() == player.GetGUID())
                actor->DespawnOrUnsummon();
    }
    player.RemoveAurasDueToSpell(Gaze, player.GetGUID());
}

void Speak(Player& player, Creature& actor, uint32 broadcast)
{
    actor.MonsterSay(broadcast, LANG_UNIVERSAL, player.GetGUID());
}

void ShowChoice(Player& player, Creature& actor, uint32 option)
{
    player.PlayerTalkClass->ClearMenus();
    player.PlayerTalkClass->GetGossipMenu().SetMenuId(VisitMenu);
    player.ADD_GOSSIP_ITEM_DB(VisitMenu, option, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
    player.SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, actor.GetGUID());
}

bool ChoseVisitOption(Player& player, uint32 menu, uint32 option)
{
    auto const& activeMenu = player.PlayerTalkClass->GetGossipMenu();
    return menu == VisitMenu && activeMenu.GetMenuId() == VisitMenu && option == 0 &&
        activeMenu.GetMenuItemAction(option) == GOSSIP_ACTION_INFO_DEF + 1;
}

bool PublishHorsemen(Player& player)
{
    for (auto const& horseman : Horsemen)
        if (!Publish(player, horseman.Entry, horseman.Location))
            return false;
    return true;
}

constexpr std::array<std::pair<uint32, uint32>, 6> Audience{{
    {Maxwell,121366}, {112506,121367}, {112504,121368}, {112505,121369}, {112507,121370}, {Maxwell,121371}
}};

constexpr std::array<std::pair<uint32, uint32>, 6> Preparation{{
    {112504,121372}, {112506,121373}, {112506,121374}, {Maxwell,121375}, {112507,121376}, {112506,121377}
}};

struct VisitActor : ScriptedAI
{
    explicit VisitActor(Creature* actor) : ScriptedAI(actor) { }

    void UpdateAI(uint32 diff) final
    {
        if (auto* player = Owner(me))
            UpdateVisit(*player, diff);
        else if (me->ToTempSummon())
            me->DespawnOrUnsummon();
    }

    virtual void UpdateVisit(Player&, uint32) { }
};

struct Guide : VisitActor
{
    explicit Guide(Creature* actor) : VisitActor(actor) { }

    void sGossipHello(Player* player) override
    {
        if (!Near(*player, me) || Has(*player, Aid) || (State(*player) & Ready))
            return;
        ShowChoice(*player, *me, 0);
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (!ChoseVisitOption(*player, menu, option) || !Near(*player, me) ||
            Has(*player, Aid) || (State(*player) & Ready) || !player->HasItemCount(ShardItem, 1, false))
            return;
        if (!Has(*player, Maxwell))
            player->KilledMonsterCredit(Maxwell, me->GetGUID());
        if (!Has(*player, Maxwell))
            return;
        player->PlayerTalkClass->ClearMenus();
        player->CLOSE_GOSSIP_MENU();
        Speak(*player, *me, 121365);
        escort = true;
        Walk();
    }

    void UpdateVisit(Player& player, uint32 diff) override
    {
        if (!Has(player, Maxwell) || Has(player, Aid))
            return;
        channelTime = channelTime > diff ? channelTime - diff : 0;
        if (timer > diff)
        {
            timer -= diff;
            return;
        }
        timer = 250;
        if (me->GetExactDist(&Ritual) > 2.5f)
        {
            if (escort && me->movespline->Finalized() && Near(player, me, 22.f))
            {
                Walk();
                timer = 2000;
            }
            return;
        }
        if (!Near(player, me, 18.f) || !PublishHorsemen(player))
            return;

        auto const state = State(player);
        if (!(state & Ready))
        {
            if (Talk(player, Audience, audienceIndex))
                Remember(player, state | Ready);
            return;
        }
        if (state & Channelled)
        {
            Publish(player, CorruptedHeart, Focus);
            return;
        }
        Creature* shard = Publish(player, DarkShard, Focus);
        if (!shard || !(state & Placed))
            return;
        shard->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        if (channelTime)
            return;
        if (!Talk(player, Preparation, preparationIndex))
            return;
        StartChannels(player, *shard);
    }

private:
    void Walk()
    {
        me->SetWalk(true);
        me->GetMotionMaster()->MovePoint(1, Ritual.GetPositionX(), Ritual.GetPositionY(), Ritual.GetPositionZ(), true);
    }

    template<std::size_t N>
    bool Talk(Player& player, std::array<std::pair<uint32, uint32>, N> const& lines, std::size_t& index)
    {
        if (index >= N)
            return true;
        if (auto* speaker = Actor(player, lines[index].first))
        {
            Speak(player, *speaker, lines[index++].second);
            timer = 2500;
        }
        return index == N;
    }

    void StartChannels(Player& player, Creature& shard)
    {
        Remember(player, State(player) & ~ChannelMask);
        channelTime = 13000;
        for (auto const& horseman : Horsemen)
            if (auto* actor = Actor(player, horseman.Entry))
                actor->CastSpell(&shard, horseman.Channel, true);
    }

    bool escort = false;
    uint32 channelTime = 0;
    uint32 timer = 0;
    std::size_t audienceIndex = 0;
    std::size_t preparationIndex = 0;
};

struct ReturnGuide : VisitActor
{
    explicit ReturnGuide(Creature* actor) : VisitActor(actor) { }

    void sGossipHello(Player* player) override
    {
        if (!Near(*player, me) || !Has(*player, Aid))
            return;
        ShowChoice(*player, *me, 1);
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (ChoseVisitOption(*player, menu, option) && Near(*player, me) && Has(*player, Aid))
        {
            player->PlayerTalkClass->ClearMenus();
            player->CLOSE_GOSSIP_MENU();
            player->CastSpell(player, FlyOut, true);
        }
    }
};

class Flight : public SpellScript
{
    PrepareSpellScript(Flight);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        if (!player || !Eligible(*player) || player->GetMapId() != Legion || player->isInFlight() || player->HasPendingTeleport())
            return SPELL_FAILED_BAD_TARGETS;
        if (GetSpellInfo()->Id == FlyOut)
            return InHall(*player) && Near(*player, Actor(*player, Grimwing)) && Has(*player, Aid) ?
                SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
        auto* source = player->FindNearestCreature(Aludane, INTERACTION_DISTANCE);
        return source && source->GetDBTableGUIDLow() == AludaneSpawn && player->GetAreaId() == KrasusLanding &&
            player->IsWithinLOSInMap(source) && player->HasItemCount(ShardItem, 1, false) ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void CreditAfterBoarding(SpellEffIndex index) { PreventHitDefaultEffect(index); }

    void Board(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        auto* player = GetCaster()->ToPlayer();
        if (!player || GetHitUnit() != player || Check() != SPELL_CAST_OK)
            return;
        auto const spell = GetSpellInfo()->Id;
        if (player->ActivateTaxiPathTo(spell == FlyIn ? 5911 : 5912, spell))
        {
            auto const objective = spell == FlyIn ? Arrive : Leave;
            if (!Has(*player, objective))
                player->KilledMonsterCredit(objective, ObjectGuid::Empty, spell);
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(Flight::Check);
        OnEffectHitTarget += SpellEffectFn(Flight::CreditAfterBoarding, EFFECT_0, SPELL_EFFECT_KILL_CREDIT);
        OnEffectHitTarget += SpellEffectFn(Flight::Board, EFFECT_1, SPELL_EFFECT_SEND_TAXI);
    }
};

bool CanUseFocus(Player* player, Unit* target, uint32 entry)
{
    auto* actor = target ? target->ToCreature() : nullptr;
    return player && InHall(*player) && Near(*player, actor) && actor->GetEntry() == entry &&
        Has(*player, Maxwell) && !Has(*player, Aid);
}

class PlaceShard : public SpellScript
{
    PrepareSpellScript(PlaceShard);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        if (!CanUseFocus(player, GetOriginalTarget(), DarkShard) || !player->HasItemCount(ShardItem, 1, false))
            return SPELL_FAILED_BAD_TARGETS;
        return (State(*player) & (Ready | Placed)) == Ready ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Acknowledge(SpellEffIndex)
    {
        if (Check() == SPELL_CAST_OK)
        {
            auto* player = GetCaster()->ToPlayer();
            Remember(*player, State(*player) | Placed);
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(PlaceShard::Check);
        OnEffectHit += SpellEffectFn(PlaceShard::Acknowledge, EFFECT_0, SPELL_EFFECT_SEND_EVENT);
    }
};

class TakeHeart : public SpellScript
{
    PrepareSpellScript(TakeHeart);

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        return CanUseFocus(player, GetOriginalTarget(), CorruptedHeart) && (State(*player) & Channelled) ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Acknowledge()
    {
        auto* player = GetCaster()->ToPlayer();
        if (!player || GetHitUnit() != player || !InHall(*player) || !Has(*player, Aid))
            return;
        auto* heart = Actor(*player, CorruptedHeart);
        if (!heart)
            return;
        heart->DespawnOrUnsummon();
        if (auto* guide = Actor(*player, Maxwell))
            Speak(*player, *guide, 121449);
        player->AddQuestDelayedEvent(QuestId, 2500, [player]
        {
            if (auto* darion = Actor(*player, 112506))
                Speak(*player, *darion, 121450);
        });
        player->AddQuestDelayedEvent(QuestId, 5000, [player]
        {
            if (auto* guide = Actor(*player, Maxwell))
                Speak(*player, *guide, 121453);
        });
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(TakeHeart::Check);
        AfterHit += SpellHitFn(TakeHeart::Acknowledge);
    }
};

class ChannelTarget : public SpellScript
{
    PrepareSpellScript(ChannelTarget);

    void SelectShard(WorldObject*& target)
    {
        auto* caster = GetCaster()->ToCreature();
        auto* player = Owner(caster);
        target = player && (State(*player) & Placed) && !(State(*player) & Channelled) ? Actor(*player, DarkShard) : nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(ChannelTarget::SelectShard, EFFECT_0, TARGET_UNIT_NEARBY_ENTRY);
    }
};

class ChannelExpiry : public AuraScript
{
    PrepareAuraScript(ChannelExpiry);

    void OnExpiry(AuraEffect const*, AuraEffectHandleModes)
    {
        auto* shard = GetTarget()->ToCreature();
        auto* player = Owner(shard);
        auto* caster = GetCaster() ? GetCaster()->ToCreature() : nullptr;
        if (!player || Owner(caster) != player || shard->GetEntry() != DarkShard ||
            GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;
        for (std::size_t index = 0; index < Horsemen.size(); ++index)
        {
            auto const& horseman = Horsemen[index];
            if (caster->GetEntry() != horseman.Entry || GetId() != horseman.Channel)
                continue;
            uint32 state = State(*player) | (1u << (index + 3));
            if ((state & ChannelMask) == ChannelMask)
            {
                state |= Channelled;
                shard->DespawnOrUnsummon();
            }
            Remember(*player, state);
            return;
        }
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(ChannelExpiry::OnExpiry, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class PlayerVisit : public PlayerScript
{
public:
    PlayerVisit() : PlayerScript("player_walking_in_shadows") { }

    void OnBeforeLogout(Player* player) override
    {
        if (player->IsInWorld() && player->HasAura(Gaze))
            ClearVisit(*player);
    }

    void OnUpdate(Player* player, uint32) override
    {
        if (!InHall(*player) || !Eligible(*player) || !Has(*player, Arrive))
        {
            if (player->IsInWorld() && player->HasAura(Gaze))
                ClearVisit(*player);
            return;
        }
        if (!player->HasAura(Gaze))
            player->CastSpell(player, Gaze, true);
        if (Has(*player, Aid))
        {
            if (player->GetExactDist(&Exit) < 30.f)
                Publish(*player, Grimwing, Exit);
            return;
        }
        if (Has(*player, Maxwell) && player->GetExactDist(&Ritual) < 28.f)
            Publish(*player, Maxwell, Ritual);
        else if (player->GetExactDist(&Entry) < 28.f)
            Publish(*player, Maxwell, Entry);
    }
};
}
