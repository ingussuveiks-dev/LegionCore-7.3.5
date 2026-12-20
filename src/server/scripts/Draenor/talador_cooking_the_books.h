#pragma once

#include "CookingTheBooks.h"

namespace CookingTheBooks
{
namespace
{
constexpr uint32 ArrivalTrigger = 10126;
constexpr uint32 TowerTrigger = 10193;
constexpr uint32 TomeVisual = 186349;
constexpr uint32 PortalVisual = 186459;
constexpr uint32 SiphonEssence = 186470;
constexpr uint32 ShadowStrike = 186967;
constexpr uint32 FelBlades = 186984;
constexpr uint32 EscapePoint = 1;
constexpr uint32 HandOverBooks = 1;
constexpr uint32 Lifetime = 5 * MINUTE * IN_MILLISECONDS;

Position const EncounterPosition{3171.47f, 754.78f, 81.32f, 3.68f};
Position const ExitPosition{3174.41f, 757.4f, 81.32f, 0.63f};
std::array<Position, 5> const BookPositions{{
    {3167.85f, 754.93f, 81.32f}, {3169.36f, 751.32f, 81.32f}, {3173.35f, 751.43f, 81.32f},
    {3174.74f, 755.14f, 81.32f}, {3171.25f, 757.47f, 81.32f}
}};

bool Has(Player const& player, uint32 credit)
{
    return player.GetQuestObjectiveData(Quest, credit) != 0;
}

bool OnAssignment(Player& player)
{
    return player.IsInWorld() && player.CanContact() && player.IsAlive() && player.GetMapId() == MapId &&
        player.GetAreaId() == TowerArea && !player.isInFlight() && !player.IsFlying() && !player.GetVehicle() &&
        player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && !Has(player, Cordana);
}

Player* Owner(Creature const& actor)
{
    auto const* summon = actor.ToTempSummon();
    auto* player = summon ? ObjectAccessor::GetPlayer(actor, summon->GetSummonerGUID()) : nullptr;
    auto const* attempt = player ? player->getQuestStatus(Quest) : nullptr;
    if (!attempt || !attempt->ScriptObjects || actor.IsQuestObjectExpired() ||
        !actor.CanTargetQuestObject(player) || actor.GetQuestObjectScope().lock() != attempt->ScriptObjects)
        return nullptr;
    return player;
}

Creature* FindCordana(Player& owner)
{
    for (auto const& guid : *owner.GetSummonList(Cordana))
        if (auto* actor = owner.GetMap()->GetCreature(guid); actor && actor->IsAlive() && Owner(*actor) == &owner)
            return actor;
    return nullptr;
}

bool CanTalk(Player& player, Creature const& actor)
{
    return OnAssignment(player) && Has(player, TravelCredit) && actor.IsAIEnabled && actor.IsAlive() &&
        actor.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP) && Owner(actor) == &player &&
        player.IsWithinDistInMap(&actor, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&actor);
}

void MeetCordana(Player& player)
{
    if (FindCordana(player))
        return;
    auto* actor = KhadgarTask::PublishTowerActor(player, Cordana, EncounterPosition, 0, Lifetime, Quest);
    if (!actor)
        return;
    actor->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
    actor->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
}

class at_talador_cooking_the_books final : public AreaTriggerScript
{
public:
    at_talador_cooking_the_books() : AreaTriggerScript("at_talador_cooking_the_books") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* trigger, bool enter) override
    {
        if (!enter || (trigger->ID != ArrivalTrigger && trigger->ID != TowerTrigger) || !OnAssignment(*player) ||
            !player->IsInAreaTriggerRadius(trigger))
            return false;
        if (!Has(*player, TravelCredit))
            player->KilledMonsterCredit(TravelCredit);
        if (trigger->ID == TowerTrigger && Has(*player, TravelCredit))
            MeetCordana(*player);
        return true;
    }
};

struct npc_talador_library_cordana final : ScriptedAI
{
    explicit npc_talador_library_cordana(Creature* actor) : ScriptedAI(actor) { }

    bool CanAIAttack(Unit const* target) const override
    {
        auto* owner = Owner(*me);
        return _fighting && owner && OnAssignment(*owner) && target && target->GetCharmerOrOwnerPlayerOrPlayerItself() == owner;
    }

    void SetGUID(ObjectGuid const& guid, int32 action) override
    {
        if (action != HandOverBooks || _fighting || _retreating)
            return;
        auto* player = Owner(*me);
        if (!player || player->GetGUID() != guid || !CanTalk(*player, *me))
            return;

        for (auto const& position : BookPositions)
        {
            auto* book = KhadgarTask::PublishTowerActor(*player, Tome, position, 0, Lifetime, Quest);
            if (!book)
            {
                RemoveBooks();
                TC_LOG_WARN("quest", "Cooking the Books could not publish all five tomes for player %u", player->GetGUIDLow());
                return;
            }
            book->setFaction(me->GetCreatureTemplate()->faction);
            book->SetMaxHealth(std::max<uint64>(1, me->GetMaxHealth() / 12));
            book->SetHealth(book->GetMaxHealth());
            book->CastSpell(book, TomeVisual, true);
            _books.push_back(book->GetGUID());
        }

        if (!Has(*player, DeliveryCredit))
            player->KilledMonsterCredit(DeliveryCredit);
        if (!Has(*player, DeliveryCredit))
        {
            RemoveBooks();
            return;
        }

        _fighting = true;
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->setFaction(14);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        for (auto const& bookGuid : _books)
        {
            auto* book = me->GetMap()->GetCreature(bookGuid);
            if (!book)
                continue;
            book->setFaction(me->getFaction());
            book->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
        }
        me->SetReactState(REACT_AGGRESSIVE);
        AttackStart(player);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*type*/) override
    {
        if (!CanAIAttack(attacker) || !BooksDefeated())
        {
            damage = 0;
            return;
        }
        if (me->HealthBelowPctDamaged(10, damage) || damage >= me->GetHealth())
        {
            damage = 0;
            _fighting = false;
            _retreating = true;
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            me->SetReactState(REACT_PASSIVE);
            me->AttackStop();
            me->InterruptNonMeleeSpells(false);
            me->GetMotionMaster()->MoveIdle();
        }
    }

    uint32 GetData(uint32 type) const override
    {
        return type == Retreat && _retreating && !_escaped;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_fighting && !_retreating)
            return;
        auto* player = Owner(*me);
        if (!player || (_fighting && !OnAssignment(*player)) ||
            (!Has(*player, Cordana) && (!OnAssignment(*player) || player->GetExactDist(me) > 30.f)))
        {
            RemoveBooks();
            me->DespawnOrUnsummon();
            return;
        }

        if (_retreating)
        {
            if (!_escaped)
                AdvanceRetreat(*player, diff);
            return;
        }

        if (_books.size() != BookPositions.size() || std::any_of(_books.begin(), _books.end(), [&](ObjectGuid const& guid) {
            return !me->GetMap()->GetCreature(guid) && !_defeatedBooks.count(guid);
        }))
        {
            TC_LOG_WARN("quest", "Cooking the Books lost a tome before its death for player %u", player->GetGUIDLow());
            RemoveBooks();
            me->DespawnOrUnsummon();
            return;
        }
        if (!UpdateVictim())
            return;
        if (_attackTimer <= diff)
        {
            uint32 const spell = BooksDefeated() ? (_useBlades ? FelBlades : ShadowStrike) : SiphonEssence;
            me->CastSpell(me->getVictim(), spell, false);
            _useBlades = !_useBlades;
            _attackTimer = 6000;
        }
        else
            _attackTimer -= diff;
        DoMeleeAttackIfReady();
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == POINT_MOTION_TYPE && point == EscapePoint && _escaped && me->GetExactDist(&ExitPosition) < 2.f)
            me->DespawnOrUnsummon();
    }

    void EnterEvadeMode() override
    {
        if (_escaped || _retreating)
            return;
        if (_fighting)
        {
            RemoveBooks();
            me->DespawnOrUnsummon();
        }
    }

    void TomeDefeated(ObjectGuid const& guid)
    {
        if (_fighting && std::find(_books.begin(), _books.end(), guid) != _books.end())
            _defeatedBooks.insert(guid);
    }

private:
    bool BooksDefeated() const
    {
        return _defeatedBooks.size() == BookPositions.size();
    }

    void RemoveBooks()
    {
        for (auto const& guid : _books)
            if (auto* book = me->GetMap()->GetCreature(guid))
                book->DespawnOrUnsummon();
        _books.clear();
        _defeatedBooks.clear();
    }

    void AdvanceRetreat(Player& player, uint32 diff)
    {
        if (Has(player, Cordana))
        {
            _escaped = true;
            RemoveBooks();
            me->CastSpell(me, PortalVisual, true);
            me->GetMotionMaster()->MovePoint(EscapePoint, ExitPosition);
            me->DespawnOrUnsummon(8000);
            return;
        }
        if (_retreatTimer > diff)
        {
            _retreatTimer -= diff;
            return;
        }
        if (!_castsLeft)
        {
            TC_LOG_WARN("quest", "Cooking the Books Felblind did not acknowledge player %u", player.GetGUIDLow());
            RemoveBooks();
            me->DespawnOrUnsummon();
            return;
        }
        --_castsLeft;
        _retreatTimer = 1000;
        me->CastSpell(me, Felblind, true);
    }

    GuidVector _books;
    GuidSet _defeatedBooks;
    uint32 _attackTimer = 4000;
    uint32 _retreatTimer = 0;
    uint8 _castsLeft = 4;
    bool _fighting = false;
    bool _retreating = false;
    bool _escaped = false;
    bool _useBlades = false;
};

struct npc_talador_library_tome final : ScriptedAI
{
    explicit npc_talador_library_tome(Creature* actor) : ScriptedAI(actor) { }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*type*/) override
    {
        auto* owner = Owner(*me);
        if (!owner || !OnAssignment(*owner) || !attacker || attacker->GetCharmerOrOwnerPlayerOrPlayerItself() != owner)
            damage = 0;
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (auto* owner = Owner(*me))
            if (auto* actor = FindCordana(*owner))
                if (auto* ai = CAST_AI(npc_talador_library_cordana, actor->AI()))
                    ai->TomeDefeated(me->GetGUID());
    }
};

class npc_talador_cordana_library final : public CreatureScript
{
public:
    npc_talador_cordana_library() : CreatureScript("npc_talador_cordana_library") { }

    CreatureAI* GetAI(Creature* actor) const override { return new npc_talador_library_cordana(actor); }

    bool OnGossipHello(Player* player, Creature* actor) override
    {
        if (!CanTalk(*player, *actor))
            return false;
        player->PlayerTalkClass->ClearMenus();
        player->PlayerTalkClass->GetGossipMenu().SetMenuId(0);
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, Has(*player, DeliveryCredit) ? "Confront Cordana." : "Give Cordana the books.",
            GOSSIP_SENDER_MAIN, HandOverBooks);
        player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, actor->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* actor, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != HandOverBooks || !CanTalk(*player, *actor))
            return false;
        player->CLOSE_GOSSIP_MENU();
        actor->AI()->SetGUID(player->GetGUID(), HandOverBooks);
        return true;
    }
};

class spell_talador_cordana_felblind final : public SpellScript
{
    PrepareSpellScript(spell_talador_cordana_felblind);

    void SelectOwner(std::list<WorldObject*>& targets)
    {
        auto* cordana = GetCaster()->ToCreature();
        auto* owner = cordana ? Owner(*cordana) : nullptr;
        if (!owner || !CanReceiveConfrontation(*owner, cordana))
        {
            targets.clear();
            return;
        }
        targets.remove_if([owner](WorldObject const* target) { return target != owner; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_talador_cordana_felblind::SelectOwner, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_talador_cordana_felblind::SelectOwner, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};
}

void AddSC_talador_cooking_the_books()
{
    new at_talador_cooking_the_books();
    new npc_talador_cordana_library();
    RegisterCreatureAI(npc_talador_library_tome);
    RegisterSpellScript(spell_talador_cordana_felblind);
}
}
