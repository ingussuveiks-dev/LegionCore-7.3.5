#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include "TemporarySummon.h"

void AddSC_dragonblight();
struct ThelzanMovementTag { using Type = void (Map::*)(); friend Type Access(ThelzanMovementTag); };
template struct FixtureAccess<ThelzanMovementTag, &Map::MoveAllCreaturesInMoveList>;
struct ThelzanGroupTag { using Type = ObjectGuid Group::*; friend Type Access(ThelzanGroupTag); };
template struct FixtureAccess<ThelzanGroupTag, &Group::m_guid>;

namespace
{
constexpr uint32 DragonblightMap = 571;
constexpr uint32 ThelzanQuest = 12473, Thelzan = 27383, Yorik = 27857, Bolvar = 27858;

struct FearCleanup
{
    std::array<LootPlayer*, 2> Players;
    ~FearCleanup()
    {
        // The shared fixture clears motion before its base-class aura cleanup.
        for (auto* player : Players)
        {
            player->GetMotionMaster()->Initialize();
            player->RemoveAllAuras();
            player->SetGroup(nullptr);
        }
    }
};

void LoadDragonblightThelzan(bool original)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(12472,12473,12474,13143,13145,13146,13147,13160,13161,13162,13163,13164,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(12472,12473,12474,13143,13145,13146,13147,13160,13161,13162,13163,13164,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND "
        "(guid IN(73314,75282) OR areaId=4246 AND id IN(26780,27383,27713,27851,27858,27868))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(12473,12474)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(12473,12474)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(12473,13164) OR SourceTypeOrReferenceId=13 AND SourceEntry IN(49734,49735,49808)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(26780,27383,27713,27851,27857,27858,27868,2785100)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(26780,27383,27713,27851,27857,27858,27868)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=27383");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0 WHERE ID IN(12472,12474,13143)");
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID IN(12472,12474,13143)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    if (!original)
        AddSC_dragonblight();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    sCreatureTextMgr->LoadCreatureTexts();
    sConditionMgr->LoadConditions();
    if (!original)
        Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Thel'zan's original loot table must load");
}

void CheckDragonblightThelzan(bool original)
{
    Map map(DragonblightMap, 300, 0, DIFFICULTY_NONE);
    auto& yorik = PlacedCreature(map, Yorik, 75282);
    LootPlayer player(Session(), map, 12473001, yorik.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(65);
    Accept(player, yorik, ThelzanQuest);
    Require(player.GetQuestStatus(ThelzanQuest) == QUEST_STATUS_NONE, "Yorik must require the actual phylactery hand-in first");
    player.SetRewardedQuest(12472);
    Accept(player, yorik, ThelzanQuest);
    Require(player.GetQuestStatus(ThelzanQuest) == QUEST_STATUS_INCOMPLETE, "Yorik must admit the original quest");
    if (original)
    {
        for (unsigned elapsed = 0; elapsed < 20000; elapsed += 100)
            yorik.Update(100);
        Require(!yorik.FindNearestCreature(Thelzan, 100.0f) && !yorik.FindNearestCreature(Bolvar, 100.0f) &&
            player.GetQuestStatus(ThelzanQuest) == QUEST_STATUS_INCOMPLETE,
            "The original acceptance must reproduce the missing Thel'zan event");
        std::cout << "EXPECTED_BROKEN 12473 accepting the actual Yorik quest leaves the phylactery, Thel'zan and Bolvar event unstarted\n";
        return;
    }

    Group party;
    LootPlayer member(Session(), map, 12473002, yorik.GetPosition());
    FearCleanup cleanup{{&player, &member}};
    InitializePlayer(member, RACE_HUMAN);
    member.SetLevel(65);
    member.SetRewardedQuest(12472);
    Accept(member, yorik, ThelzanQuest);
    party.*Access(ThelzanGroupTag{}) = ObjectGuid::Create<HighGuid::Party>(1000, 12473);
    for (LootPlayer* participant : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = participant->GetGUID();
        slot.Class = participant->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        participant->SetGroup(&party, 0);
        participant->SetMaxHealth(10000000);
        participant->SetFullHealth();
    }
    map.LoadGrid(3683.05f, -875.656f);
    map.LoadGrid(3678.689f, -951.3461f);
    auto periodic = sDB2Manager.GetSpellEffectEntry(49808, 0, 0);
    auto summon = sDB2Manager.GetSpellEffectEntry(49809, 0, 0);
    Require(periodic && periodic->EffectAura == SPELL_AURA_PERIODIC_TRIGGER_SPELL && periodic->EffectTriggerSpell == 49809 &&
        summon && summon->Effect == SPELL_EFFECT_SUMMON && summon->EffectMiscValue[0] == 27874 && summon->EffectMiscValue[1] == 64,
        "The existing 7.3.5 aura must own the periodic minion summon");
    bool seenArtifact = false, guarded = false, bolvarFought = false, defeated = false, minionSeen = false, minionAura = false;
    std::set<ObjectGuid> actors;
    for (unsigned elapsed = 0; elapsed < 125000; elapsed += 100)
    {
        yorik.Update(100);
        for (uint32 entry : {Thelzan, Bolvar, 27868u, 27874u})
        {
            std::list<Creature*> children;
            yorik.GetCreatureListWithEntryInGrid(children, entry, 100.0f);
            unsigned alive = 0;
            for (Creature* child : children)
            {
                if (!child->IsAlive() || child->IsDespawn())
                    continue;
                ++alive;
                if (entry == 27874)
                {
                    Unit* summoner = child->ToTempSummon() ? child->ToTempSummon()->GetSummoner() : nullptr;
                    Require(summoner && summoner->GetEntry() == Thelzan,
                        Trinity::StringFormat("Minion entry=%u summoner=%u native spell=%u",
                            child->GetEntry(), summoner ? summoner->GetEntry() : 0,
                            child->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL)).c_str());
                    minionSeen = true;
                }
                else
                    Require(child->ToTempSummon() && child->ToTempSummon()->GetSummonerGUID() == yorik.GetGUID(),
                        "The encounter must use its own actual actor");
                actors.insert(child->GetGUID());
                child->Update(100);
                seenArtifact |= entry == 27868;
            }
            Require(entry == 27874 || alive <= 1, "A second quest accept cannot create a duplicate encounter actor");
        }
        (map.*Access(ThelzanMovementTag{}))();
        Creature* lich = yorik.FindNearestCreature(Thelzan, 100.0f);
        Creature* highlord = yorik.FindNearestCreature(Bolvar, 100.0f);
        minionAura |= lich && lich->HasAura(49808);
        if (lich && lich->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC))
        {
            guarded = true;
            Require(!player.IsValidAttackTarget(lich) && player.GetQuestStatus(ThelzanQuest) == QUEST_STATUS_INCOMPLETE,
                "A real player cannot attack or complete the quest during the scene");
        }
        if (!defeated && minionSeen && lich && highlord && !lich->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC) && highlord->getVictim() == lich)
        {
            bolvarFought = true;
            MovePlayer(player, *lich);
            MovePlayer(member, *lich);
            ResearchPet pet(member, map);
            pet.setFaction(member.getFaction());
            pet.DealDamage(lich, std::max(lich->GetHealth(), lich->GetHealth(&pet)));
            Tick(player, 150);
            Tick(member, 150);
            defeated = !lich->IsAlive() && player.GetQuestStatus(ThelzanQuest) == QUEST_STATUS_COMPLETE &&
                member.GetQuestStatus(ThelzanQuest) == QUEST_STATUS_COMPLETE;
            Require(defeated, "The actual pet kill must award standard credit to both eligible players");
        }
        map.RemoveAllObjectsInRemoveList();
    }
    Require(seenArtifact && guarded && bolvarFought && defeated && minionSeen && minionAura,
        Trinity::StringFormat("Mausoleum receipts: phylactery=%u protected=%u Bolvar attack=%u native death=%u minions=%u aura=%u",
            unsigned(seenArtifact), unsigned(guarded), unsigned(bolvarFought), unsigned(defeated), unsigned(minionSeen), unsigned(minionAura)).c_str());
    for (auto const& guid : actors)
        Require(!map.GetCreature(guid), "The finale must clean its own encounter actors");
    auto& halford = PlacedCreature(map, 27136, 73314);
    for (LootPlayer* participant : {&player, &member})
    {
        participant->SetGroup(nullptr);
        Reward(*participant, halford, ThelzanQuest);
        Require(halford.hasQuest(12474), "The successor quest must remain with Halford");
    }
    std::cout << "PASS 12473 actual Yorik accept, phylactery, protected arrival, Bolvar fight, native minions, pet and group credit, cleanup and Halford reward\n";
}

void CheckThelzanRetry()
{
    Map map(DragonblightMap, 300, 0, DIFFICULTY_NONE);
    auto& yorik = PlacedCreature(map, Yorik, 75282);
    LootPlayer player(Session(), map, 12473003, yorik.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(65);
    player.SetRewardedQuest(12472);
    Accept(player, yorik, ThelzanQuest);
    map.LoadGrid(3683.05f, -875.656f);
    auto waitForLich = [&]() -> Creature*
    {
        for (uint32 elapsed = 0; elapsed < 30000; elapsed += 100)
        {
            yorik.Update(100);
            (map.*Access(ThelzanMovementTag{}))();
            if (Creature* lich = yorik.FindNearestCreature(Thelzan, 100.0f))
                return lich;
        }
        return nullptr;
    };
    Creature* first = waitForLich();
    Require(first, "The first accepted attempt must actually start the ritual");
    ObjectGuid const abandoned = first->GetGUID();
    Abandon(player, ThelzanQuest);
    yorik.Update(100);
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(abandoned) && !yorik.FindNearestCreature(27868, 100.0f),
        "Abandoning during the scene must remove its own boss and phylactery");
    Accept(player, yorik, ThelzanQuest);
    Creature* second = waitForLich();
    Require(second && second->GetGUID() != abandoned && player.GetQuestStatus(ThelzanQuest) == QUEST_STATUS_INCOMPLETE,
        "A renewed acceptance must start a fresh protected boss without inherited credit");
    Abandon(player, ThelzanQuest);
    yorik.Update(100);
    map.RemoveAllObjectsInRemoveList();
    std::cout << "PASS 12473 cancellation during the ritual and fresh native reacceptance\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool loginOpen = false, charOpen = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private DragonblightThelzan fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{DragonblightMap,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{DragonblightMap,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(1024);
        GameTime::UpdateGameTimers();

        bool const original = sConfigMgr->GetBoolDefault("NativeDragonblightThelzan.Original", false);
        LoadDragonblightThelzan(original);
        CheckDragonblightThelzan(original);
        if (!original)
            CheckThelzanRetry();
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    if (charOpen)
        CharacterDatabase.Close();
    if (loginOpen)
        LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
