#include <atomic>
#include <mutex>
#include <map>
#include <vector>
#include <memory>
#include <iostream>
#include <stdexcept>
#include "FunctionProcessorActual.inc"
using ObjectGuid=uint64;
constexpr uint8 MAX_KILL_CREDIT=2;
constexpr uint32 QUEST_STATUS_INCOMPLETE=1;
struct CreatureTemplate{uint32 Entry=121,KillCredit[2]={500,0};};
struct Player;
struct Creature{ObjectGuid guid=99;uint32 entry=121,rewards=0;CreatureTemplate data;ObjectGuid GetGUID(){return guid;}uint32 GetEntry(){return entry;}CreatureTemplate const*GetCreatureTemplate(){return &data;}Creature*ToCreature(){return this;}void AddRewardPlayer(ObjectGuid){++rewards;}uint32 GetMapId(){return 0;}bool HasQuestObjectScope(){return false;}Creature* GetVehicleBase(){return nullptr;}};
struct Player
{
    FunctionProcessor queue;
    bool alive = true;
    bool corpse = false;
    std::vector<uint32> credits;
    std::vector<ObjectGuid> guids;

    ObjectGuid GetGUID() { return 1; }
    bool IsAlive() { return alive; }
    bool GetCorpse() { return corpse; }
    uint32 GetQuestStatus(uint32) { return 0; }
    int32 GetQuestObjectiveData(uint32, uint32) { return 0; }
    std::shared_ptr<std::atomic<bool> const> GetQuestCancellationReceipt(uint32) { return {}; }
    Creature* GetVehicleBase() { return nullptr; }
    void AddDelayedEvent(uint64 ms, std::function<void()>&& action) { queue.AddDelayedEvent(ms, std::move(action)); }
    void KilledMonster(CreatureTemplate const*, ObjectGuid);
    void KilledMonster(CreatureTemplate const*, ObjectGuid, uint32);
    void KilledMonsterCredit(uint32 entry, ObjectGuid guid = 0, uint32 = 0)
    {
        credits.push_back(entry);
        guids.push_back(guid);
    }
};
struct Catalog{CreatureTemplate data;bool present=true;CreatureTemplate const*GetCreatureTemplate(uint32 entry){return present&&entry==121?&data:nullptr;}}catalog;
auto sObjectMgr=&catalog;
namespace ObjectAccessor{static Creature*present;Creature*GetCreature(Player&,ObjectGuid guid){return present&&present->guid==guid?present:nullptr;}}
namespace Dozercism
{
    constexpr uint32 Quest = 14423, Dozer = 35526;
    bool IsEncounterActor(Creature*) { return false; }
    bool CanParticipate(Creature&, Player*) { return false; }
}
namespace AgamandExtraction
{
    constexpr uint32 QuestId = 25006, Shadow = 38981;
    bool IsParticipant(Creature&, Player*) { return false; }
}
namespace PirateAccuracy
{
    constexpr uint32 Rowboat = 40707, FireImpact = 66728;
    Player* CannonRider(Creature*, bool) { return nullptr; }
    bool IsOwnRowboat(Creature&, Creature&) { return false; }
    uint32 GetCircleQuest(Player&) { return 0; }
}
using Unit = Creature;
constexpr uint32 ScourgeSiegeEngineer = 17878, InterrogationQuest = 27522;
bool IsPlaguewoodEngineer(Creature&) { return false; }
void RewardInterrogation(Player&, ObjectGuid, int32) { throw std::logic_error("Unexpected interrogation in ordinary credit fixture"); }
struct KillRewarder{Creature*_victim;bool _group=false;uint32 _killingSpellId=0;Player* _killer=nullptr;void _RewardKillCredit(Player*);};
#include "KilledMonster.inc"
#include "Reward.inc"
static void Require(bool ok,char const*message){if(!ok)throw std::runtime_error(message);}
int main(){try{
 for(uint32 mode=0;mode<7;++mode){Player player;auto victim=std::make_unique<Creature>();ObjectAccessor::present=victim.get();KillRewarder reward{victim.get(),mode>=3&&mode<6};if(mode>=3)player.alive=false;if(mode==4||mode==6)player.corpse=true;reward._RewardKillCredit(&player);
  if(mode==0){victim.reset();ObjectAccessor::present=nullptr;}
  if(mode==2)player.queue.KillAllFunctions();
  player.queue.Update(49);Require(player.credits.empty(),"credit deadline shortened");player.queue.Update(1);
  bool eligible=mode!=2&&mode!=4;Require(player.credits.size()==(eligible?2u:0u),"confirmed kill credit lost when corpse disappeared");if(eligible){Require(player.credits==std::vector<uint32>({121,500})&&player.guids==std::vector<ObjectGuid>({99,0}),"native template/aliases/GUIDs changed");if(victim)Require(victim->rewards==1,"live reward-player mark lost");}
  auto before=player.credits;player.queue.Update(60000);Require(player.credits==before,"queued kill delivered twice");ObjectAccessor::present=nullptr;
 }
 {Player player;Creature victim;KillRewarder reward{&victim};ObjectAccessor::present=nullptr;catalog.present=false;reward._RewardKillCredit(&player);player.queue.Update(50);Require(player.credits.empty(),"missing native template fabricated credit");catalog.present=true;}
 std::cout<<"PASS complete delayed kill credit;actual queue/native KilledMonster alias dispatcher,corpse loss/50ms/live mark/cancel/group dead-corpse/once-only/catalog missing;controlled endpoints\n";return 0;
 }catch(std::exception const&e){std::cerr<<e.what()<<'\n';return 1;}}
