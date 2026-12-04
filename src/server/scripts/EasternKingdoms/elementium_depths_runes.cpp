#include "GameObject.h"
#include "GameObjectAI.h"
#include "GameObjectPackets.h"
#include "Player.h"
#include "QuestData.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"

namespace
{
constexpr uint32 RuneRuination = 27744;
constexpr uint32 EarthRune = 46671, EarthRuneVisual = 206315, BreakEarthRune = 86957;
constexpr uint64 EarthRuneSpawn = 191998, EarthRuneVisualSpawn = 63555;

bool CanBreakRune(Player* player)
{
    return player && player->IsAlive() && !player->IsSpectator() && !player->HasPendingTeleport() &&
        player->GetQuestStatus(RuneRuination) == QUEST_STATUS_INCOMPLETE && player->FindQuestSlot(RuneRuination) < MAX_QUEST_LOG_SIZE;
}

struct npc_elementium_depths_earth_rune : ScriptedAI
{
    explicit npc_elementium_depths_earth_rune(Creature* rune) : ScriptedAI(rune) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == RuneRuination)
            BreakRune(player);
    }

    // A player with an older incomplete log can examine the same rune again.
    void sGossipHello(Player* player) override
    {
        BreakRune(player);
    }

private:
    void BreakRune(Player* player)
    {
        if (!CanBreakRune(player) || me->GetDBTableGUIDLow() != EarthRuneSpawn || player->GetQuestObjectiveData(RuneRuination, EarthRune) ||
            !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(me))
            return;

        GameObject* rune = me->FindNearestGameObject(EarthRuneVisual, 1.0f);
        if (!rune || rune->GetDBTableGUIDLow() != EarthRuneVisualSpawn || !player->canSeeOrDetect(rune) ||
            player->CastSpell(player, BreakEarthRune, true) != SPELL_CAST_OK)
            return;

        WorldPackets::GameObject::GoCustomAnim blast;
        blast.ObjectGUID = rune->GetGUID();
        blast.CustomAnim = rune->GetGoAnimProgress();
        blast.PlayAsDespawn = false;
        player->SendDirectMessage(blast.Write());
        player->KilledMonsterCredit(EarthRune, me->GetGUID(), BreakEarthRune);
    }
};

struct go_elementium_depths_rune : GameObjectAI
{
    explicit go_elementium_depths_rune(GameObject* rune) : GameObjectAI(rune) { }

    bool GossipUse(Player* player) override
    {
        return !CanBreakRune(player) || !go->GetDBTableGUIDLow() || go->GetMapId() != 0 || !player->canSeeOrDetect(go) ||
            player->GetQuestObjectiveData(RuneRuination, go->GetEntry()) ||
            !go->IsWithinDistInMap(player, go->GetInteractionDistance()) || !go->IsWithinLOSInMap(player);
    }
};
}

void AddSC_elementium_depths_runes()
{
    RegisterCreatureAI(npc_elementium_depths_earth_rune);
    RegisterGameObjectAI(go_elementium_depths_rune);
}
