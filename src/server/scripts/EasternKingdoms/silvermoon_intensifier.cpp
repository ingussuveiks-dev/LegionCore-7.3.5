#include "DB2Stores.h"
#include "GameObjectAI.h"
#include "GossipDef.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"

namespace
{
constexpr uint32 Quest = 32330, Silvermoon = 530, Mechanica = 68430, Aethas = 68086, Rommath = 68085;
constexpr uint32 LorThemar = 68084, Sha = 68259, Disc = 216484;
constexpr uint32 GossipAction = GOSSIP_ACTION_INFO_DEF + 1;
Position const Chamber{9851.f, -7517.f, -9.1524f, 4.7f};
Position const ShaPosition{9851.f, -7524.f, -9.1578f, 1.57f};

bool Active(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() && !player.HasPendingTeleport() &&
        player.GetMapId() == Silvermoon && player.GetTeam() == HORDE && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE;
}

bool TalkedToMages(Player const& player)
{
    return player.GetQuestObjectiveData(Quest, Mechanica) && player.GetQuestObjectiveData(Quest, Aethas) &&
        player.GetQuestObjectiveData(Quest, Rommath);
}

bool InChamber(Player const& player)
{
    return player.GetExactDist(&Chamber) < 30.f;
}

Creature* FindExperiment(Player& player)
{
    for (auto const& guid : *player.GetSummonList(Sha))
        if (auto* creature = ObjectAccessor::GetCreature(player, guid); creature && creature->IsAlive() &&
            creature->HasQuestObjectScope() && !creature->IsQuestObjectExpired() && !creature->IsDespawn())
            return creature;
    return nullptr;
}

void Whisper(Creature& speaker, Player& player, uint32 text)
{
    if (auto const* line = sBroadcastTextStore.LookupEntry(text))
        speaker.MonsterWhisper(DB2Manager::GetBroadcastTextValue(line, player.GetSession()->GetSessionDbLocaleIndex(), speaker.getGender()), player.GetGUID());
}

bool CanTalk(Player const& player, Creature const& actor)
{
    return Active(player) && player.IsWithinDistInMap(&actor, INTERACTION_DISTANCE) &&
        player.canSeeOrDetect(&actor) && player.IsWithinLOSInMap(&actor);
}

void UpdateDisc(Player& player)
{
    bool const eligible = Active(player) && InChamber(player) && TalkedToMages(player) &&
        !player.GetQuestObjectiveData(Quest, Sha) && !FindExperiment(player);
    if (auto* old = player.GetGameObjectbyId(Disc))
    {
        if ((eligible && old->getLootState() != GO_READY) || (!eligible && old->getLootState() != GO_ACTIVATED))
            old->Delete();
        return;
    }
    if (!eligible)
        return;

    auto disc = std::make_unique<GameObject>();
    auto* map = player.GetMap();
    if (!disc->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), Disc, map, player.GetPhaseMask(),
        Chamber, G3D::Quat(0.f, 0.f, std::sin(Chamber.GetOrientation() * .5f), std::cos(Chamber.GetOrientation() * .5f)), 255, GO_STATE_READY))
        return;

    disc->SetPhaseId(player.GetPhases(), false);
    disc->SetRespawnTime(0);
    disc->SetLootState(GO_READY);
    player.BindQuestObject(Quest, disc.get());
    if (!disc->EnableQuestScopedCollision() || !map->AddToMap(disc.get()))
    {
        disc->CleanupsBeforeDelete();
        return;
    }
    player.AddGameObject(disc.release());
}

bool StartExperiment(Player& player)
{
    auto const* properties = sSummonPropertiesStore.LookupEntry(2912);
    if (!properties)
        return false;
    auto sha = std::make_unique<TempSummon>(properties, &player, false);
    if (!sha->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), player.GetMap(), player.GetPhaseMask(),
        Sha, 0, player.GetTeam(), ShaPosition.GetPositionX(), ShaPosition.GetPositionY(), ShaPosition.GetPositionZ(), ShaPosition.GetOrientation()))
        return false;

    player.BindQuestObject(Quest, sha.get());
    if (!sha->HasQuestObjectScope())
        return false;
    sha->SetHomePosition(ShaPosition);
    sha->SetPhaseId(player.GetPhases(), false);
    sha->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    sha->InitStats(120000);
    sha->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    sha->setFaction(14);
    sha->SetReactState(REACT_AGGRESSIVE);
    if (!player.GetMap()->AddToMap(static_cast<Creature*>(sha.get())))
        return false;
    sha->InitSummon();
    auto* actor = sha.release();
    actor->AI()->AttackStart(&player);
    return true;
}

class npc_silvermoon_intensifier_mages : public CreatureScript
{
public:
    npc_silvermoon_intensifier_mages() : CreatureScript("npc_silvermoon_intensifier_mages") { }

    struct MageAI : ScriptedAI
    {
        explicit MageAI(Creature* creature) : ScriptedAI(creature) { }

        bool CanBeVisibleFor(WorldObject const* viewer) const override
        {
            auto const* player = viewer->ToPlayer();
            return player && player->GetTeam() == HORDE && player->IsActiveQuest(Quest);
        }

        void MoveInLineOfSight(Unit* visitor) override
        {
            if (auto* player = visitor->ToPlayer(); player && Active(*player) && me->GetEntry() != Mechanica &&
                player->IsWithinDistInMap(me, 24.f))
                UpdateDisc(*player);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override { return new MageAI(creature); }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!CanTalk(*player, *creature))
            return true;
        if (creature->GetEntry() == Mechanica)
        {
            player->TalkedToCreature(Mechanica, creature->GetGUID());
            player->SEND_GOSSIP_MENU(323300, creature->GetGUID());
            return true;
        }

        if (auto const* option = sBroadcastTextStore.LookupEntry(70063))
            player->ADD_GOSSIP_ITEM(GossipOptionNpc::None, DB2Manager::GetBroadcastTextValue(option,
                player->GetSession()->GetSessionDbLocaleIndex(), player->getGender()), GOSSIP_SENDER_MAIN, GossipAction);
        player->SEND_GOSSIP_MENU(323301, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN || action != GossipAction || !CanTalk(*player, *creature))
            return true;
        player->PlayerTalkClass->ClearMenus();
        bool const aethas = creature->GetEntry() == Aethas;
        if (!player->GetQuestObjectiveData(Quest, creature->GetEntry()))
            player->CastSpell(player, aethas ? 134862 : 134861, true);
        player->SEND_GOSSIP_MENU(aethas ? 323302 : 323303, creature->GetGUID());
        UpdateDisc(*player);
        return true;
    }
};

struct go_silvermoon_intensifier_disc : GameObjectAI
{
    explicit go_silvermoon_intensifier_disc(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* player) override
    {
        if (!Active(*player) || !InChamber(*player) || !TalkedToMages(*player) || player->GetQuestObjectiveData(Quest, Sha) ||
            go->GetOwnerGUID() != player->GetGUID() || !go->CanTargetQuestObject(player) || go->getLootState() != GO_READY ||
            !go->IsWithinDistInMap(player, go->GetInteractionDistance()) || !player->IsWithinLOSInMap(go) || FindExperiment(*player))
            return true;
        return !StartExperiment(*player);
    }
};

struct npc_silvermoon_intensifier_sha : ScriptedAI
{
    explicit npc_silvermoon_intensifier_sha(Creature* creature) : ScriptedAI(creature) { }

    Player* Owner() const
    {
        auto* summon = me->ToTempSummon();
        return summon && summon->GetSummoner() ? summon->GetSummoner()->ToPlayer() : nullptr;
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        auto* owner = Owner();
        if (!owner || !Active(*owner) || !InChamber(*owner) || me->IsQuestObjectExpired() ||
            !attacker || attacker->GetCharmerOrOwnerPlayerOrPlayerItself() != owner)
            damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        auto* owner = Owner();
        if (!owner || !Active(*owner) || !InChamber(*owner) || me->IsQuestObjectExpired())
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (!UpdateVictim())
            return;
        if (_bolts <= diff)
        {
            DoCastVictim(134878);
            _bolts = 3500;
        }
        else
            _bolts -= diff;
        DoMeleeAttackIfReady();
    }

    void JustDied(Unit* killer) override
    {
        auto* owner = Owner();
        if (!owner || !killer || killer->GetCharmerOrOwnerPlayerOrPlayerItself() != owner)
            return;
        if (auto* aethas = me->FindNearestCreature(Aethas, 20.f, true))
            Whisper(*aethas, *owner, 71004);
        if (auto* rommath = me->FindNearestCreature(Rommath, 20.f, true))
            Whisper(*rommath, *owner, 71003);
        if (auto* lorThemar = me->FindNearestCreature(LorThemar, 27.f, true))
        {
            Whisper(*lorThemar, *owner, 69795);
            owner->UpdateVisibilityOf(lorThemar);
        }
    }

private:
    uint32 _bolts = 2500;
};

struct npc_silvermoon_intensifier_lorthemar : ScriptedAI
{
    explicit npc_silvermoon_intensifier_lorthemar(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        auto const* player = viewer->ToPlayer();
        return player && player->GetTeam() == HORDE && player->GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE &&
            player->GetQuestObjectiveData(Quest, Sha);
    }
};
}

void AddSC_silvermoon_intensifier()
{
    new npc_silvermoon_intensifier_mages();
    RegisterGameObjectAI(go_silvermoon_intensifier_disc);
    RegisterCreatureAI(npc_silvermoon_intensifier_sha);
    RegisterCreatureAI(npc_silvermoon_intensifier_lorthemar);
}
