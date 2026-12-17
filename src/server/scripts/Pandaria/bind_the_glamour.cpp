#include "CreatureTextMgr.h"
#include "DB2Stores.h"
#include "Map.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"

namespace
{
constexpr uint32 MapId = 870;
constexpr uint32 QuestId = 31084;
constexpr uint32 ChiefSpawn = 238991;
constexpr uint32 RitualChief = 63118;
constexpr uint32 SummonChief = 123256;
constexpr uint32 ChiefProperties = 3053;
constexpr uint32 Parade = 130243;
constexpr uint32 ParadeScene = 80;
constexpr uint32 Chant = 122957;
constexpr uint32 BladeCredit = 63119;
constexpr uint32 RitualOption = GOSSIP_ACTION_INFO_DEF + QuestId;
constexpr uint32 InviteText = 62593;
constexpr uint32 Lifetime = 120000;
constexpr uint32 StrayTimeout = 5000;
Position const RitualSite{587.0f, 4000.0f, 204.214f, 0.0f};

bool CanFollow(Player& player)
{
    return player.IsAlive() && player.CanContact() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == MapId && !player.isInFlight();
}

bool NeedsRitual(Player& player)
{
    return CanFollow(player) && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(QuestId, BladeCredit);
}

bool MoveAlongVillagePath(Creature& actor, Position const& destination)
{
    auto* map = actor.GetMap();
    // Load the navigation tile across the ridge before calculating either leg.
    map->LoadGrid(690.0f, 4040.0f);
    map->LoadGrid(destination.GetPositionX(), destination.GetPositionY());
    PathGenerator route(&actor);
    route.SetPathLengthLimit(500.0f);
    if (!route.CalculatePath(destination) || route.GetPathType() != PATHFIND_NORMAL || route.GetPath().size() < 3)
        return false;

    Movement::MoveSplineInit movement(actor);
    movement.MovebyPath(route.GetPath());
    movement.SetWalk(false);
    return movement.Launch() > 0;
}

TempSummon* PublishChief(Player& player, Creature& publicChief)
{
    auto const* properties = sSummonPropertiesStore.LookupEntry(ChiefProperties);
    if (!properties)
        return nullptr;

    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    auto* map = publicChief.GetMap();
    Position const origin = publicChief.GetPosition();
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(),
            RitualChief, 0, player.GetTeam(), origin.GetPositionX(), origin.GetPositionY(), origin.GetPositionZ(), origin.GetOrientation()))
        return nullptr;

    actor->SetPhaseId(player.GetPhases(), false);
    actor->SetHomePosition(origin);
    actor->SetCreatorGUID(player.GetGUID());
    actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, SummonChief);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    player.BindQuestObject(QuestId, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;

    actor->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, 0);
    actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    actor->SetReactState(REACT_PASSIVE);
    actor->setActive(true);
    actor->InitStats(Lifetime);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;

    auto* summoned = actor.release();
    summoned->InitSummon();
    return summoned;
}

struct BindTheGlamourChief : ScriptedAI
{
    explicit BindTheGlamourChief(Creature* chief) : ScriptedAI(chief) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto found = _rituals.find(viewer->GetGUID());
        if (found == _rituals.end())
            return true;
        auto const* chief = me->GetMap()->GetCreature(found->second.Chief);
        return !chief || chief->IsDespawn() || chief->IsQuestObjectExpired();
    }

    void Start(Player& player)
    {
        if (!NeedsRitual(player) || _rituals.count(player.GetGUID()) || !player.IsWithinDistInMap(me, INTERACTION_DISTANCE) ||
            !player.InSamePhase(me) || !player.IsWithinLOSInMap(me) || !player.canSeeOrDetect(me))
            return;

        auto* chief = PublishChief(player, *me);
        if (!chief)
            return;
        if (!MoveAlongVillagePath(*chief, RitualSite))
        {
            chief->DespawnOrUnsummon();
            return;
        }

        _rituals.emplace(player.GetGUID(), Ritual{chief->GetGUID()});
        if (!me->isActiveObject())
        {
            me->setActive(true);
            _madeActive = true;
        }
        player.UpdateVisibilityOf(me);
        Speak(*chief, player, 0);
        player.CastSpell(&player, Parade, true);
    }

    void UpdateLifecycle(uint32 diff) override
    {
        for (auto current = _rituals.begin(); current != _rituals.end();)
        {
            auto* player = ObjectAccessor::GetPlayer(*me, current->first);
            auto* chief = me->GetMap()->GetCreature(current->second.Chief);
            if (player && chief && !chief->IsDespawn() && !chief->IsQuestObjectExpired() && Advance(*player, *chief, current->second, diff))
            {
                ++current;
                continue;
            }

            if (player)
                player->RemoveAurasDueToSpell(Chant, current->second.Chief);
            if (chief && !chief->IsDespawn())
                chief->DespawnOrUnsummon();
            current = _rituals.erase(current);
            if (player)
            {
                player->RemoveAurasDueToSpell(Parade);
                player->SendSpellScene(ParadeScene, nullptr, false, nullptr);
                player->UpdateVisibilityOf(me);
            }
        }

        if (_rituals.empty() && _madeActive)
        {
            me->setActive(false);
            _madeActive = false;
        }
    }

private:
    enum class Stage { Approach, Chanting, Return };

    struct Ritual
    {
        ObjectGuid Chief;
        Stage Current = Stage::Approach;
        uint32 Stray = 0;
        uint32 ChantRemaining = 0;
    };

    static void Speak(Creature& chief, Player& player, uint8 group)
    {
        sCreatureTextMgr->SendChat(&chief, group, player.GetGUID(), CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_PERSONAL);
    }

    bool Advance(Player& player, Creature& chief, Ritual& ritual, uint32 diff) const
    {
        if (ritual.Current == Stage::Return)
            return !chief.movespline->Finalized();
        if (!NeedsRitual(player) || !player.InSamePhase(&chief))
            return false;

        bool const atSite = chief.GetExactDist(RitualSite) < 3.0f;
        bool const canWitness = player.IsWithinDistInMap(&chief, 28.0f) && player.IsWithinLOSInMap(&chief);
        if (!player.IsWithinDistInMap(&chief, 55.0f) || (atSite && !canWitness))
        {
            ritual.Stray += diff;
            return ritual.Stray < StrayTimeout;
        }
        ritual.Stray = 0;

        if (ritual.Current == Stage::Approach)
        {
            if (!chief.movespline->Finalized())
                return true;
            if (!atSite)
                return false;
            chief.SetFacingToObject(&player);
            chief.HandleEmoteCommand(EMOTE_ONESHOT_SPELL_CAST);
            if (chief.CastSpell(&player, Chant, true) != SPELL_CAST_OK)
                return false;
            ritual.Current = Stage::Chanting;
            ritual.ChantRemaining = 10000;
            return true;
        }

        if (ritual.ChantRemaining > diff)
        {
            ritual.ChantRemaining -= diff;
            return true;
        }

        if (!atSite || !canWitness)
            return false;
        Speak(chief, player, 1);
        player.RemoveAurasDueToSpell(Chant, chief.GetGUID());
        player.KilledMonsterCredit(BladeCredit);
        ritual.Current = Stage::Return;
        return MoveAlongVillagePath(chief, me->GetPosition());
    }

    std::unordered_map<ObjectGuid, Ritual> _rituals;
    bool _madeActive = false;
};

class npc_bind_the_glamour_chief : public CreatureScript
{
public:
    npc_bind_the_glamour_chief() : CreatureScript("npc_bind_the_glamour_chief") { }

    CreatureAI* GetAI(Creature* chief) const override
    {
        if (chief->GetDBTableGUIDLow() == ChiefSpawn && chief->GetMapId() == MapId)
            return new BindTheGlamourChief(chief);
        return new ScriptedAI(chief);
    }

    bool OnGossipHello(Player* player, Creature* chief) override
    {
        auto const* invite = sBroadcastTextStore.LookupEntry(InviteText);
        if (!invite || chief->GetDBTableGUIDLow() != ChiefSpawn || !NeedsRitual(*player))
            return false;

        player->PrepareGossipMenu(chief, chief->GetCreatureTemplate()->GossipMenuId, true);
        player->ADD_GOSSIP_ITEM(GossipOptionNpc::None,
            DB2Manager::GetBroadcastTextValue(invite, player->GetSession()->GetSessionDbLocaleIndex(), player->getGender()),
            GOSSIP_SENDER_MAIN, RitualOption);
        player->SendPreparedGossip(chief);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* chief, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != RitualOption)
            return false;

        player->PlayerTalkClass->SendCloseGossip();
        if (auto* guide = dynamic_cast<BindTheGlamourChief*>(chief->AI()))
            guide->Start(*player);
        return true;
    }
};
}

void AddSC_bind_the_glamour()
{
    new npc_bind_the_glamour_chief();
}
