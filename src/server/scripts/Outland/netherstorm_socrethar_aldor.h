#pragma once

#include "NetherstormSocretharAldor.h"

namespace NetherstormSocretharAldor
{
    constexpr uint32 Adyen = 18537, Orelis = 19466, Karja = 19467, Kaylaan = 20794;
    constexpr uint64 KaylaanSpawn = 27049;
    constexpr uint32 Power = 35596, ReleasePower = 35597, WrathIshanah = 35598, ReviveIshanah = 35599;
    constexpr uint32 WrathKaylaan = 35600, FeignDeath = 29266;
    constexpr uint32 Ready = GOSSIP_ACTION_INFO_DEF + 1;
    constexpr uint32 ProtectedFlags = UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC;

    inline ObjectGuid SummonerGuid(Unit const& unit)
    {
        if (TempSummon const* summon = unit.ToTempSummon())
            return summon->GetSummonerGUID();
        return ObjectGuid::Empty;
    }

    inline Creature* FindCreature(Map& map, ObjectGuid guid)
    {
        if (guid.IsEmpty())
            return nullptr;
        Creature* actor = map.GetCreature(guid);
        return actor && actor->GetGUID() == guid ? actor : nullptr;
    }

    // The local portal destination and original boss placement match the reference route.
    static Position const LeaderStart{4805.796f, 3774.1116f, 210.61717f, 5.55f};
    static Position const OrelisStart{4804.807f, 3775.562f, 210.6171f, 5.53f};
    static Position const KarjaStart{4803.6367f, 3773.8438f, 210.61761f, 5.60f};
    static Position const KaylaanStart{4955.0845f, 3921.3977f, 209.04483f, 4.57f};
    static Position const IshanahStart{4866.1997f, 3799.0156f, 199.14102f, 0.47f};
    static std::array<Position, 7> const EscortPath{{
        {4819.1963f, 3769.3455f, 210.50163f}, {4842.374f, 3776.3086f, 206.5136f},
        {4860.4517f, 3791.8281f, 199.58647f}, {4883.19f, 3808.0283f, 198.98213f},
        {4898.159f, 3817.5452f, 208.13782f}, {4912.548f, 3827.1858f, 211.50491f},
        {4925.748f, 3835.356f, 211.49062f}
    }};
    static std::array<Position, 4> const KaylaanPath{{
        {4950.1494f, 3887.8508f, 212.33162f}, {4946.882f, 3872.5073f, 211.48543f},
        {4939.2324f, 3853.8499f, 211.48567f}, {4941.726f, 3852.1892f, 211.46687f}
    }};
    static std::array<Position, 7> const IshanahPath{{
        {4883.5283f, 3808.6614f, 199.50269f}, {4889.5283f, 3812.4114f, 202.75269f},
        {4898.7446f, 3817.81f, 208.48784f}, {4909.8877f, 3824.375f, 211.50648f},
        {4923.284f, 3827.5364f, 211.48683f}, {4933.633f, 3830.1167f, 211.43718f},
        {4937.065f, 3832.6042f, 211.42769f}
    }};
    static Position const KaylaanRescued{4938.0044f, 3834.3682f, 211.35002f};

    enum class Role : uint8 { Adyen, Orelis, Karja, Kaylaan, Ishanah, Ambush, Count };
    enum class Stage : uint8 { Idle, Ready, March, Ambush, Challenge, KaylaanWalk, KaylaanSpeech,
        KaylaanFight, IshanahWalk, Bargain, RescueWalk, Rescue, BossFight, Victory };

    class Encounter;

    class SupportAI final : public ScriptedAI
    {
    public:
        SupportAI(Creature* creature, Role role) : ScriptedAI(creature), _role(role) { }

        void MovementInform(uint32 type, uint32 id) override;
        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override;
        void SpellHit(Unit* caster, SpellInfo const* spell) override;
        void UpdateAI(uint32 diff) override;

    private:
        Role _role;
        uint32 _ability = 2500;
    };

    // Keep the existing SmartAI spawn event and native death/loot handling.
    class BossAI final : public SmartAI
    {
    public:
        explicit BossAI(Creature* creature) : SmartAI(creature) { }

        bool Reserve(ObjectGuid controller)
        {
            if (!_controller.IsEmpty() || !me->IsAlive() || me->isInCombat() || me->getVictim() || me->IsInEvadeMode())
                return false;
            _controller = controller;
            _flags = me->GetUInt32Value(UNIT_FIELD_FLAGS) & ProtectedFlags;
            _react = me->GetReactState();
            _protected = true;
            me->SetReactState(REACT_PASSIVE);
            me->SetFlag(UNIT_FIELD_FLAGS, ProtectedFlags);
            return true;
        }

        void Open(Unit& target)
        {
            _protected = false;
            me->SetReactState(REACT_AGGRESSIVE);
            me->RemoveFlag(UNIT_FIELD_FLAGS, ProtectedFlags);
            AttackStart(&target);
        }

        void Release()
        {
            if (_controller.IsEmpty())
                return;
            _controller.Clear();
            if (me->IsAlive())
            {
                me->SetReactState(_react);
                me->RemoveFlag(UNIT_FIELD_FLAGS, ProtectedFlags);
                me->SetFlag(UNIT_FIELD_FLAGS, _flags);
            }
            _protected = false;
        }

        void AttackStart(Unit* target) override { if (!_protected) SmartAI::AttackStart(target); }
        void MoveInLineOfSight(Unit* target) override { if (!_protected) SmartAI::MoveInLineOfSight(target); }
        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType type) override
        {
            if (_protected)
                damage = 0;
            else if (!_controller.IsEmpty() && attacker && SummonerGuid(*attacker) == _controller && damage >= me->GetHealth())
                damage = me->GetHealth() - 1;
            SmartAI::DamageTaken(attacker, damage, type);
        }
        void JustDied(Unit* killer) override;
        ObjectGuid Controller() const { return _controller; }
        bool IsReserved() const { return !_controller.IsEmpty(); }

    private:
        ObjectGuid _controller;
        uint32 _flags = 0;
        ReactStates _react = REACT_AGGRESSIVE;
        bool _protected = false;
    };

    class Encounter final : public ScriptedAI
    {
    public:
        explicit Encounter(Creature* creature) : ScriptedAI(creature) { SetCanSeeEvenInPassiveMode(true); }

        void Reset() override { CleanUp(); }

        void MoveInLineOfSight(Unit* unit) override
        {
            Player* player = unit ? unit->ToPlayer() : nullptr;
            if (!player || !CanEscort(*player) || player->IsFlying() || me->GetExactDist(player) > 18.0f)
                return;
            if (_stage == Stage::Ready)
            {
                Player* owner = ObjectAccessor::GetPlayer(*me, _owner);
                if (owner && owner->GetGroup() && owner->GetGroup() == player->GetGroup() && _viewers.insert(player->GetGUID()).second)
                    for (Role role : {Role::Adyen, Role::Orelis, Role::Karja})
                        if (Creature* actor = Get(role))
                        {
                            actor->AddPlayerInPersonnalVisibilityList(player->GetGUID());
                            actor->UpdateObjectVisibility();
                        }
                return;
            }
            if (_stage != Stage::Idle || _delay)
                return;
            if (BossAI* boss = GetBossAI(); !boss || boss->IsReserved() || !GetBoss()->IsAlive() || GetBoss()->isInCombat())
                return;

            _owner = player->GetGUID();
            _receipt = player->GetQuestCancellationReceipt(Quest);
            _viewers.insert(_owner);
            if (Group const* group = player->GetGroup())
                for (auto reference = group->GetFirstMember(); reference; reference = reference->next())
                    if (Player* member = reference->getSource(); member && CanEscort(*member) && me->GetExactDist(member) <= 55.0f)
                        _viewers.insert(member->GetGUID());

            if (!Spawn(Role::Adyen, Adyen, LeaderStart) || !Spawn(Role::Orelis, Orelis, OrelisStart) ||
                !Spawn(Role::Karja, Karja, KarjaStart))
            {
                CleanUp();
                return;
            }
            Get(Role::Adyen)->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            _stage = Stage::Ready;
            _lifetime = 90000;
            me->setActive(true);
        }

        bool CanStart(Player const& player, Creature const& adyen) const
        {
            return _stage == Stage::Ready && player.GetGUID() == _owner && IsPartyPlayer(player) &&
                &adyen == Get(Role::Adyen) && player.IsWithinDistInMap(&adyen, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&adyen);
        }

        bool Start(Player const& player, Creature& adyen)
        {
            if (!CanStart(player, adyen))
                return false;
            BossAI* boss = GetBossAI();
            if (!boss || !boss->Reserve(me->GetGUID()))
                return false;

            adyen.RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            if (Creature* kaylaan = FindPlaced(Kaylaan, KaylaanSpawn); kaylaan && kaylaan->IsAlive() && !kaylaan->isInCombat())
            {
                _staticKaylaan = kaylaan->GetGUID();
                for (auto const& viewer : _viewers)
                    kaylaan->AddToHideList(viewer);
                kaylaan->UpdateObjectVisibility();
            }
            _lifetime = 8 * MINUTE * IN_MILLISECONDS;
            _stage = Stage::March;
            _point = 0;
            FollowAdyen();
            Move(adyen, EscortPath);
            return true;
        }

        void Reached(Creature& actor, Role role, uint32 point)
        {
            if (&actor != Get(role) || point != _point + 1)
                return;
            switch (_stage)
            {
                case Stage::March:
                    if (role != Role::Adyen || actor.GetExactDist(&EscortPath[_point]) > 3.0f)
                        return;
                    if (point == 2 || point == 3 || point == 4)
                    {
                        _stage = Stage::Ambush;
                        Position const& position = EscortPath[_point++];
                        if (Creature* enemy = Spawn(Role::Ambush, point == 3 ? 20930 : 20929, position))
                            Engage(*enemy, actor);
                        else
                            CleanUp();
                    }
                    else if (++_point == EscortPath.size())
                        BeginSpeech(Stage::Challenge);
                    else
                        Move(actor, EscortPath);
                    break;
                case Stage::KaylaanWalk:
                    if (role != Role::Kaylaan || actor.GetExactDist(&KaylaanPath[_point]) > 3.0f)
                        return;
                    if (++_point == KaylaanPath.size())
                    {
                        actor.SetStandState(UNIT_STAND_STATE_KNEEL);
                        BeginSpeech(Stage::KaylaanSpeech);
                    }
                    else
                        Move(actor, KaylaanPath);
                    break;
                case Stage::IshanahWalk:
                    if (role != Role::Ishanah || actor.GetExactDist(&IshanahPath[_point]) > 3.0f)
                        return;
                    if (++_point == IshanahPath.size())
                        BeginSpeech(Stage::Bargain);
                    else
                        Move(actor, IshanahPath);
                    break;
                case Stage::RescueWalk:
                    if (role == Role::Kaylaan && actor.GetExactDist(&KaylaanRescued) <= 3.0f)
                        BeginSpeech(Stage::Rescue);
                    break;
                default:
                    break;
            }
        }

        void SummonedCreatureDies(Creature* summon, Unit*) override
        {
            if (_stage == Stage::Ambush && summon == Get(Role::Ambush))
            {
                _stage = Stage::March;
                _delay = 1000;
            }
        }

        bool AcceptDamage(Creature& target, Role role, Unit* attacker, uint32& damage)
        {
            if (&target != Get(role) || !attacker)
                return false;
            bool const support = attacker == Get(Role::Adyen) || attacker == Get(Role::Orelis) || attacker == Get(Role::Karja);
            Player* player = attacker->GetCharmerOrOwnerPlayerOrPlayerItself();
            if (role == Role::Ambush)
                return _stage == Stage::Ambush && (support || (player && IsPartyPlayer(*player)));
            if (role == Role::Kaylaan)
            {
                if (_stage != Stage::KaylaanFight || (!support && (!player || !IsPartyPlayer(*player))))
                    return false;
                uint64 const limit = std::max<uint64>(1, target.CountPctFromMaxHealth(25));
                if (target.GetHealth() <= limit + damage)
                {
                    damage = target.GetHealth() > limit ? uint32(target.GetHealth() - limit) : 0;
                    _subdued = true;
                }
                return true;
            }
            return (_stage == Stage::Ambush && attacker == Get(Role::Ambush)) ||
                (_stage == Stage::KaylaanFight && attacker == Get(Role::Kaylaan)) ||
                (_stage == Stage::BossFight && attacker == GetBoss());
        }

        Creature* SceneSpellTarget(Unit const& caster, uint32 spell) const
        {
            if (_expectedSpell != spell)
                return nullptr;
            if (spell == ReviveIshanah)
                return &caster == Get(Role::Kaylaan) ? Get(Role::Ishanah) : nullptr;
            if (&caster != GetBoss())
                return nullptr;
            return Get(spell == WrathIshanah ? Role::Ishanah : Role::Kaylaan);
        }

        void SceneHit(Creature& target, Unit* caster, uint32 spell)
        {
            if (!caster || &target != SceneSpellTarget(*caster, spell))
                return;
            if (spell == WrathIshanah || spell == WrathKaylaan)
                target.CastSpell(&target, FeignDeath, true);
            if (spell == ReviveIshanah)
                target.RemoveAurasDueToSpell(FeignDeath);
            _acknowledged = true;
        }

        void Won(Creature const& boss)
        {
            if (_stage != Stage::BossFight || &boss != GetBoss() || boss.IsAlive())
                return;
            _stage = Stage::Victory;
            _lifetime = 150000;
            if (Creature* priestess = Get(Role::Ishanah); priestess && priestess->IsAlive())
                priestess->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
        }

        Creature* WoundedAlly(Creature& healer) const
        {
            Creature* wounded = nullptr;
            for (Role role : {Role::Adyen, Role::Orelis, Role::Karja, Role::Ishanah})
                if (Creature* ally = Get(role); ally && ally->IsAlive() && !ally->HasAura(FeignDeath) &&
                    ally->HealthBelowPct(55) && healer.IsWithinDistInMap(ally, 35.0f) && healer.IsWithinLOSInMap(ally) &&
                    (!wounded || ally->GetHealthPct() < wounded->GetHealthPct()))
                    wounded = ally;
            return wounded;
        }

        void UpdateAI(uint32 diff) override
        {
            if (_stage == Stage::Idle)
            {
                _delay = diff >= _delay ? 0 : _delay - diff;
                return;
            }
            if (_stage == Stage::Victory)
            {
                if (_lifetime <= diff)
                    CleanUp();
                else
                    _lifetime -= diff;
                return;
            }

            Player* owner = ObjectAccessor::GetPlayer(*me, _owner);
            auto receipt = _receipt.lock();
            if (!owner || !receipt || receipt->load(std::memory_order_acquire) || owner->GetMap() != me->GetMap() ||
                me->GetExactDist(owner) > 240.0f || _lifetime <= diff ||
                owner->GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE || !PartyPresent())
            {
                CleanUp();
                return;
            }
            _lifetime -= diff;
            Creature* boss = GetBoss();
            if (!boss || !boss->IsAlive() || boss->IsInEvadeMode() ||
                (_stage < Stage::BossFight && (!Alive(Role::Adyen) || !Alive(Role::Orelis) || !Alive(Role::Karja))) ||
                (_stage >= Stage::KaylaanWalk && _stage < Stage::BossFight && !Alive(Role::Kaylaan)) ||
                (_stage >= Stage::IshanahWalk && _stage < Stage::BossFight && !Alive(Role::Ishanah)))
            {
                CleanUp();
                return;
            }

            if (_delay > diff)
            {
                _delay -= diff;
                return;
            }
            _delay = 0;
            switch (_stage)
            {
                case Stage::March:
                    if (ObjectGuid& ambush = _actors[Slot(Role::Ambush)]; !ambush.IsEmpty())
                    {
                        if (Creature* corpse = Get(Role::Ambush))
                            corpse->DespawnOrUnsummon();
                        ambush.Clear();
                        FollowAdyen();
                        Creature& adyen = *Get(Role::Adyen);
                        adyen.CombatStop(true);
                        Move(adyen, EscortPath);
                    }
                    break;
                case Stage::Challenge: Challenge(); break;
                case Stage::KaylaanSpeech: KaylaanSpeech(); break;
                case Stage::KaylaanFight: if (_subdued) SubdueKaylaan(); break;
                case Stage::Bargain: Bargain(); break;
                case Stage::Rescue: Rescue(); break;
                default: break;
            }
        }

        static bool CanEscort(Player const& player)
        {
            return player.IsAlive() && player.IsInWorld() && !player.HasPendingTeleport() && !player.IsSpectator() &&
                player.GetMapId() == MapId && !player.GetInstanceId() && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE;
        }

    private:
        static constexpr std::size_t Slot(Role role) { return static_cast<std::size_t>(role); }
        Creature* Get(Role role) const { return FindCreature(*me->GetMap(), _actors[Slot(role)]); }
        bool Alive(Role role) const { Creature* actor = Get(role); return actor && actor->IsAlive(); }
        Creature* FindPlaced(uint32 entry, uint64 spawn) const
        {
            return FindCreature(*me->GetMap(), ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
        }
        Creature* GetBoss() const { return FindPlaced(Socrethar, BossSpawn); }
        BossAI* GetBossAI() const { Creature* boss = GetBoss(); return boss ? dynamic_cast<BossAI*>(boss->AI()) : nullptr; }

        bool IsPartyPlayer(Player const& player) const
        {
            if (!CanEscort(player) || player.GetMap() != me->GetMap() || !_viewers.count(player.GetGUID()))
                return false;
            if (player.GetGUID() == _owner)
                return true;
            Player* owner = ObjectAccessor::GetPlayer(*me, _owner);
            return owner && player.GetGroup() && player.GetGroup() == owner->GetGroup();
        }

        bool PartyPresent() const
        {
            for (auto const& guid : _viewers)
                if (Player* member = ObjectAccessor::GetPlayer(*me, guid); member && IsPartyPlayer(*member) && me->GetExactDist(member) <= 200.0f)
                    return true;
            return false;
        }

        Creature* Spawn(Role role, uint32 entry, Position const& position)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _owner);
            if (!player)
                return nullptr;
            TempSummon* summon = me->SummonCreature(entry, position, TEMPSUMMON_TIMED_DESPAWN, 8 * MINUTE * IN_MILLISECONDS,
                0, ObjectGuid::Empty, &_viewers);
            if (!summon)
                return nullptr;
            _actors[Slot(role)] = summon->GetGUID();
            // The field receiver remains available to other party members after the leader turns in.
            if (role != Role::Ishanah)
                player->BindQuestObject(Quest, summon, false);
            summon->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
            summon->SetReactState(REACT_DEFENSIVE);
            summon->setFaction(role == Role::Ambush ? 14 : 495);
            summon->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_IMMUNE_TO_PC);
            if (role == Role::Kaylaan || role == Role::Ishanah)
            {
                summon->SetReactState(REACT_PASSIVE);
                summon->SetFlag(UNIT_FIELD_FLAGS, ProtectedFlags);
            }
            auto ai = std::make_unique<SupportAI>(summon, role);
            if (!summon->AIM_Initialize(ai.get()))
            {
                summon->DespawnOrUnsummon();
                return nullptr;
            }
            ai.release();
            return summon;
        }

        void CleanUp()
        {
            Stage const old = _stage;
            _stage = Stage::Idle;
            if (BossAI* boss = GetBossAI(); boss && boss->Controller() == me->GetGUID())
            {
                boss->Release();
                if (old == Stage::BossFight && GetBoss()->IsAlive() && GetBoss()->isInCombat() && !GetBoss()->IsInEvadeMode())
                    boss->EnterEvadeMode();
            }
            if (Creature* kaylaan = FindCreature(*me->GetMap(), _staticKaylaan))
            {
                for (auto const& viewer : _viewers)
                    kaylaan->RemoveFromHideList(viewer);
                kaylaan->UpdateObjectVisibility();
            }
            _staticKaylaan.Clear();
            auto const actors = _actors;
            _actors.fill(ObjectGuid::Empty);
            for (auto const& guid : actors)
                if (Creature* actor = FindCreature(*me->GetMap(), guid))
                    actor->DespawnOrUnsummon();
            _owner.Clear();
            _receipt.reset();
            _viewers.clear();
            _subdued = false;
            _expectedSpell = _attempts = 0;
            _delay = old == Stage::Idle ? 0 : 5000;
            me->setActive(false);
        }

        template<std::size_t N> void Move(Creature& actor, std::array<Position, N> const& path)
        {
            actor.GetMotionMaster()->MovePoint(_point + 1, path[_point]);
        }

        void FollowAdyen()
        {
            Creature* adyen = Get(Role::Adyen);
            for (Role role : {Role::Orelis, Role::Karja})
                if (Creature* ally = Get(role))
                {
                    ally->CombatStop(true);
                    ally->GetMotionMaster()->MoveFollow(adyen, 2.0f, role == Role::Orelis ? 2.1f : 4.2f);
                }
        }

        void Engage(Creature& enemy, Creature& target)
        {
            enemy.AI()->AttackStart(&target);
            for (Role role : {Role::Adyen, Role::Orelis, Role::Karja, Role::Ishanah})
                if (Creature* ally = Get(role); ally && ally->IsAlive())
                    ally->AI()->AttackStart(&enemy);
        }

        void BeginSpeech(Stage stage)
        {
            _stage = stage;
            _step = 0;
            _delay = 500;
        }

        void Say(Creature& actor, uint32 text, uint32 delay)
        {
            actor.MonsterSay(int32(text), LANG_UNIVERSAL, ObjectGuid::Empty);
            _delay = delay;
        }

        void Challenge()
        {
            Creature& boss = *GetBoss();
            switch (_step++)
            {
                case 0: Say(*Get(Role::Adyen), 18389, 6000); break;
                case 1: Say(boss, 18390, 6000); break;
                case 2: Say(*Get(Role::Adyen), 18391, 6000); break;
                case 3: Say(boss, 18392, 2500); break;
                default:
                    if (Creature* kaylaan = Spawn(Role::Kaylaan, Kaylaan, KaylaanStart))
                    {
                        _stage = Stage::KaylaanWalk;
                        _point = 0;
                        Move(*kaylaan, KaylaanPath);
                    }
                    else
                        CleanUp();
                    break;
            }
        }

        bool CastScene(Creature& caster, uint32 spell)
        {
            if (_expectedSpell != spell)
            {
                _expectedSpell = spell;
                _attempts = 0;
                _acknowledged = false;
            }
            if (_acknowledged)
            {
                _expectedSpell = 0;
                return true;
            }
            if (_attempts++ >= 3)
            {
                TC_LOG_WARN("scripts", "Socrethar Aldor event did not receive spell %u for stage %u", spell, uint32(_stage));
                CleanUp();
                return false;
            }
            caster.CastSpell(&caster, spell, true);
            _delay = 1500;
            return false;
        }

        void KaylaanSpeech()
        {
            Creature& kaylaan = *Get(Role::Kaylaan);
            switch (_step)
            {
                case 0: Say(*Get(Role::Adyen), 18393, 3400); break;
                case 1: kaylaan.SetStandState(UNIT_STAND_STATE_STAND); Say(kaylaan, 18394, 8500); break;
                case 2: Say(kaylaan, 18395, 8500); break;
                case 3: Say(kaylaan, 18396, 6000); break;
                case 4: Say(*Get(Role::Adyen), 18397, 6400); break;
                case 5: Say(kaylaan, 18398, 6400); break;
                case 6: if (!CastScene(*GetBoss(), Power)) return; Say(*GetBoss(), 18407, 3600); break;
                default:
                    _stage = Stage::KaylaanFight;
                    kaylaan.setFaction(14);
                    kaylaan.SetReactState(REACT_DEFENSIVE);
                    kaylaan.RemoveFlag(UNIT_FIELD_FLAGS, ProtectedFlags);
                    Engage(kaylaan, *Get(Role::Adyen));
                    break;
            }
            ++_step;
        }

        void SubdueKaylaan()
        {
            Creature& kaylaan = *Get(Role::Kaylaan);
            kaylaan.SetReactState(REACT_PASSIVE);
            kaylaan.SetFlag(UNIT_FIELD_FLAGS, ProtectedFlags);
            kaylaan.CombatStop(true);
            kaylaan.GetMotionMaster()->Clear();
            kaylaan.SetStandState(UNIT_STAND_STATE_KNEEL);
            Say(*GetBoss(), 18408, 5000);
            if (Creature* priestess = Spawn(Role::Ishanah, Ishanah, IshanahStart))
            {
                _stage = Stage::IshanahWalk;
                _point = 0;
                Move(*priestess, IshanahPath);
            }
            else
                CleanUp();
        }

        void Bargain()
        {
            Creature& kaylaan = *Get(Role::Kaylaan);
            Creature& priestess = *Get(Role::Ishanah);
            switch (_step)
            {
                case 0: Say(kaylaan, 18399, 6000); break;
                case 1: Say(priestess, 18400, 6200); break;
                case 2: Say(priestess, 18401, 7000); break;
                case 3: Say(*GetBoss(), 18402, 3400); break;
                default:
                    if (!CastScene(*GetBoss(), WrathIshanah))
                        return;
                    kaylaan.CastSpell(&kaylaan, ReleasePower, true);
                    kaylaan.RemoveAurasDueToSpell(Power);
                    kaylaan.setFaction(495);
                    kaylaan.SetStandState(UNIT_STAND_STATE_STAND);
                    _stage = Stage::RescueWalk;
                    _point = 0;
                    kaylaan.GetMotionMaster()->MovePoint(1, KaylaanRescued);
                    break;
            }
            ++_step;
        }

        void Rescue()
        {
            Creature& kaylaan = *Get(Role::Kaylaan);
            Creature& priestess = *Get(Role::Ishanah);
            switch (_step)
            {
                case 0: Say(kaylaan, 18404, 4000); break;
                case 1: Say(kaylaan, 18405, 1200); break;
                case 2: if (!CastScene(kaylaan, ReviveIshanah)) return; _delay = 6000; break;
                case 3: Say(*GetBoss(), 18406, 6000); break;
                case 4: if (!CastScene(*GetBoss(), WrathKaylaan)) return; _delay = 3600; break;
                default:
                    _stage = Stage::BossFight;
                    priestess.SetReactState(REACT_DEFENSIVE);
                    priestess.RemoveFlag(UNIT_FIELD_FLAGS, ProtectedFlags);
                    if (BossAI* boss = GetBossAI())
                    {
                        boss->Open(priestess);
                        Engage(*GetBoss(), priestess);
                    }
                    break;
            }
            ++_step;
        }

        std::array<ObjectGuid, static_cast<std::size_t>(Role::Count)> _actors{};
        GuidUnorderedSet _viewers;
        std::weak_ptr<QuestCancellationReceipt const> _receipt;
        ObjectGuid _owner, _staticKaylaan;
        Stage _stage = Stage::Idle;
        uint32 _delay = 0, _lifetime = 0, _expectedSpell = 0;
        uint8 _step = 0, _point = 0, _attempts = 0;
        bool _subdued = false, _acknowledged = false;
    };

    inline Encounter* FindEncounter(Unit const& unit, ObjectGuid guid)
    {
        if (guid != TriggerGuid() || unit.GetMapId() != MapId)
            return nullptr;
        Creature* trigger = FindCreature(*unit.GetMap(), guid);
        return trigger ? dynamic_cast<Encounter*>(trigger->AI()) : nullptr;
    }

    inline void BossAI::JustDied(Unit* killer)
    {
        SmartAI::JustDied(killer);
        if (Encounter* encounter = FindEncounter(*me, _controller))
            encounter->Won(*me);
        Release();
    }

    inline void SupportAI::MovementInform(uint32 type, uint32 id)
    {
        if (type == POINT_MOTION_TYPE)
            if (Encounter* encounter = FindEncounter(*me, SummonerGuid(*me)))
                encounter->Reached(*me, _role, id);
    }

    inline void SupportAI::DamageTaken(Unit* attacker, uint32& damage, DamageEffectType)
    {
        Encounter* encounter = FindEncounter(*me, SummonerGuid(*me));
        if (!encounter || !encounter->AcceptDamage(*me, _role, attacker, damage))
            damage = 0;
    }

    inline void SupportAI::SpellHit(Unit* caster, SpellInfo const* spell)
    {
        if (Encounter* encounter = FindEncounter(*me, SummonerGuid(*me)))
            encounter->SceneHit(*me, caster, spell->Id);
    }

    inline void SupportAI::UpdateAI(uint32 diff)
    {
        if (me->HasReactState(REACT_PASSIVE) || !UpdateVictim())
            return;
        if (_ability > diff)
            _ability -= diff;
        else
        {
            if (!me->HasUnitState(UNIT_STATE_CASTING))
            {
                Encounter* encounter = (_role == Role::Karja || _role == Role::Ishanah) ? FindEncounter(*me, SummonerGuid(*me)) : nullptr;
                if (Creature* ally = encounter ? encounter->WoundedAlly(*me) : nullptr)
                    DoCast(ally, 35096);
                else
                switch (_role)
                {
                    case Role::Adyen: DoCastVictim(14518); break;
                    case Role::Orelis: DoCastVictim(29426); break;
                    case Role::Karja: DoCastVictim(9734); break;
                    case Role::Kaylaan: DoCastVictim(37552); break;
                    case Role::Ishanah: DoCastVictim(15238); break;
                    case Role::Ambush: DoCastVictim(me->GetEntry() == 20930 ? 34017 : 15496); break;
                    default: break;
                }
            }
            _ability = 6500;
        }
        DoMeleeAttackIfReady();
    }

    class npc_aldor_socrethar_trigger : public CreatureScript
    {
    public:
        npc_aldor_socrethar_trigger() : CreatureScript("npc_aldor_socrethar_trigger") { }
        CreatureAI* GetAI(Creature* creature) const override
        {
            if (creature->GetGUID() == TriggerGuid())
                return new Encounter(creature);
            return nullptr;
        }
    };

    class npc_aldor_socrethar_boss : public CreatureScript
    {
    public:
        npc_aldor_socrethar_boss() : CreatureScript("npc_aldor_socrethar_boss") { }
        CreatureAI* GetAI(Creature* creature) const override
        {
            if (creature->GetMapId() == MapId && creature->GetDBTableGUIDLow() == BossSpawn)
                return new BossAI(creature);
            return new SmartAI(creature);
        }
    };

    class npc_aldor_socrethar_adyen : public CreatureScript
    {
    public:
        npc_aldor_socrethar_adyen() : CreatureScript("npc_aldor_socrethar_adyen") { }

        bool OnGossipHello(Player* player, Creature* creature) override
        {
            Encounter* encounter = FindEncounter(*creature, SummonerGuid(*creature));
            if (!encounter)
                return false;
            player->PlayerTalkClass->ClearMenus();
            if (encounter->CanStart(*player, *creature))
                if (auto const* text = sBroadcastTextStore.LookupEntry(18591))
                    player->ADD_GOSSIP_ITEM(GossipOptionNpc::None,
                        DB2Manager::GetBroadcastTextValue(text, player->GetSession()->GetSessionDbLocaleIndex(), player->getGender()),
                        GOSSIP_SENDER_MAIN, Ready);
            player->SEND_GOSSIP_MENU(10210, creature->GetGUID());
            return true;
        }

        bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
        {
            Encounter* encounter = FindEncounter(*creature, SummonerGuid(*creature));
            if (!encounter)
                return false;
            if (sender == GOSSIP_SENDER_MAIN && action == Ready)
                encounter->Start(*player, *creature);
            player->CLOSE_GOSSIP_MENU();
            return true;
        }
    };

    class spell_aldor_socrethar_scene : public SpellScript
    {
        PrepareSpellScript(spell_aldor_socrethar_scene);

        void Select(WorldObject*& target)
        {
            Unit* caster = GetCaster();
            Creature* creature = caster->ToCreature();
            if (!creature)
                return;
            auto* boss = dynamic_cast<BossAI*>(creature->AI());
            if (Encounter* encounter = FindEncounter(*creature, boss ? boss->Controller() : SummonerGuid(*creature)))
            {
                Creature* actor = encounter->SceneSpellTarget(*caster, GetSpellInfo()->Id);
                target = actor && caster->GetExactDist(actor) <= 45.0f && caster->IsWithinLOSInMap(actor) ? actor : nullptr;
            }
        }

        void Register() override
        {
            OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_aldor_socrethar_scene::Select, EFFECT_ALL, TARGET_UNIT_NEARBY_ENTRY);
        }
    };
}
