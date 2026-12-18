#include "Creature.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include <array>
#include <chrono>
#include <mutex>
#include <unordered_map>

namespace
{
constexpr uint32 Pandaria = 870, Teldrassil = 1, DalaranStory = 1106;
constexpr uint32 Insertion = 32326, KirinTor = 32331;
constexpr uint32 Fanlyr = 68077, Anduin = 68106, Jaina = 68108, DarnassusCredit = 69046, SafetyBubble = 134079;

struct Route
{
    uint32 Spell;
    uint32 Quest;
    Team Faction;
    uint32 SourceMap;
    uint32 DestinationMap;
    uint32 Gate;
    uint64 Spawn;
    bool Inbound;
};

constexpr std::array<Route, 4> Routes{{
    {135109, Insertion, HORDE, Pandaria, Teldrassil, 216710, 202612191, true},
    {135702, Insertion, HORDE, Teldrassil, Pandaria, 216780, 202612192, false},
    {134619, KirinTor, ALLIANCE, Pandaria, DalaranStory, 216420, 202612193, true},
    {134627, KirinTor, ALLIANCE, DalaranStory, Pandaria, 216607, 202612194, false},
}};

Route const* FindRoute(uint32 spell)
{
    auto const found = std::find_if(Routes.begin(), Routes.end(), [spell](Route const& route) { return route.Spell == spell; });
    return found == Routes.end() ? nullptr : &*found;
}

bool Eligible(Player const& player, Route const& route)
{
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() && player.GetTeam() == route.Faction &&
        (player.IsActiveQuest(route.Quest) || player.GetQuestRewardStatus(route.Quest));
}

void Speak(Creature& speaker, Player& traveler, uint32 text)
{
    if (auto const* line = sBroadcastTextStore.LookupEntry(text))
        speaker.MonsterWhisper(DB2Manager::GetBroadcastTextValue(line, traveler.GetSession()->GetSessionDbLocaleIndex(), speaker.getGender()),
            traveler.GetGUID());
}

struct Crossing
{
    Route const* Passage;
    std::shared_ptr<QuestCancellationReceipt const> Receipt;
    std::chrono::steady_clock::time_point Deadline;
};

std::mutex CrossingsLock;
std::unordered_map<ObjectGuid, Crossing> Crossings;

std::optional<Crossing> TakeCrossing(Player const& player)
{
    std::lock_guard lock(CrossingsLock);
    auto const found = Crossings.find(player.GetGUID());
    if (found == Crossings.end())
        return std::nullopt;
    auto const crossing = found->second;
    Crossings.erase(found);
    return crossing;
}
}

class spell_krasarang_campaign_portal : public SpellScript
{
    PrepareSpellScript(spell_krasarang_campaign_portal);

    bool Validate(SpellInfo const* info) override { return FindRoute(info->Id) && ValidateSpellInfo({SafetyBubble}); }

    SpellCastResult Check()
    {
        auto* player = GetCaster()->ToPlayer();
        auto const& route = *FindRoute(GetSpellInfo()->Id);
        if (!player || !Eligible(*player, route) || player->GetMapId() != route.SourceMap || player->HasPendingTeleport())
            return SPELL_FAILED_BAD_TARGETS;

        auto* gate = player->FindNearestGameObject(route.Gate, 10.0f);
        return gate && gate->GetDBTableGUIDLow() == route.Spawn && gate->isSpawned() && player->canSeeOrDetect(gate) &&
            gate->IsWithinDistInMap(player, gate->GetInteractionDistance()) && player->IsWithinLOSInMap(gate) ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void OnDeparture()
    {
        auto* player = GetCaster()->ToPlayer();
        auto const& route = *FindRoute(GetSpellInfo()->Id);
        if (!player || !route.Inbound)
            return;
        auto receipt = player->IsActiveQuest(route.Quest) ? player->GetQuestCancellationReceipt(route.Quest) : nullptr;
        auto const now = std::chrono::steady_clock::now();
        std::lock_guard lock(CrossingsLock);
        for (auto crossing = Crossings.begin(); crossing != Crossings.end();)
            crossing = crossing->second.Deadline <= now ? Crossings.erase(crossing) : std::next(crossing);
        Crossings.insert_or_assign(player->GetGUID(), Crossing{&route, std::move(receipt), now + std::chrono::seconds(30)});
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_krasarang_campaign_portal::Check);
        OnCast += SpellCastFn(spell_krasarang_campaign_portal::OnDeparture);
    }
};

class spell_krasarang_darnassus_credit : public SpellScript
{
    PrepareSpellScript(spell_krasarang_darnassus_credit);
    void Defer(SpellEffIndex index) { PreventHitDefaultEffect(index); }
    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_krasarang_darnassus_credit::Defer, EFFECT_2, SPELL_EFFECT_KILL_CREDIT);
    }
};

class spell_krasarang_dalaran_credit : public SpellScript
{
    PrepareSpellScript(spell_krasarang_dalaran_credit);
    void Defer(SpellEffIndex index) { PreventHitDefaultEffect(index); }
    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_krasarang_dalaran_credit::Defer, EFFECT_0, SPELL_EFFECT_KILL_CREDIT);
    }
};

class player_krasarang_campaign_arrival : public PlayerScript
{
public:
    player_krasarang_campaign_arrival() : PlayerScript("player_krasarang_campaign_arrival") { }

    void OnMapChanged(Player* player) override
    {
        if (player->GetMapId() != Teldrassil && player->HasAura(SafetyBubble))
            player->RemoveAurasDueToSpell(SafetyBubble);
        auto pending = TakeCrossing(*player);
        if (!pending || pending->Deadline <= std::chrono::steady_clock::now())
            return;

        auto const& route = *pending->Passage;
        auto const* position = sSpellMgr->GetSpellTargetPosition(route.Spell);
        if (!position || player->GetMapId() != route.DestinationMap || !Eligible(*player, route) ||
            player->GetExactDist(position->target_X, position->target_Y, position->target_Z) > 2.0f ||
            (pending->Receipt && (pending->Receipt->load(std::memory_order_acquire) ||
                player->GetQuestCancellationReceipt(route.Quest) != pending->Receipt)))
            return;

        if (route.Quest == Insertion)
        {
            player->CastSpell(player, SafetyBubble, true);
            return;
        }

        if (player->GetQuestStatus(KirinTor) != QUEST_STATUS_INCOMPLETE || player->GetQuestObjectiveData(KirinTor, Anduin))
            return;
        player->KilledMonsterCredit(Anduin);
        if (auto* anduin = player->FindNearestCreature(Anduin, 35.f, true))
            Speak(*anduin, *player, 69444);
        if (auto* jaina = player->FindNearestCreature(Jaina, 35.f, true))
            Speak(*jaina, *player, 69445);
    }

    void OnLogout(Player* player) override { TakeCrossing(*player); }
};

struct npc_krasarang_campaign_portal_receivers : ScriptedAI
{
    explicit npc_krasarang_campaign_portal_receivers(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto const* player = viewer->ToPlayer();
        if (!player)
            return false;
        if (me->GetEntry() == Fanlyr && me->GetMapId() == Teldrassil)
            return Eligible(*player, Routes[0]) && (player->GetQuestObjectiveData(Insertion, DarnassusCredit) || player->GetQuestRewardStatus(Insertion));
        if ((me->GetEntry() == Anduin || me->GetEntry() == Jaina) && me->GetMapId() == DalaranStory)
            return Eligible(*player, Routes[2]) && (player->GetQuestObjectiveData(KirinTor, Anduin) || player->GetQuestRewardStatus(KirinTor));
        return true;
    }
};

void AddSC_krasarang_campaign_portals()
{
    RegisterSpellScript(spell_krasarang_campaign_portal);
    RegisterSpellScript(spell_krasarang_darnassus_credit);
    RegisterSpellScript(spell_krasarang_dalaran_credit);
    RegisterCreatureAI(npc_krasarang_campaign_portal_receivers);
    new player_krasarang_campaign_arrival();
}
