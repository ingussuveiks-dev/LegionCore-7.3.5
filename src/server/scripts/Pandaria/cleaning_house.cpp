#include "CleaningHouse.h"
#include "Creature.h"
#include "CreatureTextMgr.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GameTime.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace
{
using namespace CleaningHouse;
constexpr uint32 EntryBlackout = 109760;
constexpr uint32 RoomLifetime = 20 * MINUTE * IN_MILLISECONDS;
constexpr uint32 Spirit = 58253;
constexpr uint32 Keg = 210230;
constexpr uint32 Bubble = 210231;
constexpr uint32 Banana = 210232;
constexpr uint32 Shield = 110189;
constexpr uint32 Slippery = 110182;
constexpr uint32 BarrelStun = 110183;
constexpr uint32 MenuOutside = 58026;
constexpr uint32 GuideMenuAction = 1;

Position const Outside{-712.786f, 1266.26f, 136.024f, 5.95157f};

struct Room
{
    uint32 Guide, Boss, Blackout, StartLine, ContinueLine, EndLine;
    Position Center;
    Position GuideOffset;
};

std::array<Room, 3> const Rooms{{
    {58027, Eddy, 109757, 56882, 56793, 56794, {-755.0f, 1351.0f, 119.131f, 0.0f}, {-6.0f, -5.0f, 0.0f, 0.5f}},
    {58028, Jooga, 109758, 56988, 56796, 56797, {-748.0f, 1321.0f, 146.714f, 0.0f}, {-7.0f, -4.5f, 0.0f, 0.5f}},
    {58029, Alemental, 109759, 56886, 56807, 56813, {-727.0f, 1157.0f, 139.178f, 0.0f}, {-7.5f, -4.5f, 0.0f, 0.5f}}
}};

bool HasVisit(Player& player)
{
    auto const status = player.GetQuestStatus(QuestId);
    return player.IsInWorld() && player.CanContact() && !player.IsSpectator() && player.GetMapId() == MapId &&
        player.FindQuestSlot(QuestId) < MAX_QUEST_LOG_SIZE && (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE);
}

Player* Visitor(Creature const& actor)
{
    auto* summon = actor.ToTempSummon();
    Player* owner = summon ? ObjectAccessor::GetPlayer(actor, summon->GetSummonerGUID()) : nullptr;
    return owner && HasVisit(*owner) && actor.HasQuestObjectScope() && !actor.IsQuestObjectExpired() &&
        actor.CanTargetQuestObject(owner) ? owner : nullptr;
}

bool CanTalk(Player& owner, Creature const& guide)
{
    return HasVisit(owner) && owner.IsAlive() && !owner.GetVehicle() && !owner.GetTransport() && !owner.isInFlight() &&
        !owner.HasPendingTeleport() && guide.IsAlive() && owner.IsWithinDistInMap(&guide, INTERACTION_DISTANCE) &&
        owner.IsWithinLOSInMap(&guide) && owner.InSamePhase(&guide);
}

bool OnRoomFloor(Player const& owner, Position& site)
{
    auto* map = owner.GetMap();
    float z = map->GetHeight(owner.GetPhases(), site.GetPositionX(), site.GetPositionY(), site.GetPositionZ() + 2.0f,
        true, 5.0f, nullptr, &owner);
    if (z <= INVALID_HEIGHT || std::abs(site.GetPositionZ() - z) > 3.75f)
        return false;
    uint32 zone, area;
    map->GetZoneAndAreaId(zone, area, site.GetPositionX(), site.GetPositionY(), z + 0.2f);
    if (area != Brewery)
        return false;
    site.m_positionZ = z;
    return true;
}

void Speak(Creature& speaker, Player const& owner, uint32 text)
{
    CreatureTextEntry line{};
    line.BroadcastTextID = text;
    sCreatureTextMgr->SendText(&speaker, &line, owner.GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
}

TempSummon* PlaceActor(Player& owner, uint32 entry, Position site, ObjectGuid source = ObjectGuid::Empty)
{
    auto* properties = sSummonPropertiesStore.LookupEntry(64);
    if (!properties || !OnRoomFloor(owner, site))
        return nullptr;
    Map* map = owner.GetMap();
    auto actor = std::make_unique<TempSummon>(properties, &owner, false);
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, owner.GetPhaseMask(), entry, 0,
            owner.GetTeam(), site.GetPositionX(), site.GetPositionY(), site.GetPositionZ(), site.GetOrientation()))
        return nullptr;
    actor->SetHomePosition(site);
    actor->SetPhaseId(owner.GetPhases(), false);
    actor->SetCreatorGUID(source);
    owner.BindQuestObject(QuestId, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;
    actor->InitStats(RoomLifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    actor->SetReactState(REACT_PASSIVE);
    actor->setActive(true);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;
    actor->InitSummon();
    return actor.release();
}

GameObject* PlaceProp(Player& owner, Creature& boss, uint32 entry, Position site)
{
    if (!OnRoomFloor(owner, site))
        return nullptr;
    auto object = std::make_unique<GameObject>();
    Map* map = owner.GetMap();
    float const halfTurn = site.GetOrientation() * 0.5f;
    if (!object->Create(sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate(), entry, map, owner.GetPhaseMask(), site,
            G3D::Quat(0, 0, std::sin(halfTurn), std::cos(halfTurn)), 255, GO_STATE_READY))
        return nullptr;
    object->SetPhaseId(owner.GetPhases(), false);
    object->SetRespawnTime(0);
    owner.BindQuestObject(QuestId, object.get());
    // The local trap's movement/contact script resolves the quest effect for its owning visitor.
    object->SetLootState(entry == Keg ? GO_READY : GO_ACTIVATED);
    if (!object->HasQuestObjectScope() || (entry == Keg && !object->EnableQuestScopedCollision()))
        return nullptr;
    boss.AddGameObject(object.get());
    if (!map->AddToMap(object.get()))
    {
        boss.RemoveGameObject(object.get(), false);
        object->CleanupsBeforeDelete();
        return nullptr;
    }
    return object.release();
}

Creature* PrivateActor(WorldObject const& reference, ObjectGuid guid)
{
    auto* actor = reference.GetMap()->GetCreature(guid);
    return actor && actor->IsInWorld() && actor->IsAlive() && !actor->IsDespawn() && !actor->IsQuestObjectExpired() &&
        actor->GetQuestObjectScope().lock() == reference.GetQuestObjectScope().lock() ? actor : nullptr;
}

void BeginBlackout(Player& owner, Creature const& source, uint32 spell)
{
    if (owner.HasAura(EntryBlackout) || std::any_of(Rooms.begin(), Rooms.end(), [&](Room const& room) { return owner.HasAura(room.Blackout); }))
        return;
    owner.PlayerTalkClass->SendCloseGossip();
    owner.CastSpell(&owner, spell, true, nullptr, nullptr, source.GetGUID());
}

struct npc_cleaning_house_boss final : ScriptedAI
{
    explicit npc_cleaning_house_boss(Creature* creature) : ScriptedAI(creature) { }

    bool Begin(Player& owner, Room const& room)
    {
        _room = &room;
        if (me->GetEntry() == Jooga)
        {
            for (float angle : {0.0f, 1.57f, 3.14f, 4.71f})
                if (!PlaceProp(owner, *me, Keg, room.Center.GetPositionWithOffset({5.0f * std::cos(angle), 5.0f * std::sin(angle), 0.0f, angle})))
                    return false;
            return Chase(owner);
        }

        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        me->SetReactState(REACT_AGGRESSIVE);
        AttackStart(&owner);
        return true;
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        auto* owner = Visitor(*me);
        if (!_room || !owner || !attacker || attacker->GetCharmerOrOwnerPlayerOrPlayerItself() != owner ||
            owner->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE || !owner->IsAlive() || me->GetExactDist(owner) > 36.0f)
        {
            damage = 0;
            return;
        }

        if (_shielded || _chasing)
        {
            damage = 0;
            return;
        }
        if (me->GetEntry() != Eddy || _shieldStage == 3)
            return;

        uint64 const floor = me->CountPctFromMaxHealth(75 - _shieldStage * 25);
        uint64 const available = me->GetHealth() > floor ? me->GetHealth() - floor : 0;
        if (damage < available)
            return;
        damage = uint32(available);
        if (me->CastSpell(me, Shield, true) != SPELL_CAST_OK || !me->HasAura(Shield))
            return;
        _shielded = true;
        _popped = 0;
        _propCount = 0;
        _replenish = 0;
        ++_shieldStage;
        me->GetMotionMaster()->Clear();
    }

    void OnSpellClick(Unit* clicker) override
    {
        auto* owner = clicker ? clicker->ToPlayer() : nullptr;
        if (!owner || owner != Visitor(*me) || !_room || me->GetEntry() != Eddy || !me->HasAura(Shield) || _popped < 3 ||
            !owner->IsAlive() || !me->IsWithinDistInMap(owner, INTERACTION_DISTANCE) || !me->IsWithinLOSInMap(owner))
            return;
        if (owner->CastSpell(me, 110199, true) != SPELL_CAST_OK)
            return;
        _shielded = false;
        me->RemoveAurasDueToSpell(Shield);
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        AttackStart(owner);
    }

    bool Pop(Player& owner)
    {
        if (&owner != Visitor(*me) || !me->HasAura(Shield) || _popped >= 3)
            return false;
        if (owner.CastSpell(me, 110186, true) != SPELL_CAST_OK)
            return false;
        if (++_popped == 3)
            me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        return true;
    }

    bool ThrowKeg(Player& owner)
    {
        if (&owner != Visitor(*me) || me->GetEntry() != Jooga || !_chasing || !me->HasAura(Slippery) || !me->IsWithinLOSInMap(&owner) ||
            me->GetExactDist(owner) > 24.0f)
            return false;
        // The native keg spell searches by entry. This impact has already resolved the owner's exact Jooga.
        if (!owner.AddAura(BarrelStun, me) || !me->HasAura(BarrelStun))
            return false;
        me->GetMotionMaster()->Clear();
        _chasing = false;
        me->RemoveAurasDueToSpell(Slippery);
        me->CastSpell(me, 130681, true);
        me->SetReactState(REACT_AGGRESSIVE);
        _nextChase = 17000;
        _nextAbility = 10000;
        Speak(*me, owner, 56995);
        AttackStart(&owner);
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        auto* owner = Visitor(*me);
        if (!_room || !owner || !owner->IsAlive())
            return;
        if (_shielded)
        {
            if (!me->HasAura(Shield))
                me->CastSpell(me, Shield, true);
            if (_replenish > diff)
                _replenish -= diff;
            else if (_propCount < 3)
            {
                float const angle = 2.0943951f * _propCount;
                auto point = _room->Center.GetPositionWithOffset({4.5f * std::cos(angle), 4.5f * std::sin(angle), 0.0f, angle});
                if (PlaceProp(*owner, *me, Bubble, point))
                    ++_propCount;
                _replenish = 650;
            }
            return;
        }

        if (me->GetEntry() == Jooga)
        {
            if (_chasing)
            {
                if (!me->HasAura(Slippery))
                    me->CastSpell(me, Slippery, true);
                return;
            }
            if (_nextChase <= diff)
            {
                Chase(*owner);
                return;
            }
            _nextChase -= diff;
        }

        if (_nextAbility <= diff)
        {
            if (me->GetEntry() == Jooga)
                TossBananas(*owner);
            else if (me->GetEntry() == Eddy)
                me->CastSpell(owner, 110262, false);
            else
            {
                static constexpr std::array<uint32, 3> fizzySpells{124654, 49922, 110297};
                if (me->CastSpell(owner, fizzySpells[_nextFizzySpell], false) == SPELL_CAST_OK)
                    _nextFizzySpell = (_nextFizzySpell + 1) % fizzySpells.size();
            }
            _nextAbility = 5500;
        }
        else
            _nextAbility -= diff;

        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    bool Chase(Player& owner)
    {
        auto* guide = PrivateActor(*me, me->GetCreatorGUID());
        if (!guide || me->CastSpell(me, Slippery, true) != SPELL_CAST_OK || !me->HasAura(Slippery))
            return false;
        _chasing = true;
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        me->GetMotionMaster()->MoveFollow(guide, 2.5f, float(M_PI));
        Speak(*me, owner, 57006);
        return true;
    }

    void TossBananas(Player& owner)
    {
        Speak(*me, owner, 57000);
        for (auto const& offset : {Position{3.0f, 1.5f, 0.0f}, Position{-3.0f, 2.5f, 0.0f}, Position{3.0f, -3.0f, 0.0f}})
            if (auto* object = PlaceProp(owner, *me, Banana, _room->Center.GetPositionWithOffset(offset)))
                object->SetRespawnTime(20);
    }

    Room const* _room = nullptr;
    uint8 _shieldStage = 0;
    uint8 _popped = 0;
    uint8 _propCount = 0;
    size_t _nextFizzySpell = 0;
    uint32 _replenish = 0;
    uint32 _nextChase = 0;
    uint32 _nextAbility = 3500;
    bool _shielded = false;
    bool _chasing = false;
};

struct npc_cleaning_house_guide final : ScriptedAI
{
    explicit npc_cleaning_house_guide(Creature* creature) : ScriptedAI(creature) { }

    void Setup(Room const& room) { _room = &room; }

    void SpiritDied(ObjectGuid guid)
    {
        if (!_room || _room->Boss != Alemental || !_begun)
            return;
        auto found = std::find(_spirits.begin(), _spirits.end(), guid);
        if (found != _spirits.end())
            _spiritDefeated[found - _spirits.begin()] = true;
    }

    void sGossipHello(Player* player) override
    {
        if (!_room || player != Visitor(*me) || !CanTalk(*player, *me) || (_begun && !Defeated(*player)))
            return;
        ShowChoice(*player);
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        auto const& shown = player->PlayerTalkClass->GetGossipMenu();
        if (!_room || menu != me->GetEntry() || option != 0 || shown.GetMenuId() != menu || !shown.GetItem(0) ||
            player != Visitor(*me) || !CanTalk(*player, *me))
            return;
        if (Defeated(*player))
        {
            BeginBlackout(*player, *me, _room->Blackout);
            return;
        }
        if (_begun)
            return;
        _begun = true;
        player->PlayerTalkClass->SendCloseGossip();
        Speak(*me, *player, _room->StartLine);
        if (_room->Boss == Alemental ? !SummonSpirits(*player) : !SummonBoss(*player))
            ReturnOutside(*player);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_room)
            return;
        auto* owner = Visitor(*me);
        if (!owner)
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (!_arrived)
        {
            if (!owner->HasPendingTeleport() && owner->GetExactDist(me) <= 7.0f)
                _arrived = true;
            else if ((_arrivalWait += diff) > 15000)
                owner->CancelQuestObjects(QuestId);
            return;
        }
        if (!owner->IsAlive() || owner->GetExactDist(_room->Center) > 36.0f)
        {
            owner->CancelQuestObjects(QuestId);
            return;
        }
        if (!_begun)
            return;
        if (Defeated(*owner))
        {
            if (!_announced)
            {
                _announced = true;
                me->GetMotionMaster()->Clear();
                Speak(*me, *owner, owner->GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE ? _room->EndLine : _room->ContinueLine);
            }
            return;
        }

        if (_room->Boss == Alemental && _boss.IsEmpty())
            FightSpirits(*owner, diff);
        else if (!PrivateActor(*me, _boss))
            ReturnOutside(*owner);
        else if (_room->Boss == Jooga && (_runTime += diff) >= 2200)
        {
            _runTime = 0;
            if (auto* jooga = PrivateActor(*me, _boss); jooga && jooga->HasAura(Slippery))
            {
                static std::array<Position, 4> const corners{{{4.5f, 4.0f, 0.0f}, {-4.0f, 4.5f, 0.0f}, {-4.0f, -3.3f, 0.0f}, {4.0f, -4.0f, 0.0f}}};
                auto point = _room->Center.GetPositionWithOffset(corners[_corner]);
                _corner = (_corner + 1) % corners.size();
                if (OnRoomFloor(*owner, point))
                    me->GetMotionMaster()->MovePoint(1, point, true);
            }
        }
    }

    static void ReturnOutside(Player& owner)
    {
        owner.CancelQuestObjects(QuestId);
        owner.CombatStopWithPets();
        owner.NearTeleportTo(Outside, true);
    }

private:
    bool Defeated(Player const& player) const { return player.GetQuestObjectiveData(QuestId, _room->Boss) > 0; }

    void ShowChoice(Player& owner)
    {
        auto& menu = owner.PlayerTalkClass->GetGossipMenu();
        owner.PlayerTalkClass->ClearMenus();
        menu.SetMenuId(me->GetEntry());
        menu.AddMenuItem(me->GetEntry(), Defeated(owner) ? 1 : 0, me->GetEntry(), GuideMenuAction);
        owner.PlayerTalkClass->SendGossipMenu(Defeated(owner) ? me->GetEntry() + 100000 : me->GetEntry(), me->GetGUID());
    }

    bool SummonBoss(Player& owner)
    {
        auto* actor = PlaceActor(owner, _room->Boss, _room->Center, me->GetGUID());
        auto* boss = actor ? dynamic_cast<npc_cleaning_house_boss*>(actor->AI()) : nullptr;
        if (!boss || !boss->Begin(owner, *_room))
            return false;
        _boss = actor->GetGUID();
        return true;
    }

    bool SummonSpirits(Player& owner)
    {
        for (uint8 index = 0; index < _spirits.size(); ++index)
        {
            float const angle = 6.2831853f * index / _spirits.size();
            auto point = _room->Center.GetPositionWithOffset({4.5f * std::cos(angle), 4.5f * std::sin(angle), 0.0f, angle});
            auto* spirit = PlaceActor(owner, Spirit, point, me->GetGUID());
            if (!spirit)
                return false;
            _spirits[index] = spirit->GetGUID();
            spirit->SetSpeed(MOVE_RUN, 0.75f);
            spirit->SetMaxHealth(std::max<uint32>(1, owner.GetMaxHealth() / 25));
            spirit->SetFullHealth();
        }
        return true;
    }

    void FightSpirits(Player& owner, uint32 diff)
    {
        if (_chenAttack > diff)
        {
            _chenAttack -= diff;
            return;
        }
        _chenAttack = 950;
        for (size_t index = 0; index < _spirits.size(); ++index)
        {
            if (_spiritDefeated[index])
                continue;
            auto* spirit = PrivateActor(*me, _spirits[index]);
            if (!spirit)
            {
                ReturnOutside(owner);
                return;
            }
            if (me->GetExactDist(spirit) > 3.0f)
            {
                if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                    me->GetMotionMaster()->MovePoint(2, spirit->GetNearPosition(1.0f, 0.0f), true);
            }
            else if (me->IsWithinLOSInMap(spirit))
                me->DealDamage(spirit, spirit->GetMaxHealth(), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
            return;
        }
        if (!SummonBoss(owner))
            ReturnOutside(owner);
    }

    std::array<ObjectGuid, 9> _spirits{};
    std::array<bool, 9> _spiritDefeated{};
    ObjectGuid _boss;
    Room const* _room = nullptr;
    uint32 _runTime = 0;
    uint32 _arrivalWait = 0;
    uint32 _chenAttack = 1400;
    size_t _corner = 0;
    bool _arrived = false;
    bool _begun = false;
    bool _announced = false;
};

struct npc_cleaning_house_spirit final : ScriptedAI
{
    explicit npc_cleaning_house_spirit(Creature* creature) : ScriptedAI(creature) { }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        if (me->HasQuestObjectScope() && !CanDefeat(attacker))
            damage = 0;
    }

    void JustDied(Unit* killer) override
    {
        if (!CanDefeat(killer))
            return;
        if (auto* guide = PrivateActor(*me, me->GetCreatorGUID()))
            if (auto* ai = dynamic_cast<npc_cleaning_house_guide*>(guide->AI()))
                ai->SpiritDied(me->GetGUID());
    }

private:
    bool CanDefeat(Unit* attacker) const
    {
        auto* owner = Visitor(*me);
        return attacker && owner && owner->IsAlive() && owner->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
            (attacker->GetCharmerOrOwnerPlayerOrPlayerItself() == owner || attacker == PrivateActor(*me, me->GetCreatorGUID()));
    }
};

class player_cleaning_house final : public PlayerScript
{
public:
    player_cleaning_house() : PlayerScript("player_cleaning_house") { }

    void OnLogin(Player* player) override
    {
        if (!HasVisit(*player) || !player->IsAlive() || player->GetAreaId() != Brewery || player->HasPendingTeleport())
            return;
        for (auto const& room : Rooms)
        {
            if (player->GetExactDist(room.Center) <= 36.0f)
            {
                npc_cleaning_house_guide::ReturnOutside(*player);
                return;
            }
        }
    }
};

struct go_cleaning_house_prop final : GameObjectAI
{
    explicit go_cleaning_house_prop(GameObject* object) : GameObjectAI(object) { }

    bool GossipUse(Player* owner) override
    {
        if (go->GetEntry() != Keg || !go->HasQuestObjectScope())
            return false;
        if (auto* boss = Boss(*owner); !_kegCooldown && boss && go->IsWithinDistInMap(owner, INTERACTION_DISTANCE) && go->IsWithinLOSInMap(owner))
            if (auto* ai = dynamic_cast<npc_cleaning_house_boss*>(boss->AI()); ai && ai->ThrowKeg(*owner))
            {
                _kegCooldown = 12000;
                go->SetFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NOT_SELECTABLE);
            }
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!go->HasQuestObjectScope() || go->IsQuestObjectExpired())
            return;
        if (go->GetEntry() == Keg)
        {
            if (_kegCooldown && diff >= _kegCooldown)
                go->RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NOT_SELECTABLE);
            _kegCooldown -= std::min(diff, _kegCooldown);
            return;
        }
        auto scope = go->GetQuestObjectScope().lock();
        if (!scope)
            return;
        auto* owner = ObjectAccessor::GetPlayer(*go, scope->Owner);
        if (!owner || !owner->IsAlive() || go->GetExactDist(owner) > (go->GetEntry() == Bubble ? 2.5f : 2.0f) || !go->IsWithinLOSInMap(owner))
            return;
        auto* boss = Boss(*owner);
        if (!boss)
            return;
        if (go->GetEntry() == Bubble)
        {
            if (auto* ai = dynamic_cast<npc_cleaning_house_boss*>(boss->AI()); ai && ai->Pop(*owner))
                go->Delete();
        }
        else if (boss->CastSpell(owner, 110207, true) == SPELL_CAST_OK)
            go->Delete();
    }

private:
    Creature* Boss(Player& owner) const
    {
        auto* boss = PrivateActor(*go, go->GetOwnerGUID());
        return boss && Visitor(*boss) == &owner && owner.IsAlive() && go->isSpawned() && go->InSamePhase(&owner) ? boss : nullptr;
    }

    uint32 _kegCooldown = 0;
};

class npc_cleaning_house_chen final : public CreatureScript
{
public:
    npc_cleaning_house_chen() : CreatureScript("npc_cleaning_house_chen") { }
    CreatureAI* GetAI(Creature* creature) const override { return new SmartAI(creature); }

    bool OnGossipHello(Player* owner, Creature* chen) override
    {
        if (!CanEnter(*owner, *chen))
            return false;
        owner->PlayerTalkClass->ClearMenus();
        owner->PrepareQuestMenu(chen->GetGUID());
        auto& menu = owner->PlayerTalkClass->GetGossipMenu();
        menu.SetMenuId(MenuOutside);
        menu.AddMenuItem(MenuOutside, 0, MenuOutside, GuideMenuAction);
        owner->PlayerTalkClass->SendGossipMenu(MenuOutside, chen->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* owner, Creature* chen, uint32 sender, uint32 action) override
    {
        auto const& menu = owner->PlayerTalkClass->GetGossipMenu();
        if (sender != MenuOutside || action != GuideMenuAction || menu.GetMenuId() != MenuOutside || !menu.GetItem(0) || !CanEnter(*owner, *chen))
            return false;
        BeginBlackout(*owner, *chen, EntryBlackout);
        return true;
    }

private:
    static bool CanEnter(Player& owner, Creature const& chen)
    {
        return chen.GetDBTableGUIDLow() == ChenSpawn && CanTalk(owner, chen) && !owner.isInCombat() &&
            owner.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE;
    }
};

class spell_cleaning_house_blackout final : public AuraScript
{
    PrepareAuraScript(spell_cleaning_house_blackout);

    void Transfer(AuraEffect const*)
    {
        // The native blackout references the retired 109739 trigger. Resolve the visit's actual destination here.
        PreventDefaultAction();
        auto* target = GetTarget();
        auto* owner = target ? target->ToPlayer() : nullptr;
        auto* unit = GetCaster();
        auto* source = unit ? unit->ToCreature() : nullptr;
        if (_transferred || !owner || !source || !CanTalk(*owner, *source))
            return;

        size_t first = 0;
        if (GetId() == EntryBlackout)
        {
            if (source->GetEntry() != Chen || source->GetDBTableGUIDLow() != ChenSpawn || owner->GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE)
                return;
            first = (GameTime::GetGameTime() / (5 * MINUTE)) % Rooms.size();
        }
        else
        {
            auto found = std::find_if(Rooms.begin(), Rooms.end(), [&](Room const& room) { return room.Blackout == GetId(); });
            if (found == Rooms.end() || source->GetEntry() != found->Guide || Visitor(*source) != owner ||
                !owner->GetQuestObjectiveData(QuestId, found->Boss))
                return;
            first = (size_t(found - Rooms.begin()) + 1) % Rooms.size();
        }

        _transferred = true;
        for (size_t step = 0; step < Rooms.size(); ++step)
        {
            auto const& room = Rooms[(first + step) % Rooms.size()];
            if (owner->GetQuestObjectiveData(QuestId, room.Boss))
                continue;
            Position arrival = room.Center.GetPositionWithOffset(room.GuideOffset);
            if (!OnRoomFloor(*owner, arrival))
                break;
            owner->CancelQuestObjects(QuestId);
            if (auto* guide = PlaceActor(*owner, room.Guide, arrival))
                if (auto* ai = dynamic_cast<npc_cleaning_house_guide*>(guide->AI()))
                {
                    ai->Setup(room);
                    owner->CombatStopWithPets();
                    owner->NearTeleportTo(arrival, true);
                    return;
                }
            break;
        }
        npc_cleaning_house_guide::ReturnOutside(*owner);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_cleaning_house_blackout::Transfer, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }

    bool _transferred = false;
};

}

void AddSC_cleaning_house()
{
    new npc_cleaning_house_chen();
    new player_cleaning_house();
    RegisterCreatureAI(npc_cleaning_house_guide);
    RegisterCreatureAI(npc_cleaning_house_boss);
    RegisterCreatureAI(npc_cleaning_house_spirit);
    RegisterGameObjectAI(go_cleaning_house_prop);
    RegisterAuraScript(spell_cleaning_house_blackout);
}
