#ifndef LEGION_GRADUATION_SPEECH_H
#define LEGION_GRADUATION_SPEECH_H

#include "ChatTextBuilder.h"
#include "GameObjectAI.h"
#include "TemporarySummon.h"
#include "WorldSession.h"

namespace GraduationSpeech
{
constexpr uint32 Quest = 25315, Credit = 40618;
constexpr uint32 MapId = 1, Area = 4996, Podium = 202996, PodiumSpawn = 180448;
constexpr uint32 Speech = 74948, LinkedAura = 94441;
constexpr uint32 Initiate = 40185, Enforcer = 39749;
constexpr uint32 RiotDuration = 15000;

struct Response
{
    uint32 Spell;
    uint32 FirstLine;
    uint32 LastLine;
    uint32 Emote;
};

constexpr std::array<Response, 3> Responses{{
    {74934, 40174, 40177, EMOTE_STATE_SIT},
    {74935, 40178, 40183, EMOTE_ONESHOT_EXCLAMATION},
    {74937, 40184, 40187, EMOTE_ONESHOT_LAUGH}
}};

struct Attempt
{
    std::shared_ptr<QuestCancellationReceipt const> Receipt;
    std::vector<ObjectGuid> Audience;
    std::vector<ObjectGuid> Enforcers;
    ObjectGuid Speaker;
    uint32 Answer = 0;
    uint32 Time = 3000;
    bool Started = false;
    bool Finished = false;
};

inline bool InReach(Player& player, GameObject const& podium)
{
    return player.IsInWorld() && player.IsAlive() && player.CanContact() && !player.IsSpectator() &&
        podium.GetMapId() == MapId && podium.GetAreaId() == Area && podium.GetDBTableGUIDLow() == PodiumSpawn &&
        player.IsWithinDistInMap(&podium, 6.0f) && player.IsWithinLOSInMap(&podium);
}

inline bool SendLine(Unit& speaker, Player& player, uint32 text)
{
    auto line = sBroadcastTextStore.LookupEntry(text);
    if (!line || !ConditionMgr::IsPlayerMeetingCondition(&player, line->ConditionID))
        return false;
    Trinity::BroadcastTextBuilder build(&speaker, CHAT_MSG_MONSTER_SAY, text, &player);
    std::unique_ptr<WorldPackets::Packet> packet(build(player.GetSession()->GetSessionDbLocaleIndex()));
    player.SendDirectMessage(packet->Write());
    return true;
}

inline void ReleasePodium(Player& player)
{
    player.RemoveAurasDueToSpell(Speech, player.GetGUID());
    player.RemoveAurasDueToSpell(LinkedAura, player.GetGUID());
}

class go_q25315_initiation_podium : public GameObjectAI
{
public:
    explicit go_q25315_initiation_podium(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* player) override
    {
        if (!player || !InReach(*player, *go) || player->isInCombat() || player->HasPendingTeleport() ||
            player->HasAura(Speech) || player->GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE)
            return true;

        auto prior = _attempts.find(player->GetGUID());
        if (prior != _attempts.end())
        {
            if (!prior->second.Started || prior->second.Finished)
                return true;
            Despawn(prior->second);
            _attempts.erase(prior);
        }

        auto receipt = player->GetQuestCancellationReceipt(Quest);
        if (!receipt || receipt->load())
            return true;
        _attempts[player->GetGUID()].Receipt = std::move(receipt);
        return false; // The type-22 podium casts its original spell for the player.
    }

    Attempt* Find(Player& player)
    {
        auto attempt = _attempts.find(player.GetGUID());
        if (attempt == _attempts.end() || attempt->second.Finished || !InReach(player, *go) ||
            player.isInCombat() || player.GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE ||
            attempt->second.Receipt->load() || player.GetQuestCancellationReceipt(Quest) != attempt->second.Receipt)
            return nullptr;
        return &attempt->second;
    }

    bool CanAnswer(Player& player)
    {
        auto attempt = Find(player);
        return attempt && attempt->Answer && player.HasAura(Speech, player.GetGUID()) &&
            GetLiveActor(player, attempt->Speaker);
    }

    void Answer(Player& player, uint32 spell)
    {
        auto attempt = Find(player);
        if (!attempt || !attempt->Answer || !player.HasAura(Speech, player.GetGUID()))
            return;
        Creature* speaker = GetLiveActor(player, attempt->Speaker);
        if (!speaker)
            return;

        bool const correct = spell == attempt->Answer;
        attempt->Answer = 0;
        attempt->Speaker.Clear();
        SendLine(*speaker, player, correct ? urand(40191, 40194) : urand(40195, 40199));
        if (!correct)
            return;

        // A speech response belongs only to its speaker. It is not a group kill.
        player.KilledMonsterCredit(Credit);
        if (player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE)
        {
            attempt->Finished = true;
            attempt->Time = RiotDuration;
            StartRiot(player, *attempt);
            ReleasePodium(player);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        for (auto current = _attempts.begin(); current != _attempts.end();)
        {
            Attempt& attempt = current->second;
            Player* player = ObjectAccessor::GetPlayer(*go, current->first);
            if (!player || attempt.Receipt->load() || !Update(*player, attempt, diff))
            {
                Despawn(attempt);
                if (player)
                    ReleasePodium(*player);
                current = _attempts.erase(current);
            }
            else
                ++current;
        }
    }

private:
    Creature* GetLiveActor(Player& player, ObjectGuid const& guid) const
    {
        auto actor = ObjectAccessor::GetCreature(*go, guid);
        if (actor && actor->IsAlive() && !actor->IsDespawn() && !actor->IsQuestObjectExpired() &&
            actor->IsWithinDistInMap(&player, 26.0f) && actor->IsWithinLOSInMap(&player))
            return actor;
        return nullptr;
    }

    bool SpawnGroup(Player& player, uint8 group, uint32 entry, std::vector<ObjectGuid>& actors)
    {
        auto rows = sObjectMgr->GetSummonGroup(Podium, SUMMONER_TYPE_GAMEOBJECT, group);
        auto properties = sSummonPropertiesStore.LookupEntry(64);
        if (!rows || rows->empty() || !properties)
            return false;

        for (TempSummonData const& row : *rows)
        {
            if (row.entry != entry)
                return false;
            auto actor = std::make_unique<TempSummon>(properties, &player, false);
            Map* map = player.GetMap();
            Position const& position = row.pos;
            if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map,
                player.GetPhaseMask(), entry, 0, player.GetTeam(), position.GetPositionX(), position.GetPositionY(),
                position.GetPositionZ(), position.GetOrientation()))
                return false;
            actor->SetPhaseId(player.GetPhases(), false);
            actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
            player.BindQuestObject(Quest, actor.get());
            actor->SetTempSummonType(row.sumType);
            actor->InitStats(row.time);
            actor->SetReactState(REACT_PASSIVE);
            actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
            if (!map->AddToMap(static_cast<Creature*>(actor.get())))
                return false;
            actor->InitSummon();
            actors.push_back(actor.release()->GetGUID());
        }
        return true;
    }

    bool Update(Player& player, Attempt& attempt, uint32 diff)
    {
        if (attempt.Finished)
        {
            if (attempt.Time <= diff || !player.IsInWorld() || player.GetMap() != go->GetMap())
                return false;
            attempt.Time -= diff;
            return true;
        }
        if (!Find(player))
            return false;
        bool ready = player.HasAura(Speech, player.GetGUID()) && !player.HasPendingTeleport();
        if (ready && !attempt.Started)
        {
            auto landing = sSpellMgr->GetSpellTargetPosition(Speech);
            ready = landing && landing->target_mapId == player.GetMapId() &&
                player.GetExactDist(landing->target_X, landing->target_Y, landing->target_Z) < 0.8f;
        }
        if (!ready)
        {
            if (attempt.Started || attempt.Time <= diff)
                return false;
            attempt.Time -= diff;
            return true;
        }
        if (!attempt.Started)
        {
            if (!SpawnGroup(player, 0, Initiate, attempt.Audience))
                return false;
            attempt.Started = true;
            attempt.Time = 1000;
        }
        if (attempt.Time > diff)
        {
            attempt.Time -= diff;
            return true;
        }

        std::vector<Creature*> speakers;
        for (ObjectGuid const& guid : attempt.Audience)
            if (Creature* actor = GetLiveActor(player, guid))
                speakers.push_back(actor);
        if (speakers.empty())
            return false;
        Creature* speaker = speakers[urand(0, uint32(speakers.size() - 1))];
        Response const& response = Responses[urand(0, uint32(Responses.size() - 1))];
        if (!SendLine(*speaker, player, urand(response.FirstLine, response.LastLine)))
            return false;
        speaker->HandleEmoteCommand(response.Emote);
        attempt.Speaker = speaker->GetGUID();
        attempt.Answer = response.Spell;
        attempt.Time = 10000;
        return true;
    }

    void StartRiot(Player& player, Attempt& attempt)
    {
        if (!SpawnGroup(player, 1, Enforcer, attempt.Enforcers))
            return;
        for (size_t index = 0; index < attempt.Enforcers.size(); ++index)
        {
            Creature* enforcer = GetLiveActor(player, attempt.Enforcers[index]);
            Creature* initiate = GetLiveActor(player, attempt.Audience[index % attempt.Audience.size()]);
            if (!enforcer || !initiate || !enforcer->IsAIEnabled || !initiate->IsAIEnabled)
                continue;
            enforcer->AI()->AttackStart(initiate);
            initiate->AI()->AttackStart(enforcer);
        }
    }

    void Despawn(Attempt const& attempt)
    {
        for (auto const* actors : {&attempt.Audience, &attempt.Enforcers})
            for (ObjectGuid const& guid : *actors)
                if (Creature* actor = ObjectAccessor::GetCreature(*go, guid))
                    actor->DespawnOrUnsummon();
    }

    std::unordered_map<ObjectGuid, Attempt> _attempts;
};

inline go_q25315_initiation_podium* FindPodium(Player& player)
{
    if (GameObject* podium = player.FindNearestGameObject(Podium, 8.0f))
        return dynamic_cast<go_q25315_initiation_podium*>(podium->AI());
    return nullptr;
}

class spell_q25315_podium_cast : public SpellScript
{
    PrepareSpellScript(spell_q25315_podium_cast);

    SpellCastResult Check()
    {
        Player* player = GetCaster()->ToPlayer();
        auto podium = player ? FindPodium(*player) : nullptr;
        if (auto attempt = podium ? podium->Find(*player) : nullptr; attempt && !attempt->Started && !player->HasAura(Speech))
            return SPELL_CAST_OK;
        return SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override { OnCheckCast += SpellCheckCastFn(spell_q25315_podium_cast::Check); }
};

class spell_q25315_podium_aura : public AuraScript
{
    PrepareAuraScript(spell_q25315_podium_aura);

    void Update(uint32 /*diff*/)
    {
        Player* player = GetAura()->GetUnitOwner()->ToPlayer();
        if (!player || !player->IsInWorld() || player->HasPendingTeleport())
            return;
        auto podium = FindPodium(*player);
        if (!podium || !podium->Find(*player))
            ReleasePodium(*player);
    }

    void Register() override { OnAuraUpdate += AuraUpdateFn(spell_q25315_podium_aura::Update); }
};

class spell_q25315_podium_answer : public SpellScript
{
    PrepareSpellScript(spell_q25315_podium_answer);

    SpellCastResult Check()
    {
        Player* player = GetCaster()->ToPlayer();
        auto podium = player ? FindPodium(*player) : nullptr;
        return podium && podium->CanAnswer(*player) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Speak()
    {
        if (Player* player = GetCaster()->ToPlayer())
            if (auto podium = FindPodium(*player))
                podium->Answer(*player, GetSpellInfo()->Id);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_q25315_podium_answer::Check);
        AfterCast += SpellCastFn(spell_q25315_podium_answer::Speak);
    }
};
}

#endif
