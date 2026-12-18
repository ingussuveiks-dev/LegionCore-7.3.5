#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GroupMgr.h"
#include "MokMorokkChallenge.h"
#include "SmartScriptMgr.h"
#include <fstream>
#include <thread>

void AddSC_dustwallow_mok_morokk();
struct MokMorokkSave { using Type = void (Player::*)(CharacterDatabaseTransaction&); friend Type Access(MokMorokkSave); };
struct MokMorokkLoad { using Type = void (Player::*)(PreparedQueryResult); friend Type Access(MokMorokkLoad); };
template struct FixtureAccess<MokMorokkSave, &Player::_SaveQuestStatus>;
template struct FixtureAccess<MokMorokkLoad, &Player::_LoadQuestStatusObjectives>;

namespace
{
using namespace MokMorokkChallenge;
constexpr uint32 Brood = 27415;
constexpr uint32 MokMorokk = 4500;
constexpr uint64 MokMorokkSpawn = 92199;
constexpr uint32 DrazZilb = 4501;
constexpr uint64 DrazZilbSpawn = 92037;

void LoadDuel(bool baseline)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* sql : {
        "CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(27415,27418)",
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(92037,92199)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27415,27418)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(27415,27418)",
        "CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=4500 AND source_type=0"})
        WorldDatabase.DirectExecute(sql);

    if (!baseline)
    {
        char const* migration = std::getenv("LEGION_MOK_MOROKK_MIGRATION");
        Require(migration, "A staged duel migration is required");
        for (int pass = 0; pass < 2; ++pass)
        {
            std::ifstream contents(migration);
            Require(bool(contents), "Could not read the duel migration");
            for (std::string statement; std::getline(contents, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(27415,27418) ORDER BY ID");
    LoadBarrensQuests(query.c_str(), 2);
    auto flag = WorldDatabase.Query("SELECT SpecialFlags FROM quest_template_addon WHERE ID=27418");
    Require(bool(flag), "Missing challenge quest addon");
    auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(QuestId));
    quest->SetSpecialFlag(flag->Fetch()[0].GetUInt8());
    Require(quest->GetObjectives().empty(), "Mok'Morokk should retain its native event-only quest layout");
    Require(quest->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT) != baseline, "Unexpected event gate");

    sObjectMgr->LoadScriptNames();
    if (!baseline)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_dustwallow_mok_morokk();
        sScriptMgr->SwapScriptContext(true);
    }
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 150000);
    HashMapHolder<Player>::SetSize(27500);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
}

void ReloadVictory(Player& player)
{
    auto transaction = CharacterDatabase.BeginTransaction();
    (player.*Access(MokMorokkSave{}))(transaction);
    CharacterDatabase.CommitTransaction(transaction);
    auto* statement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_QUESTSTATUS_OBJECTIVES);
    statement->setUInt32(0, player.GetSession()->GetAccountId());
    statement->setUInt64(1, player.GetGUIDLow());
    auto operation = CharacterDatabase.AsyncQuery(statement);
    operation.WithPreparedCallback([&](PreparedQueryResult result)
    {
        Require(bool(result), "The native saver did not persist Mok'Morokk's victory");
        player.getQuestStatus(QuestId)->SavedScriptData = 0;
        (player.*Access(MokMorokkLoad{}))(result);
        Require(player.getQuestStatus(QuestId)->SavedScriptData == Victory, "The native loader lost Mok'Morokk's victory");
    });
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!operation.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out reading the reloaded victory");
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void Strike(Unit& attacker, Creature& opponent, uint64 scaledDamage)
{
    uint64 const damage = uint64(std::ceil(scaledDamage * double(opponent.GetHealthMultiplierForTarget(&attacker))));
    Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "Invalid simulated weapon damage");
    attacker.DealDamage(&opponent, uint32(damage));
}

void CheckDuel()
{
    bool const baseline = std::getenv("LEGION_MOK_MOROKK_BASELINE") != nullptr;
    LoadDuel(baseline);
    Map map(1, 0, 0, DIFFICULTY_NONE);
    auto* challenger = Spawn(map, MokMorokk, MokMorokkSpawn);
    auto* receiver = Spawn(map, DrazZilb, DrazZilbSpawn);
    Require(challenger && receiver, "Missing original Brackenwall quest contacts");

    LootPlayer owner(KeepSession(map, "Mok'Morokk challenger"), map, 27401, challenger->GetPosition());
    LootPlayer visitor(KeepSession(map, "Mok'Morokk visitor"), map, 27402, challenger->GetPosition());
    for (auto* player : {&owner, &visitor})
    {
        PrepareVisitor(*player, player == &owner ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(40);
        player->SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player->getLevel()));
    }

    Accept(owner, *challenger, QuestId);
    if (baseline)
    {
        Require(owner.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The original premature completion did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL original 27418 data completed the quest on acceptance\n";
        owner.GetSession()->SetPlayer(nullptr);
        visitor.GetSession()->SetPlayer(nullptr);
        return;
    }
    Require(!owner.IsActiveQuest(QuestId), "Challenge appeared before the five Onyxia eggs were rewarded");
    owner.SetRewardedQuest(Brood);
    visitor.SetRewardedQuest(Brood);
    Accept(visitor, *challenger, QuestId);
    Require(!visitor.IsActiveQuest(QuestId), "Alliance request bypassed Horde admission");

    // A COMPLETE status saved before the duel was implemented needs a real victory.
    {
        LootPlayer legacy(KeepSession(map, "Mok'Morokk legacy quest"), map, 27403, receiver->GetPosition());
        PrepareVisitor(legacy, RACE_ORC);
        legacy.SetLevel(40);
        legacy.AddQuest(sQuestDataStore->GetQuestTemplate(QuestId), nullptr);
        legacy.CompleteQuest(QuestId);
        Reward(legacy, *receiver, QuestId);
        Require(legacy.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !legacy.GetQuestRewardStatus(QuestId),
            "The reward packet accepted the old premature completion");
        legacy.GetSession()->SetPlayer(nullptr);
    }

    Accept(owner, *challenger, QuestId);
    Require(owner.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The real challenge did not start as incomplete");
    Require(!challenger->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER), "The acceptance did not start the duel AI");

    auto const initialHealth = challenger->GetHealth();
    Strike(owner, *challenger, challenger->GetHealth(&owner));
    Require(challenger->GetHealth() == initialHealth && owner.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE,
        "Damage during the challenge speech counted as a victory");
    Require(ObjectAccessor::GetPlayer(*challenger, owner.GetGUID()) == &owner, "The native map did not register the test player");
    challenger->AI()->UpdateAI(3000);
    Require(challenger->isInCombat() && challenger->getFaction() == 16, "Mok'Morokk did not accept the challenge");
    Strike(visitor, *challenger, challenger->GetHealth(&visitor));
    Require(challenger->GetHealth() == initialHealth, "A bystander could take over the duel");
    Strike(owner, *challenger, challenger->GetMaxHealth(&owner) / 4);
    Require(challenger->GetHealth() < initialHealth && owner.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE,
        "A hit above the surrender threshold completed the challenge");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = owner.FindQuestSlot(QuestId);
    owner.GetSession()->HandleQuestLogRemoveQuest(abandon);
    challenger->AI()->UpdateAI(1);
    Require(!owner.IsActiveQuest(QuestId) && challenger->IsFullHealth() && challenger->getFaction() != 16,
        "Abandoning left Mok'Morokk hostile or preserved the quest");

    // Complete the native home movement checkpoint before accepting a new duel.
    challenger->ClearUnitState(UNIT_STATE_EVADE);
    Move(owner, challenger->GetHomePosition());
    Accept(owner, *challenger, QuestId);
    challenger->AI()->UpdateAI(3000);
    Require(challenger->isInCombat() && owner.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE,
        "The challenge could not be accepted a second time");

    if (std::getenv("LEGION_MOK_MOROKK_PET"))
    {
        LootPlayer member(KeepSession(map, "Mok'Morokk party member"), map, 27404, challenger->GetPosition());
        PrepareVisitor(member, RACE_ORC);
        member.SetLevel(40);
        member.SetRewardedQuest(Brood);
        member.AddQuest(sQuestDataStore->GetQuestTemplate(QuestId), nullptr);
        owner.SetName("DuelLeader");
        member.SetName("DuelMember");
        for (auto* subject : {&owner, &member})
            sWorld->AddCharacterInfo(subject->GetGUID(), subject->GetSession()->GetAccountId(), subject->GetName(),
                GENDER_MALE, subject->getRace(), subject->getClass(), 40);
        std::unique_ptr<Group, decltype([](Group* value) { value->Disband(true); })> party(new Group());
        Require(party->Create(&owner), "Could not create the isolated challenge party");
        sGroupMgr->AddGroup(party.get());
        Require(party->AddMember(&member), "Could not add an eligible party member");
        LootPet pet(member, map);
        Strike(pet, *challenger, challenger->GetHealth(&pet));
        Require(member.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && member.getQuestStatus(QuestId)->SavedScriptData == Victory,
            "The pet's owner did not receive eligible party credit");
        party.reset();
        member.GetSession()->SetPlayer(nullptr);
    }
    else
        Strike(owner, *challenger, challenger->GetHealth(&owner));
    Require(challenger->IsAlive() && owner.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE &&
        owner.getQuestStatus(QuestId)->SavedScriptData == Victory && !visitor.IsActiveQuest(QuestId),
        "A lethal blow did not surrender, or credited an unrelated player");
    Require(!challenger->movespline->Finalized() && challenger->GetHealth() * 4 <= challenger->GetMaxHealth(),
        "Mok'Morokk did not flee at quarter health");
    bool reachedRetreat = false;
    Position const retreatEnd{-3108.94f, -2839.60f, 34.28f};
    for (uint32 elapsed = 0; elapsed < 30000; elapsed += 100)
    {
        challenger->Update(100);
        map.MoveAllCreaturesInMoveList();
        reachedRetreat |= challenger->GetExactDist(&retreatEnd) < 2.0f;
        if (reachedRetreat && challenger->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER))
            break;
    }
    Require(reachedRetreat && challenger->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER),
        "The retreat did not reach its last waypoint and restore the quest giver");
    ReloadVictory(owner);
    Move(owner, receiver->GetPosition());
    Reward(owner, *receiver, QuestId);
    Require(owner.GetQuestRewardStatus(QuestId), "Draz'Zilb did not reward the persisted duel victory");
    auto const money = owner.GetMoney();
    Reward(owner, *receiver, QuestId);
    Require(owner.GetMoney() == money, "The challenge reward was paid twice");
    owner.GetSession()->SetPlayer(nullptr);
    visitor.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS original quest packets, faction and prerequisite, saved false completion, abandonment, scaled surrender, reload and Draz'Zilb reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDuel, false); }
