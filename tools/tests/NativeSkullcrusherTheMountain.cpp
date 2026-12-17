#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GroupMgr.h"
#include "ItemEnchantmentMgr.h"
#include "SkullcrusherTheMountain.h"
#include "WorldSession.h"
#include <fstream>

void AddSC_skullcrusher_the_mountain();

namespace
{
using namespace SkullcrusherTheMountain;

constexpr uint32 Hammer = 46717;
constexpr uint32 HammerSpawn = 191999;
Position const Summit{-5248.09f, -4829.98f, 444.471f, 0.994838f};
Position const Ledge{-5220.09f, -4829.98f, 449.762f, 3.141593f};
std::string UpdateFile;

void LoadLocalInputs()
{
    std::string sql =
#include "NativeBaeldunRescue.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(27784,27786,27787,27788) ORDER BY ID");
    LoadBarrensQuests(sql.c_str(), 4);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=0 AND "
        "(guid IN(191999,192104,192105,192106,192108) OR guid BETWEEN 192234 AND 192252)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27784,27786,27787,27788)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(27784,27786,27787,27788)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_questender ADD PRIMARY KEY (id,quest)");
    Require(!WorldDatabase.Query("SELECT 1 FROM legion_world.conditions WHERE SourceTypeOrReferenceId IN(19,20) "
        "AND SourceEntry IN(27784,27786,27787,27788)"), "The quest fixture requires the recorded condition-free relations");

    std::ifstream update(UpdateFile);
    Require(bool(update), "Open the staged Skullcrusher database update");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        if (line.back() == ';' || (line.back() == '\r' && line.size() > 1 && line[line.size() - 2] == ';'))
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }
    Require(statement.empty(), "The test did not consume the full staged update");
    auto placement = WorldDatabase.Query("SELECT COUNT(*) FROM creature WHERE guid IN(192104,192105,192106,192108) "
        "OR (guid BETWEEN 192234 AND 192252 AND guid<>192239)");
    Require(placement && !placement->Fetch()[0].GetUInt32(), "The static encounter still overlaps the private battle");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_skullcrusher_the_mountain();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 193000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sAchievementMgr->LoadCriteriaList();
}

Creature* PersonalActor(Player& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* actor = player.GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
            actor->HasQuestObjectScope() && !actor->IsQuestObjectExpired() && actor->IsInPersonnalVisibilityList(player.GetGUID()))
            return actor;
    std::list<Creature*> actors;
    player.GetCreatureListWithEntryInGrid(actors, entry, 90.0f);
    for (auto* actor : actors)
        if (actor->IsAlive() && !actor->IsDespawn() && actor->HasQuestObjectScope() &&
            actor->IsInPersonnalVisibilityList(player.GetGUID()))
            return actor;
    return nullptr;
}

void Advance(LootPlayer& player, LootPlayer* companion, uint32 duration)
{
    constexpr std::array<uint32, 23> entries{46732,46892,46893,46895,46897,46899,46900,46904,46905,
        47038,47039,50599,50612,50635,50636,50638,50640,50643,50653,50655,50600,50637,47260};
    for (uint32 t = 0; t < duration; t += 100)
    {
        player.Unit::Update(100);
        if (companion)
            companion->Unit::Update(100);
        GuidUnorderedSet actors;
        for (auto id : entries)
        {
            auto const* owned = player.GetSummonList(id);
            actors.insert(owned->begin(), owned->end());
            if (companion)
            {
                auto const* companionOwned = companion->GetSummonList(id);
                actors.insert(companionOwned->begin(), companionOwned->end());
            }
        }
        for (auto const& guid : actors)
            if (auto* actor = player.GetMap()->GetCreature(guid); actor && !actor->IsDespawn() && actor->IsInWorld())
                actor->Update(100);
        player.GetMap()->MoveAllCreaturesInMoveList();
        player.GetMap()->RemoveAllObjectsInRemoveList();
    }
}

void Click(Player& player, Creature const& actor)
{
    player.SetMovedUnit(&player);
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = actor.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
}

class SummitPet : public LootPet
{
public:
    SummitPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

class SummitPlayer : public LootPlayer
{
public:
    using LootPlayer::LootPlayer;
    ~SummitPlayer()
    {
        CancelQuestObjects(AllianceQuest);
        CancelQuestObjects(HordeQuest);
        GetMap()->RemoveAllObjectsInRemoveList();
    }
};

class SummitParty : public Group
{
public:
    ~SummitParty()
    {
        for (auto* member : Members)
            if (member && member->GetGroup() == this)
                member->SetGroup(nullptr);
    }

    std::array<Player*, 2> Members{};
};

void ObserveIntro(LootPlayer& player, uint32 elapsed)
{
    auto* camera = PersonalActor(player, Camera);
    auto* gronn = PersonalActor(player, IntroGronn);
    auto* mirror = PersonalActor(player, Mirror);
    std::cout << "SITE intro " << elapsed << " camera=" << bool(camera) << " gronn=" << bool(gronn) << " mirror=" << bool(mirror)
        << " view=" << bool(player.GetViewpoint()) << " player=" << player.GetPositionX() << ',' << player.GetPositionZ();
    if (camera)
        std::cout << " cameraX=" << camera->GetPositionX() << " finalized=" << camera->movespline->Finalized();
    if (gronn)
        std::cout << " casting=" << gronn->HasUnitState(UNIT_STATE_CASTING) << " distance="
            << (mirror ? gronn->GetExactDist(mirror) : 0.0f);
    std::cout << '\n';
}

void Route(Map& map, Creature& hammer, uint8 race, bool usePet)
{
    bool const alliance = race == RACE_HUMAN;
    uint32 const quest = alliance ? AllianceQuest : HordeQuest;
    uint32 const previous = alliance ? 27784 : 27786;
    uint32 const leaderEntry = alliance ? 46895 : 46897;
    uint32 const instrumentEntry = alliance ? 50653 : 50655;
    uint32 const flightEntry = alliance ? 50612 : 50599;
    SummitPlayer player(KeepSession(map, "Skullcrusher adventurer"), map, alliance ? 4 : 8, Summit);
    SummitPlayer outsider(KeepSession(map, "Skullcrusher passerby"), map, alliance ? 5 : 9, Summit);
    SummitPlayer partner(KeepSession(map, "Skullcrusher partner"), map, alliance ? 6 : 10, Summit);
    for (auto* member : {&player, &outsider, &partner})
    {
        PrepareVisitor(*member, race);
        member->SetLevel(110);
        member->SetMaxHealth(500000);
        member->SetHealth(member->GetMaxHealth());
    }
    Accept(player, hammer, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE, "Hammer skipped the original faction prerequisite");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(previous);
    Accept(player, hammer, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Hammer did not accept the faction quest");
    Require(player.GetViewpoint() && PersonalActor(player, Camera) && !PersonalActor(outsider, Camera),
        "The original acceptance did not start a private camera");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Advance(player, nullptr, 100);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE && !PersonalActor(player, Camera) && !player.GetViewpoint(),
        "Abandoning left the original camera or attempt active");
    Accept(player, hammer, quest);
    Require(player.GetViewpoint() && PersonalActor(player, Camera), "A fresh acceptance could not restart the intro");
    LootPlayer* companion = alliance ? &partner : nullptr;
    if (companion)
    {
        const_cast<RewardedQuestSet&>(companion->getRewardedQuests()).insert(previous);
        Accept(*companion, hammer, quest);
        Require(companion->GetViewpoint() && PersonalActor(*companion, Camera) != PersonalActor(player, Camera),
            "Two eligible players did not receive independent intros");
    }
    player.KilledMonsterCredit(BackhandCredit);
    Require(!player.GetQuestObjectiveData(quest, BackhandCredit), "A generic credit skipped the scene");
    Advance(player, companion, 12000);
    Require(!player.GetQuestObjectiveData(quest, BackhandCredit) && player.GetViewpoint(),
        "The first milestone advanced before the real backhand");
    ObserveIntro(player, 12000);
    uint32 elapsed = 12000;
    for (uint32 interval : {7000u, 1500u, 2000u, 7500u})
    {
        Advance(player, companion, interval);
        elapsed += interval;
        ObserveIntro(player, elapsed);
    }
    std::cout << "SITE backhand " << quest << ' ' << player.GetPositionX() << ' ' << player.GetPositionY() << ' '
        << player.GetPositionZ() << ' ' << player.GetQuestObjectiveData(quest, BackhandCredit) << '\n';
    Require(player.GetQuestObjectiveData(quest, BackhandCredit) == 1 && !player.GetViewpoint() &&
        player.GetExactDist(Ledge) < 2.0f, "The camera, real backhand and landing did not establish the first milestone");

    SummitParty group;
    if (companion)
    {
        Require(companion->GetQuestObjectiveData(quest, BackhandCredit) == 1 && !companion->GetViewpoint(),
            "The second intro did not earn its own backhand milestone");
        group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(27787, 0);
        group.Members = {&player, &partner};
        for (auto* member : group.Members)
        {
            Group::MemberSlot slot;
            slot.Guid = member->GetGUID();
            slot.Class = member->getClass();
            const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
            member->SetGroup(&group, 0);
            Move(*member, Summit);
        }
    }

    Move(player, Summit);
    hammer.AI()->MoveInLineOfSight_Safe(&player);
    auto* boss = PersonalActor(player, Boss);
    auto* leader = PersonalActor(player, leaderEntry);
    Require(boss && leader && !PersonalActor(outsider, Boss), "The encounter did not publish the correct private faction");
    ObjectGuid bossGuid = boss->GetGUID();
    ObjectGuid leaderGuid = leader->GetGUID();
    if (companion)
        Require(PersonalActor(*companion, Boss) == boss, "The nearby eligible party member did not share the battle");
    outsider.DealDamage(boss, 100000000);
    Require(boss->GetHealth() == boss->GetMaxHealth(), "An unrelated visitor damaged the encounter");
    player.DealDamage(boss, 100000000);
    Require(boss->IsAlive() && !PersonalActor(player, instrumentEntry), "One hit skipped the leader and reinforcements");
    for (uint32 phase = 0; phase <= 7 && !leader->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK); ++phase)
    {
        std::cout << "SITE battle " << phase << " boss=" << boss->GetHealth() << '/' << boss->GetMaxHealth()
            << " leader=" << leader->GetHealth() << '/' << leader->GetMaxHealth() << " faction="
            << boss->getFaction() << '/' << leader->getFaction()
            << " victim=" << (boss->getVictim() ? boss->getVictim()->GetEntry() : 0)
            << " at " << boss->GetPositionX() << ',' << boss->GetPositionY() << ',' << boss->GetPositionZ()
            << " leader at " << leader->GetPositionX() << ',' << leader->GetPositionY() << ',' << leader->GetPositionZ()
            << " distance=" << boss->GetExactDist(leader)
            << " casting=" << boss->HasUnitState(UNIT_STATE_CASTING) << '\n';
        Advance(player, companion, 1000);
    }
    Require(leader->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK), "The combat Fist did not leave the leader ready for revival");
    Move(outsider, leader->GetPosition());
    Click(outsider, *leader);
    Advance(player, companion, 2500);
    Require(map.GetCreature(leaderGuid) == leader, "The leader despawned during the unrelated click check");
    Require(!PersonalActor(player, instrumentEntry) && !leader->IsStandState(), "A nearby passerby revived the private leader");
    Move(player, leader->GetPosition());
    Click(player, *leader);
    Require(!PersonalActor(player, instrumentEntry), "The instrument appeared before the revival cast completed");
    Advance(player, companion, 3000);
    auto* instrument = PersonalActor(player, instrumentEntry);
    Require(map.GetCreature(leaderGuid) == leader, "The leader despawned during revival");
    Require(instrument && leader->IsStandState(),
        "The native revival did not stand the leader up and drop the faction instrument");
    Move(player, instrument->GetPosition());
    Click(player, *instrument);
    Require(PersonalActor(player, flightEntry), "The real instrument did not call the faction reinforcement");
    Click(player, *instrument);
    Require(player.GetSummonList(flightEntry)->size() == 3, "Repeated clicks called a second set of reinforcements");
    Require(map.GetCreature(bossGuid) == boss, "The boss disappeared as the player called the reinforcements");
    player.DealDamage(boss, 100000000);
    Require(boss->IsAlive(), "The battle ended before the reinforcement arrived");
    Advance(player, companion, 5000);
    std::cout << "SITE rally " << quest << " player health=" << player.GetHealth()
        << " battle present=" << (map.GetCreature(bossGuid) == boss) << '\n';
    Require(map.GetCreature(bossGuid) == boss && player.IsAlive(), "The encounter ended before the reinforcements landed");
    Require(boss->GetCustomData() == RallyAcknowledged, "The reinforcements did not reach the battle");

    SummitPet pet(player, map);
    if (usePet)
        pet.DealDamage(boss, 100000000);
    else
        player.DealDamage(boss, 100000000);
    Advance(player, companion, 900);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(quest, Boss) == 1, "The real final blow did not award native quest credit");
    Require(map.GetCreature(leaderGuid) == leader && leader->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER),
        "The matching leader was not a turn-in");
    if (companion)
        Require(companion->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && companion->GetQuestObjectiveData(quest, Boss) == 1,
            "Native death credit did not advance an eligible grouped player");
    Move(player, leader->GetPosition());
    Reward(player, *leader, quest);
    Require(player.GetQuestRewardStatus(quest), "The native reward packet failed at the scenario leader");
    if (companion)
    {
        Advance(player, companion, 100);
        Move(*companion, Summit);
        hammer.AI()->MoveInLineOfSight_Safe(companion);
        auto* receiver = PersonalActor(*companion, leaderEntry);
        Require(receiver && receiver->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER),
            "The eligible group member could not recover a ready turn-in");
        Move(*companion, receiver->GetPosition());
        Reward(*companion, *receiver, quest);
        Require(companion->GetQuestRewardStatus(quest), "The eligible group member could not collect a reward");
    }
    std::cout << "PASS " << quest << " scene, fight, reinforcement, " << (usePet ? "pet" : "player") << " final blow and faction reward\n";
}

void CheckSummit()
{
    LoadLocalInputs();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    Map map(0, 320, 0, DIFFICULTY_NONE);
    map.LoadGrid(Summit.GetPositionX(), Summit.GetPositionY());
    auto* hammer = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Hammer, HammerSpawn));
    Require(hammer && hammer->IsAlive(), "The original Hammer did not load");
    Route(map, *hammer, RACE_HUMAN, false);
    Route(map, *hammer, RACE_ORC, true);
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, CheckSummit, false);
}
