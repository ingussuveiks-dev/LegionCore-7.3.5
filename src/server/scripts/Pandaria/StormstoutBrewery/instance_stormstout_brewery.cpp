/*====================
======================*/

#include "stormstout_brewery.h"

#include <array>
#include <bitset>

namespace
{
constexpr uint32 UncleGao = 59074;
constexpr uint32 GaoSpawn = 198590;
constexpr uint32 YanZhuSpawn = 201030;
constexpr uint32 DormantYanZhu = UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC;

Position const DarkBrew[] = {
    {-702.09f, 1158.76f, 166.22f, 0.24f}, {-704.20f, 1166.94f, 166.22f, 0.24f}
};
Position const WheatBrew[] = {
    {-709.23f, 1152.57f, 166.22f, 0.17f}, {-711.52f, 1160.55f, 166.22f, 0.17f}, {-713.58f, 1168.67f, 166.22f, 0.17f},
    {-701.03f, 1154.85f, 166.22f, 0.17f}, {-703.38f, 1162.76f, 166.22f, 0.17f}, {-705.75f, 1170.97f, 166.22f, 0.17f},
    {-693.20f, 1157.04f, 166.22f, 0.17f}, {-695.33f, 1165.07f, 166.22f, 0.17f}, {-697.44f, 1173.05f, 166.22f, 0.17f}
};
Position const AleBrew[] = {
    {-700.52f, 1167.84f, 166.22f, 0.25f}, {-698.25f, 1159.97f, 166.22f, 0.25f},
    {-708.61f, 1165.69f, 166.22f, 0.25f}, {-706.43f, 1157.70f, 166.22f, 0.25f}
};

struct TastingWave
{
    uint32 Entry;
    uint32 SpawnVisual;
    Position const* Spawns;
    std::size_t Count;
};

// Match the existing Bloated, Yeasty and Fizzy packs on the way to the tasting room.
constexpr TastingWave TastingWaves[] = {
    {59518, 128244, DarkBrew, std::size(DarkBrew)},
    {66413, 128242, WheatBrew, std::size(WheatBrew)},
    {59520, 128243, AleBrew, std::size(AleBrew)}
};
}

class instance_stormstout_brewery : public InstanceMapScript
{
public:
    instance_stormstout_brewery() : InstanceMapScript("instance_stormstout_brewery", 961) {}

    struct instance_stormstout_brewery_InstanceMapScript : public InstanceScript
    {
        instance_stormstout_brewery_InstanceMapScript(InstanceMap* map) : InstanceScript(map) {}

        ObjectGuid ookookGuid;
        ObjectGuid hoptallusGuid;
        ObjectGuid yanzhuGuid;
        ObjectGuid ookexitdoorGuid;
        ObjectGuid doorGuid;
        ObjectGuid door2Guid;
        ObjectGuid door3Guid;
        ObjectGuid door4Guid;
        ObjectGuid lastdoorGuid;
        ObjectGuid carrotdoorGuid;
        ObjectGuid sTriggerGuid;
        uint16 HoplingCount;
        uint16 GoldenHoplingCount;

        void Initialize() override
        {
            SetHeaders(DataHeader);
            SetBossNumber(3);
            ookookGuid.Clear();
            hoptallusGuid.Clear();
            yanzhuGuid.Clear();
            ookexitdoorGuid.Clear();
            doorGuid.Clear();
            door2Guid.Clear();
            door3Guid.Clear();
            door4Guid.Clear();
            lastdoorGuid.Clear();
            carrotdoorGuid.Clear();
            HoplingCount = 0;
            GoldenHoplingCount = 0;
            sTriggerGuid.Clear();
        }

        void OnGameObjectCreate(GameObject* go) override
        {
            switch (go->GetEntry())
            {
            case GO_EXIT_OOK_OOK:
                ookexitdoorGuid = go->GetGUID();
                break;
            case GO_DOOR:
                doorGuid = go->GetGUID();
                break;
            case GO_DOOR2:
                door2Guid = go->GetGUID();
                break;
            case GO_DOOR3:
                door3Guid = go->GetGUID();
                break;
            case GO_DOOR4:
                door4Guid = go->GetGUID();
                break;
            case GO_LAST_DOOR:
                lastdoorGuid = go->GetGUID();
                break;
            case GO_CARROT_DOOR:
                carrotdoorGuid = go->GetGUID();
                break;
            }
        }

        void OnCreatureCreate(Creature* creature) override
        {
            switch (creature->GetEntry())
            {
                case NPC_OOK_OOK:
                    ookookGuid = creature->GetGUID();
                    break;
                case NPC_HOPTALLUS:
                    hoptallusGuid = creature->GetGUID();
                    break;
                case NPC_YAN_ZHU:
                    yanzhuGuid = creature->GetGUID();
                    if (UsesTastingWaves() && creature->GetDBTableGUIDLow() == YanZhuSpawn && TastingRoomPending())
                    {
                        _addedBossFlags = DormantYanZhu & ~creature->GetUInt32Value(UNIT_FIELD_FLAGS);
                        creature->SetFlag(UNIT_FIELD_FLAGS, _addedBossFlags);
                        creature->SetVisible(false);
                    }
                    break;
                case UncleGao:
                    if (creature->GetDBTableGUIDLow() == GaoSpawn)
                        _gaoGuid = creature->GetGUID();
                    break;
                case NPC_TRIGGER_SUMMONER:
                    sTriggerGuid = creature->GetGUID();
                    break;
            }
        }
        
        bool SetBossState(uint32 id, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(id, state))
                return false;

            switch (id)
            {
            case DATA_OOK_OOK:
                {
                    if (state == DONE)
                    {
                        HandleGameObject(ookexitdoorGuid, true);
                        HandleGameObject(doorGuid, true);
                        HandleGameObject(door2Guid, true);
                        if (auto trigger = instance->GetCreature(sTriggerGuid))
                        {
                            trigger->CastSpell(trigger, SPELL_HOPPER_SUM_EXPLOSIVE);
                            trigger->CastSpell(trigger, SPELL_HOPPER_SUM_HAMMER);
                            trigger->CastSpell(trigger, SPELL_HOPLING_AURA_3);
                        }
                    }
                }
                break;
            case DATA_HOPTALLUS:
                {
                    switch (state)
                    {
                    case NOT_STARTED:
                        HandleGameObject(door2Guid, true);
                        break;
                    case IN_PROGRESS:
                        HandleGameObject(door2Guid, false);
                        if (auto trigger = instance->GetCreature(sTriggerGuid))
                        {
                            trigger->RemoveAurasDueToSpell(SPELL_HOPPER_SUM_EXPLOSIVE);
                            trigger->RemoveAurasDueToSpell(SPELL_HOPPER_SUM_HAMMER);
                            trigger->RemoveAurasDueToSpell(SPELL_HOPLING_AURA_3);
                        }
                        break;
                    case DONE:
                        {
                            HandleGameObject(door2Guid, true);
                            HandleGameObject(door3Guid, true);
                            HandleGameObject(door4Guid, true);
                            if (auto go = instance->GetGameObject(carrotdoorGuid))
                                go->Delete();
                        }
                        break;
                    }
                }
                break;
            case DATA_YAN_ZHU:
                {
                    switch (state)
                    {
                    case NOT_STARTED:
                    case DONE:
                        HandleGameObject(lastdoorGuid, true);
                        break;
                    case IN_PROGRESS:
                        HandleGameObject(lastdoorGuid, false);
                        break;
                    }
                }
                break;
            }
            return true;
        }

        void SetData(uint32 type, uint32 data) override
        {
            if (type == DATA_HOPLING)
            {
                HoplingCount = data;
                if (HoplingCount > 100)
                    HoplingCount = 100;
            }

            if (type == DATA_GOLDEN_HOPLING)
                GoldenHoplingCount = data;
        }

        uint32 GetData(uint32 type) const override
        {
            if (type == DATA_HOPLING)
                return HoplingCount;

            if (type == DATA_GOLDEN_HOPLING)
                return GoldenHoplingCount;

            return 0;
        }

        ObjectGuid GetGuidData(uint32 type) const override
        {
            switch (type)
            {
                case NPC_OOK_OOK:
                    return ookookGuid;
                case NPC_HOPTALLUS:
                    return hoptallusGuid;
                case NPC_YAN_ZHU:
                    return yanzhuGuid;
            }

            return ObjectGuid::Empty;
        }

        void Update(uint32 diff) override
        {
            InstanceScript::Update(diff);
            if (!UsesTastingWaves() || !TastingRoomPending() || GetBossState(DATA_HOPTALLUS) != DONE)
                return;

            if (_tastingDelay > diff)
            {
                _tastingDelay -= diff;
                return;
            }
            _tastingDelay = 1000;

            Creature* gao = instance->GetCreature(_gaoGuid);
            if (!gao || !gao->IsAlive())
                return;

            Player* player = FindTastingPlayer(*gao);
            if (!player)
            {
                if (_waveStarted && ++_emptyRoomChecks >= 10)
                    ClearLivingAlementals();
                return;
            }
            _emptyRoomChecks = 0;

            if (!_waveStarted)
            {
                _waveStarted = true;
                _tastingDelay = 5000;
                return;
            }

            TastingWave const& wave = TastingWaves[_finishedWaves];
            for (std::size_t slot = 0; slot < wave.Count; ++slot)
            {
                if (_fallen.test(slot) || _alementals[slot])
                    continue;

                if (auto* alemental = gao->SummonCreature(wave.Entry, wave.Spawns[slot], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 120000))
                {
                    _alementals[slot] = alemental->GetGUID();
                    alemental->CastSpell(alemental, wave.SpawnVisual, true);
                    if (alemental->IsWithinLOSInMap(player))
                        alemental->AI()->AttackStart(player);
                }
            }
        }

        void CreatureDies(Creature* creature, Unit*) override
        {
            if (!TastingRoomPending())
                return;

            auto slot = std::find(_alementals.begin(), _alementals.end(), creature->GetGUID());
            if (slot == _alementals.end())
                return;

            _fallen.set(std::distance(_alementals.begin(), slot));
            slot->Clear();
            if (_fallen.count() != TastingWaves[_finishedWaves].Count)
                return;

            ++_finishedWaves;
            _fallen.reset();
            SaveToDB();
            _waveStarted = false;
            if (!TastingRoomPending())
                RevealYanZhu();
        }

        void OnCreatureRemove(Creature* creature) override
        {
            InstanceScript::OnCreatureRemove(creature);
            auto slot = std::find(_alementals.begin(), _alementals.end(), creature->GetGUID());
            if (slot != _alementals.end())
                slot->Clear();
        }

        void ReadSaveDataMore(std::istringstream& data) override
        {
            uint32 finished = 0;
            if (data >> finished && finished <= std::size(TastingWaves))
                _finishedWaves = finished;
            if (!TastingRoomPending())
                RevealYanZhu();
        }

        void WriteSaveDataMore(std::ostringstream& data) override
        {
            data << _finishedWaves << ' ';
        }

    private:
        bool UsesTastingWaves() const
        {
            return instance->GetDifficultyID() == DIFFICULTY_NORMAL || instance->GetDifficultyID() == DIFFICULTY_HEROIC;
        }

        bool TastingRoomPending() const
        {
            return _finishedWaves < std::size(TastingWaves) && GetBossState(DATA_YAN_ZHU) != DONE;
        }

        Player* FindTastingPlayer(Creature const& gao) const
        {
            for (auto const& ref : instance->GetPlayers())
                if (Player* player = ref.getSource(); player && player->IsAlive() && !player->isGameMaster() &&
                    player->GetPositionZ() > 160.f && gao.IsWithinDistInMap(player, _waveStarted ? 55.f : 30.f) &&
                    (_waveStarted || gao.IsWithinLOSInMap(player)))
                    return player;

            return nullptr;
        }

        void ClearLivingAlementals()
        {
            for (ObjectGuid& guid : _alementals)
            {
                if (Creature* alemental = instance->GetCreature(guid))
                    alemental->DespawnOrUnsummon();
                guid.Clear();
            }
            _waveStarted = false;
            _emptyRoomChecks = 0;
        }

        void RevealYanZhu()
        {
            if (Creature* yanZhu = instance->GetCreature(yanzhuGuid); yanZhu && yanZhu->GetDBTableGUIDLow() == YanZhuSpawn)
            {
                yanZhu->RemoveFlag(UNIT_FIELD_FLAGS, _addedBossFlags);
                yanZhu->SetVisible(true);
            }
            _addedBossFlags = 0;
        }

        ObjectGuid _gaoGuid;
        std::array<ObjectGuid, std::size(WheatBrew)> _alementals;
        std::bitset<std::size(WheatBrew)> _fallen;
        uint32 _finishedWaves = 0;
        uint32 _tastingDelay = 1000;
        uint32 _addedBossFlags = 0;
        uint8 _emptyRoomChecks = 0;
        bool _waveStarted = false;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_stormstout_brewery_InstanceMapScript(map);
    }
};

void AddSC_instance_stormstout_brewery()
{
    new instance_stormstout_brewery();
}
