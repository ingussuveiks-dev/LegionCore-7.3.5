#include <cassert>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <vector>
using uint32 = uint32_t;
using uint64 = uint64_t;
using uint8 = uint8_t;
using int8 = int8_t;
#include "Slots.inc"
#include "ContactConstants.inc"
struct ObjectGuid
{
    uint64 _high=0,_low=0;
    ObjectGuid(uint32 low=0):_low(low) {}
    ObjectGuid(uint64 high,uint64 low):_high(high),_low(low) {}
    bool operator<(ObjectGuid const&) const;
    bool operator==(ObjectGuid const& other) const { return _high==other._high && _low==other._low; }
    bool IsEmpty() const { return !_high && !_low; }
    explicit operator bool() const { return !IsEmpty(); }
};
#include "GuidCompare.inc"
using QuestStatus = uint32;
#include "NativeCastResults.inc"
#include "NativeData.inc"
enum { NPC_HIPPOGRYPH_DALARAN=105883, NPC_HIPPOGRYPH_SCENARIO=106203, NPC_HIPPOGRYPH_DALARAN_SUM=105886, NPC_HIPPOGRYPH_SCENARIO_SUM=106205,
    SPELL_SUMMON_HIPPO=209884, SPELL_SUMMON_HIPPO_INST=210358,
    QUEST_STATUS_NONE=0, QUEST_STATUS_COMPLETE=1, QUEST_STATUS_INCOMPLETE=3, CLASS_PALADIN=2, UNIT_FIELD_NPC_FLAGS=0, UNIT_FIELD_NPC_FLAGS2=1, UNIT_FIELD_FLAGS_2=2, UNIT_NPC_FLAG_SPELLCLICK=16777216,
    NPC_CLICK_CAST_CASTER_CLICKER=1, NPC_CLICK_CAST_TARGET_CLICKER=2, NPC_CLICK_CAST_ORIG_CASTER_OWNER=4,
    MAX_SPELL_EFFECTS=32, SPELL_AURA_CONTROL_VEHICLE=236, SPELLVALUE_BASE_POINT0=0, MAX_EFFECT_MASK=0xffffffff };
uint32 warnings=0;
#define TC_LOG_WARN(...) (++warnings)
#define TC_LOG_ERROR(...) assert(false)
uint32 SpellValueMod(uint32 value) { return value; }
struct Player;
struct Creature;
struct TempSummon;
struct Unit;
using WorldObject=Unit;
struct Pose { float m_positionX=0,m_positionY=0,m_positionZ=0; };
struct Transport { uint32 identity=1;uint32 GetGUIDLow() const {return identity;} };
struct AreaTriggerContext
{
    struct Info { bool WithObjectSize=true; } info;
    Info const& GetAreaTriggerInfo() const { return info; }
} unusedAreaTrigger;
struct FactionEntry { bool reputation=false;bool CanHaveReputation() const {return reputation;} } factionFixture;
struct FactionTemplateEntry { uint32 Faction=0; } factionTemplateFixture;
struct FactionStore { bool present=true;FactionEntry const* LookupEntry(uint32) const {return present?&factionFixture:nullptr;} } sFactionStore;
struct FactionTemplateStore { bool present=true;FactionTemplateEntry const* LookupEntry(uint32) const {return present?&factionTemplateFixture:nullptr;} } sFactionTemplateStore;
struct ReputationManager { ReputationRank rank=REP_NEUTRAL;ReputationRank GetRank(FactionEntry const*) const {return rank;} };
struct Session {bool loading=false,logout=false;bool PlayerLoading() const {return loading;}bool PlayerLogout() const {return logout;}};
namespace ObjectAccessor { Creature* GetCreatureOrPetOrVehicle(Player&,ObjectGuid); }
struct SpellInfo
{
    uint32 identity=0,EffectMask=0;
    struct Effect { uint32 ApplyAuraName=0; } effect;
    Effect const* GetEffect(uint32,uint32) const { return &effect; }
};
struct InstanceScript { uint32 event=0; uint32 GetData(uint32 identity) { assert(identity==DATA_YRGRIM_EVENT); return event; } } scenarioInstance;
struct Scenario { uint32 identity=1082,step=5; uint32 GetScenarioId() const { return identity; } } actualScenario;
struct ScenarioManager
{
    std::map<uint32,Scenario*> scenarios{{99,&actualScenario}};
    Scenario* GetScenario(uint32 instance) { auto found=scenarios.find(instance);return found==scenarios.end()?nullptr:found->second; }
} scenarios;
auto* sScenarioMgr=&scenarios;
struct Cast { uint32 spell; void* target; bool triggered; };
struct Unit
{
    virtual ~Unit()=default;
    virtual Player* ToPlayer() { return nullptr; }
    virtual Creature* ToCreature() { return nullptr; }
    virtual TempSummon* ToTempSummon() { return nullptr; }
    uint32 entry=0,identity=17,map=1,phase=1;
    bool inWorld=true;
    float positionX=0,positionY=0,positionZ=0,objectSize=0.5f;
    Transport* m_transport=nullptr;
    struct Movement {struct Relative {Pose Pos;} transport;} m_movementInfo;
    uint64 guidHigh=0;
    Unit* vehicle=nullptr;
    SpellCastResult result=SPELL_CAST_OK;
    std::function<void()> castHook;
    std::vector<Cast> casts;
    struct Vehicle { uint32 GetCreatureEntry() const { assert(false); return 0; } };
    Vehicle* GetVehicleKit() { return nullptr; }
    uint32 GetEntry() const { return entry; }
    ObjectGuid GetGUID() const { return {guidHigh,identity}; }
    ObjectGuid GetOwnerGUID() const { return 0; }
    uint32 GetSpawnMode() const { return 0; }
    bool IsInWorld() const {return inWorld;}
    bool IsInMap(Unit const* other) const { return inWorld && other->inWorld && map==other->map; }
    bool InSamePhase(Unit const* other) const { return phase==other->phase; }
    Unit* GetVehicleBase() const { return vehicle; }
    bool IsWithinDistInMap(WorldObject const*,float,bool=true,bool=false) const;
    bool _IsWithinDist(WorldObject const*,float,bool,bool=false) const;
    bool IsAreaTrigger() const {return false;}
    bool IsUnit() const {return true;}
    bool IsPlayer() const {return false;}
    AreaTriggerContext const* ToAreaTrigger() const {return &unusedAreaTrigger;}
    Unit const* ToUnit() const {return this;}
    float GetObjectSize() const {return objectSize;}
    float GetModelSize() const {return objectSize;}
    float GetPositionX() const {return positionX;}
    float GetPositionY() const {return positionY;}
    float GetPositionZ() const {return positionZ;}
    Transport* GetTransport() const {return m_transport;}
    bool HandleSpellClick(Unit*,int8=-1);
    SpellCastResult CastSpell(Unit* target,uint32 spell,bool triggered) { casts.push_back({spell,target,triggered}); if(castHook) castHook(); return result; }
    void CastSpell(Unit* target,SpellInfo const* spell,bool triggered,void*,void*,ObjectGuid) { CastSpell(target,spell->identity,triggered); }
    void CastCustomSpell(uint32,uint32,int,Unit*,bool,void*,void*,ObjectGuid) { assert(false); }
};
struct OutdoorPvP { void HandleSpellClick(Player*,Unit*) { assert(false); } };
struct Item
{
    uint32 entry=128866,count=1;
    bool trade=false;
    uint32 GetEntry() const { return entry; }
    uint32 GetCount() const { return count; }
    bool IsInTrade() const { return trade; }
};
struct Bag { uint32 GetBagSize() const { return 1; } } bagFixture;
struct Player : Unit
{
    uint32 quest=0,team=0,playerClass=2,selectedScenario=0;
    bool hasInstance=false;
    bool alive=true,rewarded=false;
    bool ownedWeapon=true,bankWeapon=false;
    bool bagWeapon=false,bankBagWeapon=false;
    mutable Item weapon;
    Session session;
    Session* m_session=&session;
    bool deleted=false,changingMap=false,flight=false,mSemaphoreTeleport_Near=false,mSemaphoreTeleport_Far=false;
    bool visible=true,lineOfSight=true;
    ReputationManager reputation;
    Player* ToPlayer() override { return this; }
    QuestStatus GetQuestStatus(uint32 questId) const { assert(questId==42017); return quest; }
    InstanceScript* GetInstanceScript() const { return hasInstance?&scenarioInstance:nullptr; }
    uint32 GetInstanceId() const { return 99; }
    uint32 GetGUIDLow() const { return identity; }
    bool IsAlive() const { return alive; }
    bool GetQuestRewardStatus(uint32 questId) const { assert(questId==42017); return rewarded; }
    uint32 getClass() const { return playerClass; }
    bool IsDelete() const {return deleted;}
    bool IsChangeMap() const {return changingMap;}
    bool isInFlight() const {return flight;}
    ReputationManager const& GetReputationMgr() const {return reputation;}
    Creature* GetNPCIfCanInteractWith(ObjectGuid,uint32,uint32=0);
    bool CanContact();
    bool canSeeOrDetect(Unit const*) const {return visible;}
    bool IsWithinLOSInMap(Unit const*) const {return lineOfSight;}
#include "Teleport.inc"
    bool HasItemCount(uint32 item,uint32 count,bool bank) const;
    uint8 GetInventoryEndSlot() const { return INVENTORY_SLOT_ITEM_END; }
    Item* GetItemByPos(uint32 bag,uint32 slot) const
    {
        if(bag==INVENTORY_SLOT_BAG_0 && ((ownedWeapon && slot==EQUIPMENT_SLOT_OFFHAND) || (bankWeapon && slot==BANK_SLOT_ITEM_START)))return &weapon;
        if(slot==0 && ((bagWeapon && bag==INVENTORY_SLOT_BAG_START) || (bankBagWeapon && bag==BANK_SLOT_BAG_START)))return &weapon;
        return nullptr;
    }
    Bag* GetBagByPos(uint8 slot) const { return (bagWeapon && slot==INVENTORY_SLOT_BAG_START) || (bankBagWeapon && slot==BANK_SLOT_BAG_START)?&bagFixture:nullptr; }
    OutdoorPvP* GetOutdoorPvP() { return nullptr; }
    bool canSeeSpellClickOn(Creature const*) const;
};
#include "ItemCount.inc"
struct BaseAI { virtual ~BaseAI()=default; virtual void OnSpellClick(Unit*)=0; virtual void Reset()=0; };
struct Creature : Unit
{
    BaseAI* ai=nullptr;
    bool summoned=false,IsAIEnabled=true;
    uint32 hides=0;
    uint32 mapId=1220,instance=99;
    uint64 spawn = 0;
    bool alive=true,hostile=false,spellclick=true;
    ObjectGuid charmer;
    uint32 npcFlags2=0,unitFlags2=18432;
    struct Template {uint32 TypeFlags[2]={0,0};} creatureTemplate;
    std::vector<ObjectGuid> hidden;
    Creature* ToCreature() override { return this; }
    BaseAI* AI() { return ai; }
    bool isSummon() const { return summoned; }
    uint32 GetMapId() const { return mapId; }
    uint32 GetInstanceId() const { return instance; }
    uint64 GetDBTableGUIDLow() const { return spawn; }
    bool IsAlive() const {return alive;}
    Template const* GetCreatureTemplate() const {return &creatureTemplate;}
    ObjectGuid GetCharmerGUID() const {return charmer;}
    bool IsHostileTo(Player const*) const {return hostile;}
    uint32 getFaction() const {return 35;}
    bool HasFlag(uint32 field,uint32 flag) const
    {
        if(field==UNIT_FIELD_NPC_FLAGS){assert(flag==UNIT_NPC_FLAG_SPELLCLICK);return spellclick;}
        if(field==UNIT_FIELD_NPC_FLAGS2)return (npcFlags2 & flag)!=0;
        assert(field==UNIT_FIELD_FLAGS_2);return (unitFlags2 & flag)!=0;
    }
    void DestroyForPlayer(Player* player) { ++hides; hidden.push_back(player->GetGUID()); }
};
struct TempSummon : Creature
{
    Unit* summoner=nullptr;
    TempSummon* ToTempSummon() override { return summoned?this:nullptr; }
    Unit* GetSummoner() const { return summoner; }
};
namespace ObjectAccessor
{
    std::map<ObjectGuid,Creature*> creatures;
    Creature* GetCreatureOrPetOrVehicle(Player&,ObjectGuid identity) {auto found=creatures.find(identity);return found==creatures.end()?nullptr:found->second;}
    std::map<ObjectGuid,Player*> players;
    Player* GetPlayer(Creature const&,ObjectGuid identity) { auto found=players.find(identity); return found==players.end()?nullptr:found->second; }
}
#include "Contact.inc"
#include "TruthguardRoute.inc"
struct Script : BaseAI
{
    Creature* me;
    explicit Script(Creature* actor):me(actor) { actor->ai=this;ObjectAccessor::creatures[actor->GetGUID()]=actor; }
#include "BoardingRequests.inc"
#include "Summon.inc"
#include "Click.inc"
#include "Reset.inc"
};
struct Aura { template<class... Values> static Aura* TryRefreshStackOrCreate(Values...) { assert(false); return nullptr; } void ApplyForTargets() { assert(false); } };
using ConditionList=std::vector<int>;
struct ConditionSourceInfo { ConditionSourceInfo(Unit*,Unit*) {} };
struct ConditionMgr
{
    ConditionList GetConditionsForSpellClickEvent(uint32,uint32) const { return {}; }
    bool IsObjectMeetToConditions(ConditionSourceInfo&,ConditionList const& rows) const { assert(rows.empty()); return true; }
} conditions;
auto* sConditionMgr=&conditions;
struct SpellClickInfo { uint32 spellId=0,castFlags=0; bool IsFitToRequirements(Unit const*,Unit const*) const { return true; } };
using SpellClickInfoContainer=std::multimap<uint32,SpellClickInfo>;
using SpellClickInfoMapBounds=std::pair<SpellClickInfoContainer::const_iterator,SpellClickInfoContainer::const_iterator>;
struct ObjectMgr
{
    SpellClickInfoContainer clicks;
    SpellClickInfoMapBounds GetSpellClickInfoMapBounds(uint32 identity) const { return clicks.equal_range(identity); }
} templates;
auto* sObjectMgr=&templates;
struct SpellMgr
{
    SpellInfo spell;
    SpellInfo const* GetSpellInfo(uint32 identity) { spell.identity=identity; return &spell; }
} spells;
auto* sSpellMgr=&spells;
#include "Visibility.inc"
#include "Dispatch.inc"
int main(int argc,char** argv)
{
    assert(argc==2);
    std::ifstream input(argv[1]);
    uint32 entry,spell,flags,user,add;
    while(input>>entry>>spell>>flags>>user>>add)
    {
        assert(user==0 && add==1 && flags==1);
        templates.clicks.emplace(entry,SpellClickInfo{spell,flags});
    }
    assert(input.eof());
#ifdef BASELINE
    assert(templates.clicks.size()==2);
#else
    assert(templates.clicks.empty());
#endif
    uint32 cases=0;
    for(uint32 actorEntry : {105883u,106203u})
        for(uint32 status : {0u,1u,3u,5u,6u})
            for(uint32 event=0;event<9;++event)
                for(bool present : {false,true})
                    for(bool summoned : {false,true})
                        for(uint32 kind=0;kind<3;++kind)
                            for(uint32 team : {0u,1u})
                                for(SpellCastResult result : {SPELL_CAST_OK,SPELL_FAILED_ERROR,SPELL_FAILED_BAD_TARGETS,SPELL_FAILED_DONT_REPORT})
                                {
                                    Player player; Unit pet,guardian;
                                    player.quest=status; player.hasInstance=present; player.team=team; scenarioInstance.event=event;
                                    Unit* clicker=kind==0?static_cast<Unit*>(&player):kind==1?&pet:&guardian;
                                    clicker->result=result;
                                    Creature actor; actor.entry=actorEntry; actor.mapId=actorEntry==105883?1220:1495; actor.summoned=summoned; Script script(&actor);
                                    bool admitted=kind==0 && !summoned && (actorEntry==105883?status==3:present && event==7);
#if !defined(BASELINE) && !defined(BOARDING_BASELINE) && !defined(ADMISSION_BASELINE)
                                    admitted=admitted && (status==3 || status==1);
#endif
                                    warnings=0;
                                    assert(player.canSeeSpellClickOn(&actor));
                                    bool handled=actor.HandleSpellClick(clicker);
#ifdef BASELINE
                                    assert(handled && clicker->casts.size()==1u+uint32(admitted));
                                    assert(clicker->casts.front().target==&actor && !clicker->casts.front().triggered);
                                    assert(actor.hides==uint32(admitted) && warnings==0);
#else
                                    assert(!handled && clicker->casts.size()==uint32(admitted));
#ifdef BOARDING_BASELINE
                                    assert(actor.hides==uint32(admitted && result==SPELL_CAST_OK));
#else
                                    assert(actor.hides==0);
                                    assert(script.boardingRequests.size()==uint32(admitted && result==SPELL_CAST_OK));
#endif
                                    assert(warnings==uint32(admitted && result!=SPELL_CAST_OK));
#endif
                                    if(admitted) { auto const& cast=clicker->casts.back(); assert(cast.target==&player && cast.triggered && cast.spell==(actorEntry==105883?209884u:210358u)); }
                                    ++cases;
                                }
#ifndef BASELINE
    for(uint32 actorEntry : {105883u,106203u})
    {
        Player player; player.quest=3; player.hasInstance=true; scenarioInstance.event=7;
        Creature actor; actor.entry=actorEntry; actor.mapId=actorEntry==105883?1220:1495; Script script(&actor);
        player.result=SPELL_FAILED_DONT_REPORT;
        actor.HandleSpellClick(&player); assert(actor.hides==0 && player.casts.size()==1);
        player.quest=0; player.hasInstance=false;
        actor.HandleSpellClick(&player); assert(actor.hides==0 && player.casts.size()==1);
        player.quest=3; player.hasInstance=true; player.result=SPELL_CAST_OK;
        actor.HandleSpellClick(&player); assert(player.casts.size()==2);
#ifdef BOARDING_BASELINE
        assert(actor.hides==1);
#else
        assert(actor.hides==0 && script.boardingRequests.size()==1);
#endif
    }
#endif
#if !defined(BASELINE) && !defined(BOARDING_BASELINE)
    uint32 boardingCases=0;
    for(uint32 actorEntry : {105883u,106203u})
        for(uint32 variant=0;variant<16;++variant)
            for(uint32 team : {0u,1u})
            {
                Player player,stranger; player.quest=3; player.hasInstance=true; player.team=team; stranger.identity=18;
                scenarioInstance.event=7;
                Creature actor; actor.entry=actorEntry; actor.mapId=actorEntry==105883?1220:1495; Script script(&actor);
                TempSummon bird; bird.summoned=true; bird.entry=actorEntry==105883?105886:106205; bird.summoner=&player;
                ObjectAccessor::players={{17,&player},{18,&stranger}};
                player.castHook=[&] { actor.HandleSpellClick(&player); };
                actor.HandleSpellClick(&player);
                player.castHook={};
                assert(player.casts.size()==1 && actor.hides==0 && script.boardingRequests.size()==1);
                script.Reset();
                actor.HandleSpellClick(&player); assert(player.casts.size()==1);
                player.vehicle=&bird;
                switch(variant)
                {
                    case 1: player.vehicle=nullptr; break;
                    case 2: bird.summoner=&stranger; break;
                    case 3: bird.summoner=nullptr; break;
                    case 4: bird.summoned=false; break;
                    case 5: bird.entry=actorEntry==105883?106205:105886; break;
                    case 6: bird.map=2; break;
                    case 7: bird.phase=2; break;
                    case 8: ObjectAccessor::players.clear(); break;
                    case 9: player.map=2; break;
                    case 10: player.phase=2; break;
                    case 11: player.alive=false; break;
                    case 12: player.quest=0; break;
                    case 13: player.quest=5; break;
                    case 14: player.rewarded=true; break;
                    case 15: player.quest=1; break;
                }
                script.UpdateBoardingRequests(0);
                bool boarded=variant==0 || variant==15;
                assert(actor.hides==uint32(boarded));
                script.UpdateBoardingRequests(0xffffffff);
                assert(actor.hides==uint32(boarded) && script.boardingRequests.empty());
                script.UpdateBoardingRequests(5000); assert(actor.hides==uint32(boarded));
                ++boardingCases;
            }
    for(uint32 actorEntry : {105883u,106203u})
    {
        Player player,stranger; player.quest=stranger.quest=3; player.hasInstance=stranger.hasInstance=true; stranger.identity=18;
        scenarioInstance.event=7;
        Creature actor; actor.entry=actorEntry; actor.mapId=actorEntry==105883?1220:1495; Script script(&actor);
        ObjectAccessor::players={{17,&player},{18,&stranger}};
        actor.HandleSpellClick(&player); actor.HandleSpellClick(&stranger);
        assert(script.boardingRequests.size()==2 && actor.hides==0);
        script.UpdateBoardingRequests(4999); actor.HandleSpellClick(&player); assert(player.casts.size()==1);
        TempSummon bird; bird.summoned=true; bird.entry=actorEntry==105883?105886:106205; bird.summoner=&stranger; stranger.vehicle=&bird;
        script.UpdateBoardingRequests(1);
        assert(script.boardingRequests.empty() && actor.hidden==std::vector<ObjectGuid>{18});
        actor.HandleSpellClick(&player); assert(player.casts.size()==2 && actor.hides==1);
        actor.HandleSpellClick(&stranger); assert(stranger.casts.size()==1);
        player.vehicle=&bird; bird.summoner=&player;
        script.UpdateBoardingRequests(5000);
        assert(actor.hidden==std::vector<ObjectGuid>({18,17}) && script.boardingRequests.empty());
        player.vehicle=nullptr;
        actor.HandleSpellClick(&player); assert(player.casts.size()==3);
        player.quest=0; script.UpdateBoardingRequests(0); assert(script.boardingRequests.empty());
        player.quest=3; actor.HandleSpellClick(&player); assert(player.casts.size()==4 && actor.hides==2);
        {
            Creature reentry; reentry.entry=actorEntry; reentry.mapId=actorEntry==105883?1220:1495; Script fresh(&reentry);
            reentry.HandleSpellClick(&player);
            assert(player.casts.size()==5 && fresh.boardingRequests.size()==1 && reentry.hides==0);
        }
        {
            Creature shared; shared.entry=actorEntry; shared.mapId=actorEntry==105883?1220:1495; Script separate(&shared);
            Player first,second; first.quest=second.quest=3; first.hasInstance=second.hasInstance=true;
            first.guidHigh=1; second.guidHigh=2;
            ObjectAccessor::players={{first.GetGUID(),&first},{second.GetGUID(),&second}};
            shared.HandleSpellClick(&first); shared.HandleSpellClick(&second);
            assert(separate.boardingRequests.size()==2 && first.casts.size()==1 && second.casts.size()==1);
            TempSummon owned; owned.summoned=true; owned.entry=bird.entry; owned.summoner=&second; second.vehicle=&owned;
            separate.UpdateBoardingRequests(0);
            assert(shared.hidden==std::vector<ObjectGuid>{second.GetGUID()} && separate.boardingRequests.size()==1);
        }
        ++boardingCases;
    }
    std::cout << "PASS: " << boardingCases << " boarding identity/revocation/timeout/group-label cases; ";
    uint32 admissionCases=0,earlyRequests=0;
    for(uint32 actorEntry : {105883u,106203u})
        for(uint32 variant=0;variant<24;++variant)
            for(uint32 team : {0u,1u})
            {
                Player player;player.quest=3;player.hasInstance=true;player.team=team;
                Creature actor;actor.entry=actorEntry;actor.mapId=actorEntry==105883?1220:1495;Script script(&actor);
                scenarioInstance.event=7;actualScenario={1082,5};scenarios.scenarios={{99,&actualScenario}};
                switch(variant)
                {
                    case 1: player.playerClass=1;break;
                    case 2: player.playerClass=3;break;
                    case 3: player.quest=0;break;
                    case 4: player.quest=5;break;
                    case 5: player.quest=6;break;
                    case 6: player.rewarded=true;break;
                    case 7: player.alive=false;break;
                    case 8: player.map=2;break;
                    case 9: player.phase=2;break;
                    case 10: actor.mapId=1;break;
                    case 11: scenarios.scenarios.clear();break;
                    case 12: actualScenario.identity=909;break;
                    case 13: actualScenario.identity=1068;break;
                    case 14: player.quest=1;actualScenario.step=6;break;
                    case 15: player.selectedScenario=909;break;
                    case 16: actor.instance=100;break;
                    case 17: player.ownedWeapon=false;break;
                    case 18: player.ownedWeapon=false;player.bankWeapon=true;break;
                    case 19: player.weapon.trade=true;break;
                    case 20: player.weapon.entry=128867;break;
                    case 21: player.weapon.count=0;break;
                    case 22: player.ownedWeapon=false;player.bagWeapon=true;break;
                    case 23: player.ownedWeapon=false;player.bankBagWeapon=true;break;
                }
                bool admitted=actorEntry==105883?(variant==0 || variant==11 || variant==12 || variant==13 || variant==15 || variant==16 || variant>=17):
                    (variant==0 || variant==14 || variant==15 || variant==18 || variant==22 || variant==23);
                bool legacy=actorEntry==105883?player.quest==3:true;
                actor.HandleSpellClick(&player);
#ifdef ADMISSION_BASELINE
                assert(player.casts.size()==uint32(legacy));
#else
                assert(player.casts.size()==uint32(admitted));
#endif
                if(legacy && !admitted)++earlyRequests;
                assert(actor.hides==0);
                ++admissionCases;
            }
    actualScenario={1082,6};scenarios.scenarios={{99,&actualScenario}};
    for(uint32 actorEntry : {105883u,106203u})
        for(uint32 playerClass=1;playerClass<=12;++playerClass)
            for(uint32 team : {0u,1u})
            {
                Player player;player.quest=3;player.hasInstance=true;player.playerClass=playerClass;player.team=team;
                Creature actor;actor.entry=actorEntry;actor.mapId=actorEntry==105883?1220:1495;Script script(&actor);
                scenarioInstance.event=7;
                actor.HandleSpellClick(&player);
#ifdef ADMISSION_BASELINE
                assert(player.casts.size()==1);
#else
                assert(player.casts.size()==uint32(playerClass==2));
#endif
                if(playerClass!=2)++earlyRequests;
                ++admissionCases;
            }
    std::cout << "PASS: " << admissionCases << " source admission cases and " << earlyRequests << " pinned early-request paths; ";
#if !defined(ADMISSION_BASELINE)
    uint32 contactCases=0,remoteRequests=0;
    for(uint32 actorEntry : {105883u,106203u})
        for(uint32 variant=0;variant<47;++variant)
            for(uint32 team : {0u,1u})
            {
                Player player;player.quest=3;player.hasInstance=true;player.team=team;
                Creature actor,foreign;actor.entry=actorEntry;actor.mapId=actorEntry==105883?1220:1495;Script script(&actor);
                Transport first,second;second.identity=2;
                scenarioInstance.event=7;actualScenario={1082,6};scenarios.scenarios={{99,&actualScenario}};
                factionTemplateFixture={31};factionFixture={false};sFactionStore.present=sFactionTemplateStore.present=true;
                switch(variant)
                {
                    case 1: player.deleted=true;break;
                    case 2: player.inWorld=false;break;
                    case 3: player.changingMap=true;break;
                    case 4: player.m_session=nullptr;break;
                    case 5: player.session.loading=true;break;
                    case 6: player.session.logout=true;break;
                    case 7: player.mSemaphoreTeleport_Near=true;break;
                    case 8: player.mSemaphoreTeleport_Far=true;break;
                    case 9: player.flight=true;break;
                    case 10: ObjectAccessor::creatures.clear();break;
                    case 11: ObjectAccessor::creatures[actor.GetGUID()]=&foreign;break;
                    case 12: actor.alive=false;break;
                    case 13: actor.alive=false;actor.creatureTemplate.TypeFlags[0]=CREATURE_TYPEFLAGS_DEAD_INTERACT;break;
                    case 14: actor.spellclick=false;break;
                    case 15: actor.charmer=18;break;
                    case 16: actor.hostile=true;actor.unitFlags2 &= ~UNIT_FLAG2_ALLOW_ENEMY_INTERACT;break;
                    case 17: actor.hostile=true;actor.unitFlags2=UNIT_FLAG2_ALLOW_ENEMY_INTERACT;break;
                    case 18: factionFixture.reputation=true;player.reputation.rank=REP_UNFRIENDLY;break;
                    case 19: factionFixture.reputation=true;player.reputation.rank=REP_HOSTILE;break;
                    case 20: factionFixture.reputation=true;player.reputation.rank=REP_NEUTRAL;break;
                    case 21: player.reputation.rank=REP_HATED;break;
                    case 22: sFactionTemplateStore.present=false;break;
                    case 23: factionFixture.reputation=true;sFactionStore.present=false;break;
                    case 24: player.visible=false;break;
                    case 25: player.lineOfSight=false;break;
                    case 26: player.positionX=5.999f;break;
                    case 27: player.positionX=6;break;
                    case 28: player.positionX=6.001f;break;
                    case 29: player.positionZ=6;break;
                    case 30: player.positionX=4;player.positionY=4;break;
                    case 31: player.positionX=5;player.positionY=5;break;
                    case 32: actor.objectSize=player.objectSize=0;player.positionX=4.999f;break;
                    case 33: actor.objectSize=player.objectSize=0;player.positionX=5;break;
                    case 34: actor.objectSize=2;player.objectSize=1;player.positionX=7.999f;break;
                    case 35: actor.m_transport=player.m_transport=&first;player.positionX=1000;player.m_movementInfo.transport.Pos.m_positionX=2;break;
                    case 36: actor.m_transport=player.m_transport=&first;player.m_movementInfo.transport.Pos.m_positionX=6;break;
                    case 37: actor.m_transport=&first;player.m_transport=&second;player.positionX=1000;break;
                    case 38: actor.m_transport=&first;player.m_transport=&second;player.m_movementInfo.transport.Pos.m_positionX=1000;player.positionX=1;break;
                    case 39: actor.spellclick=false;actor.npcFlags2=UNIT_NPC_FLAG_SPELLCLICK;break;
                    case 40: actor.inWorld=false;break;
                    case 41: player.positionX=6;player.lineOfSight=false;break;
                    case 42: actor.m_transport=&first;player.m_transport=&second;second.identity=first.identity;player.positionX=1000;player.m_movementInfo.transport.Pos.m_positionX=2;break;
                    case 43: actor.m_transport=player.m_transport=&first;player.m_movementInfo.transport.Pos={3,4,3};break;
                    case 44: actor.m_transport=player.m_transport=&first;player.m_movementInfo.transport.Pos.m_positionZ=6;break;
                    case 45: player.positionZ=5.999f;break;
                    case 46: player.mSemaphoreTeleport_Near=player.mSemaphoreTeleport_Far=true;break;
                }
                bool admitted=variant==0 || variant==13 || variant==17 || variant==20 || variant==21 || variant==22 || variant==23 ||
                    variant==26 || variant==30 || variant==32 || variant==34 || variant==35 || variant==38 || variant==42 || variant==43 || variant==45;
                bool legacy=variant!=2 && variant!=40;
                actor.HandleSpellClick(&player);
#ifdef CONTACT_BASELINE
                assert(player.casts.size()==uint32(legacy));
#else
                assert(player.casts.size()==uint32(admitted));
#endif
                assert(actor.hides==0);
                if(legacy && !admitted)++remoteRequests;
                if(!admitted)
                {
                    player.inWorld=actor.inWorld=true;
                    player.deleted=player.changingMap=player.flight=false;
                    player.m_session=&player.session;player.session={};
                    player.mSemaphoreTeleport_Near=player.mSemaphoreTeleport_Far=false;
                    player.visible=player.lineOfSight=actor.alive=actor.spellclick=true;
                    actor.charmer={};actor.hostile=false;actor.unitFlags2=18432;actor.npcFlags2=0;
                    actor.objectSize=player.objectSize=0.5f;
                    actor.positionX=actor.positionY=actor.positionZ=player.positionX=player.positionY=player.positionZ=0;
                    actor.m_transport=player.m_transport=nullptr;
                    factionTemplateFixture={31};factionFixture={false};sFactionStore.present=sFactionTemplateStore.present=true;
                    ObjectAccessor::creatures[actor.GetGUID()]=&actor;
                    actor.HandleSpellClick(&player);actor.HandleSpellClick(&player);
                    assert(player.casts.size()==1 && script.boardingRequests.size()==1 && actor.hides==0);
                }
                ++contactCases;
            }
    std::cout << "PASS: " << contactCases << " native contact/NPC/distance cases and " << remoteRequests << " pinned unauthorized request paths; ";
#endif
#endif
    std::cout << "PASS: " << cases << " extracted native dispatch/visibility and actual AI admission cases; ";
#ifdef BASELINE
    std::cout << "pinned edca8e77 pre-AI rows cast for ineligible/nonplayer clicks and double-cast eligible clicks; rejected AI summons still hide source.\n";
#elif defined(BOARDING_BASELINE)
    std::cout << "pinned643bda5a accepts a summon request without a spawned/boarded actor yet immediately hides its source; no live vehicle/client proof.\n";
#elif defined(ADMISSION_BASELINE)
    std::cout << "pinned3460d7f6 accepts foreign/dead/inactive/rewarded/map/phase source requests and shared1495 event7 without actual1082; no native completed boarding or client proof.\n";
#elif defined(CONTACT_BASELINE)
    std::cout << "pinnedb613d584 allows distant, hidden/occluded, transferring or native-ineligible NPC requests; no renderer, actual collision geometry or live faction gameplay proof.\n";
#else
    std::cout << "pending requests suppress reentrant/repeated clicks, only actual matching owned vehicle acknowledgment hides source; rejected or timed-out requests retain retry. Native HandleSpellClick false return still dispatches AI; no live spawn, boarding, group/faction gameplay or client rendering proof.\n";
#endif
}
