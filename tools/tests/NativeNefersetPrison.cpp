#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "GroupMgr.h"
#include "MotionMaster.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"

void AddSC_zone_uldum();

namespace
{
constexpr uint32 PrisonQuest = 27707, NextQuest = 27738, TahetClue = 46461;
constexpr uint32 Prisoner = 46425, Enforcer = 46432, Captain = 46441, UldumMap = 1;

void LoadPrison()
{
    LoadBarrensQuests(
#include "NativeNefersetPrison.inc"
        , 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(115629,191290,191664)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27707,27738)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(27707,27738)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(46425,46432,46441,4642500)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=46425");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=46432");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadCreatures();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The authentic enforcer loot was not loaded");
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadPointsOfInterest();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913000);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_zone_uldum();
    sScriptMgr->SwapScriptContext(true);
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "An authored Uldum actor was missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(UldumMap, entry, spawn));
    Require(actor && actor->IsAlive(), "An authored Uldum actor did not publish");
    return *actor;
}

void Start(LootPlayer& player, Creature& prisoner)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = prisoner.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = prisoner.GetGUID();
    select.GossipID = Prisoner;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void Tick(Creature& prisoner, uint32 millis)
{
    for (uint32 elapsed = 0; elapsed < millis; elapsed += 100)
    {
        prisoner.Update(100);
        prisoner.GetMap()->MoveAllCreaturesInMoveList();
        prisoner.GetMap()->RemoveAllObjectsInRemoveList();
    }
}

std::vector<Creature*> FindWave(Creature& prisoner, Player& owner, uint32 entry)
{
    std::list<Creature*> nearby;
    prisoner.GetCreatureListWithEntryInGrid(nearby, entry, 65.0f);
    std::vector<Creature*> wave;
    for (Creature* actor : nearby)
        if (auto summon = actor->ToTempSummon(); summon && summon->GetSummonerGUID() == owner.GetGUID() &&
            summon->HasQuestObjectScope() && !summon->IsQuestObjectExpired() && !summon->IsDespawn())
            wave.push_back(actor);
    return wave;
}

void Strike(Unit& attacker, Creature& enemy)
{
    uint32 const strike = enemy.GetMaxHealth();
    for (uint32 attempt = 0; attempt < 20 && enemy.IsAlive(); ++attempt)
    {
        auto before = enemy.GetHealth();
        attacker.DealDamage(&enemy, strike, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Require(enemy.GetHealth() < before, "An eligible player or companion did not damage the actual rescuer's enemy");
    }
    Require(!enemy.IsAlive(), "The actual prison enemy did not die from real damage");
}

void CheckPrison()
{
    LoadPrison();
    Map map(UldumMap, 333, 0, DIFFICULTY_NONE);
    Creature& giver = Actor(map, 46136, 115629);
    Creature& prisoner = Actor(map, Prisoner, 191290);
    bool const horde = sConfigMgr->GetBoolDefault("NativeNefersetPrison.Horde", false);
    uint8 const race = horde ? RACE_ORC : RACE_HUMAN;
    LootPlayer player(KeepSession(map, "Neferset Prison rescuer"), map, 769, giver.GetPosition());
    LootPlayer ally(KeepSession(map, "Neferset Prison party member"), map, 770, giver.GetPosition());
    LootPlayer outsider(KeepSession(map, "Neferset Prison nearby outsider"), map, 771, giver.GetPosition());
    for (LootPlayer* visitor : {&player, &ally, &outsider})
    {
        PrepareVisitor(*visitor, race);
        visitor->SetLevel(85);
        const_cast<RewardedQuestSet&>(visitor->getRewardedQuests()).insert(27632);
        Accept(*visitor, giver, PrisonQuest);
        Require(visitor->GetQuestStatus(PrisonQuest) == QUEST_STATUS_INCOMPLETE, "The real Vizier did not give Neferset Prison");
        Move(*visitor, prisoner.GetPosition());
    }

    Group group;
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(PrisonQuest, 0);
    for (LootPlayer* visitor : {&player, &ally})
    {
        Group::MemberSlot slot;
        slot.Guid = visitor->GetGUID();
        slot.Class = visitor->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        visitor->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);
    auto unlink = [&](Group* linked)
    {
        player.SetGroup(nullptr);
        ally.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(linked);
    };
    auto groupLink = std::unique_ptr<Group, decltype(unlink)>(&group, unlink);

    auto initial = player.GetQuestCancellationReceipt(PrisonQuest);
    Start(player, prisoner);
    Start(player, prisoner);
    Tick(prisoner, 8300);
    auto abandoned = FindWave(prisoner, player, Enforcer);
    Require(abandoned.size() == 2, "The first real gossip failed or duplicate gossip multiplied its first wave");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(PrisonQuest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Tick(prisoner, 500);
    Require(initial && initial->load() && FindWave(prisoner, player, Enforcer).empty() &&
        !ally.GetQuestObjectiveData(PrisonQuest, TahetClue), "Abandoning left old private attackers or awarded a party clue");
    Move(player, giver.GetPosition());
    Accept(player, giver, PrisonQuest);
    Move(player, prisoner.GetPosition());

    Creature& publicCaptain = Actor(map, Captain, 191664);
    Move(outsider, publicCaptain.GetPosition());
    Strike(outsider, publicCaptain);
    Tick(prisoner, 1000);
    Require(!player.GetQuestObjectiveData(PrisonQuest, TahetClue) && !outsider.GetQuestObjectiveData(PrisonQuest, TahetClue),
        "A public Captain death granted the rescue clue");
    Move(outsider, prisoner.GetPosition());
    Start(player, prisoner);
    Tick(prisoner, 8300);

    auto wave = FindWave(prisoner, player, Enforcer);
    Require(wave.size() == 2 && ally.canSeeOrDetect(wave.front()) && !outsider.canSeeOrDetect(wave.front()),
        "The private wave did not admit its eligible party or exposed it to unrelated observers");
    Require(wave.front()->getVictim() == &player && wave.front()->GetMotionMaster()->GetCurrentMovementGeneratorType() == CHASE_MOTION_TYPE,
        "A real first-wave enemy did not chase the player who opened the rescue");
    uint32 const health = wave.front()->GetHealth();
    outsider.DealDamage(wave.front(), health, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(wave.front()->GetHealth() == health, "A nearby outsider damaged another party's private rescue");
    Tick(prisoner, 40000);
    Require(FindWave(prisoner, player, Captain).empty(), "Elapsed time skipped the actual first battle");
    for (Creature* enemy : wave)
        Strike(player, *enemy);
    Tick(prisoner, 7400);
    wave = FindWave(prisoner, player, Enforcer);
    Require(wave.size() == 2, "The second native two-enforcer wave did not follow actual first-wave deaths");
    for (Creature* enemy : wave)
        Strike(ally, *enemy);
    Tick(prisoner, 10400);
    auto captains = FindWave(prisoner, player, Captain);
    Require(captains.size() == 1 && !player.GetQuestObjectiveData(PrisonQuest, TahetClue), "The actual Captain did not follow both waves without premature credit");
    if (horde)
    {
        LootPet pet(player, map);
        pet.setFaction(player.getFaction());
        pet.SetPhaseMask(player.GetPhaseMask(), false);
        pet.SetPhaseId(player.GetPhases(), false);
        pet.SetOwnerGUID(ObjectGuid::Empty);
        player.SetMinion(&pet, true);
        auto detach = [&player](LootPet* companion) { player.SetMinion(companion, false); };
        auto linked = std::unique_ptr<LootPet, decltype(detach)>(&pet, detach);
        Strike(pet, *captains.front());
    }
    else
        Strike(player, *captains.front());
    Tick(prisoner, 600);
    Require(player.GetQuestObjectiveData(PrisonQuest, TahetClue) == 1 && ally.GetQuestObjectiveData(PrisonQuest, TahetClue) == 1 &&
        !outsider.GetQuestObjectiveData(PrisonQuest, TahetClue), "The real Captain death did not award each eligible party member exactly one clue");

    Reward(player, prisoner, PrisonQuest);
    Reward(ally, prisoner, PrisonQuest);
    Require(player.GetQuestRewardStatus(PrisonQuest) && ally.GetQuestRewardStatus(PrisonQuest), "The original prisoner failed to reward the real rescue");
    Move(player, giver.GetPosition());
    Accept(player, giver, NextQuest);
    Require(player.GetQuestStatus(NextQuest) == QUEST_STATUS_INCOMPLETE, "The Vizier did not offer The Pit of Scales after the actual prisoner reward");
    std::cout << "PASS native Neferset Prison gossip, both enforcer waves, private Captain, party credit, prisoner reward and The Pit of Scales\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckPrison, false);
}
