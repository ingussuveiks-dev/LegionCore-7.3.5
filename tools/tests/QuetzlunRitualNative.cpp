#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include "TemporarySummon.h"

void AddSC_zuldrak();

namespace
{
constexpr uint32 ZulDrakMap = 571, RitualQuest = 12685, RitualKit = 39187, RitualSpell = 52366;

void LoadQuetzlun()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(12674,12675,12684,12685,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(12674,12675,12684,12685,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND guid IN(260546,64212,47220)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_addon AS SELECT * FROM legion_world.creature_addon WHERE guid IN(260546,64212,47220)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=571 AND (guid=42663 OR guid BETWEEN 106515 AND 106519)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(12675,12684,12685)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(12675,12684,12685)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts AS SELECT * FROM legion_world.event_scripts WHERE id=18858");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(23837,28479,28671,28785,28795,2867100,2878500)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceEntry IN(23837,52340,52366,52381,52388,12685)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(28401,28671,28785)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=12674");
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
    sObjectMgr->LoadCreatureAddons();
    sObjectMgr->LoadCreatureTemplateAddons();
    sCreatureTextMgr->LoadCreatureTexts();
    sObjectMgr->LoadGameobjects();
    sScriptDataStore->LoadEventScripts();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_zuldrak();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
}

void UseKit(Map& map, LootPlayer& player)
{
    WaitForItem(player, RitualSpell);
    auto item = player.GetItemByEntry(RitualKit);
    auto info = sSpellMgr->GetSpellInfo(RitualSpell);
    Require(item && item->IsInWorld() && info, "The real ritual kit and its native aura are required");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = RitualSpell;
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, info->CalcCastTime(&player) + 6000);
    (map.*Access(BoreanQueueTag{}))();
}

void CheckQuetzlun(bool original)
{
    Map map(ZulDrakMap, 300, 0, DIFFICULTY_NONE);
    auto& harkoa = PlacedCreature(map, 28401, 260546);
    auto& prophet = PlacedCreature(map, 28671, 64212);
    auto& altar = PlacedObject(map, 42663);
    auto& khufu = PlacedCreature(map, 28479, 47220);
    Group group;
    LootPlayer player(Session(), map, 12685001, harkoa.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(75);
    Accept(player, harkoa, RitualQuest);
    Require(player.GetQuestStatus(RitualQuest) == QUEST_STATUS_NONE, "Blood of a Dead God must precede the ritual");
    player.SetRewardedQuest(12684);
    Accept(player, harkoa, RitualQuest);
    Require(player.GetQuestStatus(RitualQuest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(RitualKit), "Har'koa must offer the actual ritual kit");
    Require(altar.GetEntry() == 300216 && altar.GetGOInfo()->spellFocus.spellFocusType == 1555, "The original ritual focus must load");
    UseKit(map, player);
    Require(!player.HasAura(RitualSpell) && !altar.FindNearestCreature(23837, 40.0f), "The kit cannot start from Har'koa's camp");
    MovePlayer(player, altar);
    UseKit(map, player);
    std::list<Creature*> bunnies;
    altar.GetCreatureListWithEntryInGrid(bunnies, 23837, 40.0f);
    if (original)
    {
        Require(!bunnies.empty() && !dynamic_cast<SmartAI*>(bunnies.front()->AI()), "The original event must summon a bunny without its expected ritual SmartAI");
        for (uint32 step = 0; step < 420; ++step)
            prophet.Update(100);
        Require(prophet.GetEntry() == 28671 && !altar.FindNearestCreature(28785, 40.0f) &&
            player.GetQuestStatus(RitualQuest) == QUEST_STATUS_INCOMPLETE, "The original summon alone must leave the shielded prophet unchanged");
        std::cout << "EXPECTED_BROKEN 12685 real ritual kit summons the altar bunnies without starting the prophet encounter\n";
        return;
    }
    Require(!bunnies.empty() && dynamic_cast<SmartAI*>(bunnies.front()->AI()), "Original ritual actors must accompany the use of the native kit");
    Require(prophet.HasAura(53143) && prophet.GetEntry() == 28671, "The prophet must remain shielded before the reclaim");
    Abandon(player, RitualQuest);
    prophet.Update(100);
    Require(!player.HasItemCount(RitualKit) && prophet.HasAura(53143) &&
        prophet.GetEntry() == 28671 && !altar.FindNearestCreature(28785, 40.0f),
        "Abandonment must cancel the transformation and leave the shielded prophet available");
    MovePlayer(player, harkoa);
    Accept(player, harkoa, RitualQuest);
    Require(player.GetQuestStatus(RitualQuest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(RitualKit), "Har'koa must allow retry after abandonment");
    MovePlayer(player, altar);
    LootPlayer onlooker(Session(), map, 12685002, prophet.GetPosition());
    InitializePlayer(onlooker, RACE_HUMAN);
    onlooker.SetLevel(75);
    UseKit(map, player);
    bool appeared = false, reclaimed = false;
    for (uint32 step = 0; step < 420; ++step)
    {
        Tick(player, 100);
        prophet.Update(100);
        if (auto spirit = altar.FindNearestCreature(28785, 40.0f))
        {
            appeared = true;
            spirit->Update(100);
        }
        reclaimed |= prophet.HasAura(52381);
        if (prophet.GetEntry() == 28795)
            break;
    }
    Require(appeared && reclaimed && prophet.GetEntry() == 28795, Trinity::StringFormat(
        "The original spirit must actually reclaim power before the prophet transforms: appeared=%u reclaimed=%u entry=%u",
        unsigned(appeared), unsigned(reclaimed), prophet.GetEntry()).c_str());
    Require(prophet.getVictim() == &player && !prophet.HasAura(53143),
        "The drained prophet must attack the kit owner even when another player is closer");
    Require(player.GetQuestStatus(RitualQuest) == QUEST_STATUS_INCOMPLETE, "The transformation must not confer kill credit");
    LootPlayer member(Session(), map, 12685003, harkoa.GetPosition());
    InitializePlayer(member, RACE_HUMAN);
    member.SetLevel(75);
    member.SetRewardedQuest(12684);
    Accept(member, harkoa, RitualQuest);
    Require(member.GetQuestStatus(RitualQuest) == QUEST_STATUS_INCOMPLETE, "A nearby party member must have the active quest");
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(1000, RitualQuest);
    for (LootPlayer* participant : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = participant->GetGUID();
        slot.Class = participant->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        participant->SetGroup(&group, 0);
    }
    MovePlayer(player, prophet);
    MovePlayer(member, prophet);
    ResearchPet pet(player, map);
    pet.setFaction(player.getFaction());
    pet.DealDamage(&prophet, std::max(prophet.GetHealth(), prophet.GetHealth(&pet)));
    Tick(player, 150);
    Tick(member, 150);
    player.SetGroup(nullptr);
    member.SetGroup(nullptr);
    Require(!prophet.IsAlive() && player.GetQuestStatus(RitualQuest) == QUEST_STATUS_COMPLETE,
        "A real pet kill of the transformed prophet must complete the original objective");
    Require(member.GetQuestStatus(RitualQuest) == QUEST_STATUS_COMPLETE && onlooker.GetQuestStatus(RitualQuest) == QUEST_STATUS_NONE,
        "The pet's kill must credit the eligible nearby member without crediting the onlooker");
    Reward(player, khufu, RitualQuest);
    Reward(member, khufu, RitualQuest);
    std::cout << "PASS 12685 item, abandon/retry, actual spirit reclaim, pet kill, group credit and original turn-in\n";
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Quetzlun fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{ZulDrakMap,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{ZulDrakMap,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(1024);
        GameTime::UpdateGameTimers();
        LoadQuetzlun();
        CheckQuetzlun(sConfigMgr->GetBoolDefault("NativeQuetzlunRitual.Original", false));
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
