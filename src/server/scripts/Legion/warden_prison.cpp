#include "ScriptedEscortAI.h"
#include "CreatureTextMgr.h"
#include "Group.h"
#include "MapManager.h"
#include "PathGenerator.h"
#include "SmartAI.h"
#include "ScriptMgr.h"
#include "GameObjectAI.h"
#include "QuestData.h"
#include "QuestObjectScope.h"
#include "TemporarySummon.h"
#include "WardensBreakingOut.h"

namespace
{
constexpr uint32 FelInfusion = 38689;
constexpr uint32 SoulFragment = 89297;
constexpr uint32 FelEnergyBar = 133508;
constexpr uint32 RestoreFelEnergy = 133509;
constexpr uint32 CreditSoulFragment = 133511;
constexpr uint32 WardensPrisonMap = 1468;
constexpr uint32 WardensPrisonZone = 7814;
constexpr uint32 StopGuldan = 38723;
constexpr uint32 BetrayerScene = 1016;
constexpr uint32 BetrayerSceneSpell = 187864;
constexpr uint32 EnterChamberCredit = 99303;
constexpr uint32 ChamberArea = 7819;
constexpr uint32 Crusher = 97632;
constexpr uint32 Sledge = 92990;
constexpr uint32 CrusherSpawn = 366536;
constexpr uint32 SledgeSpawn = 366539;
constexpr uint32 ChamberVictory = 106241;
Position const ChamberEntrance{4084.27f, -298.11f, -282.07f, 3.118031f};
constexpr uint32 BreakingOut = WardensBreakingOut::QuestId;
constexpr uint32 WardensCells = 7873;
constexpr uint32 PrisonAwakening = 191649;
constexpr uint32 PrisonAwakeningReceipt = 40422;
constexpr uint32 MaievCellsSpawn = 366418;
constexpr uint64 PrisonLever = 131125;
constexpr int32 StartPrisonerRoute = 38672;
constexpr uint32 RiseOfTheIllidari = 38690;
constexpr uint32 IllidariWard = 7872;
constexpr uint32 WardenCell = 244588;
constexpr uint32 OpenWardenCell = 193119;
constexpr uint32 FreedIllidari = 96762;
constexpr std::array<uint64, 8> WardenCells{131064, 131067, 131069, 131081, 131089, 131101, 131105, 131122};
constexpr std::array<uint32, 8> FreedActors{97614, 97622, 97618, 97616, 97615, 97620, 97617, 97619};

bool NeedsBetrayerChamber(Player const* player)
{
    return player && player->IsInWorld() && player->IsAlive() && player->getClass() == CLASS_DEMON_HUNTER &&
        player->GetMapId() == WardensPrisonMap && player->GetZoneId() == WardensPrisonZone &&
        player->GetQuestStatus(StopGuldan) == QUEST_STATUS_INCOMPLETE && !player->GetQuestObjectiveData(StopGuldan, EnterChamberCredit);
}

void ConfirmBetrayerChamberArrival(Player* player, uint8 remaining)
{
    if (!NeedsBetrayerChamber(player))
        return;

    if (!player->HasPendingTeleport())
    {
        if (player->GetExactDist(&ChamberEntrance) < 6.0f)
            player->KilledMonsterCredit(EnterChamberCredit);
        return;
    }

    if (remaining)
        player->AddQuestDelayedEvent(StopGuldan, 250, [player, remaining] { ConfirmBetrayerChamberArrival(player, remaining - 1); });
}

void CreditBetrayerChamber(Player* player, Creature* source)
{
    if (!player || !player->IsInWorld() || !player->IsAlive() || player->getClass() != CLASS_DEMON_HUNTER ||
        player->GetMap() != source->GetMap() || player->GetAreaId() != ChamberArea || !player->InSamePhase(source) ||
        !player->IsAtGroupRewardDistance(source))
        return;

    bool credited = false;
    for (uint32 id : {StopGuldan, 40253u})
    {
        if (player->GetQuestStatus(id) != QUEST_STATUS_INCOMPLETE || !player->GetQuestObjectiveData(id, EnterChamberCredit) ||
            player->GetQuestObjectiveData(id, ChamberVictory))
            continue;

        Quest const* quest = sQuestDataStore->GetQuestTemplate(id);
        if (!quest || (player->GetGroup() && player->GetGroup()->isRaidGroup() && !quest->IsAllowedInRaid(source->GetMap()->GetDifficultyID())))
            continue;

        for (auto const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID == ChamberVictory && objective.Amount == 1)
            {
                player->SetQuestObjectiveData(quest, &objective, 1);
                player->SendQuestUpdateAddCredit(quest, ObjectGuid::Empty, objective, 1);
                if (player->CanCompleteQuest(id))
                    player->CompleteQuest(id);
                credited = true;
                break;
            }
    }

    if (credited)
    {
        source->CastSpell(player, 210461, true); // Taking Power
        player->CastSpell(player, 195327, true); // Vengeful Retreat
    }
}

void CreditBetrayerGroup(Player* player, Creature* source)
{
    if (!player)
        return;

    if (Group* group = player->GetGroup())
        for (GroupReference* member = group->GetFirstMember(); member; member = member->next())
            CreditBetrayerChamber(member->getSource(), source);
    else
        CreditBetrayerChamber(player, source);
}

bool CanFreeIllidari(Player const& player, GameObject const& cell)
{
    return player.IsInWorld() && player.GetMapId() == WardensPrisonMap && player.GetAreaId() == IllidariWard &&
        player.getClass() == CLASS_DEMON_HUNTER && (player.IsAlive() || !player.GetCorpse()) &&
        player.GetQuestStatus(RiseOfTheIllidari) == QUEST_STATUS_INCOMPLETE && player.InSamePhase(&cell);
}

class spell_warden_prison_open_cell : public SpellScript
{
    PrepareSpellScript(spell_warden_prison_open_cell);

    void FreePrisoner(SpellEffIndex effect)
    {
        auto target = GetHitUnit();
        auto opener = target ? target->ToPlayer() : nullptr;
        if (!opener || opener != GetCaster() || opener->GetMapId() != WardensPrisonMap)
            return;

        PreventHitDefaultEffect(effect);
        int32 const receipt = GetEffectValue();
        if (receipt <= 0 || size_t(receipt) > WardenCells.size())
            return;

        size_t const index = size_t(receipt - 1);
        auto cell = opener->GetMap()->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(WardensPrisonMap, WardenCell, WardenCells[index]));
        if (!cell || !cell->isSpawned() || !CanFreeIllidari(*opener, *cell) || !opener->IsAlive() ||
            !opener->IsWithinDistInMap(cell, cell->GetInteractionDistance()) || !opener->IsWithinLOSInMap(cell))
            return;

        auto credit = [cell, index](Player* player)
        {
            if (!player || !CanFreeIllidari(*player, *cell) || !player->IsAtGroupRewardDistance(cell))
                return;

            auto status = player->getQuestStatus(RiseOfTheIllidari);
            uint32 const bit = 1u << index;
            if (!status || (status->SavedScriptData & bit))
                return;

            int32 const previous = player->GetQuestObjectiveData(RiseOfTheIllidari, FreedIllidari);
            status->SavedScriptData |= bit;
            player->KilledMonsterCredit(FreedActors[index]);
            player->KilledMonsterCredit(FreedIllidari);
            if (player->GetQuestObjectiveData(RiseOfTheIllidari, FreedIllidari) == previous && player->getQuestStatus(RiseOfTheIllidari) == status)
                status->SavedScriptData &= ~bit;
        };

        if (Group* group = opener->GetGroup())
        {
            for (GroupReference* member = group->GetFirstMember(); member; member = member->next())
                credit(member->getSource());
        }
        else
            credit(opener);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_warden_prison_open_cell::FreePrisoner, EFFECT_1, SPELL_EFFECT_KILL_CREDIT2);
    }
};

class spell_breaking_out_complete : public SpellScript
{
    PrepareSpellScript(spell_breaking_out_complete);

    SpellCastResult CheckMilestones()
    {
        auto player = GetCaster()->ToPlayer();
        return player && player->GetMapId() == WardensPrisonMap && WardensBreakingOut::HasAllMilestones(*player) ?
            SPELL_CAST_OK : SPELL_FAILED_DONT_REPORT;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_breaking_out_complete::CheckMilestones);
    }
};

struct PrisonerRoute
{
    uint32 Cell;
    uint64 CellSpawn;
    uint32 Freed;
    uint32 Escort;
    uint64 RackSpawn;
    uint32 Armed;
    uint32 Reunited;
    Position Start;
    Position Rendezvous;
};

std::array<PrisonerRoute, 2> const PrisonerRoutes{{
    {103655, 366425, 92849, 99632, 131118, 112277, 112287, {4309.16f, -589.73f, -281.40f, 6.09f}, {4324.5f, -582.7f, -281.92f, 0.0f}},
    {103658, 366424, 92848, 99631, 131119, 112276, 99326, {4341.70f, -589.69f, -281.40f, 3.26f}, {4329.7f, -582.7f, -281.92f, 0.0f}}
}};

bool IsBreakingOut(Player& player)
{
    if (player.GetMapId() != WardensPrisonMap || player.GetAreaId() != WardensCells ||
        player.getClass() != CLASS_DEMON_HUNTER || !player.IsAlive() || player.HasPendingTeleport())
        return false;

    // Older saves could mark the quest complete as soon as the cells opened.
    if (player.GetQuestStatus(BreakingOut) == QUEST_STATUS_COMPLETE && !WardensBreakingOut::HasAllMilestones(player))
        player.IncompleteQuest(BreakingOut);
    return player.GetQuestStatus(BreakingOut) == QUEST_STATUS_INCOMPLETE;
}

struct npc_breaking_out_escort : SmartAI
{
    explicit npc_breaking_out_escort(Creature* creature) : SmartAI(creature) { }

    void DoAction(int32 action) override
    {
        SmartAI::DoAction(action);
        if (action != StartPrisonerRoute || _route)
            return;

        auto route = std::find_if(PrisonerRoutes.begin(), PrisonerRoutes.end(), [this](PrisonerRoute const& candidate)
        {
            return candidate.Escort == me->GetEntry();
        });
        Player* owner = GetOwner();
        if (route == PrisonerRoutes.end() || !owner)
            return;

        _route = &*route;
        me->SetReactState(REACT_PASSIVE);
        me->SetWalk(false);
        if (owner->GetQuestObjectiveData(BreakingOut, _route->Armed))
            Rendezvous();
        else if (GameObject* rack = FindObject(_route->RackSpawn); rack && rack->isSpawned())
        {
            me->SetVirtualItem(0, 0);
            me->SetVirtualItem(1, 0);
            me->SetVirtualItem(2, 0);
            Position approach = rack->GetPosition();
            approach.m_positionZ = me->GetHeight(approach.GetPositionX(), approach.GetPositionY(), approach.GetPositionZ());
            if (approach.GetPositionZ() > INVALID_HEIGHT)
                MoveTo(1, approach);
        }
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        SmartAI::MovementInform(type, point);
        Player* owner = GetOwner();
        if (!_route || !owner || type != POINT_MOTION_TYPE)
            return;

        if (point == 1)
        {
            GameObject* rack = FindObject(_route->RackSpawn);
            if (!rack || !rack->isSpawned() || !me->IsWithinDistInMap(rack, INTERACTION_DISTANCE))
                return;

            me->HandleEmoteCommand(EMOTE_ONESHOT_LOOT);
            owner->KilledMonsterCredit(_route->Armed);
            if (owner->GetQuestObjectiveData(BreakingOut, _route->Armed))
                Rendezvous();
        }
        else if (point == 2 && owner->GetQuestObjectiveData(BreakingOut, _route->Armed) &&
            me->GetExactDist(&_route->Rendezvous) < 2.0f)
        {
            if (GameObject const* lever = FindObject(PrisonLever); lever && me->IsWithinDistInMap(lever, 12.0f))
                owner->KilledMonsterCredit(_route->Reunited);
        }
    }

private:
    Player* GetOwner() const
    {
        auto summon = me->ToTempSummon();
        auto owner = summon && summon->GetSummoner() ? summon->GetSummoner()->ToPlayer() : nullptr;
        if (!owner || !IsBreakingOut(*owner) || !owner->IsWithinDistInMap(me, 32.0f) || me->IsQuestObjectExpired() ||
            !me->CanTargetQuestObject(owner))
            return nullptr;
        return owner;
    }

    GameObject* FindObject(uint64 spawn) const
    {
        auto placement = sObjectMgr->GetGOData(spawn);
        return placement ? me->GetMap()->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(WardensPrisonMap, placement->id, spawn)) : nullptr;
    }

    void Rendezvous() const
    {
        me->LoadEquipment(1, true);
        MoveTo(2, _route->Rendezvous);
    }

    void MoveTo(uint32 point, Position const& destination) const
    {
        PathGenerator path(me);
        path.SetPathLengthLimit(60.0f);
        if (path.CalculatePath(destination) && (path.GetPathType() & PATHFIND_NORMAL))
            me->GetMotionMaster()->MovePoint(point, destination);
        else
            TC_LOG_WARN("scripts", "Breaking Out: no walkable route for prisoner %u to point %u", me->GetEntry(), point);
    }

    PrisonerRoute const* _route = nullptr;
};

class spell_warden_prison_fel_energy : public AuraScript
{
    PrepareAuraScript(spell_warden_prison_fel_energy);

    void RestoreProgress(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer(); player && player->GetMapId() == WardensPrisonMap && player->IsActiveQuest(FelInfusion))
            player->SetPower(POWER_ALTERNATE, player->GetQuestObjectiveData(FelInfusion, SoulFragment));
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_warden_prison_fel_energy::RestoreProgress, EFFECT_0,
            SPELL_AURA_ENABLE_ALT_POWER, AURA_EFFECT_HANDLE_REAL);
    }
};
}

class go_q38690 : public GameObjectScript
{
public:
    go_q38690() : GameObjectScript("go_q38690") { }

    struct go_q38690AI : public GameObjectAI
    {
        go_q38690AI(GameObject* go) : GameObjectAI(go)
        {

        }

        bool GossipUse(Player* player) override
        {
            if (!player || go->GetMapId() != WardensPrisonMap || go->GetEntry() != WardenCell || !go->isSpawned() ||
                go->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) ||
                !CanFreeIllidari(*player, *go) || !player->IsAlive() || !player->canSeeOrDetect(go) ||
                !player->IsWithinDistInMap(go, go->GetInteractionDistance()) || !player->IsWithinLOSInMap(go))
                return true;

            auto cell = std::find(WardenCells.begin(), WardenCells.end(), go->GetDBTableGUIDLow());
            auto status = player->getQuestStatus(RiseOfTheIllidari);
            if (cell == WardenCells.end() || !status)
                return true;

            size_t const index = cell - WardenCells.begin();
            if (!(status->SavedScriptData & (1u << index)))
                player->CastCustomSpell(OpenWardenCell, SPELLVALUE_BASE_POINT1, int32(index + 1), player);
            return true;
        }
    };

    GameObjectAI* GetAI(GameObject* go) const override
    {
        return new go_q38690AI(go);
    }
};

//! 92782 92776
class npc_q38689 : public CreatureScript
{
public:
    npc_q38689() : CreatureScript("npc_q38689") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_q38689AI(creature);
    }

    struct npc_q38689AI : public ScriptedAI
    {

        npc_q38689AI(Creature* creature) : ScriptedAI(creature)
        {
            creature->SetCorpseDelay(30);
            creature->SetRespawnDelay(15);
        }
        
        EventMap events;

        void Reset() override
        {
            events.Reset();
            if (me->getVictim() || me->IsInEvadeMode())
                return;

            std::list<Unit*> list;
            me->GetAttackableUnitListInRange(list, 70.0f);
            for (auto enemy : list)
            {
                if (enemy->ToPlayer())
                    continue;
                me->AI()->AttackStart(enemy);
                break;
            }
        }
        
        void EnterCombat(Unit* who) override
        {
            if (me->GetEntry() == 92782)
                events.RescheduleEvent(EVENT_1, 15000); // 200992
            if (me->GetEntry() == 92776)
            {
                if (urand(0, 1) == 1)
                    Talk(urand(0, 10));
                events.RescheduleEvent(EVENT_2, 14000); // 200930
                events.RescheduleEvent(EVENT_3, 20000); // 200963
            }
        }

        void JustDied(Unit* killer) override
        {
            if (me->GetMapId() != WardensPrisonMap || me->GetZoneId() != WardensPrisonZone || !me->IsDamageEnoughForLootingAndReward())
                return;

            Player* credited = me->GetLootRecipient();
            if (!credited && killer)
                credited = killer->GetCharmerOrOwnerPlayerOrPlayerItself();
            if (!credited)
                return;

            auto reward = [this](Player* player)
            {
                if (!player || !player->CanContact() || !player->IsAlive() || player->getClass() != CLASS_DEMON_HUNTER ||
                    !player->IsAtGroupRewardDistance(me) || !player->InSamePhase(me))
                    return;

                uint8 const fragments = urand(2, 10);
                for (uint8 i = 0; i < fragments && player->GetQuestStatus(FelInfusion) == QUEST_STATUS_INCOMPLETE; ++i)
                {
                    int32 const before = player->GetQuestObjectiveData(FelInfusion, SoulFragment);
                    player->CastSpell(player, CreditSoulFragment, true);
                    if (player->GetQuestObjectiveData(FelInfusion, SoulFragment) <= before)
                        break;
                    if (player->HasAura(FelEnergyBar))
                        player->CastSpell(player, RestoreFelEnergy, true);
                }
            };

            if (Group* group = credited->GetGroup())
            {
                for (GroupReference* member = group->GetFirstMember(); member; member = member->next())
                    reward(member->getSource());
            }
            else
                reward(credited);
        }
        
        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
                return;

            events.Update(diff);
            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_1:
                        DoCast(200992);
                        events.RescheduleEvent(EVENT_1, 15000); // 200992
                        break;
                    case EVENT_2:
                        DoCast(200930);
                        events.RescheduleEvent(EVENT_2, 14000); // 200930
                        break;
                    case EVENT_3:
                        DoCast(200963);
                        events.RescheduleEvent(EVENT_3, 20000); // 200963
                        break;
                }
            }
            DoMeleeAttackIfReady();
        }

    };
};

//! 187864
class spell_q38723 : public SpellScriptLoader
{
public:
    spell_q38723() : SpellScriptLoader("spell_q38723") { }

    class spell_q38723_AuraScript : public AuraScript
    {
        PrepareAuraScript(spell_q38723_AuraScript);

        std::shared_ptr<QuestCancellationReceipt const> attempt;

        void OnApply(AuraEffect const*, AuraEffectHandleModes)
        {
            Player* player = GetTarget()->ToPlayer();
            if (NeedsBetrayerChamber(player))
                attempt = player->GetQuestCancellationReceipt(StopGuldan);
        }

        void OnRemove(AuraEffect const*, AuraEffectHandleModes)
        {
            Player* player = GetTarget()->ToPlayer();
            if (!NeedsBetrayerChamber(player) || !attempt || attempt->load(std::memory_order_acquire) ||
                player->GetQuestCancellationReceipt(StopGuldan) != attempt || player->HasPendingTeleport() ||
                !player->HasSceneStatus(BetrayerScene, SCENE_COMPLETE))
                return;

            if (player->TeleportTo(WardensPrisonMap, &ChamberEntrance))
                player->AddQuestDelayedEvent(StopGuldan, 250, [player] { ConfirmBetrayerChamberArrival(player, 39); });
        }

        void Register() override
        {
            OnEffectApply += AuraEffectApplyFn(spell_q38723_AuraScript::OnApply, EFFECT_0, SPELL_AURA_ACTIVATE_SCENE, AURA_EFFECT_HANDLE_REAL);
            OnEffectRemove += AuraEffectRemoveFn(spell_q38723_AuraScript::OnRemove, EFFECT_0, SPELL_AURA_ACTIVATE_SCENE, AURA_EFFECT_HANDLE_REAL);
        }
    };

    AuraScript* GetAuraScript() const override
    {
        return new spell_q38723_AuraScript();
    }
};

//! 92990, 97632
class npc_q38723 : public CreatureScript
{
public:
    npc_q38723() : CreatureScript("npc_q38723") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_q38723AI(creature);
    }

    struct npc_q38723AI : public ScriptedAI
    {

        npc_q38723AI(Creature* creature) : ScriptedAI(creature)
        {
            creature->SetCorpseDelay(30);
            creature->SetRespawnDelay(15);
        }

        EventMap events;
        void Reset() override
        {
            events.Reset();
            
            if (me->getVictim() || me->IsInEvadeMode())
                return;

            std::list<Unit*> list;
            me->GetAttackableUnitListInRange(list, 70.0f);
            for (auto enemy : list)
            {
                if (enemy->ToPlayer())
                    continue;
                me->AI()->AttackStart(enemy);
                break;
            }
        }
        
        void EnterCombat(Unit* who) override
        {
            if (me->GetEntry() == 92990)
            {
                events.RescheduleEvent(EVENT_1, 20000); // 199602
                events.RescheduleEvent(EVENT_4, 5000);
            }
            if (me->GetEntry() == 97632)
                events.RescheduleEvent(EVENT_2, 16000); // 199645
            events.RescheduleEvent(EVENT_3, 42000); // 199556
        }

        void DamageTakenAfterScaling(Unit*, uint32& damage, DamageEffectType) override
        {
            Creature* partner = GetOtherAdd();
            if (!partner || !partner->IsAlive() || damage >= me->GetHealth())
                return;

            double const remaining = double(me->GetHealth() - damage) / me->GetMaxHealth();
            uint64 const health = std::max<uint64>(1, uint64(remaining * partner->GetMaxHealth()));
            partner->SetHealth(std::min(health, partner->GetHealth()));
        }

        void JustDied(Unit* killer) override
        {
            Creature* partner = GetOtherAdd();
            if (!partner || !killer)
                return;

            if (partner->IsAlive())
            {
                // Finish the linked actor only after the first native death.
                // Only the second death can run the encounter reward.
                if (killer != me && killer != partner)
                    killer->Kill(partner, false);
                return;
            }

            CreditBetrayerGroup(killer->GetCharmerOrOwnerPlayerOrPlayerItself(), me);
            CreditBetrayerGroup(me->GetLootRecipient(), me);
            CreditBetrayerGroup(partner->GetLootRecipient(), me);

            // The authored Kayn and Altruis also fight the pair and can finish it.
            if (Creature* ally = killer->ToCreature(); ally &&
                ((ally->GetEntry() == 92984 && ally->GetDBTableGUIDLow() == 366537) ||
                 (ally->GetEntry() == 92985 && ally->GetDBTableGUIDLow() == 366538)))
            {
                std::list<Player*> players;
                me->GetPlayerListInGrid(players, 74.0f);
                for (Player* player : players)
                    CreditBetrayerChamber(player, me);
            }
        }
        
        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
                return;

            events.Update(diff);
            
            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_1:
                        DoCast(199602);
                        events.RescheduleEvent(EVENT_1, 20000); // 199602
                        break;
                    case EVENT_2:
                        DoCast(199645);
                        events.RescheduleEvent(EVENT_2, 16000); // 199645
                        break;
                    case EVENT_3:
                        DoCast(199556);
                        events.RescheduleEvent(EVENT_3, 42000); // 199556
                        break;
                    case EVENT_4:
                    {
                        std::list<Player*> playerList;
                        me->GetPlayerListInGrid(playerList, 30.0f);
                        for (auto plr : playerList)
                        {
                            Conversation* conversation = new Conversation;
                            if (!conversation->CreateConversation(sObjectMgr->GetGenerator<HighGuid::Conversation>()->Generate(), 528, plr, NULL, *plr))
                                delete conversation;
                        }
                        events.RescheduleEvent(EVENT_5, 5000);
                    }
                    break;
                    case EVENT_5:
                    {
                        std::list<Player*> playerList;
                        me->GetPlayerListInGrid(playerList, 30.0f);
                        for (auto plr : playerList)
                        {
                            Conversation* conversation = new Conversation;
                            if (!conversation->CreateConversation(sObjectMgr->GetGenerator<HighGuid::Conversation>()->Generate(), 529, plr, NULL, *plr))
                                delete conversation;
                        }
                        events.RescheduleEvent(EVENT_6, 5000);
                    }
                    break;
                    case EVENT_6:
                    {
                        std::list<Player*> playerList;
                        me->GetPlayerListInGrid(playerList, 30.0f);
                        for (auto plr : playerList)
                        {
                            Conversation* conversation = new Conversation;
                            if (!conversation->CreateConversation(sObjectMgr->GetGenerator<HighGuid::Conversation>()->Generate(), 530, plr, NULL, *plr))
                                delete conversation;
                        }
                        events.RescheduleEvent(EVENT_6, 5000);
                    }
                    break;
                }
            }
            DoMeleeAttackIfReady();
        }
        
        Creature* GetOtherAdd()
        {
            if (me->GetMapId() != WardensPrisonMap)
                return nullptr;

            bool const crusher = me->GetEntry() == Crusher && me->GetDBTableGUIDLow() == CrusherSpawn;
            if (!crusher && (me->GetEntry() != Sledge || me->GetDBTableGUIDLow() != SledgeSpawn))
                return nullptr;

            auto const guid = ObjectGuid::Create<HighGuid::Creature>(WardensPrisonMap,
                crusher ? Sledge : Crusher, crusher ? SledgeSpawn : CrusherSpawn);
            Creature* partner = me->GetMap()->GetCreature(guid);
            return partner && partner->IsInWorld() && me->InSamePhase(partner) && me->IsWithinDistInMap(partner, 100.0f)
                ? partner : nullptr;
        }

    };
};

/*
[1] byte70: False
[1] [0] Waypoint: X: 4436.342 Y: -285.1404 Z: -245.9517
[1] [1] Waypoint: X: 4436.776 Y: -284.2395 Z: -245.9517
[1] [2] Waypoint: X: 4446.447 Y: -295.8958 Z: -235.3393
[1] [3] Waypoint: X: 4456.686 Y: -311.0035 Z: -207.6675
[1] [4] Waypoint: X: 4460.651 Y: -321.5399 Z: -187.7354
[1] [5] Waypoint: X: 4454.374 Y: -328.5417 Z: -165.5679
[1] [6] Waypoint: X: 4447.924 Y: -327.4219 Z: -153.9652
[1] [7] Waypoint: X: 4448.483 Y: -319.5451 Z: -144.8872
[1] [8] Waypoint: X: 4454.757 Y: -318.3906 Z: -127.1212
[1] [9] Waypoint: X: 4455.591 Y: -325.2778 Z: -107.7209
[1] [10] Waypoint: X: 4449.187 Y: -328.9375 Z: -85.20784
[1] [11] Waypoint: X: 4444.792 Y: -325.2083 Z: -66.88081
[1] [12] Waypoint: X: 4446.588 Y: -317.9913 Z: -27.77394
[1] [13] Waypoint: X: 4451.853 Y: -316.2778 Z: -6.795706
[1] [14] Waypoint: X: 4454.854 Y: -320.9028 Z: 38.56396
[1] [15] Waypoint: X: 4454.283 Y: -324.1094 Z: 68.72004
[1] [16] Waypoint: X: 4451.352 Y: -326.1875 Z: 91.97843
[1] [17] Waypoint: X: 4451.143 Y: -327.8229 Z: 136.2271
[1] [18] Waypoint: X: 4451.238 Y: -351.0729 Z: 129.3609
[1] [19] Waypoint: X: 4451.238 Y: -351.0729 Z: 129.3609
[1] RecID: 4372
[1] InitialRawFacing: 1.121713
*/
class npc_q39682 : public CreatureScript
{
public:
    npc_q39682() : CreatureScript("npc_q39682") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_q39682AI(creature);
    }

    struct npc_q39682AI : public npc_escortAI
    {
        npc_q39682AI(Creature* creature) : npc_escortAI(creature), PlayerOn(false)
        {
        }

        bool PlayerOn;
        void Reset() override
        {
            PlayerOn = false;
        }

        void OnCharmed(bool /*apply*/) override
        {
        }


        void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
        {
            if (!apply || who->GetTypeId() != TYPEID_PLAYER)
                return;

            PlayerOn = true;
            Start(false, true, who->GetGUID());
        }

        void WaypointReached(uint32 i) override
        {
            switch (i)
            {
                case 20:    // for NPC_BASTIA_2
                    if (Player* player = GetPlayerForEscort())
                    {
                        WorldLocation loc;
                        loc.m_mapId = 1468;
                        loc.m_positionX = 4450.89f;
                        loc.m_positionY = -431.51f;
                        loc.m_positionZ = 119.26f;
                        loc.SetOrientation(player->GetOrientation());
                        player->SetHomebind(loc, 7866);
                        player->SendBindPointUpdate();

                        player->KilledMonsterCredit(96659);
                        SetEscortPaused(true);
                        player->ExitVehicle();
                    }
                    break;
            }
        }

        void UpdateAI(uint32 diff) override
        {
            npc_escortAI::UpdateAI(diff);

            if (PlayerOn)
            {
                if (Player* player = GetPlayerForEscort())
                    player->SetClientControl(me, false);
                PlayerOn = false;
            }
        }
    };
};

//Q: 39685
class npc_q39685 : public CreatureScript
{
public:
    npc_q39685() : CreatureScript("npc_q39685") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_q39685AI(creature);
    }

    enum data
    {
        SPELL_ID = 0,
        SPELL_AURA = 195189,
    };
    struct npc_q39685AI : public ScriptedAI
    {
        npc_q39685AI(Creature* creature) : ScriptedAI(creature), cooldown(0)
        {
        }

        uint32 cooldown;

        void Reset() override
        {
            cooldown = 0;
            me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
            me->SetUInt32Value(UNIT_FIELD_MOUNT_DISPLAY_ID, 51861);
            me->RemoveAurasDueToSpell(SPELL_AURA);
            me->CastSpell(me, SPELL_AURA, true);
            //me->AddAura(SPELL_AURA, me);
            
        }

        void OnSpellClick(Unit* Clicker) override
        {
            Player* player = Clicker ? Clicker->ToPlayer() : nullptr;
            if (!player || cooldown)
                return;

            player->KilledMonsterCredit(me->GetEntry());
            //Clicker->CastSpell(me, SPELL_ID, false);
                

            cooldown = 5000;
            me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        }

        void EnterCombat(Unit* /*who*/) override
        {
            return;
        }

        void UpdateAI(uint32 diff) override
        {
            if (cooldown)
            {
                if (cooldown <= diff)
                {
                    me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                    cooldown = 0;
                }
                else
                    cooldown -= diff;
            }
        }
    };
};

//! 96682
class npc_q39683 : public CreatureScript
{
public:
    npc_q39683() : CreatureScript("npc_q39683") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_q39683AI(creature);
    }

    //! Scripted_NoMovementAI HACK!
    struct npc_q39683AI : public ScriptedAI
    {
        EventMap events;
        ObjectGuid playerGuid;
        int8 lowStep;
        bool phase2;
        
        npc_q39683AI(Creature* creature) : ScriptedAI(creature), phase2(false)
        {
            lowStep = 1;
            creature->SetCorpseDelay(30);
            creature->SetRespawnDelay(15);
            me->SetHealth(me->CountPctFromMaxHealth(21));
            me->setRegeneratingHealth(false);
        }

        enum data
        {
            REWARD_SPELL = 210486,
            REWARD_SPELL2 = 195440,
            CREDIT = 106254,                   
        };

        void EnterCombat(Unit* victim) override
        {
            sCreatureTextMgr->SendChat(me, TEXT_GENERIC_0, victim->GetGUID());

            Player *player = victim->ToPlayer();
            if (!player)
                return;

            lowStep = 1;

            float health_pct = 100.0f;
            if (player->GetQuestStatus(39684) == QUEST_STATUS_COMPLETE || player->GetQuestStatus(39684) ==  QUEST_STATUS_REWARDED)
            {
                ++lowStep;
                health_pct -= 40.0f;
            }
            if (player->GetQuestStatus(39685) == QUEST_STATUS_COMPLETE || player->GetQuestStatus(39685) == QUEST_STATUS_COMPLETE)
            {
                ++lowStep;
                health_pct -= 40.0f;
            }

         //   me->SetHealth(float(me->GetMaxHealth() / 100.0f)*health_pct);
            me->SetHealth(me->CountPctFromMaxHealth(21));
            events.RescheduleEvent(EVENT_1, 20000); // 199758
            events.RescheduleEvent(EVENT_2, 15000); // 199836
        }
        
        void Reset() override
        {
            phase2 = false;
            events.Reset();
            me->SetHealth(me->CountPctFromMaxHealth(21));
            me->setRegeneratingHealth(false);
        }

        //! HACK!!! ANTIL FINISH EVENT
        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType dmgType) override
        {
            damage *= lowStep;
            if (me->HealthBelowPct(5) && !phase2)
            {
                phase2 = true;
                DoCast(199828);
                Talk(2);
            }
        }

        void JustDied(Unit* killer) override
        {
            Player *player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            if (!player)
                return;

            sCreatureTextMgr->SendChat(me, TEXT_GENERIC_3, player->GetGUID());
            player->CastSpell(player, REWARD_SPELL, true);
            player->CastSpell(player, REWARD_SPELL2, true);
            player->KilledMonsterCredit(CREDIT);
        }
        void UpdateAI(uint32 diff) override
        {
            UpdateVictim();

            events.Update(diff);
            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_1:
                        DoCast(199758);
                        events.RescheduleEvent(EVENT_1, 40000); // 199758
                        break;
                    case EVENT_2:
                        DoCast(199836);
                        events.RescheduleEvent(EVENT_2, 31000); // 199836
                        break;
                }
            }
            DoMeleeAttackIfReady();
        }
    };
};

//! 96675
class npc_dh_questgiver_96675 : public CreatureScript
{
public:
    npc_dh_questgiver_96675() : CreatureScript("npc_dh_questgiver_96675") {}
    enum data
    {
        QUEST_03 = 39686,
        GO_ELEVATOR = 244644,
        CREDIT = 96814,
    };
    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_03) // La lecon du parchemin brulant
        {
            WorldLocation loc;
            loc.m_mapId = 1468;
            loc.m_positionX = 4317.87f;
            loc.m_positionY = -451.61f;
            loc.m_positionZ = 259.36f;
            loc.SetOrientation(player->GetOrientation());
            player->SetHomebind(loc, 7866);
            player->SendBindPointUpdate();

            creature->GetMap()->LoadGrid(4450.857f, -451.7679f); //voice

            std::list<GameObject*> lList;
            creature->GetGameObjectListWithEntryInGrid(lList, GO_ELEVATOR, 500.0f);
            if (lList.empty())
            {
                creature->MonsterSay("SCRIPT::npc_dh_questgiver_96675 no elevator", LANG_UNIVERSAL, player->GetGUID());
                return true;
            }
            //creature->MonsterSay("SCRIPT::npc_dh_questgiver_96675 OK", LANG_UNIVERSAL, player->GetGUID());

            GameObject* elevator = *lList.begin();
            player->AddToExtraLook(elevator->GetGUID());

            UpdateData transData(player->GetMapId());
            elevator->BuildCreateUpdateBlockForPlayer(&transData, player);
            player->KilledMonsterCredit(CREDIT);
            sCreatureTextMgr->SendChat(creature, TEXT_GENERIC_0, player->GetGUID());
        }

        return true;
    }
};

//! 244455
class go_q39687 : public GameObjectScript
{
public:
    go_q39687() : GameObjectScript("go_q39687") { }

    struct go_q39687AI : public GameObjectAI
    {
        go_q39687AI(GameObject* go) : GameObjectAI(go)
        {

        }

        enum data
        {
            QUEST = 39687,
            CREDIT = 100166,
        };

        bool GossipHello(Player* player, bool isUse) override
        {
            if (!isUse)
                return true;

            if (player->GetQuestStatus(QUEST) == QUEST_STATUS_INCOMPLETE)
            {
                player->CastSpell(player, 226867);
                player->KilledMonsterCredit(CREDIT);
                return false;
            }
            else
                return true;
        }
    };

    GameObjectAI* GetAI(GameObject* go) const override
    {
        return new go_q39687AI(go);
    }
};

//! Kor'vas Bloodthorn (97644)
class npc_dh_questgiver_97644 : public CreatureScript
{
public:
    npc_dh_questgiver_97644() : CreatureScript("npc_dh_questgiver_97644") {}
    
    enum data
    {
        A_NEW_DIRECTION = 40373,
        OPEN_LEADER_CHOICE = 196650,
        LEADER_GOSSIP_MENU = 19012,
    };
    
    bool OnQuestAccept(Player* player, Creature* /*creature*/, Quest const* quest) override
    {
        if (quest->GetQuestId() == A_NEW_DIRECTION)
            player->CastSpell(player, OPEN_LEADER_CHOICE, true);

        return true;
    }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_dh_questgiver_97644AI(creature);
    }

    //! Scripted_NoMovementAI HACK!
    struct npc_dh_questgiver_97644AI : public Scripted_NoMovementAI
    {
        npc_dh_questgiver_97644AI(Creature* creature) : Scripted_NoMovementAI(creature) {}

        GuidSet m_player_for_event;

        void sGossipSelect(Player* player, uint32 menuId, uint32 option) override
        {
            auto const& menu = player->PlayerTalkClass->GetGossipMenu();
            if (menuId != LEADER_GOSSIP_MENU || menuId != menu.GetMenuId() || option != 0 ||
                !menu.GetItem(option) || me->GetMapId() != WardensPrisonMap || !player->IsAlive() ||
                player->getClass() != CLASS_DEMON_HUNTER ||
                player->GetQuestStatus(A_NEW_DIRECTION) != QUEST_STATUS_INCOMPLETE ||
                !player->IsWithinLOSInMap(me))
                return;

            player->PlayerTalkClass->ClearMenus();
            player->PlayerTalkClass->SendCloseGossip();
            player->CastSpell(player, OPEN_LEADER_CHOICE, true);
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (who->GetTypeId() != TYPEID_PLAYER || who->IsOnVehicle())
                return;

            GuidSet::iterator itr = m_player_for_event.find(who->GetGUID());
            if (itr != m_player_for_event.end())
                return;

            if (!me->IsWithinDistInMap(who, 10.0f))
                return;
            
            Conversation* conversation = new Conversation;
            if (!conversation->CreateConversation(sObjectMgr->GetGenerator<HighGuid::Conversation>()->Generate(), 536, who, NULL, *who))
                delete conversation;
            m_player_for_event.insert(who->GetGUID());
        }

    };
};

//! 96783
class npc_q39694 : public CreatureScript
{
public:
    npc_q39694() : CreatureScript("npc_q39694") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_q39694AI(creature);
    }

    struct npc_q39694AI : public ScriptedAI
    {
        SummonList summons;
        EventMap events;
        ObjectGuid playerGuid;
        npc_q39694AI(Creature* creature) : ScriptedAI(creature), summons(me)
        {
            creature->SetCorpseDelay(30);
            creature->SetRespawnDelay(15);
        }

        enum data
        {
            REWARD_SPELL = 210500,
            REWARD_SPELL2 = 195450,
            CREDIT = 106255,
            CREDIT2 = 113812,
            
            SPELL_1 = 200027,  // 45
            SPELL_2 = 200007,  // 5 + 35
            SPELL_3 = 200353,  // 16 + 50  say + summon
            SPELL_4 = 200002,  // 23  say
            
        };
        
        void Reset() override
        {
            summons.DespawnAll();
            events.Reset();
        }

        void EnterCombat(Unit* victim) override
        {
            Talk(0);
            events.RescheduleEvent(EVENT_1, 45000);
            events.RescheduleEvent(EVENT_2, 5000);
            events.RescheduleEvent(EVENT_3, 15000);
            events.RescheduleEvent(EVENT_4, 23000);
        }
        
        void JustSummoned(Creature* summon) override
        { 
            summons.Summon(summon);
        }

        void JustDied(Unit* killer) override
        {
            Player *player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            if (!player)
                return;

            Talk(2);

            std::list<Player*> playerList;
            me->GetPlayerListInGrid(playerList, 60.0f);
            for (auto plr : playerList)
            {
                plr->CastSpell(plr, REWARD_SPELL, true);
                plr->CastSpell(plr, REWARD_SPELL2, true);
                plr->KilledMonsterCredit(CREDIT);
                plr->KilledMonsterCredit(CREDIT2);
            }
        }
        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
                return;    

            events.Update(diff);
            
            if (uint32 eventId = events.ExecuteEvent())
            {
                switch(eventId)
                {
                    case EVENT_1:
                        DoCast(SPELL_1);
                        events.RescheduleEvent(EVENT_1, 45000);
                        break;
                    case EVENT_2:
                        DoCast(SPELL_2);
                        events.RescheduleEvent(EVENT_2, 35000);
                        break;
                    case EVENT_3:
                    {
                        DoCast(SPELL_3);
                        Talk(1);
                        for (uint8 i = 0; i < 4; i++)
                        {
                            if (Creature* add = me->SummonCreature(101505, 4221.51f + irand(-3, 3), -627.92f + irand(-3, 3), 255.12f, 3.10f))
                            {
                                add->GetMotionMaster()->MovePoint(0, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
                                DoZoneInCombat(add, 50.0f);
                            }
                        }
                        for (uint8 i = 0; i < 4; i++)
                        {
                            if (Creature* add = me->SummonCreature(101505, 4146.97f + irand(-3, 3), -626.29f + irand(-3, 3), 255.12f, 6.27f))
                            {
                                add->GetMotionMaster()->MovePoint(0, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
                                DoZoneInCombat(add, 50.0f);
                            }
                        }
                        events.RescheduleEvent(EVENT_3, 50000);
                    }
                        break;
                    case EVENT_4:
                        DoCast(SPELL_4);
                        events.RescheduleEvent(EVENT_4, 23000);
                        break;
                }

            }
            DoMeleeAttackIfReady();
        }
    };
};

class npc_92718 : public CreatureScript
{
public:
    npc_92718() : CreatureScript("npc_92718") { }
    
    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() == 38672)
        {
            if (Creature* tar = player->SummonCreature(creature->GetEntry(), creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(), creature->GetOrientation()))
            {
                sCreatureTextMgr->SendChat(tar, TEXT_GENERIC_1, player->GetGUID());
                tar->GetMotionMaster()->MovePoint(0, 4325.57f, -562.81f, -281.74f);
                tar->DespawnOrUnsummon(7000);
                tar->AddPlayerInPersonnalVisibilityList(player->GetGUID());
            }
        }
        return true;
    }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_92718AI(creature);
    }

    struct npc_92718AI : public ScriptedAI
    {
        npc_92718AI(Creature* creature) : ScriptedAI(creature) {}

        GuidSet m_player_for_event;

        void MoveInLineOfSight(Unit* who) override
        {
            Player* player = who->ToPlayer();
            if (!player || player->IsOnVehicle())
                return;

            // The native conversation needs this Maiev to be visible before the
            // cast records the awakening and prevents another attempt.
            if (me->GetDBTableGUIDLow() == MaievCellsSpawn && me->GetMapId() == WardensPrisonMap && player->GetAreaId() == WardensCells &&
                player->getClass() == CLASS_DEMON_HUNTER && player->IsAlive() && !player->HasPendingTeleport() &&
                player->GetQuestStatus(38668) == QUEST_STATUS_NONE && player->GetQuestStatus(38669) == QUEST_STATUS_NONE &&
                !player->GetQuestRewardStatus(PrisonAwakeningReceipt) && player->FindNearestCreature(me->GetEntry(), 25.0f) == me)
                player->CastSpell(player, PrisonAwakening, true);

            // Quest starts are not replayed for an accepted log after reconnecting.
            if (me->GetDBTableGUIDLow() == 366529 && me->GetMapId() == WardensPrisonMap && me->InSamePhase(who) &&
                NeedsBetrayerChamber(player) && me->IsWithinDistInMap(who, 8.0f) && me->IsWithinLOSInMap(who) &&
                !player->HasPendingTeleport() && !who->HasAura(BetrayerSceneSpell))
                who->CastSpell(who, BetrayerSceneSpell, true);

            GuidSet::iterator itr = m_player_for_event.find(who->GetGUID());
            if (itr != m_player_for_event.end())
                return;

            if (!me->IsWithinDistInMap(who, 10.0f))
                return;
            
            who->CastSpell(who, 192605, true);
            m_player_for_event.insert(who->GetGUID());
        }

    };
};

class spell_199760 : public SpellScriptLoader
{
    public:
        spell_199760() : SpellScriptLoader("spell_199760") { }

        class spell_199760_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_199760_SpellScript);

            void HandleDummy(SpellEffIndex /*effIndex*/)
            {
                PreventHitDefaultEffect(EFFECT_0);

                if (!GetCaster())
                    return;

                Position pos = GetCaster()->GetRandomNearPosition(20.0f);
                WorldLocation* dest = const_cast<WorldLocation*>(GetExplTargetDest());
                dest->Relocate(pos);
            }

            void Register() override
            {
                OnEffectLaunch += SpellEffectFn(spell_199760_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_199760_SpellScript();
        }
};

class npc_102391 : public CreatureScript
{
public:
    npc_102391() : CreatureScript("npc_102391") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_102391AI(creature);
    }

    struct npc_102391AI : public npc_escortAI
    {
        npc_102391AI(Creature* creature) : npc_escortAI(creature) {}

        GuidSet m_player_for_event;
        ObjectGuid leftAdd;
        ObjectGuid rightAdd;
        ObjectGuid bossGUID = ObjectGuid::Create<HighGuid::Creature>(me->GetMapId(), 96680, 365929);

        void IsSummonedBy(Unit* summoner) override
        {
            me->RemoveAura(202212);
            if (summoner->GetTypeId() != TYPEID_PLAYER)
                return;

            Start(false, true, summoner->GetGUID());
            if (TempSummon* add = me->SummonCreature(96656, 4445.42f, -679.495f, 117.316f, 5.73285f, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 28500))
            {
                add->AddPlayerInPersonnalVisibilityList(summoner->GetGUID());
                leftAdd = add->GetGUID();
            }
            if (TempSummon* add = me->SummonCreature(96656, 4453.46f, -680.844f, 117.284f, 4.0283f, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 28500))
            {
                add->AddPlayerInPersonnalVisibilityList(summoner->GetGUID());
                rightAdd = add->GetGUID();
            }
        }

        void WaypointReached(uint32 waypointId) override
        {
            switch (waypointId)
            {
            case 3:
                Talk(TEXT_GENERIC_1);
                break;
            }
        }

        void WaypointStart(uint32 waypointId) override
        {
            switch (waypointId)
            {
            case 1:
                if (Creature* boss = me->GetCreature(*me, bossGUID))
                    boss->CastSpell(boss, 202220, true);
                break;
            case 4:
                if (Creature* left = me->GetCreature(*me, leftAdd))
                    left->GetMotionMaster()->MoveFollow(me, 0.5f, 90.0f);
                if (Creature* right = me->GetCreature(*me, rightAdd))
                    right->GetMotionMaster()->MoveFollow(me, 0.5f, 270.0f);
                break;
            }
        }

        void MoveInLineOfSight(Unit* who) override
        {
            // only the static spawn should do this, the summons are for the escape sequence
            if (me->isSummon())
                return;

            if (who->GetTypeId() != TYPEID_PLAYER || who->IsOnVehicle())
                return;

            GuidSet::iterator itr = m_player_for_event.find(who->GetGUID());
            if (itr != m_player_for_event.end())
                return;

            if (!me->IsWithinDistInMap(who, 50.0f))
                return;

            if (who->ToPlayer()->GetQuestStatus(39684) == QUEST_STATUS_INCOMPLETE)
                Talk(TEXT_GENERIC_0, who->GetGUID());
            
            m_player_for_event.insert(who->GetGUID());
        }

    };
};

class spell_196460 : public SpellScriptLoader
{
public:
    spell_196460() : SpellScriptLoader("spell_196460") { }

    class spell_196460_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_196460_SpellScript);

        void HandleDummy(SpellEffIndex /*effIndex*/)
        {
            if (!GetCaster())
                return;

            uint32 missiles = urand(1, 3);
            float directionX = frand(0.0f, 6.0f);
            float directionY = 6.0f - directionX;
            if (urand(0, 1))
                directionX *= -1.0f;
            if (urand(0, 1))
                directionY *= -1.0f;

            Position pos = GetCaster()->GetRandomNearPosition(25.0f);
            for (int i = 0; i < missiles; i++)
            {
                GetCaster()->CastSpellDelay(pos, 196504, true, i * 1000);
                pos.m_positionX += directionX;
                pos.m_positionY += directionY;
            }
        }

        void Register() override
        {
            OnEffectLaunch += SpellEffectFn(spell_196460_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_196460_SpellScript();
    }
};

class spell_196462 : public SpellScriptLoader
{
public:
    spell_196462() : SpellScriptLoader("spell_196462") { }

    class spell_196462_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_196462_SpellScript);

        void HandleDummy(SpellEffIndex /*effIndex*/)
        {
            if (!GetCaster())
                return;

            Position pos = GetCaster()->GetPosition();
            pos.SetOrientation(frand(0.0f, 2.0f) * static_cast<float>(M_PI));
            GetCaster()->CastSpell(pos, 194853, true);
        }

        void Register() override
        {
            OnEffectLaunch += SpellEffectFn(spell_196462_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        }
    };

    SpellScript* GetSpellScript() const override
    {
        return new spell_196462_SpellScript();
    }
};

// 103658 103655
class npc_q38672 : public CreatureScript
{
public:
    npc_q38672() : CreatureScript("npc_q38672") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_q38672AI(creature);
    }

    struct npc_q38672AI : Scripted_NoMovementAI
    {
        explicit npc_q38672AI(Creature* creature) : Scripted_NoMovementAI(creature) { }

        void OnSpellClick(Unit* clicker) override
        {
            if (Player* player = clicker ? clicker->ToPlayer() : nullptr)
                RestoreEscort(*player);
        }

        void MoveInLineOfSight(Unit* visitor) override
        {
            if (Player* player = visitor ? visitor->ToPlayer() : nullptr)
                RestoreEscort(*player);
        }

    private:
        void RestoreEscort(Player& player)
        {
            if (!IsBreakingOut(player) || !player.IsWithinDistInMap(me, 28.0f) || !player.InSamePhase(me))
                return;

            auto route = std::find_if(PrisonerRoutes.begin(), PrisonerRoutes.end(), [this](PrisonerRoute const& candidate)
            {
                return candidate.Cell == me->GetEntry() && candidate.CellSpawn == me->GetDBTableGUIDLow();
            });
            if (route == PrisonerRoutes.end() || !player.GetQuestObjectiveData(BreakingOut, route->Freed) ||
                player.GetQuestObjectiveData(BreakingOut, route->Reunited))
                return;

            for (ObjectGuid const& guid : *player.GetSummonList(route->Escort))
                if (auto existing = me->GetMap()->GetCreature(guid); existing && existing->IsAlive() &&
                    !existing->IsDespawn() && existing->HasQuestObjectScope() && !existing->IsQuestObjectExpired())
                    return;

            auto now = getMSTime();
            auto retry = _lastRequest.find(player.GetGUID());
            if (retry != _lastRequest.end() && getMSTimeDiff(retry->second, now) < 3000)
                return;

            if (auto actor = me->GetMap()->SummonCreature(route->Escort, route->Start, sSummonPropertiesStore.LookupEntry(64),
                30000, &player, ObjectGuid::Empty, 0, 0, player.GetGUID()))
            {
                if (auto ai = actor->AI())
                {
                    _lastRequest.erase(player.GetGUID());
                    player.BindQuestObject(BreakingOut, actor);
                    ai->DoAction(StartPrisonerRoute);
                    return;
                }
                TC_LOG_WARN("scripts", "Breaking Out: prisoner %u has no escort AI", route->Escort);
                actor->UnSummon();
            }
            else
                TC_LOG_WARN("scripts", "Breaking Out: could not summon freed prisoner %u", route->Escort);
            _lastRequest[player.GetGUID()] = now;
        }

        std::unordered_map<ObjectGuid, uint32> _lastRequest;
    };
};
class go_244923 : public GameObjectScript
{
public:
    go_244923() : GameObjectScript("go_244923") { }

    bool OnQuestReward(Player* player, GameObject* go, Quest const* quest, uint32) override
    {
        if (quest->GetQuestId() == 38672)
        {
            if (Creature* targ = player->SummonCreature(92980, 4328.41f, -583.50f, -281.92f, 3.29f))
            {
                targ->AddPlayerInPersonnalVisibilityList(player->GetGUID());
                sCreatureTextMgr->SendChat(targ, TEXT_GENERIC_0, player->GetGUID());
                targ->GetMotionMaster()->MovePoint(0, 4330.08f, -548.28f, -281.75f);
                targ->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
                targ->DespawnOrUnsummon(11000);
            }
            
            if (Creature* targ = player->SummonCreature(92986, 4322.64f, -583.44f, -281.92f, 0.02f))
            {
                targ->AddPlayerInPersonnalVisibilityList(player->GetGUID());
                targ->GetMotionMaster()->MovePoint(0, 4321.75f, -548.86f, -281.75f);
                targ->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
                targ->DespawnOrUnsummon(11000);
            }
        }
        return true;
    }
};

class npc_96665 : public CreatureScript
{
public:
    npc_96665() : CreatureScript("npc_96665") {}
        
    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        switch(quest->GetQuestId()) 
        {
            case 39682:
                if(Creature* targ = player->SummonCreature(creature->GetEntry(), creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(), creature->GetOrientation()))
                {
                    targ->AddPlayerInPersonnalVisibilityList(player->GetGUID());
                    sCreatureTextMgr->SendChat(targ, TEXT_GENERIC_0, player->GetGUID());
                    targ->DespawnOrUnsummon(15000);
                    targ->GetMotionMaster()->MovePoint(0, 4243.23f, -298.26f, -281.19f);
                }  
                if(Creature* targ = player->SummonCreature(92986, 4078.70f, -288.80f, -281.45f, 3.16f))
                {
                    targ->AddPlayerInPersonnalVisibilityList(player->GetGUID());
                    targ->GetMotionMaster()->MovePoint(0, 4243.23f, -298.26f, -281.19f);
                    targ->DespawnOrUnsummon(15000);
                }  
                break;
            
            default:
                break;
        }

        return true;
    }
    
    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_96665AI(creature);
    }
    struct npc_96665AI : public ScriptedAI
    {
        npc_96665AI(Creature* creature) : ScriptedAI(creature) 
        {
            check1 = false;
            check2 = false;
            timer = 0;
        }
        
        bool check1;
        bool check2;
        uint32 timer;
        
        void IsSummonedBy(Unit* summoner) override
        {
            if (summoner->GetTypeId() == TYPEID_PLAYER)
            {
                check1 = true;
                timer = 4000;
            }
            else 
                me->DespawnOrUnsummon();
        }
        
        void UpdateAI(uint32 diff) override
        {
            if (check1)
                if (timer <= diff)
                {
                    if (Creature* t = me->FindNearestCreature(92986, 50.0f, true))
                        t->AI()->Talk(2);
                    check1 = false;
                    timer = 5000;
                    check2 = true;
                } else timer -= diff;
                
            if (check2)
                if (timer <= diff)
                {
                    Talk(2);
                    check2 = false;
                } else timer -= diff;
        }

    };
};

class npc_96666 : public CreatureScript
{
public:
    npc_96666() : CreatureScript("npc_96666") {}
            
    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_96666AI(creature);
    }
    struct npc_96666AI : public ScriptedAI
    {
        npc_96666AI(Creature* creature) : ScriptedAI(creature) {}
        GuidSet m_player_for_event;
        
        void MoveInLineOfSight(Unit* who) override
        {
            if (who->GetTypeId() != TYPEID_PLAYER || !me->IsWithinDistInMap(who, 10.0f))
                return;

            GuidSet::iterator itr = m_player_for_event.find(who->GetGUID());
            if (itr != m_player_for_event.end())
                return;           

            if (Creature* targ = who->SummonCreature(97978, 4149.20f, -877.07f, 291.37f, 1.01f, TEMPSUMMON_MANUAL_DESPAWN, 0, who->GetGUID(), NULL))
            {
                targ->SetDisplayId(68476);
                targ->GetMotionMaster()->MovePoint(0, 4154.08f, -868.86f, 291.69f, 1.00f);
            }
            
            m_player_for_event.insert(who->GetGUID());
        }
    };
    
};



void AddSC_warden_prison()
{
    RegisterAuraScript(spell_warden_prison_fel_energy);
    RegisterSpellScript(spell_breaking_out_complete);
    RegisterSpellScript(spell_warden_prison_open_cell);
    new go_q38690();
    new npc_q38689();
    new spell_q38723();
    new npc_q38723();
    new npc_q39682();
    new npc_q39685();
    new npc_q39683();
    new npc_dh_questgiver_96675();
    new go_q39687();
    new npc_dh_questgiver_97644();
    new npc_q39694();
    new npc_92718();
    new spell_199760();
    new npc_102391();
    new spell_196460();
    new spell_196462();
    RegisterCreatureAI(npc_breaking_out_escort);
    new npc_q38672();
    new go_244923();
    new npc_96665();
    new npc_96666();
}
