#ifndef TANAAN_FEL_DEFENSE_CANNON_H
#define TANAAN_FEL_DEFENSE_CANNON_H

#include "SmartAI.h"
#include "TanaanFelDefenseCannon.h"

namespace TanaanFelDefenseCannon
{
constexpr uint32 GateArea = 7766;
constexpr uint32 DestructionSpell = 182283;
constexpr uint32 Pile = 240914;
constexpr uint32 PileSpawn = 25150763;
constexpr int32 PlayDestruction = 1;
constexpr float ReachDistance = 25.0f;

inline bool AtGate(Player& player)
{
    return player.IsInWorld() && player.GetMapId() == MapId && player.GetAreaId() == GateArea &&
        player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport();
}

inline bool CanReach(Player& player, Creature const& cannon)
{
    return AtGate(player) && player.GetQuestStatus(QuestFor(player)) == QUEST_STATUS_INCOMPLETE &&
        player.IsWithinDistInMap(&cannon, ReachDistance) && player.canSeeOrDetect(&cannon) &&
        player.IsWithinLOSInMap(&cannon) && !cannon.IsQuestObjectExpired() && cannon.CanTargetQuestObject(&player);
}

inline void RecordApproach(Player& player, Creature const& cannon)
{
    if (!player.GetQuestObjectiveData(QuestFor(player), ReachCredit) && CanReach(player, cannon))
        player.KilledMonsterCredit(ReachCredit);
}

struct npc_tanaan_fel_defense_cannon : SmartAI
{
    explicit npc_tanaan_fel_defense_cannon(Creature* creature) : SmartAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (me->HasQuestObjectScope())
            me->SetReactState(REACT_PASSIVE);
        SmartAI::IsSummonedBy(summoner);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (auto* player = who ? who->ToPlayer() : nullptr; player && IsOwner(*player, *me) && me->HasQuestObjectScope())
            RecordApproach(*player, *me);
        SmartAI::MoveInLineOfSight(who);
    }

    void UpdateAI(uint32 diff) override
    {
        SmartAI::UpdateAI(diff);
        if (_destroying || !me->HasQuestObjectScope() || me->IsQuestObjectExpired())
            return;

        auto* summon = me->ToTempSummon();
        auto* owner = summon && summon->GetSummoner() ? summon->GetSummoner()->ToPlayer() : nullptr;
        if (!owner || !AtGate(*owner))
            return;

        uint32 const quest = QuestFor(*owner);
        RecordApproach(*owner, *me);
        if (owner->GetQuestObjectiveData(quest, ReachCredit) && owner->GetQuestObjectiveData(quest, DestructionCredit))
        {
            _destroying = true;
            DoAction(PlayDestruction);
        }
    }

private:
    bool _destroying = false;
};

struct go_tanaan_fel_defense_ammunition : GameObjectAI
{
    explicit go_tanaan_fel_defense_ammunition(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* player) override
    {
        if (!player || !AtGate(*player) || player->GetUnitBeingMoved() != player ||
            go->GetEntry() != Pile || go->GetDBTableGUIDLow() != PileSpawn || go->GetMapId() != MapId ||
            go->GetGoType() != GAMEOBJECT_TYPE_SPELLCASTER || go->GetGOInfo()->spellCaster.spell != DestructionSpell ||
            !go->isSpawned() || !player->canSeeOrDetect(go) || !go->IsWithinDistInMap(player, go->GetInteractionDistance()) ||
            !player->IsWithinLOSInMap(go))
            return true;

        uint32 const quest = QuestFor(*player);
        if (!NeedsCannon(*player))
            return true;

        Creature* cannon = FindCannon(*player);
        if (!cannon)
        {
            player->CastSpell(player, SummonSpell, true);
            cannon = FindCannon(*player);
        }
        if (!cannon || !cannon->HasQuestObjectScope())
            return true;

        RecordApproach(*player, *cannon);
        return !player->GetQuestObjectiveData(quest, ReachCredit) || player->GetQuestObjectiveData(quest, DestructionCredit);
    }

    bool GossipHello(Player* player, bool) override
    {
        if (!GossipUse(player))
            go->Use(player);
        return true;
    }
};

class tanaan_fel_defense_recovery : public PlayerScript
{
public:
    tanaan_fel_defense_recovery() : PlayerScript("tanaan_fel_defense_recovery") { }

    void OnUpdateZone(Player* player, uint32 /*zone*/, uint32 area) override
    {
        if (area == GateArea && AtGate(*player) && NeedsCannon(*player) && !FindCannon(*player))
            player->CastSpell(player, SummonSpell, true);
    }
};
}

#endif
