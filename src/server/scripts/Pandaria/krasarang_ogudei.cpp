#include "GameObject.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellScript.h"

namespace
{
constexpr uint32 TakingAdvantage = 32118;
constexpr uint32 EnterSpell = 134550;
constexpr uint32 LeaveSpell = 134562;

struct Portal
{
    uint32 Map;
    uint32 Entry;
    uint64 Spawn;
};

constexpr Portal Outpost{870, 216491, 99026};
constexpr Portal Ruins{1062, 216492, 76951};
}

class spell_krasarang_ogudei_portal : public SpellScript
{
    PrepareSpellScript(spell_krasarang_ogudei_portal);

    bool Validate(SpellInfo const* info) override
    {
        return info->Id == EnterSpell || info->Id == LeaveSpell;
    }

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        bool const entering = GetSpellInfo()->Id == EnterSpell;
        auto const& portal = entering ? Outpost : Ruins;
        if (!player || !player->IsAlive() || player->IsSpectator() || player->HasPendingTeleport() ||
            player->GetMapId() != portal.Map)
            return SPELL_FAILED_BAD_TARGETS;

        if (entering)
        {
            auto const status = player->GetQuestStatus(TakingAdvantage);
            if (player->GetTeam() != HORDE || (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE &&
                status != QUEST_STATUS_REWARDED))
                return SPELL_FAILED_BAD_TARGETS;
        }

        auto* gate = player->FindNearestGameObject(portal.Entry, 10.0f);
        return gate && gate->GetDBTableGUIDLow() == portal.Spawn && gate->isSpawned() && player->canSeeOrDetect(gate) &&
            gate->IsWithinDistInMap(player, gate->GetInteractionDistance()) && player->IsWithinLOSInMap(gate) ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_krasarang_ogudei_portal::Check);
    }
};

void AddSC_krasarang_ogudei()
{
    RegisterSpellScript(spell_krasarang_ogudei_portal);
}
