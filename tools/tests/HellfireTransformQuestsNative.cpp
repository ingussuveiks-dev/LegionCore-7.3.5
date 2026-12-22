#define main ClassWeaponOfferProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main

#include "ConditionMgr.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_quest_spell_scripts();

namespace
{
struct TransformRoute
{
    uint32 Quest, PreviousQuest, Giver, GiverSpawn, Source, SourceSpawn, Transformed, Item, Spell;
};

constexpr TransformRoute Antidote{10255, 9372, 16991, 13249, 16880, 12277, 16992, 23337, 34665};
constexpr TransformRoute Arzeth{10369, 10368, 19361, 22790, 19354, 22767, 20680, 29513, 35460};
constexpr uint32 MapId = 530;

void LoadTransformRoutes()
{
    auto quests = WorldDatabase.Query(
#include "NativeHellfireTransformQuests.inc"
    );
    Require(quests && quests->GetRowCount() == 4, "Both quests and their real predecessors must load");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(Arzeth.Quest + 1);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        Require(bool(addon), "Original addon row is missing");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->PrevQuestID)
            quest->prevQuests.push_back(quest->PrevQuestID);
        for (auto const& route : {Antidote, Arzeth})
        {
            if (quest->Id != route.Quest)
                continue;
            Require(quest->PrevQuestID == route.PreviousQuest && quest->SourceItemId == route.Item && quest->SourceItemIdCount == 1,
                "The original prerequisite and supplied item are required");
            auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
                "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", quest->Id);
            Require(objectives && objectives->GetRowCount() == 2, "Both original objectives must load");
            for (auto [type, object] : {std::pair{QUEST_OBJECTIVE_MONSTER, route.Transformed}, std::pair{QUEST_OBJECTIVE_ITEM, route.Item}})
            {
                auto row = objectives->Fetch();
                Require(row[2].GetUInt8() == type && row[4].GetUInt32() == object && row[5].GetUInt32() == 1,
                    "The original death and item objectives must be preserved");
                quest->LoadQuestObjective(row);
                objectives->NextRow();
            }
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_DELIVER);
        }
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(13249,12277,22767,22790)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(10255,10369)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(10255,10369)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(16880,19354) AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(34665,35460)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(16880,19354)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=17 AND SourceEntry IN(34665,35460)) OR (SourceTypeOrReferenceId=22 AND SourceEntry=19354)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Original normal loot must load");
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_quest_spell_scripts();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

Creature* FindSpawn(Map& map, uint32 entry, uint32 spawnId)
{
    auto data = sObjectMgr->GetCreatureData(spawnId);
    Require(data && data->id == entry && data->mapid == map.GetId(), "Original Hellfire placement is required");
    map.LoadGrid(data->posX, data->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawnId));
    Require(actor && actor->IsAlive(), "The original actor did not enter its grid");
    return actor;
}

void MoveTo(LootPlayer& player, Creature const& actor)
{
    auto position = actor.GetPosition();
    player.GetMap()->PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
}

void UseQuestItem(LootPlayer& player, TransformRoute const& route, Creature& target)
{
    auto info = sSpellMgr->GetSpellInfo(route.Spell);
    Require(info, "The original item spell must exist");
    auto coolingDown = [&] { return player.GetGlobalCooldownMgr().HasGlobalCooldown(info) || player.HasSpellCooldown(route.Spell); };
    for (unsigned pulse = 0; pulse < 100 && coolingDown(); ++pulse)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        GameTime::UpdateGameTimers();
        Tick(player, 50);
    }
    Require(!coolingDown(), "The fixture must wait for the real item cooldown");
    auto item = player.GetItemByEntry(route.Item);
    Require(item && item->IsInWorld(), "Native item cast requires the actual quest item");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = route.Spell;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 1500);
}

void CheckTransform(TransformRoute const& route, bool original)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto giver = FindSpawn(map, route.Giver, route.GiverSpawn);
    auto actor = FindSpawn(map, route.Source, route.SourceSpawn);
    auto session = new WorldSession(0, "Hellfire quest test", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, 4020000 + route.Quest, giver->GetPosition());
    player.SetLevel(60);
    player.SetRace(RACE_HUMAN);
    player.setFactionForRace(RACE_HUMAN);
    player.InitDisplayIds();
    player.GetReputationMgr().LoadFromDB({});
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    for (auto field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);

    Require(giver->hasQuest(route.Quest) && giver->hasInvolvedQuest(route.Quest), "The original giver and receiver must load");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = giver->GetGUID();
    accept.QuestID = route.Quest;
    session->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The original predecessor must be required");
    player.SetRewardedQuest(route.PreviousQuest);
    session->HandleQuestGiverAcceptQuest(accept);
    auto quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(route.Item) == 1,
        "Original acceptance must issue one item without completing the quest");

    if (!original)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(route.Quest);
        Require(abandon.Entry < MAX_QUEST_LOG_SIZE, "The accepted quest must occupy the normal quest log");
        session->HandleQuestLogRemoveQuest(abandon);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE && !player.HasItemCount(route.Item, 1, true),
            "Native abandonment must take back the supplied quest item");
        session->HandleQuestGiverAcceptQuest(accept);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(route.Item) == 1 &&
            !player.GetQuestObjectiveData(route.Quest, route.Transformed), "Reacceptance must supply one fresh item without kill credit");
        std::cout << "PASS " << route.Quest << " normal abandonment removes its supplied item and reacceptance issues one\n";
    }

    if (!original && route.Quest == Arzeth.Quest)
    {
        auto wrongTarget = FindSpawn(map, Antidote.Source, Antidote.SourceSpawn);
        MoveTo(player, *wrongTarget);
        UseQuestItem(player, route, *wrongTarget);
        Require(!wrongTarget->HasAura(route.Spell) && wrongTarget->GetEntry() == Antidote.Source,
            "The original staff must not affect a different hostile creature");
    }
    MoveTo(player, *actor);
    auto kill = [&](Unit& killer)
    {
        actor->LowerPlayerDamageReq(uint32(actor->GetMaxHealth()));
        actor->SetLootRecipient(&player);
        killer.Kill(actor, false);
        Require(!actor->IsAlive(), "The original actor must actually die");
        player.Kill(actor, false);
        Tick(player, 100);
    };
    kill(player);
    Require(!player.GetQuestObjectiveData(route.Quest, route.Transformed), "The original unmodified creature must not credit the quest");
    actor->RemoveCorpse(false);
    actor->Respawn();
    Require(actor->IsAlive() && actor->GetEntry() == route.Source, "An ordinary respawn must restore the original creature");
    UseQuestItem(player, route, *actor);
    Require(actor->IsAlive() && actor->GetEntry() == route.Transformed && !player.GetQuestObjectiveData(route.Quest, route.Transformed),
        "The item must transform the original actor without awarding death credit");

    if (route.Quest == Arzeth.Quest)
    {
        bool const oldAbilities = sConditionMgr->IsObjectMeetingSmartEventConditions(route.Source, 0, SMART_SCRIPT_TYPE_CREATURE, &player, actor) ||
            sConditionMgr->IsObjectMeetingSmartEventConditions(route.Source, 1, SMART_SCRIPT_TYPE_CREATURE, &player, actor);
        Require(oldAbilities == original, "The old elite abilities did not match the weakened-state rules");
        if (original)
        {
            actor->AI()->EnterEvadeMode();
            Require(actor->GetEntry() == route.Transformed, "The original data must reproduce the permanently weakened reset");
            std::cout << "EXPECTED_BROKEN 10369 keeps elite ability events and the weakened entry after evade\n";
            return;
        }
        Require(actor->HasAura(route.Spell), "The real staff aura must open a window to begin combat");
        // Isolate the idle path without consuming the native leave-combat aura.
        actor->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IN_COMBAT);
        Require(!actor->isInCombat(), "The idle recovery fixture must leave no active fight");
        auto updateActor = [&](unsigned duration)
        {
            for (unsigned elapsed = 0; elapsed < duration; elapsed += 100)
                actor->Update(100);
        };
        updateActor(500);
        Require(actor->GetEntry() == route.Transformed && actor->HasAura(route.Spell), "Idle recovery closed the original staff window early");
        updateActor(2500);
        Require(actor->GetEntry() == route.Source && !player.GetQuestObjectiveData(route.Quest, route.Transformed),
            "An unused staff window must restore Arzeth after aura expiry");

        actor->AI()->AttackStart(&player);
        actor->SetInCombatWith(&player);
        player.SetInCombatWith(actor);
        Require(actor->isInCombat() && actor->getVictim() == &player, "An actual fight must precede the second staff use");
        UseQuestItem(player, route, *actor);
        Require(actor->GetEntry() == route.Transformed && actor->isInCombat() && actor->getVictim() == &player,
            "The staff must reopen the encounter and retain an existing fight after idle recovery");
        updateActor(3000);
        Require(actor->GetEntry() == route.Transformed && !actor->HasAura(route.Spell),
            "Aura expiration during combat must retain the weakened creature");
        actor->AI()->EnterEvadeMode();
        Require(actor->GetEntry() == route.Source && !player.GetQuestObjectiveData(route.Quest, route.Transformed),
            "A living Arzeth must recover his original template after evade without granting credit");
        actor->ClearUnitState(UNIT_STATE_EVADE);
        actor->GetMotionMaster()->MoveIdle();
        UseQuestItem(player, route, *actor);
        Require(actor->GetEntry() == route.Transformed, "Original staff could not start a new attempt after evade");
    }

    {
        LootPet pet(player, map);
        pet.setFaction(player.getFaction());
        kill(pet);
    }
    Require(player.GetQuestObjectiveData(route.Quest, route.Transformed) == 1 &&
        player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && player.GetItemCount(route.Item) == 1,
        "One player-owned pet death must award the original credit while retaining the quest item");
    MoveTo(player, *giver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = giver->GetGUID();
    reward.QuestID = route.Quest;
    reward.ItemChoiceID = quest->RewardChoiceItemId[0];
    if (auto choices = sDB2Manager.GetQuestPackageItems(quest->PackageID))
        for (auto choice : *choices)
            if (player.CanSelectQuestPackageItem(choice))
            {
                reward.ItemChoiceID = choice->ItemID;
                break;
            }
    if (!reward.ItemChoiceID)
        if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
            reward.ItemChoiceID = fallback->front()->ItemID;
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.HasItemCount(route.Item),
        "The original questgiver must reward the quest and consume the item");
    std::cout << "PASS " << route.Quest << " original item cast, transformed pet kill, exactly-once credit and native reward\n";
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
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Hellfire fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{530,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{530,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadTransformRoutes();
        bool const original = sConfigMgr->GetBoolDefault("NativeHellfireTransformQuests.Original", false);
        CheckTransform(Antidote, original);
        CheckTransform(Arzeth, original);
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        std::cerr << error.what() << '\n';
        return 1;
    }
}
