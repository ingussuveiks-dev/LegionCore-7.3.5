#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestObjectScope.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"
#include <array>

namespace
{
constexpr uint32 MapId = 0, Zone = 4922, Quest = 28378, Credit = 48489;
constexpr uint32 Fanny = 48499, Keegan = 48500, StoryProperties = 719, LeavePoint = 1;
constexpr uint64 FannySpawn = 14620018;
Position const KeeganSite{-3255.f, -4288.f, 160.494f, 4.71f};
Position const CavePassage{-3250.f, -4286.f, 160.54f, 1.06f};

bool NeedsRescue(Player& player)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetTeam() == ALLIANCE && player.GetMapId() == MapId && player.GetZoneId() == Zone &&
        player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE;
}

Creature* PersonalFanny(Player& player)
{
    for (auto const& guid : *player.GetSummonList(Fanny))
        if (auto actor = ObjectAccessor::GetCreature(player, guid); actor && actor->IsAlive() &&
            !actor->IsDespawn() && actor->HasQuestObjectScope() && !actor->IsQuestObjectExpired())
            return actor;
    return nullptr;
}

TempSummon* PublishActor(Player& player, uint32 entry, Position const& position)
{
    auto properties = sSummonPropertiesStore.LookupEntry(StoryProperties);
    if (!properties)
        return nullptr;
    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    Map* map = player.GetMap();
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map,
        player.GetPhaseMask(), entry, 0, player.GetTeam(), position.GetPositionX(), position.GetPositionY(),
        position.GetPositionZ(), position.GetOrientation()))
        return nullptr;
    player.BindQuestObject(Quest, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;
    actor->SetHomePosition(position);
    actor->SetPhaseId(player.GetPhases(), false);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    actor->SetReactState(REACT_PASSIVE);
    actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_NPC);
    actor->setActive(true);
    actor->InitStats(30000);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    actor->InitSummon();
    return actor.release();
}

void Speak(Creature& speaker, Player const& player, uint32 text)
{
    CreatureTextEntry message{};
    message.BroadcastTextID = text;
    sCreatureTextMgr->SendText(&speaker, &message, player.GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
}

struct npc_glopgut_fanny : ScriptedAI
{
    explicit npc_glopgut_fanny(Creature* actor) : ScriptedAI(actor) { }

    bool CanBeVisibleFor(WorldObject const* seer) const override
    {
        if (me->ToTempSummon() || me->GetDBTableGUIDLow() != FannySpawn)
            return ScriptedAI::CanBeVisibleFor(seer);
        auto unit = seer ? seer->ToUnit() : nullptr;
        auto player = unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        return player && NeedsRescue(*player) && !PersonalFanny(*player) && ScriptedAI::CanBeVisibleFor(seer);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        auto player = who->ToPlayer();
        if (!player || me->GetDBTableGUIDLow() != FannySpawn || !NeedsRescue(*player) ||
            !player->canSeeOrDetect(me) || !me->IsWithinDistInMap(player, 9.0f) ||
            !me->IsWithinLOSInMap(player) || PersonalFanny(*player))
            return;

        auto fanny = PublishActor(*player, Fanny, me->GetPosition());
        if (!fanny || !fanny->IsAIEnabled)
        {
            if (fanny)
                fanny->UnSummon();
            return;
        }
        auto keegan = PublishActor(*player, Keegan, KeeganSite);
        if (!keegan)
        {
            fanny->UnSummon();
            return;
        }
        fanny->AI()->SetGUID(keegan->GetGUID(), 0);
        player->UpdateVisibilityForPlayer();
    }

    void SetGUID(ObjectGuid const& guid, int32) override { _keegan = guid; }

    void UpdateAI(uint32 diff) override
    {
        if (!me->ToTempSummon() || _finished)
            return;
        Player* player = Witness();
        Creature* keegan = me->GetMap()->GetCreature(_keegan);
        if (!player || !keegan || keegan->IsQuestObjectExpired())
        {
            Finish(0);
            return;
        }
        if (diff < _timer)
        {
            _timer -= diff;
            return;
        }
        if (_leaving)
        {
            Finish(0);
            return;
        }
        static constexpr std::array<uint32, 5> Lines{{48736,48739,48737,48740,48738}};
        Creature* speaker = _line % 2 == 0 ? me : keegan;
        speaker->SetFacingToObject(_line == 0 ? static_cast<Unit*>(player) : (speaker == me ? keegan : me));
        Speak(*speaker, *player, Lines[_line++]);
        _timer = 2300;
        if (_line == Lines.size())
        {
            _leaving = true;
            _timer = 9500;
            me->SetWalk(true);
            me->GetMotionMaster()->MovePoint(LeavePoint, CavePassage);
        }
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type != POINT_MOTION_TYPE || point != LeavePoint || !_leaving || _finished ||
            me->GetExactDist(&CavePassage) > 2.0f)
            return;
        Player* player = Witness();
        Creature* keegan = me->GetMap()->GetCreature(_keegan);
        if (!player || !keegan || keegan->IsQuestObjectExpired())
        {
            Finish(0);
            return;
        }
        keegan->SetFacingToObject(player);
        Speak(*keegan, *player, 48741);
        player->RewardPlayerAndGroupAtEvent(Credit, me);
        Finish(3000);
    }

private:
    Player* Witness() const
    {
        auto player = ObjectAccessor::GetPlayer(*me, me->ToTempSummon()->GetSummonerGUID());
        return player && NeedsRescue(*player) && !me->IsQuestObjectExpired() &&
            me->IsWithinDistInMap(player, 20.0f) && me->IsWithinLOSInMap(player) ? player : nullptr;
    }

    void Finish(uint32 delay)
    {
        _finished = true;
        if (auto keegan = me->GetMap()->GetCreature(_keegan))
            keegan->DespawnOrUnsummon(delay);
        me->DespawnOrUnsummon(delay);
    }

    ObjectGuid _keegan;
    uint32 _timer = 400;
    std::size_t _line = 0;
    bool _leaving = false;
    bool _finished = false;
};
}

void AddSC_glopgut_rescue()
{
    RegisterCreatureAI(npc_glopgut_fanny);
}
