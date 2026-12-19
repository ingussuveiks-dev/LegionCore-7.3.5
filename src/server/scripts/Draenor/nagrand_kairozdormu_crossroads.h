#ifndef LEGIONCORE_NAGRAND_KAIROZDORMU_CROSSROADS_H
#define LEGIONCORE_NAGRAND_KAIROZDORMU_CROSSROADS_H

#include "ChatTextBuilder.h"
#include "KairozdormuTrail.h"
#include "ObjectVisitors.hpp"

namespace KairozdormuTrail
{
namespace
{
constexpr uint32 ConversationProperties = 3054;
constexpr uint32 Greeting = 86978, GreetingSound = 43840;
constexpr uint32 FollowTrail = 86980, FollowTrailSound = 44967;
Position const ChromieAtCrossroads{3530.0f, 4931.0f, 99.7602f, 3.42f};
Position const ChromieInGlade{3735.75f, 4067.0f, 216.742f, 3.27f};

bool AtSite(Creature const& actor, uint32 entry, Position const& site)
{
    return actor.GetMapId() == MapId && actor.GetEntry() == entry &&
        actor.GetHomePosition().GetExactDist(&site) <= 5.0f;
}

Creature* FindActor(Player& owner, uint32 entry, Position const& site)
{
    for (auto const& guid : *owner.GetSummonList(entry))
        if (auto* actor = owner.GetMap()->GetCreature(guid); actor && AtSite(*actor, entry, site) &&
            !actor->IsDespawn() && !actor->IsQuestObjectExpired() && actor->IsAlive())
            return actor;
    return nullptr;
}

enum class ActorRole { Questgiver, Vision, FlyingVision, Ambush };

struct ActorOptions
{
    ActorRole Role = ActorRole::Questgiver;
    uint32 Quest = 0;
    uint32 Lifetime = 0;
    uint32 Properties = ConversationProperties;
    uint32 Spell = 0;
    uint64 Health = 0;
};

TempSummon* PlaceActor(Player& owner, uint32 entry, Position const& position, ActorOptions const& options = {})
{
    auto const* properties = sSummonPropertiesStore.LookupEntry(options.Properties);
    if (!properties)
        return nullptr;

    Map* map = owner.GetMap();
    map->LoadGrid(position.GetPositionX(), position.GetPositionY());
    auto summon = std::make_unique<TempSummon>(properties, &owner, false);
    if (!summon->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, owner.GetPhaseMask(),
        entry, 0, owner.GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    summon->SetHomePosition(position);
    summon->SetCreatedBySpell(options.Spell);
    summon->SetPhaseId(owner.GetPhases(), false);
    summon->AddPlayerInPersonnalVisibilityList(owner.GetGUID());
    if (options.Quest)
    {
        owner.BindQuestObject(options.Quest, summon.get());
        if (!summon->HasQuestObjectScope())
            return nullptr;
    }

    summon->SetReactState(REACT_PASSIVE);
    if (options.Role == ActorRole::Vision || options.Role == ActorRole::FlyingVision)
    {
        summon->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, 0);
        summon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    }
    if (options.Role == ActorRole::FlyingVision)
    {
        summon->SetCanFly(true);
        summon->SetDisableGravity(true);
    }

    summon->InitStats(options.Lifetime);
    if (options.Health)
    {
        summon->SetCreateHealth(options.Health);
        summon->SetMaxHealth(options.Health);
        summon->SetFullHealth();
    }
    if (!map->AddToMap(static_cast<Creature*>(summon.get())))
    {
        owner.GetSummonList(entry)->remove(summon->GetGUID());
        return nullptr;
    }

    summon->InitSummon();
    return summon.release();
}

void Speak(Creature& speaker, Player& player, uint32 text, uint32 sound)
{
    Trinity::BroadcastTextBuilder builder(&speaker, CHAT_MSG_MONSTER_SAY, text, &player);
    Trinity::LocalizedPacketDo<Trinity::BroadcastTextBuilder> localized(builder);
    localized(&player);
    if (sound)
        speaker.PlayDirectSound(sound, &player);
}

constexpr uint32 TarnishedRoleMenu = 16887, SpiritOfKairozdormu = 84744;
Position const KairozArena{3742.f, 4070.f, 216.742f, 3.27f};
bool CanSelectTarnishedRole(Player& player, Creature const& actor);
bool StartTarnishedBronze(Player& player, Creature& actor, uint32 role);

struct npc_nagrand_kairozdormu_crossroads : ScriptedAI
{
    explicit npc_nagrand_kairozdormu_crossroads(Creature* creature) : ScriptedAI(creature) { }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        if (AtSite(*me, Khadgar, Crossroads) && quest->GetQuestId() == DragonsTale)
            Speak(*me, *player, FollowTrail, FollowTrailSound);
        if (AtSite(*me, Khadgar, Glade) && quest->GetQuestId() == TarnishedBronze)
            if (auto* chromie = FindActor(*player, Chromie, Glade))
                Speak(*chromie, *player, 86318, 43847);
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        auto& current = player->PlayerTalkClass->GetGossipMenu();
        if (menu != TarnishedRoleMenu || menu != current.GetMenuId() || !current.GetItem(option) ||
            !CanSelectTarnishedRole(*player, *me))
            return;

        auto const offer = _roleOffer.lock();
        if (!offer || offer->load() || offer != player->GetQuestCancellationReceipt(TarnishedBronze))
            return;

        if (StartTarnishedBronze(*player, *me, option))
        {
            _roleOffer.reset();
            player->PlayerTalkClass->ClearMenus();
            player->PlayerTalkClass->SendCloseGossip();
        }
    }

    void RememberRoleOffer(Player& player)
    {
        _roleOffer = player.GetQuestCancellationReceipt(TarnishedBronze);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        auto* summon = me->ToTempSummon();
        if (!summon || me->GetMapId() != MapId)
            return;

        bool const atCrossroads = AtSite(*me, me->GetEntry(), Crossroads);
        if (!atCrossroads && !AtSite(*me, me->GetEntry(), Glade))
            return;
        Position const& site = atCrossroads ? Crossroads : Glade;
        auto* summoner = summon->GetSummoner();
        auto* player = summoner ? summoner->ToPlayer() : nullptr;
        if (!player || player->GetMap() != me->GetMap() ||
            !(atCrossroads ? CanMeet(*player) : CanMeetInGlade(*player)) || player->GetExactDist(&site) > DepartureRange)
        {
            summon->UnSummon();
            return;
        }

        if (atCrossroads && !_greeted && me->GetEntry() == Chromie && player->IsActiveQuest(FugitiveDragon) &&
            me->IsWithinDistInMap(player, 18.0f) && me->IsWithinLOSInMap(player))
        {
            _greeted = true;
            Speak(*me, *player, Greeting, GreetingSound);
        }
    }

private:
    bool _greeted = false;
    std::weak_ptr<QuestCancellationReceipt const> _roleOffer;
};

class KairozdormuQuestgiverScript final : public CreatureScript
{
public:
    KairozdormuQuestgiverScript() : CreatureScript("npc_nagrand_kairozdormu_crossroads") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_nagrand_kairozdormu_crossroads(creature);
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!CanSelectTarnishedRole(*player, *creature))
            return false;
        auto* ai = dynamic_cast<npc_nagrand_kairozdormu_crossroads*>(creature->AI());
        if (!ai)
            return false;
        ai->RememberRoleOffer(*player);
        player->PrepareGossipMenu(creature, TarnishedRoleMenu, true);
        player->SendPreparedGossip(creature);
        return true;
    }
};

class player_nagrand_kairozdormu_crossroads : public PlayerScript
{
public:
    player_nagrand_kairozdormu_crossroads() : PlayerScript("player_nagrand_kairozdormu_crossroads") { }

    void OnUpdate(Player* player, uint32 /*diff*/) override
    {
        if (!IsPresent(*player))
            return;

        if (player->GetExactDist(&Crossroads) <= ApproachRange && CanMeet(*player))
            PlacePair(*player, Crossroads, ChromieAtCrossroads);
        if (player->GetExactDist(&Glade) <= ApproachRange && CanMeetInGlade(*player) &&
            !FindActor(*player, SpiritOfKairozdormu, KairozArena))
            PlacePair(*player, Glade, ChromieInGlade);
    }

    void OnBeforeLogout(Player* player) override
    {
        if (player->GetMapId() != MapId)
            return;
        for (auto const* site : {&Crossroads, &Glade})
            for (auto entry : {Khadgar, Chromie})
                if (auto* actor = FindActor(*player, entry, *site))
                    actor->DespawnOrUnsummon();
    }

private:
    void PlacePair(Player& player, Position const& khadgar, Position const& chromie)
    {
        if (!FindActor(player, Khadgar, khadgar))
            PlaceActor(player, Khadgar, khadgar);
        if (!FindActor(player, Chromie, chromie))
            PlaceActor(player, Chromie, chromie);
    }
};
}

void AddSC_nagrand_kairozdormu_crossroads()
{
    new KairozdormuQuestgiverScript();
    new player_nagrand_kairozdormu_crossroads();
}
}

#endif
