#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include <fstream>

namespace
{
constexpr uint32 TalbukQuest = 10427, FollowUp = 10429, Tagger = 29817, Tag = 35771;
constexpr uint32 Doe = 20610, Sire = 20777, Credit = 20982, Sleeping = 42648;

struct TagParty
{
    TagParty(Player& first, Player& second) : Caster(first), Member(second)
    {
        Party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(1000, TalbukQuest);
        for (auto* player : {&Caster, &Member})
        {
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(Party.GetMemberSlots()).push_back(slot);
            player->SetGroup(&Party, 0);
        }
    }

    ~TagParty()
    {
        Caster.SetGroup(nullptr);
        Member.SetGroup(nullptr);
    }

    Group Party;
    Player& Caster;
    Player& Member;
};

void LoadTalbukFixture(char const* migration)
{
    auto shadow = [](std::string const& table, std::string const& filter)
    {
        std::string const seed = "talbuk_seed_" + table;
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + seed + " LIKE " + table).c_str());
        WorldDatabase.DirectExecute(("INSERT INTO " + seed + " SELECT * FROM " + table + " WHERE " + filter).c_str());
        WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " LIKE " + seed).c_str());
        auto const definition = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
        Require(definition && definition->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The Talbuk probe requires temporary world rows");
        WorldDatabase.DirectExecute(("INSERT INTO " + table + " SELECT * FROM " + seed).c_str());
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        shadow(table, "ID IN(10426,10427,10429,30052)");
    shadow("quest_objectives", "QuestID IN(10426,10427,10429,30052)");
    shadow("quest_visual_effect", "ID=251645");
    shadow("creature", "map=530 AND (guid IN(27207,26933,27375) OR guid BETWEEN 26439 AND 26452 OR guid BETWEEN 27004 AND 27012)");
    shadow("creature_queststarter", "quest IN(10426,10427,10429)");
    shadow("creature_questender", "quest IN(10426,10427,10429)");
    shadow("creature_text", "CreatureID IN(20610,20777)");
    shadow("creature_loot_template", "Entry IN(20610,20777)");
    shadow("conditions", "(SourceTypeOrReferenceId IN(13,17) AND SourceEntry IN(35771,40347,42648)) OR "
        "(SourceTypeOrReferenceId=22 AND SourceEntry IN(20610,20777))");
    shadow("smart_scripts", "(source_type=0 AND entryorguid IN(20610,20777)) OR (source_type=9 AND entryorguid IN(2061000,2077700))");
    if (migration)
    {
        for (int repeat = 0; repeat < 2; ++repeat)
        {
            std::ifstream sql(migration);
            Require(bool(sql), "Cannot read the Talbuk candidate migration");
            for (std::string statement; std::getline(sql, statement, ';');)
                if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original Talbuk loot must load");
    sConditionMgr->LoadConditions();
}

void CastTag(LootPlayer& player, Creature& talbuk)
{
    WaitForItem(player, Tag);
    MovePlayer(player, talbuk);
    UseToTransform(player, talbuk, Tagger, Tag);
    Tick(player, 250);
}

void CheckTalbuk(bool original)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, 20871, 27207);
    LootPlayer player(Session(), map, 10427001, giver.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(68);
    auto const* quest = sQuestDataStore->GetQuestTemplate(TalbukQuest);
    Require(quest && !player.CanTakeQuest(quest, false), "Aurine's original Flora prerequisite must gate the offer");
    player.SetRewardedQuest(FloraQuest);
    Accept(player, giver, TalbukQuest);
    Require(player.GetQuestStatus(TalbukQuest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Tagger) == 1,
        "Aurine must provide the original tagger on normal acceptance");

    auto& first = PlacedCreature(map, Doe, 26439);
    Require(first.GetHealthPct() > 20.0f, "The first Doe must be above the weakening threshold");
    CastTag(player, first);
    Require(!player.GetQuestObjectiveData(TalbukQuest, Credit) && !first.HasAura(Sleeping),
        "The native health gate must reject a healthy Doe");

    auto& wrong = PlacedCreature(map, Lasher, 26933);
    wrong.SetHealth(1);
    CastTag(player, wrong);
    Require(!player.GetQuestObjectiveData(TalbukQuest, Credit) && !wrong.HasAura(Sleeping),
        "A weakened creature of a different entry must not grant credit");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(TalbukQuest);
    Require(abandon.Entry < MAX_QUEST_LOG_SIZE, "The accepted Talbuk quest must have a log slot");
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(player.GetQuestStatus(TalbukQuest) == QUEST_STATUS_NONE && !player.HasItemCount(Tagger, 1, true),
        "Abandonment must take back the original tagger");
    Require(player.AddItem(Tagger, 1), "Fixture could not represent a stale old tagger");
    auto weaken = [](Creature& target)
    {
        target.SetHealth(std::max<uint64>(1, target.GetMaxHealth() / 6));
        target.Update(1000);
        Require(target.HasAuraState(AURA_STATE_HEALTHLESS_20_PERCENT), "A weakened Talbuk must gain the native target aura state");
    };
    weaken(first);
    CastTag(player, first);
    if (original)
    {
        for (int tick = 0; tick < 5; ++tick)
            first.Update(1000);
        Require(first.HasAura(Sleeping) && player.GetQuestStatus(TalbukQuest) == QUEST_STATUS_NONE,
            "The old tagger did not reproduce sleeping an animal without an active quest");
        std::cout << "COUNTERFACTUAL original Talbuk Tagger sleeps a weakened Doe without an active quest\n";
        return;
    }
    Require(!first.HasAura(Sleeping) && player.GetQuestStatus(TalbukQuest) == QUEST_STATUS_NONE,
        "A stale carried tagger must not put a Doe to sleep without an active attempt");
    player.DestroyItemCount(Tagger, 1, true);
    MovePlayer(player, giver);
    Accept(player, giver, TalbukQuest);
    Require(player.GetItemCount(Tagger) == 1 && !player.GetQuestObjectiveData(TalbukQuest, Credit),
        "A new attempt must begin with one item and zero credit");

    constexpr uint32 Does[] = {26439, 26440, 26442, 26443, 26444, 26445};
    constexpr uint32 Sires[] = {27004, 27005, 27006, 27007, 27008, 27009};
    LootPlayer member(Session(), map, 10427002, giver.GetPosition());
    InitializePlayer(member, RACE_HUMAN);
    member.SetLevel(68);
    member.SetRewardedQuest(FloraQuest);
    Accept(member, giver, TalbukQuest);
    Require(member.GetQuestStatus(TalbukQuest) == QUEST_STATUS_INCOMPLETE, "The eligible group member must accept the same quest");
    TagParty party(player, member);
    uint32 count = 0;
    uint32 groupCount = 0;
    for (uint32 species : {Doe, Sire})
        for (uint32 guid : (species == Doe ? Does : Sires))
        {
            auto& target = PlacedCreature(map, species, guid);
            bool const nearby = count != 1;
            MovePlayer(member, nearby ? target : giver);
            weaken(target);
            CastTag(player, target);
            Require(target.IsAlive() && target.HasAura(Sleeping) && player.GetQuestObjectiveData(TalbukQuest, Credit) == ++count,
                "A living weakened animal must fall asleep and grant exactly one native tag credit");
            groupCount += nearby ? 1 : 0;
            Require(member.GetQuestObjectiveData(TalbukQuest, Credit) == groupCount,
                "Only a nearby eligible group member must share each native tag credit");
            if (count == 1)
            {
                CastTag(player, target);
                Require(player.GetQuestObjectiveData(TalbukQuest, Credit) == 1 && member.GetQuestObjectiveData(TalbukQuest, Credit) == 1,
                    "A second tag must not count the same animal for either group member");
                auto const taggedGuid = target.GetGUID();
                for (int step = 0; step < 16; ++step)
                {
                    if (auto* tagged = map.GetCreature(taggedGuid))
                        tagged->Update(1000);
                    map.MoveAllCreaturesInMoveList();
                    map.RemoveAllObjectsInRemoveList();
                }
                auto* tagged = map.GetCreature(taggedGuid);
                Require((!tagged || !tagged->IsAlive()) && player.GetQuestObjectiveData(TalbukQuest, Credit) == 1 &&
                    member.GetQuestObjectiveData(TalbukQuest, Credit) == 1,
                    "The original sleeping animal must despawn without awarding another tag");
            }
        }
    MovePlayer(player, giver);
    Require(player.GetQuestStatus(TalbukQuest) == QUEST_STATUS_COMPLETE && !player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(FollowUp), false),
        "Twelve distinct tags must enable the reward before the next offer");
    Reward(player, giver, TalbukQuest);
    Require(player.GetQuestRewardStatus(TalbukQuest) && !player.HasItemCount(Tagger, 1, true) &&
        player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(FollowUp), false),
        "Aurine must take the tagger and open When Nature Goes Too Far on native reward");
    std::cout << "PASS twelve living Talbuk tags, denied healthy or stale casts, repeat protection, abandonment, and native reward\n";
}
}

int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Netherstorm fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        auto const* migration = std::getenv("LEGION_TALBUK_TAGGING_MIGRATION");
        LoadTalbukFixture(migration);
        CheckTalbuk(migration == nullptr);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
