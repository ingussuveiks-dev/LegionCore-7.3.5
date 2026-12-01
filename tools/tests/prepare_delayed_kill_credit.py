"""Full kill-credit helper, original file reversal, native catalog lookup."""
from pathlib import Path
import subprocess,sys
from prepare_core_delayed_owners import block,ROOT
BASE='cc4eb0ea7'; RECENT='743c2d507'; PATH='src/server/game/Entities/Player/KillRewarder.cpp'
OLD='''            ObjectGuid victimGuid = creature->GetGUID();
            player->AddDelayedEvent(50, [=]() -> void
            {
                if (Creature* target = ObjectAccessor::GetCreature(*player, victimGuid))
                {
                    player->KilledMonster(target->GetCreatureTemplate(), victimGuid);
                    target->AddRewardPlayer(player->GetGUID());
                }
            });'''
INTERROGATION_RECEIPT='''            bool const engineer = victimEntry == ScourgeSiegeEngineer && IsPlaguewoodEngineer(*creature);
            auto interrogationReceipt = engineer && player->GetQuestStatus(InterrogationQuest) == QUEST_STATUS_INCOMPLETE ?
                player->GetQuestCancellationReceipt(InterrogationQuest) : nullptr;
'''
INTERROGATION_GUARD='''                bool const interrogationPending = engineer && player->GetQuestStatus(InterrogationQuest) == QUEST_STATUS_INCOMPLETE;
                bool const sameInterrogation = interrogationPending && interrogationReceipt &&
                    !interrogationReceipt->load(std::memory_order_acquire) &&
                    player->GetQuestCancellationReceipt(InterrogationQuest) == interrogationReceipt;
                int32 const previousEngineerKills = sameInterrogation ?
                    player->GetQuestObjectiveData(InterrogationQuest, ScourgeSiegeEngineer) : 0;
'''
CONFIRMED='''                if (CreatureTemplate const* victimTemplate = sObjectMgr->GetCreatureTemplate(victimEntry))
                    player->KilledMonster(victimTemplate, victimGuid,
                        sunkByCannon ? PirateAccuracy::FireImpact :
                        (sfgReceipt && !sfgReceipt->load(std::memory_order_acquire) ? 69743 : 0));'''
NEW='''                if (!interrogationPending || sameInterrogation)
'''+ '\n'.join('    '+line for line in CONFIRMED.splitlines())+'''

                if (sameInterrogation)
                    RewardInterrogation(*player, victimGuid, previousEngineerKills);'''

def verify():
    old=subprocess.check_output(['git','-C',str(ROOT),'show',BASE+':'+PATH]).decode('utf-8-sig').replace('\r\n','\n');new=(ROOT/PATH).read_text()
    assert old.count(OLD)==1
    expected=subprocess.check_output(['git','-C',str(ROOT),'show',RECENT+':'+PATH]).decode('utf-8-sig').replace('\r\n','\n')
    helper=new[new.index('namespace\n{'):new.index('// == KillRewarder')]
    remaining=new
    for addition in ('#include "CreatureTextMgr.h"\n','#include "PlaguelandsCaravan.h"\n',helper,INTERROGATION_RECEIPT,INTERROGATION_GUARD):
        assert remaining.count(addition)==1,addition
        remaining=remaining.replace(addition,'',1)
    assert remaining.count(NEW)==1
    assert remaining.replace(NEW,CONFIRMED,1)==expected,'undeclared reward/owner/group/XP change'
    marker='inline void KillRewarder::_RewardKillCredit('
    return block(old,marker),block(new,marker)
if __name__=='__main__':
    old,new=verify();out=Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True);(out/'Reward.inc').write_text(old if len(sys.argv)>2 and sys.argv[2]=='baseline' else new)
    player=(ROOT/'src/server/game/Entities/Player/Player.cpp').read_text()
    signature='void Player::KilledMonster(CreatureTemplate const* cInfo, ObjectGuid guid'
    (out/'KilledMonster.inc').write_text(block(player,signature+')')+'\n'+block(player,signature+', uint32 killingSpellId)'))
    (out/'FunctionProcessorActual.inc').write_text((ROOT/'src/common/Utilities/FunctionProcessor.cpp').read_text())
    print('PASS exact delayed-credit scope: confirmed victim entry/native template survives corpse loss,50ms/native group guard/live reward-mark retained;full file pinned,other rewards unchanged')
