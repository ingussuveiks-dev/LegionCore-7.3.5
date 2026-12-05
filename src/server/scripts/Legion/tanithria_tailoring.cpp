#include "Map.h"
#include "LyndrasTailoring.h"
#include "ScriptMgr.h"
#include "SpellMgr.h"
#include "SpellPackets.h"
#include "SpellScript.h"
#include "TanithriaTailoring.h"

namespace
{
using namespace TanithriaTailoring;

class player_tanithria_recipe : public PlayerScript
{
public:
    player_tanithria_recipe() : PlayerScript("player_tanithria_recipe") { }

    void OnUpdate(Player* player, uint32) override
    {
        GameObject* table = nullptr;
        if (CanPractice(*player))
            table = player->GetMap()->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, FinishingTable, TableSpawn));
        UpdateRecipe(*player, Recipe, table && IsUsableTable(*table, *player));

        GameObject* lyndrasTable = nullptr;
        if (LyndrasTailoring::CanPractice(*player))
            lyndrasTable = player->GetMap()->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(LyndrasTailoring::MapId,
                LyndrasTailoring::FinishingTable, LyndrasTailoring::TableSpawn));
        bool const canUseLyndrasTable = lyndrasTable && LyndrasTailoring::IsUsableTable(*lyndrasTable, *player);
        UpdateRecipe(*player, LyndrasTailoring::RobeRecipe, canUseLyndrasTable);
        UpdateRecipe(*player, LyndrasTailoring::BracersRecipe, canUseLyndrasTable);
    }

    void OnMapChanged(Player* player) override { OnUpdate(player, 0); }
    void OnLogout(Player* player) override
    {
        player->RemoveTemporarySpell(Recipe);
        player->RemoveTemporarySpell(LyndrasTailoring::RobeRecipe);
        player->RemoveTemporarySpell(LyndrasTailoring::BracersRecipe);
    }

private:
    static void UpdateRecipe(Player& player, uint32 recipe, bool available)
    {
        if (available)
        {
            if (player.HasSpell(recipe))
                return;
            player.AddTemporarySpell(recipe);
            WorldPackets::Spells::LearnedSpells packet;
            packet.SpellID.push_back(recipe);
            packet.SuppressMessaging = true;
            player.SendDirectMessage(packet.Write());
        }
        else if (player.HasSpell(recipe))
        {
            player.RemoveTemporarySpell(recipe);
            if (player.HasSpell(recipe))
                return;
            WorldPackets::Spells::UnlearnedSpells packet;
            packet.SpellID.push_back(recipe);
            packet.SuppressMessaging = true;
            player.SendDirectMessage(packet.Write());
        }
    }
};

class spell_tanithria_craft_robe : public SpellScript
{
    PrepareSpellScript(spell_tanithria_craft_robe);

    void RememberInventory()
    {
        if (Player* player = GetCaster()->ToPlayer())
            _robesBeforeHit = player->GetItemCount(Robe);
    }

    void RequireCraftedRobe(SpellEffIndex index)
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || player->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE || player->GetItemCount(Robe) <= _robesBeforeHit)
            PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        BeforeHit += SpellHitFn(spell_tanithria_craft_robe::RememberInventory);
        OnEffectHitTarget += SpellEffectFn(spell_tanithria_craft_robe::RequireCraftedRobe, EFFECT_1, SPELL_EFFECT_KILL_CREDIT);
    }

    uint32 _robesBeforeHit = 0;
};

class spell_tanithria_reward_recipes : public SpellScript
{
    PrepareSpellScript(spell_tanithria_reward_recipes);

    void ResolveRewardEffect(SpellEffIndex index)
    {
        // Build 26972 keeps both learn effects but lacks the third effect's target.
        if (GetSpellInfo()->GetEffect(index)->TriggerSpell == 186740 && !sSpellMgr->GetSpellInfo(186740))
            PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_tanithria_reward_recipes::ResolveRewardEffect, EFFECT_2, SPELL_EFFECT_FORCE_CAST);
    }
};

class spell_lyndras_reward_recipes : public SpellScript
{
    PrepareSpellScript(spell_lyndras_reward_recipes);

    void ResolveRewardEffect(SpellEffIndex index)
    {
        // Build 26972 keeps both learn effects but lacks the third effect's target.
        if (GetSpellInfo()->GetEffect(index)->TriggerSpell == 186768 && !sSpellMgr->GetSpellInfo(186768))
            PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_lyndras_reward_recipes::ResolveRewardEffect, EFFECT_2, SPELL_EFFECT_FORCE_CAST);
    }
};
}

void AddSC_tanithria_tailoring()
{
    new player_tanithria_recipe();
    RegisterSpellScript(spell_tanithria_craft_robe);
    RegisterSpellScript(spell_tanithria_reward_recipes);
    RegisterSpellScript(spell_lyndras_reward_recipes);
}
