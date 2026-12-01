#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"

namespace
{
constexpr uint32 EngineersQuest = 27522;
constexpr uint32 RideQuest = 27489;
constexpr uint32 NextQuest = 27524;
constexpr uint32 Engineer = 17878;
constexpr uint32 PlaceClue = 45845;
constexpr uint32 CaptorClue = 45846;

void LoadInterrogation()
{
    LoadBarrensQuests(
#include "NativeScourgeEngineer.inc"
        , 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=0 AND "
        "(id=17878 OR guid IN (25190041,25190042,25190073,25190074))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27522,27524)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(27522,27524)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=17878");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry=17878";
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    loot = original;
    auto text = WorldDatabase.Query("SELECT COUNT(*) FROM creature_text");
    if (text && text->Fetch()[0].GetUInt32())
    {
        sCreatureTextMgr->LoadCreatureTexts();
        uint8 expectedGroup = 0;
        for (auto broadcast : {45873u,45874u,45875u,45877u,45878u,45879u})
        {
            uint8 group = 255;
            Require(sCreatureTextMgr->HasBroadCastText(Engineer, broadcast, group) && group == expectedGroup++,
                "A localized original interrogation line did not load at the corresponding stage");
        }
    }
    HashMapHolder<Creature>::SetSize(25190075);
    HashMapHolder<Pet>::SetSize(1000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

Creature* ReachInterrogationActor(Map& map, uint32 entry, uint64 guid)
{
    auto placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->id == entry && placement->mapid == 0, "The original Plaguelands actor is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, entry, guid));
    Require(actor && actor->IsAlive(), "The original Plaguelands actor did not load");
    return actor;
}

void DefeatEngineer(LootPlayer& player, Creature& engineer, bool petKill, bool dispatch = true)
{
    auto hit = [&engineer](Unit& attacker)
    {
        uint64 const health = std::max(engineer.GetHealth(), engineer.GetHealth(&attacker));
        float const scale = std::max(1.0f, engineer.GetHealthMultiplierForTarget(&attacker));
        attacker.DealDamage(&engineer, uint32(std::ceil(double(health) * scale)) + 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    };
    if (petKill)
    {
        LootPet pet(player, *player.GetMap());
        pet.SetOwnerGUID(ObjectGuid::Empty);
        player.SetMinion(&pet, true);
        pet.SetOwnerGUID(player.GetGUID());
        pet.Relocate(engineer.GetPosition());
        pet.setFaction(player.getFaction());
        pet.SetLevel(player.getLevel());
        Require(pet.IsControlledByPlayer() && pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "Missing native engineer pet owner");
        hit(pet);
        player.SetMinion(&pet, false);
    }
    else
        hit(player);
    if (dispatch)
        Advance(player, 1000);
    Require(!engineer.IsAlive(), "A real engineer did not die from the lethal hit");
}

void PrepareEngineerVisitor(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    player.SetLevel(39);
}

void RecordRide(LootPlayer& player)
{
    // The independently tested caravan is this quest's native prerequisite.
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(RideQuest);
}

void CheckInterrogation()
{
    LoadInterrogation();
    Map map(0, 300, 0, DIFFICULTY_NONE);
    // The pinned counterfactual has only the westward Tarenar added for Blind Fury.
    bool const northpass = sObjectMgr->GetCreatureData(25190073) != nullptr;
    auto giver = ReachInterrogationActor(map, 45729, northpass ? 25190073 : 25190041);
    auto fiona = ReachInterrogationActor(map, 45417, northpass ? 25190074 : 25190042);
    LootPlayer player(KeepSession(map, "Engineer native faction quest"), map, 2752201, giver->GetPosition());
    PrepareEngineerVisitor(player, RACE_HUMAN);
    Accept(player, *giver, EngineersQuest);
    Require(player.GetQuestStatus(EngineersQuest) == QUEST_STATUS_NONE, "Tarenar bypassed the preceding Northpass ride");
    RecordRide(player);
    if (northpass)
    {
        auto wrongTarenar = ReachInterrogationActor(map, 45729, 25190041);
        auto wrongFiona = ReachInterrogationActor(map, 45417, 25190042);
        Require(wrongTarenar->hasInvolvedQuest(NextQuest) && !wrongTarenar->hasQuest(EngineersQuest) &&
            !wrongFiona->hasInvolvedQuest(EngineersQuest), "A different station kept the interrogation offer or reward");
        Move(player, wrongTarenar->GetPosition());
        Accept(player, *wrongTarenar, EngineersQuest);
        Require(player.GetQuestStatus(EngineersQuest) == QUEST_STATUS_NONE, "Accepted the interrogation at Plaguewood");
        Move(player, giver->GetPosition());
    }
    Accept(player, *giver, EngineersQuest);
    Require(player.GetQuestStatus(EngineersQuest) == QUEST_STATUS_INCOMPLETE, "The original Tarenar could not start the engineer quest");

    LootPlayer member(KeepSession(map, "Engineer native nearby group"), map, 2752202, giver->GetPosition());
    LootPlayer distant(KeepSession(map, "Engineer native distant group"), map, 2752203, giver->GetPosition());
    LootPlayer horde(KeepSession(map, "Engineer native Horde quest"), map, 2752204, giver->GetPosition());
    Group group;
    if (northpass)
    {
        for (auto visitor : {&member, &distant, &horde})
        {
            PrepareEngineerVisitor(*visitor, visitor == &horde ? RACE_ORC : RACE_HUMAN);
            RecordRide(*visitor);
            Accept(*visitor, *giver, EngineersQuest);
            Require(visitor->GetQuestStatus(EngineersQuest) == QUEST_STATUS_INCOMPLETE, "A second eligible player could not accept");
        }
        group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(27522, 0);
        for (auto visitor : {&player, &member, &distant})
        {
            Group::MemberSlot slot;
            slot.Guid = visitor->GetGUID();
            slot.Class = visitor->getClass();
            const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
            visitor->SetGroup(&group, 0);
        }
        sGroupMgr->AddGroup(&group);
    }

    uint32 count = 0;
    for (uint64 guid : {127089,127091,127214,127215,127216,127218})
    {
        auto engineer = ReachInterrogationActor(map, Engineer, guid);
        Move(player, engineer->GetPosition());
        if (northpass)
        {
            Move(member, engineer->GetPosition());
            Move(horde, engineer->GetPosition());
        }
        DefeatEngineer(player, *engineer, guid == 127215 || guid == 127218);
        Require(player.GetQuestObjectiveData(EngineersQuest, Engineer) == ++count, "A real engineer's death did not count exactly once");
        if (northpass)
        {
            Advance(member, 1000);
            for (auto visitor : {&player, &member})
                Require(visitor->GetQuestObjectiveData(EngineersQuest, Engineer) == count &&
                    visitor->GetQuestObjectiveData(EngineersQuest, PlaceClue) == (count >= 4 ? 1 : 0) &&
                    visitor->GetQuestObjectiveData(EngineersQuest, CaptorClue) == (count == 6 ? 1 : 0),
                    "An eligible player missed the fourth or sixth native milestone");
            Require(!distant.GetQuestObjectiveData(EngineersQuest, Engineer) && !horde.GetQuestObjectiveData(EngineersQuest, Engineer),
                "A distant group member or nearby nonparticipant received credit");
        }
    }
    if (northpass)
    {
        for (auto visitor : {&player, &member, &distant})
            visitor->SetGroup(nullptr);
        sGroupMgr->RemoveGroup(&group);
    }
    std::cout << "Engineer native deaths=" << player.GetQuestObjectiveData(EngineersQuest, Engineer)
        << " location=" << player.GetQuestObjectiveData(EngineersQuest, PlaceClue)
        << " captor=" << player.GetQuestObjectiveData(EngineersQuest, CaptorClue) << '\n';
    Require(player.GetQuestStatus(EngineersQuest) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(EngineersQuest, PlaceClue) == 1 && player.GetQuestObjectiveData(EngineersQuest, CaptorClue) == 1,
        "Six genuine deaths failed to deliver the distinct native interrogation clues");
    Move(player, fiona->GetPosition());
    Reward(player, *fiona, EngineersQuest);
    Require(player.GetQuestRewardStatus(EngineersQuest), "The original Fiona could not receive the completed interrogation");
    Accept(player, *fiona, NextQuest);
    Require(player.GetQuestStatus(NextQuest) == QUEST_STATUS_COMPLETE, "The original Blind Fury offer did not follow the true interrogation");

    auto oldAttempt = horde.GetQuestCancellationReceipt(EngineersQuest);
    auto stale = ReachInterrogationActor(map, Engineer, 127223);
    Move(horde, stale->GetPosition());
    DefeatEngineer(horde, *stale, true, false);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = horde.FindQuestSlot(EngineersQuest);
    horde.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Move(horde, giver->GetPosition());
    Accept(horde, *giver, EngineersQuest);
    Advance(horde, 1000);
    Require(oldAttempt && oldAttempt->load(std::memory_order_acquire) && horde.GetQuestStatus(EngineersQuest) == QUEST_STATUS_INCOMPLETE &&
        !horde.GetQuestObjectiveData(EngineersQuest, Engineer), "A queued death crossed an abandonment and reacceptance");

    auto quest = sQuestDataStore->GetQuestTemplate(EngineersQuest);
    for (auto const& objective : quest->GetObjectives())
        if (objective.ObjectID == Engineer)
            horde.SetQuestObjectiveData(quest, &objective, 6, true);
    Require(horde.GetQuestObjectiveData(EngineersQuest, Engineer) == 6 && !horde.GetQuestObjectiveData(EngineersQuest, PlaceClue) &&
        horde.GetQuestStatus(EngineersQuest) == QUEST_STATUS_INCOMPLETE, "An old saved attempt should still need its missing clues");
    for (uint64 guid : {127224,127225})
    {
        auto engineer = ReachInterrogationActor(map, Engineer, guid);
        Move(horde, engineer->GetPosition());
        DefeatEngineer(horde, *engineer, guid == 127225);
        Require(horde.GetQuestObjectiveData(EngineersQuest, PlaceClue) == 1 &&
            horde.GetQuestObjectiveData(EngineersQuest, CaptorClue) == (guid == 127225 ? 1 : 0),
            "An old attempt did not resume at the next missing clue after a genuine death");
    }
    Move(horde, fiona->GetPosition());
    Reward(horde, *fiona, EngineersQuest);
    Require(horde.GetQuestRewardStatus(EngineersQuest), "A saved Horde attempt could not actually receive its reward");
    std::cout << "PASS interrogation deaths and staged clues, two factions, pet kills, eligible group, stale receipt, old saved kills and original Northpass reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckInterrogation);
}
