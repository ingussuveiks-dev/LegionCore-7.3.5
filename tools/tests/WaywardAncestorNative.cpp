#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

void AddSC_quest_spell_scripts();

namespace
{
constexpr uint32 Pandaria = 870, QuestId = 29752, Staff = 74771, Channel = 104596, Credit = 61290;
constexpr uint32 PeiZhi = 55614, PeiZhiSpawn = 372223, Ancestor = 55290;
constexpr std::array<uint32, 12> Spawns{222911, 222961, 222964, 222966, 222967, 222968,
    222969, 222971, 222972, 222976, 222978, 222979};

void LoadWaywardQuest()
{
    auto quests = WorldDatabase.Query(
#include "NativeWaywardQuest.inc"
    );
    Require(quests && quests->GetRowCount() == 1, "Missing original Wayward Dead quest record");
    auto quest = new Quest(quests->Fetch());
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(QuestId + 1);
    indexed[QuestId] = quest;
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(QuestId, quest);
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=29752");
    Require(bool(addon), "Missing original Wayward Dead add-on");
    quest->LoadQuestTemplateAddon(addon->Fetch());
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=29752");
    Require(objectives && objectives->GetRowCount() == 1, "Missing Wayward Dead objective");
    quest->LoadQuestObjective(objectives->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE "
        "map=870 AND guid IN(372223,222911,222961,222964,222966,222967,222968,222969,222971,222972,222976,222978,222979)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=29752");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=29752");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry=104596");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_quest_spell_scripts();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sConditionMgr->LoadConditions();
}

void UseStaff(LootPlayer& player, Creature& target)
{
    MovePlayer(player, target);
    Item* staff = player.GetItemByEntry(Staff);
    Require(staff && staff->IsInWorld(), "Pei-Zhi did not provide the carried staff");
    auto spell = sSpellMgr->GetSpellInfo(Channel);
    for (uint32 step = 0; step < 100 && (player.GetGlobalCooldownMgr().HasGlobalCooldown(spell) || player.HasSpellCooldown(Channel)); ++step)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        GameTime::UpdateGameTimers();
    }
    Require(!player.GetGlobalCooldownMgr().HasGlobalCooldown(spell) && !player.HasSpellCooldown(Channel), "The staff cooldown must finish normally");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = staff->GetGUID();
    use.bagIndex = staff->GetBagSlot();
    use.slot = staff->GetSlot();
    use.Cast.SpellID = Channel;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
}

void AdvanceChannel(LootPlayer& player, Creature& target, uint32 milliseconds)
{
    for (uint32 elapsed = 0; elapsed < milliseconds; elapsed += 10)
    {
        player.Update(10);
        target.Update(10);
    }
}

void CheckWayward(bool original)
{
    Map map(Pandaria, 300, 0, DIFFICULTY_NONE);
    Creature& giver = PlacedCreature(map, PeiZhi, PeiZhiSpawn);
    LootPlayer player(Session(), map, QuestId, giver.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(80);
    Accept(player, giver, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Staff) == 1,
        "Original quest acceptance must give one Staff of Pei-Zhi");

    Creature& interrupted = PlacedCreature(map, Ancestor, Spawns[0]);
    UseStaff(player, interrupted);
    AdvanceChannel(player, interrupted, 250);
    Require(interrupted.HasAura(Channel, player.GetGUID()), "The staff did not begin its native channel");
    Require(player.GetQuestObjectiveData(QuestId, Credit) == 0, "Credit arrived before the 3-second tick");
    player.InterruptSpell(CURRENT_CHANNELED_SPELL);
    AdvanceChannel(player, interrupted, 3300);
    Require(player.GetQuestObjectiveData(QuestId, Credit) == 0 && !interrupted.IsDespawn(), "Interrupted channel consumed an ancestor");

    if (!original)
    {
        Creature& abandoned = PlacedCreature(map, Ancestor, Spawns.back());
        UseStaff(player, abandoned);
        AdvanceChannel(player, abandoned, 250);
        Require(abandoned.HasAura(Channel, player.GetGUID()), "The native staff channel did not begin before abandonment");
        Abandon(player, QuestId);
        Require(!player.HasItemCount(Staff), "Abandonment must remove the original quest staff");
        AdvanceChannel(player, abandoned, 3300);
        Require(!abandoned.IsDespawn(), "The canceled attempt consumed an ancestor");
        Accept(player, giver, QuestId);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Staff) == 1 &&
            player.GetQuestObjectiveData(QuestId, Credit) == 0, "Reacceptance must start with a fresh staff and zero credit");
    }

    Creature& first = PlacedCreature(map, Ancestor, Spawns[1]);
    UseStaff(player, first);
    AdvanceChannel(player, first, 250);
    Require(first.HasAura(Channel, player.GetGUID()), "The second native staff channel did not reach its target");
    AdvanceChannel(player, first, 3000);
    if (original)
    {
        Require(player.GetQuestObjectiveData(QuestId, Credit) == 0 && !first.IsDespawn(), "The original missing credit was not reproduced");
        std::cout << "EXPECTED_BROKEN: a completed original staff channel gives no Wayward Dead progress.\n";
        return;
    }
    Require(player.GetQuestObjectiveData(QuestId, Credit) == 1 && first.IsDespawn(), "Completed channel did not consume the real ancestor once");
    AdvanceChannel(player, first, 100);
    for (uint32 count = 2; count <= 10; ++count)
    {
        Creature& target = PlacedCreature(map, Ancestor, Spawns[count]);
        UseStaff(player, target);
        AdvanceChannel(player, target, 3200);
        Require(player.GetQuestObjectiveData(QuestId, Credit) == int32(count), "A distinct completed channel must grant exactly one credit");
    }
    Reward(player, giver, QuestId);
    std::cout << "PASS: Pei-Zhi offer, staff interruption, abandonment and reacceptance, ten native periodic credits and reward.\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Wayward Dead database fixtures");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Pandaria, {}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Pandaria, {}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadWaywardQuest();
        CheckWayward(sConfigMgr->GetBoolDefault("NativeWaywardAncestor.Original", false));
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
