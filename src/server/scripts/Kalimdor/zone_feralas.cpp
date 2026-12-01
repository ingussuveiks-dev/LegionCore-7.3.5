/*
 * Copyright (C) 2008-2012 TrinityCore <http://www.trinitycore.org/>
 * Copyright (C) 2006-2009 ScriptDev2 <https://scriptdev2.svn.sourceforge.net/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

/* ScriptData
SDName: Feralas
SD%Complete: 0
SDComment: Quest support:
SDCategory: Feralas
EndScriptData */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedEscortAI.h"
#include "ScriptedGossip.h"
#include "SmartAI.h"

namespace
{
constexpr uint32 ShoreStrider = 5359;
constexpr uint32 ShrunkenStrider = 14603;
constexpr uint32 ShrinkerSpell = 23359;

struct npc_zorbin_shore_strider : SmartAI
{
    explicit npc_zorbin_shore_strider(Creature* creature) : SmartAI(creature) { }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        SmartAI::SpellHit(caster, spell);
        // The native template change refreshes the dynamic flags. Keep the
        // original tap if another player was already fighting this strider.
        if (spell->Id == ShrinkerSpell && IsShrunkenStrider() && me->hasLootRecipient())
            me->SetFlag(OBJECT_FIELD_DYNAMIC_FLAGS, UNIT_DYNFLAG_TAPPED);
    }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType /*type*/) override
    {
        if (!damage || !attacker || attacker->IsPlayer() || !attacker->IsControlledByPlayer() ||
            me->hasLootRecipient() || !IsShrunkenStrider())
            return;
        // The ordinary loot tap accepts a player or vehicle. Resolve the
        // actual player behind a pet or guardian before the native death.
        Player* player = attacker->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!player)
            if (Unit* owner = attacker->GetAnyOwner())
                player = owner->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (player && player->IsInWorld() && player->GetMap() == me->GetMap())
            me->SetLootRecipient(player);
    }

private:
    bool IsShrunkenStrider() const
    {
        return me->GetEntry() == ShrunkenStrider && me->GetOriginalEntry() == ShoreStrider &&
            me->GetMapId() == 1 && me->GetZoneId() == 357 && me->GetDBTableGUIDLow();
    }
};
}

void AddSC_feralas()
{
    RegisterCreatureAI(npc_zorbin_shore_strider);
}
