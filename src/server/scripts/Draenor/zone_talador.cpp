#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "ChatTextBuilder.h"
#include "ConditionMgr.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Garrison.h"
#include "GossipDef.h"
#include "Group.h"
#include "Item.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestData.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SmartAI.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellPackets.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "ThreatManager.h"
#include <array>
#include <bit>

namespace
{
constexpr uint32 VindicatorDalu = 79970;
constexpr uint32 GatekeepersAlliance = 34777;
constexpr uint32 GatekeepersHorde = 34776;
constexpr uint32 TaladorMap = 1116;
constexpr uint32 AuchenaiPrecipice = 7114;
constexpr uint32 FactionHostile = 14;
constexpr uint32 MonsterHostileToMineWorkers = 2634;

constexpr uint32 KaelynaraAlliance = 34448;
constexpr uint32 KaelynaraHorde = 34447;
constexpr uint32 KaelynaraAudience = 78703;
constexpr uint32 KaelynaraVictory = 78501;
constexpr uint32 JoruneDeparture = 158496;
constexpr uint32 JoruneReturn = 158500;
constexpr uint32 JoruneReturnMenu = 16367;
constexpr uint32 MineKaelynara = 78346, MineDoruu = 78538;
constexpr uint32 MineKaelynaraSpawn = 330541, MineDoruuSpawn = 327611;
constexpr uint32 SceneKaelynara = 78704, SceneCrystal = 78707;
constexpr uint32 ArcaneBarrier = 163518, WardVisual = 78775, ChannelVisual = 156062;
constexpr uint32 WardSceneLifetime = 30000, WardChannelDuration = 6500;
Position const JoruneCrystalPosition{2438.0f, 2724.4f, 118.607f, 5.35842f};

struct JoruneMage
{
    uint32 Quest;
    uint32 MineSpawn;
    uint32 GardenSpawn;
    uint32 MineMenu;
    uint32 SceneMage;
    uint32 SummonMage;
    uint32 Preparation;
    uint32 Challenge;
};

JoruneMage const Elandra{KaelynaraAlliance, 146980514, 146980558, 16357, 78706, 158932, 81155, 81156};
JoruneMage const Manduil{KaelynaraHorde, 330546, 146980559, 16356, 78705, 158930, 81186, 81187};

TempSummon* MakeJoruneActor(Player& player, uint32 quest, uint32 entry, uint32 spell, uint32 propertiesId, Position const& position)
{
    SummonPropertiesEntry const* properties = sSummonPropertiesStore.LookupEntry(propertiesId);
    if (!properties || !sSpellMgr->GetSpellInfo(spell))
        return nullptr;

    auto actor = std::make_unique<TempSummon>(properties, &player, false);
    Map* map = player.GetMap();
    if (!actor->Create(sObjectMgr->GetGenerator<HighGuid::Creature>()->Generate(), map, player.GetPhaseMask(), entry, 0,
        player.GetTeam(), position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation()))
        return nullptr;

    actor->SetPhaseId(player.GetPhases(), false);
    actor->SetHomePosition(position);
    actor->SetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL, spell);
    actor->AddPlayerInPersonnalVisibilityList(player.GetGUID());
    player.BindQuestObject(quest, actor.get());
    if (!actor->HasQuestObjectScope())
        return nullptr;

    actor->SetUInt32Value(UNIT_FIELD_NPC_FLAGS, 0);
    actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    actor->SetReactState(REACT_PASSIVE);
    actor->InitStats(WardSceneLifetime);
    actor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    if (!map->AddToMap(static_cast<Creature*>(actor.get())))
        return nullptr;

    auto* published = actor.release();
    published->InitSummon();
    return published;
}

void SendTaladorLine(Player& player, Creature& actor, uint32 line, ChatMsg type)
{
    BroadcastTextEntry const* text = sBroadcastTextStore.LookupEntry(line);
    if (!text)
        return;

    LocaleConstant const locale = player.GetSession()->GetSessionDbcLocale();
    Trinity::BroadcastTextBuilder builder(&actor, type, line, &player);
    std::unique_ptr<WorldPackets::Packet> packet(builder(locale));
    player.SendDirectMessage(packet->Write());
    if (uint32 sound = text->SoundEntriesID[actor.getGender() == GENDER_FEMALE && text->SoundEntriesID[1] ? 1 : 0])
        actor.PlayDirectSound(sound, &player);
}

struct npc_talador_jorune_mage : SmartAI
{
    explicit npc_talador_jorune_mage(Creature* creature) : SmartAI(creature) { }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        JoruneMage const& mage = player->GetTeam() == ALLIANCE ? Elandra : Manduil;
        if (option != 0 || (menu != mage.MineMenu && menu != JoruneReturnMenu))
        {
            SmartAI::sGossipSelect(player, menu, option);
            return;
        }
        if (!player->IsAlive() || player->IsSpectator() || player->HasPendingTeleport() || player->isInCombat() ||
            me->GetMapId() != TaladorMap || !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !me->IsWithinLOSInMap(player))
            return;

        if (menu == mage.MineMenu && me->GetDBTableGUIDLow() == mage.MineSpawn &&
            player->GetQuestStatus(mage.Quest) == QUEST_STATUS_INCOMPLETE)
            BeginWardScene(*player, mage);
        else if (menu == JoruneReturnMenu && me->GetDBTableGUIDLow() == mage.GardenSpawn &&
            player->GetQuestStatus(mage.Quest) == QUEST_STATUS_COMPLETE && player->GetQuestObjectiveData(mage.Quest, KaelynaraVictory))
        {
            player->PlayerTalkClass->SendCloseGossip();
            player->CastSpell(player, JoruneReturn, true);
        }
    }

    void UpdateLifecycle(uint32 diff) override
    {
        for (auto scene = _scenes.begin(); scene != _scenes.end();)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, scene->first);
            if (player && AdvanceWardScene(*player, scene->second, diff))
            {
                ++scene;
                continue;
            }

            FinishWardScene(scene->first, scene->second, player);
            scene = _scenes.erase(scene);
        }
    }

private:
    struct WardScene
    {
        JoruneMage const& Route;
        std::shared_ptr<QuestCancellationReceipt const> Receipt;
        ObjectGuid OriginalWard;
        std::array<ObjectGuid, 3> Actors;
        uint32 Delay = 4000;
        uint8 Step = 0;
    };

    void BeginWardScene(Player& player, JoruneMage const& mage)
    {
        if (_scenes.count(player.GetGUID()) || !player.canSeeOrDetect(me) || !player.InSamePhase(me))
            return;

        auto receipt = player.GetQuestCancellationReceipt(mage.Quest);
        // The mine mage is faction-phased. The ward and Doruu are shared spawns.
        Creature* original = FindMineActor(MineKaelynara, MineKaelynaraSpawn, 50.0f);
        Creature* doruu = FindMineActor(MineDoruu, MineDoruuSpawn, 12.0f);
        if (!receipt || receipt->load() || !original || !doruu || original->ShouldHideFor(player.GetGUID()))
            return;

        TempSummon* speaker = MakeJoruneActor(player, mage.Quest, mage.SceneMage, mage.SummonMage, 3485, me->GetPosition());
        TempSummon* ward = MakeJoruneActor(player, mage.Quest, SceneKaelynara, 158937, 719, original->GetPosition());
        TempSummon* crystal = MakeJoruneActor(player, mage.Quest, SceneCrystal, 158933, 3485, JoruneCrystalPosition);
        if (!speaker || !ward || !crystal)
        {
            for (auto* actor : {speaker, ward, crystal})
                if (actor)
                    actor->DespawnOrUnsummon();
            return;
        }

        ward->CastSpell(ward, ArcaneBarrier, true);
        ward->CastSpell(ward, WardVisual, true);
        _scenes.emplace(player.GetGUID(), WardScene{mage, std::move(receipt), original->GetGUID(),
            {speaker->GetGUID(), ward->GetGUID(), crystal->GetGUID()}});
        me->AddToHideList(player.GetGUID());
        original->AddToHideList(player.GetGUID());
        player.UpdateVisibilityOf(me);
        player.UpdateVisibilityOf(original);
        player.PlayerTalkClass->SendCloseGossip();
        SendTaladorLine(player, *speaker, mage.Preparation, CHAT_MSG_MONSTER_SAY);
        if (!player.GetQuestObjectiveData(mage.Quest, KaelynaraAudience))
            player.KilledMonsterCredit(KaelynaraAudience);
    }

    Creature* FindMineActor(uint32 entry, uint32 spawn, float range) const
    {
        Creature* actor = me->GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(TaladorMap, entry, spawn));
        return actor && actor->IsAlive() && !actor->IsDespawn() && me->GetExactDist(actor) <= range ? actor : nullptr;
    }

    bool AdvanceWardScene(Player& player, WardScene& scene, uint32 diff) const
    {
        if (scene.Receipt->load() || !player.IsAlive() || player.IsSpectator() || !player.CanContact() ||
            player.HasPendingTeleport() || player.isInCombat() || player.GetQuestStatus(scene.Route.Quest) != QUEST_STATUS_INCOMPLETE ||
            !player.GetQuestObjectiveData(scene.Route.Quest, KaelynaraAudience) ||
            !player.InSamePhase(me) || !player.IsWithinDistInMap(me, 25.0f))
            return false;

        auto* map = me->GetMap();
        Creature* speaker = map->GetCreature(scene.Actors[0]);
        Creature* ward = map->GetCreature(scene.Actors[1]);
        Creature* crystal = map->GetCreature(scene.Actors[2]);
        for (auto* actor : {speaker, ward, crystal})
            if (!actor || !actor->IsAlive() || actor->IsDespawn() || actor->IsQuestObjectExpired())
                return false;

        if (scene.Delay > diff)
        {
            scene.Delay -= diff;
            return true;
        }

        switch (scene.Step++)
        {
            case 0:
                if (Creature* doruu = FindMineActor(MineDoruu, MineDoruuSpawn, 12.0f))
                    SendTaladorLine(player, *doruu, 81159, CHAT_MSG_MONSTER_SAY);
                else
                    return false;
                scene.Delay = 3500;
                return true;
            case 1:
                if (!StartWardChannel(player, *speaker, *crystal))
                    return false;
                SendTaladorLine(player, *speaker, scene.Route.Challenge, CHAT_MSG_MONSTER_YELL);
                scene.Delay = 2500;
                return true;
            case 2:
                SendTaladorLine(player, *ward, 81160, CHAT_MSG_MONSTER_YELL);
                scene.Delay = WardChannelDuration - 2500;
                return true;
            case 3:
                speaker->ClearDynamicValue(UNIT_DYNAMIC_FIELD_CHANNEL_OBJECTS);
                speaker->SetChannelSpellId(0);
                speaker->SetChannelSpellXSpellVisualId(0);
                ward->RemoveAurasDueToSpell(ArcaneBarrier);
                ward->RemoveAurasDueToSpell(WardVisual);
                scene.Delay = 1300;
                return true;
            default:
                player.CastSpell(&player, JoruneDeparture, true);
                return false;
        }
    }

    static bool StartWardChannel(Player& player, Creature& mage, Creature& crystal)
    {
        SpellInfo const* spell = sSpellMgr->GetSpellInfo(ChannelVisual);
        uint32 const visual = spell ? spell->GetSpellXSpellVisualId(&mage, &crystal) : 0;
        if (!visual)
            return false;

        mage.SetFacingToObject(&crystal);
        mage.AddChannelObject(crystal.GetGUID());
        mage.SetChannelSpellId(ChannelVisual);
        mage.SetChannelSpellXSpellVisualId(visual);
        WorldPackets::Spells::SpellChannelStart channel;
        channel.CasterGUID = mage.GetGUID();
        channel.SpellID = ChannelVisual;
        channel.SpellXSpellVisualID = visual;
        channel.ChannelDuration = WardChannelDuration;
        player.SendDirectMessage(channel.Write());
        return true;
    }

    void FinishWardScene(ObjectGuid owner, WardScene const& scene, Player* player) const
    {
        Map* map = me->GetMap();
        for (ObjectGuid actorId : scene.Actors)
            if (Creature* actor = map->GetCreature(actorId))
                actor->DespawnOrUnsummon();
        for (Creature* original : {me, map->GetCreature(scene.OriginalWard)})
        {
            if (!original)
                continue;
            original->RemoveFromHideList(owner);
            if (player)
                player->UpdateVisibilityOf(original);
        }
    }

    std::unordered_map<ObjectGuid, WardScene> _scenes;
};

namespace GordalDroppingIn
{
constexpr uint32 Catapult = 230978;
constexpr uint32 CatapultMark = 162515;
constexpr uint32 CatapultCredit = 80399;
constexpr uint32 PortalCredit = 80418;
constexpr uint32 AllCatapults = 0b111;
constexpr uint32 StartGateWalk = 1;

struct Route
{
    uint32 Quest;
    uint32 MageSpawn;
    uint32 GateCredit;
    uint32 Portal;
    uint64 PortalSpawn;
    uint32 PortalSpell;
    Position Landing;
};

Route const Krelas{34879, 377210, 80413, 235824, 146980563, 162394, {1630.2f, 1745.43f, 309.246f, 0.0f}};
Route const Serena{34913, 377204, 80612, 231105, 146980564, 162792, {1666.69f, 1675.32f, 304.048f, 0.0f}};

Route const& For(Player const& player)
{
    return player.GetTeam() == ALLIANCE ? Serena : Krelas;
}

bool CanInteract(Player const& player, WorldObject const& actor, float distance)
{
    return player.IsAlive() && !player.IsSpectator() && !player.HasPendingTeleport() && !player.GetVehicle() &&
        player.GetMapId() == TaladorMap && player.IsWithinDistInMap(&actor, distance) && player.IsWithinLOSInMap(&actor) &&
        player.canSeeOrDetect(&actor) && player.GetQuestStatus(For(player).Quest) == QUEST_STATUS_INCOMPLETE;
}

bool CanUse(Player const& player, GameObject const& object)
{
    return object.isSpawned() && !object.HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NOT_SELECTABLE) &&
        CanInteract(player, object, object.GetInteractionDistance());
}

void ConfirmPortalArrival(Player& player, Route const& route,
    std::shared_ptr<QuestCancellationReceipt const> const& receipt, uint8 checks)
{
    if (!player.IsAlive() || player.GetQuestStatus(route.Quest) != QUEST_STATUS_INCOMPLETE ||
        player.GetQuestCancellationReceipt(route.Quest) != receipt || player.GetQuestObjectiveData(route.Quest, PortalCredit))
        return;
    if (!player.HasPendingTeleport() && player.GetMapId() == TaladorMap && player.GetExactDist(route.Landing) <= 8.0f)
    {
        player.KilledMonsterCredit(PortalCredit);
        return;
    }
    if (checks)
        player.AddDelayedEvent(500, [&player, route, receipt, checks] { ConfirmPortalArrival(player, route, receipt, checks - 1); });
}
}

struct npc_talador_gordal_gate_mage : SmartAI
{
    explicit npc_talador_gordal_gate_mage(Creature* creature) : SmartAI(creature) { }

    void MoveInLineOfSight(Unit* unit) override
    {
        using namespace GordalDroppingIn;
        SmartAI::MoveInLineOfSight(unit);
        Player* player = unit->ToPlayer();
        if (!player || !me->IsAlive() || !CanInteract(*player, *me, 5.0f))
            return;

        auto const& route = For(*player);
        if (me->GetDBTableGUIDLow() != route.MageSpawn || player->GetQuestObjectiveData(route.Quest, route.GateCredit) ||
            player->GetQuestObjectiveData(route.Quest, Catapult) != AllCatapults)
            return;

        player->KilledMonsterCredit(route.GateCredit);
        if (!_walkStarted)
        {
            _walkStarted = true;
            GetScript()->ProcessEventsFor(SMART_EVENT_DATA_SET, player, StartGateWalk, 1);
        }
    }

private:
    bool _walkStarted = false;
};

struct go_talador_gordal_catapult : GameObjectAI
{
    explicit go_talador_gordal_catapult(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool) override { return GossipUse(player); }

    bool GossipUse(Player* player) override
    {
        using namespace GordalDroppingIn;
        uint32 mark = 0;
        switch (go->GetDBTableGUIDLow())
        {
            case 146980560: mark = 0b001; break;
            case 146980561: mark = 0b010; break;
            case 146980562: mark = 0b100; break;
            default: return false;
        }
        if (!CanUse(*player, *go))
            return true;

        auto const& route = For(*player);
        Quest const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
        if (!quest)
            return true;
        auto const& objectives = quest->GetObjectives();
        auto ledger = std::find_if(objectives.begin(), objectives.end(), [](QuestObjective const& objective)
        {
            return objective.ObjectID == Catapult && objective.Type == QUEST_OBJECTIVE_GAMEOBJECT &&
                objective.Amount == AllCatapults && (objective.Flags & QUEST_OBJECTIVE_FLAG_HIDDEN);
        });
        auto counter = std::find_if(objectives.begin(), objectives.end(), [](QuestObjective const& objective)
        {
            return objective.ObjectID == CatapultCredit && objective.Type == QUEST_OBJECTIVE_MONSTER && objective.Amount == 3;
        });
        if (ledger == objectives.end() || counter == objectives.end())
            return true;

        uint32 const previous = player->GetQuestObjectiveData(route.Quest, Catapult);
        if ((previous & mark) || player->CastSpell(player, CatapultMark, true) != SPELL_CAST_OK)
            return true;

        uint32 const updated = previous | mark;
        uint32 const count = std::popcount(updated);
        player->SetQuestObjectiveData(quest, &*ledger, updated);
        player->SetQuestObjectiveData(quest, &*counter, count);
        player->SendQuestUpdateAddCredit(quest, go->GetGUID(), *counter, count);
        return true;
    }
};

struct go_talador_gordal_portal : GameObjectAI
{
    explicit go_talador_gordal_portal(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool) override { return GossipUse(player); }

    bool GossipUse(Player* player) override
    {
        using namespace GordalDroppingIn;
        auto const& route = For(*player);
        if (go->GetEntry() != route.Portal || go->GetDBTableGUIDLow() != route.PortalSpawn || !CanUse(*player, *go) ||
            !player->GetQuestObjectiveData(route.Quest, route.GateCredit) || player->GetQuestObjectiveData(route.Quest, PortalCredit) ||
            player->GetQuestObjectiveData(route.Quest, Catapult) != AllCatapults)
            return true;

        auto receipt = player->GetQuestCancellationReceipt(route.Quest);
        // The template spell only schedules the transfer. Cast its native teleport here
        // so the accepted attempt and the actual movement request stay in the same update.
        if (receipt && player->CastSpell(player, route.PortalSpell, true) == SPELL_CAST_OK && player->HasPendingTeleport())
            ConfirmPortalArrival(*player, route, receipt, 20);
        return true;
    }
};

class spell_talador_gordal_portal_credit : public SpellScript
{
    PrepareSpellScript(spell_talador_gordal_portal_credit);

    void BeforeArrival(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_talador_gordal_portal_credit::BeforeArrival, EFFECT_1, SPELL_EFFECT_KILL_CREDIT);
    }
};

struct MineRescuePair
{
    uint32 Attacker;
    uint32 Miner;
    uint32 MinerEntry;
};

// Match the adjacent original spawns. The other wraiths and ragers in the mine
// still provide their ordinary combat and Arcane Essence loot.
constexpr MineRescuePair MineRescuePairs[] = {
    {327558, 327560, 78353}, {327571, 327573, 78353}, {327576, 327580, 78354},
    {327577, 327578, 78354}, {327582, 327583, 78354}, {327586, 327585, 78353},
    {327591, 327592, 78354}, {327594, 327595, 78353}, {327596, 327599, 78354},
    {327597, 327598, 78353}, {327600, 327604, 78354}, {327601, 327602, 78353},
    {327610, 327613, 78354}, {327615, 327618, 78353}, {327620, 327622, 78353}
};

struct npc_talador_mine_attacker : ScriptedAI
{
    explicit npc_talador_mine_attacker(Creature* creature) : ScriptedAI(creature)
    {
        if (me->GetMapId() == TaladorMap)
            for (auto const& pair : MineRescuePairs)
                if (pair.Attacker == me->GetDBTableGUIDLow())
                    _minerGuid = ObjectGuid::Create<HighGuid::Creature>(TaladorMap, pair.MinerEntry, pair.Miner);
    }

    void Reset() override
    {
        _threatened = false;
        if (!_minerGuid.IsEmpty())
            me->setFaction(MonsterHostileToMineWorkers);
        if (auto* miner = FindMiner())
            miner->SetStandState(UNIT_STAND_STATE_KNEEL);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        ThreatenMiner();
        if (_minerGuid.IsEmpty() || who->GetCharmerOrOwnerPlayerOrPlayerItself())
            ScriptedAI::MoveInLineOfSight(who);
    }

    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType) override
    {
        if (!_minerGuid.IsEmpty() && victim->GetGUID() == _minerGuid)
            damage = uint32(std::min<uint64>(damage, victim->GetHealth() - 1));
    }

    void DamageTaken(Unit* attacker, uint32&, DamageEffectType) override
    {
        if (!_threatened || !attacker || !attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
            return;
        if (Unit* victim = me->getVictim(); victim && victim->GetGUID() == _minerGuid)
            AttackStart(attacker);
    }

    void JustDied(Unit* killer) override
    {
        if (!_threatened || !killer || !killer->GetCharmerOrOwnerPlayerOrPlayerItself())
            return;
        Creature* miner = FindMiner();
        if (!miner)
            return;

        // The attacking templates' original KillCredit1 delivers 78442 through the native death handler.
        miner->SetStandState(UNIT_STAND_STATE_STAND);
        if (Player* recipient = me->GetLootRecipient())
            miner->AI()->Talk(3, recipient->GetGUID());
        miner->SetWalk(false);
        float x, y, z;
        miner->GetClosePoint(x, y, z, 0.0f, 8.0f);
        miner->GetMotionMaster()->MovePoint(1, x, y, z);
        miner->DespawnOrUnsummon(6000);
    }

    void UpdateAI(uint32 diff) override
    {
        ThreatenMiner();
        if (Unit* victim = me->getVictim(); victim && victim->GetGUID() == _minerGuid)
            DoMeleeAttackIfReady();
        else
            ScriptedAI::UpdateAI(diff);
    }

private:
    Creature* FindMiner() const
    {
        if (_minerGuid.IsEmpty())
            return nullptr;
        auto* miner = me->GetMap()->GetCreature(_minerGuid);
        return miner && miner->IsAlive() ? miner : nullptr;
    }

    void ThreatenMiner()
    {
        if (me->getVictim() || !me->IsAlive())
            return;
        if (Creature* miner = FindMiner(); miner && me->IsWithinDistInMap(miner, 15.0f) && me->IsWithinLOSInMap(miner))
        {
            miner->SetStandState(UNIT_STAND_STATE_KNEEL);
            AttackStart(miner);
            _threatened = me->getVictim() == miner;
        }
    }

    ObjectGuid _minerGuid;
    bool _threatened = false;
};

struct npc_talador_auchindoun_gatekeeper : ScriptedAI
{
    explicit npc_talador_auchindoun_gatekeeper(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _challenger.Clear();
        _warned = false;
        _events.Reset();
        me->RestoreFaction();
        me->SetReactState(REACT_DEFENSIVE);
        me->SetFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
    }

    void sGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (option != 0 || menu != me->GetCreatureTemplate()->GossipMenuId ||
            me->GetMapId() != TaladorMap || me->GetAreaId() != AuchenaiPrecipice)
            return;

        player->PlayerTalkClass->SendCloseGossip();
        if (!_challenger.IsEmpty() || !player->IsAlive() || player->IsSpectator() ||
            player->HasPendingTeleport() || !player->InSamePhase(me) ||
            !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !me->IsWithinLOSInMap(player))
            return;

        uint32 const quest = ChallengeQuest(*player);
        if (player->GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE || player->GetQuestObjectiveData(quest, me->GetEntry()))
            return;

        _challenger = player->GetGUID();
        me->SetFullHealth();
        me->RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->setFaction(FactionHostile);
        AttackStart(player);
        Talk(0, player->GetGUID());
        _events.ScheduleEvent(Strike, 2500);
        _events.ScheduleEvent(Control, 6500);
        _events.ScheduleEvent(Signature, 12500);
    }

    void DamageTakenAfterScaling(Unit* attacker, uint32& damage, DamageEffectType) override
    {
        auto* challenger = ActiveChallenger();
        auto* participant = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!challenger || !participant || (participant != challenger &&
            (!challenger->IsInSameGroupWith(participant) || !participant->IsAtGroupRewardDistance(me))))
        {
            damage = 0;
            return;
        }

        if (damage >= me->GetHealth(attacker) || me->HealthBelowPctDamaged(5, damage))
        {
            damage = 0;
            _challenger.Clear();
            Talk(2, challenger->GetGUID());
            CreditVictory(*challenger);
            EnterEvadeMode();
        }
        else if (!_warned && me->HealthBelowPctDamaged(35, damage))
        {
            _warned = true;
            Talk(1, challenger->GetGUID());
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_challenger.IsEmpty())
            return;
        if (!ActiveChallenger() || !UpdateVictim())
        {
            EnterEvadeMode();
            return;
        }

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        bool const dalu = me->GetEntry() == VindicatorDalu;
        switch (_events.ExecuteEvent())
        {
            case Strike:
                DoCastVictim(dalu ? 162221 : 175812);
                _events.ScheduleEvent(Strike, dalu ? 8000 : 5500);
                break;
            case Control:
                DoCastVictim(dalu ? 13005 : 154477);
                _events.ScheduleEvent(Control, dalu ? 14000 : 10000);
                break;
            case Signature:
                if (dalu || me->HealthBelowPct(55))
                    DoCast(me, dalu ? 161919 : 175809);
                _events.ScheduleEvent(Signature, 12000);
                break;
            default:
                break;
        }
        DoMeleeAttackIfReady();
    }

private:
    enum ChallengeEvent : uint32 { Strike = 1, Control, Signature };

    static uint32 ChallengeQuest(Player const& player)
    {
        return player.GetTeam() == ALLIANCE ? GatekeepersAlliance : GatekeepersHorde;
    }

    void CreditVictory(Player& challenger)
    {
        uint32 const quest = ChallengeQuest(challenger);
        auto giveCredit = [&](Player& member)
        {
            if (member.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
                member.TalkedToCreature(me->GetEntry(), me->GetGUID());
        };

        // A successful creature interaction returns before group iteration in RewardPlayerAndGroupAtEvent.
        giveCredit(challenger);
        if (auto* party = challenger.GetGroup())
            party->BroadcastWorker([&](Player* member)
            {
                if (member && member != &challenger && member->IsInWorld() && member->InSamePhase(me) &&
                    member->IsAtGroupRewardDistance(me) && (member->IsAlive() || !member->GetCorpse()))
                    giveCredit(*member);
            });
    }

    Player* ActiveChallenger() const
    {
        auto* player = ObjectAccessor::GetPlayer(*me, _challenger);
        if (!player || !player->IsAlive() || player->HasPendingTeleport() ||
            player->GetQuestStatus(ChallengeQuest(*player)) != QUEST_STATUS_INCOMPLETE ||
            !player->InSamePhase(me) || !me->IsWithinDistInMap(player, 65.0f))
            return nullptr;
        return player;
    }

    ObjectGuid _challenger;
    EventMap _events;
    bool _warned = false;
};

class condition_talador_has_garrison : public ConditionScript
{
public:
    condition_talador_has_garrison() : ConditionScript("condition_talador_has_garrison") { }

    bool OnConditionCheck(Condition*, ConditionSourceInfo& source) override
    {
        auto* target = source.mConditionTargets[0];
        auto* player = target ? target->ToPlayer() : nullptr;
        auto* garrison = player ? player->GetGarrisonPtr() : nullptr;
        return garrison && garrison->HasGarrison(GARRISON_TYPE_GARRISON);
    }
};
}

#include "talador_final_step.h"
#include "khadgar_task.h"
#include "hunter_hunted.h"
#include "talador_cooking_the_books.h"
#include "draenor_ring_blessing.h"
#include "bladefury_infiltration.h"
#include "Shattrath/ShattrathScenario.h"

void AddSC_talador_garrison_condition()
{
    new condition_talador_has_garrison();
}

void AddSC_wod_talador()
{
    RegisterCreatureAI(npc_talador_auchindoun_gatekeeper);
    RegisterCreatureAI(npc_talador_mine_attacker);
    RegisterCreatureAI(npc_talador_jorune_mage);
    RegisterCreatureAI(npc_talador_gordal_gate_mage);
    RegisterGameObjectAI(go_talador_gordal_catapult);
    RegisterGameObjectAI(go_talador_gordal_portal);
    RegisterSpellScript(spell_talador_gordal_portal_credit);
    AddSC_talador_final_step();
    KhadgarTask::AddSC_talador_khadgar_task();
    HunterHunted::AddSC_talador_hunter_hunted();
    CookingTheBooks::AddSC_talador_cooking_the_books();
    DraenorRingBlessing::AddSC_draenor_ring_blessing();
    BladefuryInfiltration::AddSC_bladefury_infiltration();
    BladefuryInfiltration::AddSC_bladefury_garona_recruitment();
    AddSC_battle_for_shattrath();
    AddSC_talador_garrison_condition();
}
