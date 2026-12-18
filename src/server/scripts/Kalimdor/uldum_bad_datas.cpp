#include "DB2Stores.h"
#include "GameObject.h"
#include "GossipDef.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace
{
constexpr uint32 QuestId = 28403, Chamber = 5672, Starter = 48528, Harrison = 48547, Receiver = 48558;
constexpr uint32 Thokesh = 48554, Console = 207166, SummonHarrison = 90384, SummonThokesh = 90402, UploadData = 90430;
constexpr uint64 StarterSpawn = 190937, ConsoleSpawn = 36744, ReceiverSpawn = 202612182;
constexpr uint32 ReadyMenu = 48528, ReadyOption = 0;
constexpr uint32 AtReceiver = 1;

Position const Crossroads{-8892.f, 215.f, -21.77f};
Position const ConsoleApproach{-8998.f, 202.f, -21.76f};
Position const ConsoleRetreat{-8990.02f, 213.778f, -21.77f};
Position const Finish{-8987.54f, 27.3462f, -17.9603f, 1.57f};

bool NeedsEscort(Player const& player)
{
    return player.IsInWorld() && player.IsAlive() && !player.IsSpectator() && player.GetMapId() == 1 &&
        player.IsActiveQuest(QuestId) && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
}

TempSummon* SummonActor(Player& player, uint32 spellId, Position const& position)
{
    auto const* spell = sSpellMgr->GetSpellInfo(spellId);
    auto const* effect = spell ? spell->GetEffect(EFFECT_0, DIFFICULTY_NONE) : nullptr;
    auto const* properties = effect ? sSummonPropertiesStore.LookupEntry(effect->MiscValueB) : nullptr;
    if (!properties || effect->Effect != SPELL_EFFECT_SUMMON || spell->GetDuration(DIFFICULTY_NONE) <= 0)
        return nullptr;

    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), player.GetMap(), player.GetPhaseMask(),
        effect->MiscValue, 0, player.GetTeam(), position.GetPositionX(), position.GetPositionY(),
        position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    player.BindQuestObject(QuestId, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;

    actor->SetHomePosition(position);
    actor->SetPhaseId(player.GetPhases(), false);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    actor->SetReactState(REACT_PASSIVE);
    actor->setActive(true);
    actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, spellId);
    actor->InitStats(spell->GetDuration(DIFFICULTY_NONE));
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!player.GetMap()->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    actor->InitSummon();
    return actor.release();
}

struct npc_uldum_bad_datas_start : ScriptedAI
{
    explicit npc_uldum_bad_datas_start(Creature* creature) : ScriptedAI(creature) { }

    void sGossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        auto const& menu = player->PlayerTalkClass->GetGossipMenu();
        if (menuId != ReadyMenu || option != ReadyOption || menu.GetMenuId() != ReadyMenu || !menu.GetItem(ReadyOption) ||
            me->GetEntry() != Starter || me->GetDBTableGUIDLow() != StarterSpawn)
            return;

        player->PlayerTalkClass->ClearMenus();
        player->PlayerTalkClass->SendCloseGossip();
        if (!NeedsEscort(*player) || player->GetAreaId() != Chamber || player->IsMounted() || player->GetVehicle() ||
            !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) || !player->IsWithinLOSInMap(me))
            return;

        for (auto const& guid : *player->GetSummonList(Harrison))
            if (auto* existing = ObjectAccessor::GetCreature(*player, guid); existing && existing->HasQuestObjectScope() &&
                !existing->IsQuestObjectExpired() && !existing->IsDespawn())
                return;

        SummonActor(*player, SummonHarrison, *me);
    }
};

enum class EscortStep : uint8
{
    Start, AtCrossroads, AtConsole, Inspecting, StepBack, CodesAccepted, SystemFailure, Leave, AtFinish, Complete
};

struct npc_uldum_bad_datas_escort : ScriptedAI
{
    explicit npc_uldum_bad_datas_escort(Creature* creature) : ScriptedAI(creature) { }

    uint32 GetData(uint32 id) const override { return id == AtReceiver && _step == EscortStep::AtFinish && !_moving; }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || !_moving || id != static_cast<uint32>(_step))
            return;
        if (me->GetExactDist(&_destination) > 3.f)
        {
            me->DespawnOrUnsummon();
            return;
        }
        _moving = false;
        _timer = 1;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_step == EscortStep::Complete)
            return;
        auto* summon = me->ToTempSummon();
        auto* player = summon && summon->GetSummoner() ? summon->GetSummoner()->ToPlayer() : nullptr;
        if (!player || !NeedsEscort(*player) || summon->IsQuestObjectExpired() || !summon->HasQuestObjectScope())
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }
        if (_moving)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (!player->IsWithinDistInMap(me, 32.f))
        {
            _timer = 500;
            return;
        }

        switch (_step)
        {
            case EscortStep::Start:
                Say(48791, *player);
                Move(EscortStep::AtCrossroads, Crossroads);
                break;
            case EscortStep::AtCrossroads:
                Say(48792, *player);
                Move(EscortStep::AtConsole, ConsoleApproach);
                break;
            case EscortStep::AtConsole:
                if (auto* console = FindConsole())
                {
                    me->SetFacingToObject(console);
                    Say(48793, *player);
                    _step = EscortStep::Inspecting;
                    _timer = 3600;
                }
                else
                    me->DespawnOrUnsummon();
                break;
            case EscortStep::Inspecting:
                if (auto* console = FindConsole())
                {
                    me->HandleEmoteCommand(EMOTE_ONESHOT_USE_STANDING);
                    if (auto* voice = SummonActor(*player, SummonThokesh, *console))
                    {
                        _voice = voice->GetGUID();
                        Move(EscortStep::StepBack, ConsoleRetreat);
                        break;
                    }
                }
                me->DespawnOrUnsummon();
                break;
            case EscortStep::StepBack:
                if (!SpeakAsThokesh(48795, *player))
                    break;
                _step = EscortStep::CodesAccepted;
                _timer = 3400;
                break;
            case EscortStep::CodesAccepted:
                Say(48804, *player);
                _step = EscortStep::SystemFailure;
                _timer = 3000;
                break;
            case EscortStep::SystemFailure:
                if (!SpeakAsThokesh(48807, *player))
                    break;
                _step = EscortStep::Leave;
                _timer = 3400;
                break;
            case EscortStep::Leave:
                Say(48805, *player);
                Say(48806, *player);
                Move(EscortStep::AtFinish, Finish);
                break;
            case EscortStep::AtFinish:
                _timer = 500;
                if (player->GetAreaId() == Chamber && player->IsWithinDistInMap(me, 12.f) &&
                    me->IsWithinLOSInMap(player) && me->CastSpell(player, UploadData, true) == SPELL_CAST_OK &&
                    player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE)
                {
                    _step = EscortStep::Complete;
                    me->DespawnOrUnsummon(100);
                }
                break;
            case EscortStep::Complete:
                break;
        }
    }

private:
    void Say(int32 broadcastText, Player const& player) { me->MonsterSay(broadcastText, LANG_UNIVERSAL, player.GetGUID()); }

    bool SpeakAsThokesh(int32 broadcastText, Player const& player)
    {
        if (auto* voice = ObjectAccessor::GetCreature(*me, _voice); voice && voice->GetEntry() == Thokesh &&
            voice->HasQuestObjectScope() && !voice->IsQuestObjectExpired())
        {
            voice->MonsterSay(broadcastText, LANG_UNIVERSAL, player.GetGUID());
            return true;
        }
        me->DespawnOrUnsummon();
        return false;
    }

    GameObject* FindConsole() const
    {
        std::list<GameObject*> consoles;
        me->GetGameObjectListWithEntryInGrid(consoles, Console, 12.f);
        for (auto* console : consoles)
            if (console->GetDBTableGUIDLow() == ConsoleSpawn && console->isSpawned() && me->InSamePhase(console))
                return console;
        return nullptr;
    }

    void Move(EscortStep next, Position const& destination)
    {
        PathGenerator path(me);
        if (!path.CalculatePath(destination.GetPositionX(), destination.GetPositionY(), destination.GetPositionZ()) ||
            !(path.GetPathType() & PATHFIND_NORMAL))
        {
            me->DespawnOrUnsummon();
            return;
        }

        _destination = destination;
        _step = next;
        _moving = true;
        _timer = 70000;
        me->SetWalk(false);
        me->GetMotionMaster()->MovePoint(static_cast<uint32>(next), destination);
    }

    EscortStep _step = EscortStep::Start;
    Position _destination;
    ObjectGuid _voice;
    uint32 _timer = 500;
    bool _moving = false;
};

struct npc_uldum_bad_datas_receiver : ScriptedAI
{
    explicit npc_uldum_bad_datas_receiver(Creature* creature) : ScriptedAI(creature) { }

    bool CanBeVisibleFor(WorldObject const* viewer) const override
    {
        if (me->GetDBTableGUIDLow() != ReceiverSpawn)
            return true;
        auto const* player = viewer ? viewer->ToPlayer() : nullptr;
        return player && (player->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE || player->GetQuestRewardStatus(QuestId));
    }
};

class spell_uldum_bad_datas_credit : public SpellScript
{
    PrepareSpellScript(spell_uldum_bad_datas_credit);

    void VerifyEscort(SpellEffIndex index)
    {
        auto* harrison = GetCaster()->ToTempSummon();
        auto* player = GetHitPlayer();
        if (!harrison || harrison->GetEntry() != Harrison || !player || harrison->GetSummonerGUID() != player->GetGUID() ||
            !harrison->HasQuestObjectScope() || harrison->IsQuestObjectExpired() || !harrison->AI() ||
            !harrison->AI()->GetData(AtReceiver) || !NeedsEscort(*player) || player->GetAreaId() != Chamber ||
            !harrison->IsWithinDistInMap(player, 12.f) || !harrison->IsWithinLOSInMap(player))
            PreventHitDefaultEffect(index);
    }

    void Register() override { OnEffectHitTarget += SpellEffectFn(spell_uldum_bad_datas_credit::VerifyEscort, EFFECT_0, SPELL_EFFECT_KILL_CREDIT); }
};
}

void AddSC_uldum_bad_datas()
{
    RegisterCreatureAI(npc_uldum_bad_datas_start);
    RegisterCreatureAI(npc_uldum_bad_datas_escort);
    RegisterCreatureAI(npc_uldum_bad_datas_receiver);
    RegisterSpellScript(spell_uldum_bad_datas_credit);
}
