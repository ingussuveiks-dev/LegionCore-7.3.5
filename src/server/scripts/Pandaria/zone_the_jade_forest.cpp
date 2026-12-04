#include "ArboretumSerpent.h"
#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "Item.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace
{
using ArboretumSerpent::MapId;
constexpr uint32 Hatching = 30142;
constexpr uint32 Growing = 30143;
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
    summon->SetTempSummonType(lifetime ? TEMPSUMMON_TIMED_DESPAWN : TEMPSUMMON_DEAD_DESPAWN);
    summon->InitStats(lifetime);
    if (!map->AddToMap(static_cast<Creature*>(summon.get())))
        return nullptr;

    summon->InitSummon();
    return summon.release();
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
    RegisterCreatureAI(npc_arboretum_pen_serpent);
    new player_arboretum_pen_serpent();
    RegisterAuraScript(spell_arboretum_feeding_companion);
    RegisterSpellScript(spell_arboretum_feed_hatchling);
}
