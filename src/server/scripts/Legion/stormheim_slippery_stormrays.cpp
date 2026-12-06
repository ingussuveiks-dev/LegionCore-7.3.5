#include <unordered_set>

#include "DB2Stores.h"
#include "GameObject.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Optional.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "QuestData.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace
{
constexpr uint32 MapId = 1220, AreaId = 7847, BaitPile = 247875;
constexpr uint32 School = 104321, StunnedFish = 104322;
constexpr uint32 BaitOverride = 226650, FishBomb = 206417, SummonFish = 206425, FishProperties = 1362;
constexpr float SchoolRadius = 4.f;
constexpr uint8 FishPerSchool = 6;

bool HasActiveStormrays(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && player.GetMapId() == MapId && player.GetAreaId() == AreaId &&
        player.GetQuestStatus(QUEST_SLIPPERY_STORMRAYS) == QUEST_STATUS_INCOMPLETE &&
        player.FindQuestSlot(QUEST_SLIPPERY_STORMRAYS) < MAX_QUEST_LOG_SIZE &&
        player.CanRewardWorldQuest(sQuestDataStore->GetQuestTemplate(QUEST_SLIPPERY_STORMRAYS));
}

void RefreshBaitAction(Player& player)
{
    bool const hasAction = player.HasAura(BaitOverride, player.GetGUID());
    if (!hasAction && player.GetMapId() != MapId)
        return;

    if (!HasActiveStormrays(player) || !player.HasItemCount(ITEM_BOOM_BAIT))
    {
        if (hasAction)
            player.RemoveAurasDueToSpell(BaitOverride, player.GetGUID());
        return;
    }

    if (!hasAction && !player.HasAuraType(SPELL_AURA_OVERRIDE_SPELLS))
        player.CastSpell(&player, BaitOverride, true);
}

Creature* TargetSchool(Player& player, WorldLocation const* destination, float range)
{
    if (!destination || (destination->GetMapId() != MAPID_INVALID && destination->GetMapId() != MapId) ||
        !HasActiveStormrays(player) || player.GetVehicle() ||
        !player.HasItemCount(ITEM_BOOM_BAIT) || !player.HasAura(BaitOverride, player.GetGUID()) ||
        !player.IsWithinDist3d(destination, range))
        return nullptr;

    std::list<Creature*> schools;
    player.GetCreatureListWithEntryInGrid(schools, School, range + SchoolRadius);
    float bestDistance = SchoolRadius;
    Creature* result = nullptr;
    for (Creature* school : schools)
    {
        float distance = school->GetExactDist(destination);
        if (distance < bestDistance && school->IsAlive() && !school->IsDespawn() && school->GetAreaId() == AreaId &&
            school->GetDBTableGUIDLow() && player.IsWithinDistInMap(school, range) &&
            player.InSamePhase(school) && player.IsWithinLOSInMap(school))
        {
            bestDistance = distance;
            result = school;
        }
    }
    return result;
}

void LaunchStunnedFish(Player& player, Creature& school)
{
    Map& map = *player.GetMap();
    auto const* properties = sSummonPropertiesStore.LookupEntry(FishProperties);
    auto const* summonSpell = sSpellMgr->GetSpellInfo(SummonFish);
    if (!properties || !summonSpell || summonSpell->GetDuration() <= 0)
        return;

    Position center = school.GetPosition();
    float const towardPlayer = school.GetAngle(&player);
    float const distance = std::min(12.f, school.GetExactDist2d(&player) * 0.8f);
    center.m_positionX += distance * std::cos(towardPlayer);
    center.m_positionY += distance * std::sin(towardPlayer);
    std::array<Position, FishPerSchool> landings;
    auto placeFish = [&](Position const& from)
    {
        for (uint8 i = 0; i < FishPerSchool; ++i)
        {
            float const angle = towardPlayer + float(i) * float(M_PI) / 3.f;
            float const x = from.GetPositionX() + 2.5f * std::cos(angle);
            float const y = from.GetPositionY() + 2.5f * std::sin(angle);
            float const height = map.GetHeight(x, y, std::max(school.GetPositionZ(), player.GetPositionZ()) + 3.f, true, 10.f);
            if (height <= INVALID_HEIGHT || std::abs(height - school.GetPositionZ()) > 7.f)
                return false;
            landings[i].Relocate(x, y, height + 0.15f, angle);
        }
        return true;
    };
    if (!placeFish(center) && !placeFish(school.GetPosition()))
        return;

    std::vector<TempSummon*> fish;
    for (uint8 i = 0; i < FishPerSchool; ++i)
    {
        TempSummon* stunned = map.SummonCreature(StunnedFish, school.GetPosition(), properties,
            uint32(summonSpell->GetDuration()), &player, school.GetGUID(), SummonFish, 0, player.GetGUID());
        if (!stunned)
        {
            for (TempSummon* created : fish)
                created->DespawnOrUnsummon();
            return;
        }
        player.BindQuestObject(QUEST_SLIPPERY_STORMRAYS, stunned);
        fish.push_back(stunned);
    }

    player.CastSpell(&school, FishBomb, true);
    for (uint8 i = 0; i < FishPerSchool; ++i)
        fish[i]->GetMotionMaster()->MoveJump(landings[i], 10.f, 7.f);
    school.DespawnOrUnsummon();
}
}

class spell_stormheim_boom_bait : public SpellScript
{
    PrepareSpellScript(spell_stormheim_boom_bait);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({BaitOverride, FishBomb, SummonFish}) && sSummonPropertiesStore.LookupEntry(FishProperties);
    }

    SpellCastResult CheckTarget()
    {
        Player* player = GetCaster()->ToPlayer();
        return player && TargetSchool(*player, GetExplTargetDest(), GetSpellInfo()->GetMaxRange(false, player)) ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void BombSchool()
    {
        if (Player* player = GetCaster()->ToPlayer())
            if (Creature* school = TargetSchool(*player, GetExplTargetDest(), GetSpellInfo()->GetMaxRange(false, player)))
                LaunchStunnedFish(*player, *school);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_stormheim_boom_bait::CheckTarget);
        AfterCast += SpellCastFn(spell_stormheim_boom_bait::BombSchool);
    }
};

struct npc_stormheim_stunned_stormray : PassiveAI
{
    explicit npc_stormheim_stunned_stormray(Creature* creature) : PassiveAI(creature) { }

    void OnSpellClick(Unit* clicker) override
    {
        Player* player = clicker ? clicker->ToPlayer() : nullptr;
        TempSummon* fish = me->ToTempSummon();
        if (_collected || !player || !fish || !fish->IsAlive() || fish->IsDespawn() || !fish->movespline->Finalized() ||
            fish->GetSummonerGUID() != player->GetGUID() || fish->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonFish ||
            !fish->HasQuestObjectScope() || !fish->CanTargetQuestObject(player) || !HasActiveStormrays(*player) ||
            !player->HasItemCount(ITEM_BOOM_BAIT) || !player->InSamePhase(fish) ||
            !player->IsWithinDistInMap(fish, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(fish))
            return;

        _collected = true;
        if (player->AddItem(ITEM_STUNNED_STORMRAY, 1))
            fish->DespawnOrUnsummon();
        else
            _collected = false;
    }

private:
    bool _collected = false;
};

class player_stormheim_slippery_stormrays : public PlayerScript
{
public:
    player_stormheim_slippery_stormrays() : PlayerScript("player_stormheim_slippery_stormrays") { }

    void OnLootItem(Player* player, Item* item, uint32) override
    {
        if (!item || item->GetEntry() != ITEM_BOOM_BAIT)
            return;
        if (GameObject const* pile = ObjectAccessor::GetGameObject(*player, player->GetLootGUID()); pile && pile->GetEntry() == BaitPile)
            RefreshBaitAction(*player);
    }

    void OnUpdate(Player* player, uint32) override { RefreshBaitAction(*player); }

    void OnQuestComplete(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_SLIPPERY_STORMRAYS)
            player->RemoveAurasDueToSpell(BaitOverride, player->GetGUID());
    }
};

void AddSC_stormheim_slippery_stormrays()
{
    RegisterSpellScript(spell_stormheim_boom_bait);
    RegisterCreatureAI(npc_stormheim_stunned_stormray);
    new player_stormheim_slippery_stormrays();
}
