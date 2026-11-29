#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 Challenger = 43110;
constexpr uint32 Credit = 43120;
constexpr uint32 Ring = 2177;
Position const Balcony{-13257.36f, 284.44f, 33.326f};

struct ArenaPet : LootPet
{
    ArenaPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadInputs()
{
    auto rows = WorldDatabase.Query(
#include "NativeGurubashiChallenge.inc"
    );
    Require(rows && rows->GetRowCount() == 2, "Missing the original arena quests");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(26453);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN(26451,26452)");
    Require(objectives && objectives->GetRowCount() == 2, "Expected one combat objective per challenge");
    do
    {
        auto row = objectives->Fetch();
        Require(row[2].GetUInt8() == QUEST_OBJECTIVE_MONSTER && row[4].GetUInt32() == Credit && row[5].GetUInt32() == 1,
            "The original arena credit changed");
        quests[row[1].GetUInt32()]->LoadQuestObjective(row);
    } while (objectives->NextRow());
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(26451,26452)");
    Require(addons && addons->GetRowCount() == 2, "Missing the original standard and repeatable flags");
    do
    {
        auto row = addons->Fetch();
        auto quest = quests[row[0].GetUInt32()];
        quest->LoadQuestTemplateAddon(row);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
        if (auto previous = row[4].GetInt32())
            quest->prevQuests.push_back(previous);
    } while (addons->NextRow());
    auto data = sObjectMgr->GetCreatureTemplate(Challenger);
    Require(data && data->KillCredit[0] == Credit, "The real summoned challenger lost its credit alias");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=3229 AND id=43099");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(43099,43110)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(26451,26452)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(26451,26452)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadCreatures();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
}

Position FindRing(Map& map)
{
    map.LoadGrid(-13215.0f, 276.0f);
    for (float x = -13214.0f; x >= -13242.0f; x -= 2.0f)
        for (float y = 275.0f; y <= 296.0f; y += 2.0f)
        {
            float z = map.GetHeight(x, y, 39.0f, true, 45.0f);
            if (z > 0.0f && map.GetAreaId(x, y, z + 0.1f) == Ring)
                return {x, y, z + 0.1f};
        }
    throw std::runtime_error("The matching extracted maps did not identify the Battle Ring floor");
}

void Play(Map& map, LootPlayer& player, WorldSession& session, Creature& guard,
    Position const& ring, uint32 questId, uint32 itemId, uint32 spellId, Unit* pet)
{
    auto quest = sQuestDataStore->GetQuestTemplate(questId);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = questId;
    accept.QuestGiverGUID = guard.GetGUID();
    session.HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE, "Stone Guard Towhide did not start the native quest");
    auto item = player.GetItemByEntry(itemId);
    Require(item, "The native quest did not issue its battle standard");
    auto spell = sSpellMgr->GetSpellInfo(spellId);
    Require(spell && spell->CastingReq.RequiredAreasID == 2670, "The original battle standard lost its area group");
    auto const previous = *player.GetSummonList(Challenger);
    Require(player.CastSpell(&player, spellId, false, item) == SPELL_FAILED_INCORRECT_AREA &&
        *player.GetSummonList(Challenger) == previous, "The battle standard summoned from the balcony");
    map.PlayerRelocation(&player, ring.GetPositionX(), ring.GetPositionY(), ring.GetPositionZ(), 0.0f);
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());
    if (pet)
        map.CreatureRelocation(pet->ToCreature(), ring.GetPositionX(), ring.GetPositionY(), ring.GetPositionZ(), 0.0f);
    auto result = player.CastSpell(&player, spellId, false, item);
    std::cout << "STANDARD quest=" << questId << " result=" << unsigned(result) << " area=" << player.GetAreaId() << std::endl;
    Require(result == SPELL_CAST_OK, "The real battle standard failed on the extracted arena floor");
    Tick(player, 6000);
    auto const& summons = *player.GetSummonList(Challenger);
    Require(summons.size() == previous.size() + 1, "The battle standard failed to summon exactly one real challenger");
    auto newest = std::find_if(summons.begin(), summons.end(), [&](ObjectGuid guid)
    {
        return std::find(previous.begin(), previous.end(), guid) == previous.end();
    });
    Require(newest != summons.end(), "The second standard reused an earlier contestant");
    auto challenger = map.GetCreature(*newest);
    Require(challenger && challenger->IsAlive() && challenger->AI(), "The native opponent is unavailable after the summon");
    Require(!player.GetQuestObjectiveData(questId, Credit), "Summoning awarded the kill without a fight");
    Unit* killer = pet ? pet : &player;
    auto dealt = killer->DealDamage(challenger, uint32(challenger->GetMaxHealth()));
    Tick(player, 1000);
    std::cout << "COMBAT damage=" << dealt << " health=" << challenger->GetHealth() << " dead=" << challenger->isDead(false)
        << " owner=" << challenger->GetCharmerOrOwnerGUID().IsPlayer() << " tap=" << challenger->IsDamageEnoughForLootingAndReward()
        << " credit=" << player.GetQuestObjectiveData(questId, Credit) << " status=" << player.GetQuestStatus(questId) << std::endl;
    Require(challenger->isDead(false) && player.GetQuestObjectiveData(questId, Credit) == 1 &&
        player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE, "The opponent's native death did not credit the eligible quest");
    map.PlayerRelocation(&player, Balcony.GetPositionX(), Balcony.GetPositionY(), Balcony.GetPositionZ(), 0.0f);
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = questId;
    reward.QuestGiverGUID = guard.GetGUID();
    reward.ItemChoiceID = 0;
    session.HandleQuestGiverChooseReward(reward);
    Require(player.FindQuestSlot(questId) == MAX_QUEST_LOG_SIZE &&
        (quest->IsDaily() ? player.GetDailyQuestStatus(questId) == QUEST_STATUS_REWARDED && !player.CanTakeQuest(quest, false) :
            player.GetQuestRewardStatus(questId)),
        "Stone Guard Towhide rejected the native arena reward");
    map.RemoveAllObjectsInRemoveList();
    std::cout << "PASS offered standard, native arena restriction, " << (pet ? "pet" : "player") << " death credit and reward for " << questId << '\n';
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Reward requires private test databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<Pet>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadInputs();
        {
            Map map(0, 300, 0, DIFFICULTY_NONE);
            auto ring = FindRing(map);
            std::cout << "RING " << ring.GetPositionX() << ' ' << ring.GetPositionY() << ' ' << ring.GetPositionZ() << std::endl;
            auto session = new WorldSession(0, "Gurubashi challenge probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
            LootPlayer player(session, map, 26951, Balcony);
            player.SetLevel(30);
            player.SetClass(CLASS_HUNTER);
            player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
            player.UpdateZone(player.GetZoneId(), player.GetAreaId());
            auto guard = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, 43099, 3229));
            Require(guard, "The original Stone Guard Towhide failed to spawn");
            Play(map, player, *session, *guard, ring, 26451, 58860, 80598, nullptr);
            ArenaPet pet(player, map);
            Play(map, player, *session, *guard, ring, 26452, 60387, 82594, &pet);
        }
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
