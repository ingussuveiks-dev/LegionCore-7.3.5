#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

#include "SmartScriptMgr.h"
#include "SmartAI.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 CullerQuest = 11868, LaneQuest = 11892, Karen = 25803, Horn = 35293;
constexpr std::array<uint32, 5> DetaParents{11866, CullerQuest, 11872, 11879, 11884};
constexpr uint32 HellfireMap = 530, BurnHorde = 10792, BurnAlliance = 10895, Torch = 31347, BurningTorch = 31346, Beacon = 31739;

void ShadowSixtyTable(char const* table, std::string const& where)
{
    WorldDatabase.DirectExecute(Trinity::StringFormat(
        "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE %s", table, table, where.c_str()).c_str());
}

void LoadCullerQuestData()
{
    // Include one existing visual-bearing quest so the native loader has a real visual row.
    std::string const questIds = "(11864,11865,11866,11867,11868,11869,11870,11871,11872,11876,11878,11879,11884,11892,30052)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowSixtyTable(table, "ID IN" + questIds);
    ShadowSixtyTable("quest_objectives", "QuestID IN" + questIds);
    ShadowSixtyTable("quest_visual_effect", "ID IN (SELECT ID FROM legion_world.quest_objectives WHERE QuestID IN" + questIds + ")");
    ShadowSixtyTable("creature_queststarter", "quest IN(11868,11892)");
    ShadowSixtyTable("creature_questender", "quest IN(11868,11892)");
    ShadowSixtyTable("creature", "map=571 AND guid IN(59102,74701,74703)");
    ShadowSixtyTable("smart_scripts", "source_type=0 AND entryorguid=25803");
    ShadowSixtyTable("creature_loot_template", "Entry=25803");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Original Karen loot must load");
}

void CheckCuller(Races race, bool petKill, bool original)
{
    Map map(BoreanMap, 300, 0, DIFFICULTY_NONE);
    auto& zaza = PlacedCreature(map, 25811, 74703);
    auto& lathorius = PlacedCreature(map, 25809, 74701);
    auto& karen = PlacedCreature(map, Karen, 59102);
    Require(sSmartScriptMgr->GetScript(Karen, SMART_SCRIPT_TYPE_CREATURE).size() == 3, "The three original combat rows must load");
    bool const hasCombatScript = dynamic_cast<SmartAI*>(karen.AI()) != nullptr;
    if (original)
    {
        Require(!hasCombatScript, "The original template must leave Karen's existing SmartAI rows unused");
        std::cout << "EXPECTED_BROKEN 11868 Karen's three authored events did not initialize on spawn 59102\n";
    }
    else
        Require(hasCombatScript, "The restored Karen combat script must initialize");
    Group group;
    LootPlayer player(Session(), map, 11868000 + race, zaza.GetPosition());
    LootPlayer member(Session(), map, 11868100 + race, zaza.GetPosition());
    LootPlayer outsider(Session(), map, 11868200 + race, zaza.GetPosition());
    for (LootPlayer* p : {&player, &member, &outsider})
        InitializePlayer(*p, race);

    auto followUp = sQuestDataStore->GetQuestTemplate(LaneQuest);
    Require(followUp && lathorius.hasQuest(LaneQuest) && lathorius.hasInvolvedQuest(LaneQuest) &&
        followUp->prevQuests.size() == DetaParents.size(), "Harold Lane needs the loaded five-way quest chain at Lathorius");
    for (uint32 parent : DetaParents)
    {
        auto quest = sQuestDataStore->GetQuestTemplate(parent);
        Require(quest && quest->ExclusiveGroup == -11884 &&
            std::find(followUp->prevQuests.begin(), followUp->prevQuests.end(), int32(parent)) != followUp->prevQuests.end(),
            "The original negative group and forward quest edge must reach Harold Lane");
    }

    Accept(player, zaza, CullerQuest);
    Require(player.GetQuestStatus(CullerQuest) == QUEST_STATUS_NONE, "Unfit for Death must be rewarded first");
    for (LootPlayer* p : {&player, &member})
    {
        p->SetRewardedQuest(Unfit);
        Accept(*p, zaza, CullerQuest);
        Require(p->GetQuestStatus(CullerQuest) == QUEST_STATUS_INCOMPLETE &&
            !p->GetQuestObjectiveData(CullerQuest, Karen), "Culler acceptance must begin before the real kill");
    }
    for (uint32 parent : DetaParents)
        if (parent != CullerQuest)
            member.SetRewardedQuest(parent);
    Accept(member, lathorius, LaneQuest);
    Require(member.GetQuestStatus(LaneQuest) == QUEST_STATUS_NONE && !member.HasItemCount(Horn),
        "Other four rewards cannot bypass the Culler reward");

    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(1000, 11868);
    for (LootPlayer* p : {&player, &member, &outsider})
    {
        Group::MemberSlot slot;
        slot.Guid = p->GetGUID();
        slot.Class = p->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        p->SetGroup(&group, 0);
        MovePlayer(*p, karen);
    }
    if (petKill)
    {
        ResearchPet pet(player, map);
        pet.setFaction(player.getFaction());
        pet.DealDamage(&karen, std::max(karen.GetHealth(), karen.GetHealth(&pet)));
        Tick(player, 150);
        Tick(member, 150);
    }
    else
    {
        player.DealDamage(&karen, std::max(karen.GetHealth(), karen.GetHealth(&player)));
        Tick(player, 150);
        Tick(member, 150);
    }
    Require(!karen.IsAlive() && player.GetQuestObjectiveData(CullerQuest, Karen) == 1 &&
        member.GetQuestObjectiveData(CullerQuest, Karen) == 1 && outsider.GetQuestStatus(CullerQuest) == QUEST_STATUS_NONE,
        "One real player or pet kill must award only the eligible player and group member");
    Require(!member.CanTakeQuest(followUp, false), "A completed Culler objective cannot replace its actual reward");
    for (LootPlayer* p : {&player, &member, &outsider})
        p->SetGroup(nullptr);

    Reward(player, zaza, CullerQuest);
    Accept(player, lathorius, LaneQuest);
    Require(player.GetQuestStatus(LaneQuest) == QUEST_STATUS_NONE && !player.HasItemCount(Horn),
        "Culler alone cannot open Harold Lane");
    Reward(member, zaza, CullerQuest);
    Accept(member, lathorius, LaneQuest);
    Require(member.GetQuestStatus(LaneQuest) == QUEST_STATUS_INCOMPLETE && member.GetItemCount(Horn) == 1,
        "All five rewards must open the original Lathorius offer and provide the horn");
    std::cout << "PASS 11868 race=" << race << " pet=" << petKill
        << " native Zaza admission, group credit and reward; five-way 11892 admission and horn\n";
}

void PrintZethCatalog()
{
    sObjectMgr->LoadItemTemplates();
    for (uint32 entry : {31346u,31347u,31739u})
    {
        auto item = sObjectMgr->GetItemTemplate(entry);
        Require(item != nullptr, "Missing a native Zeth'Gor item");
        for (auto effect : item->Effects)
            std::cout << "CASE item=" << entry << " spell=" << effect->SpellID << " charges=" << effect->Charges
                << " cooldown=" << effect->CoolDownMSec << " categoryCooldown=" << effect->CategoryCoolDownMSec << '\n';
    }
    for (uint32 entry : {38345u,35724u,36372u,36373u,36374u,34386u,39106u,39107u,39108u,36302u})
    {
        auto spell = sSpellMgr->GetSpellInfo(entry);
        if (!spell)
            continue;
        std::cout << "CASE spell=" << entry << " focus=" << spell->CastingReq.RequiresSpellFocus
            << " cast=" << spell->CalcCastTime() << " range=" << spell->GetMaxRange(spell->IsPositive()) << '\n';
        for (auto effect : spell->Effects)
            if (effect && effect->IsEffect())
                std::cout << "CASE effect=" << uint32(effect->EffectIndex) << " type=" << effect->Effect
                    << " targets=" << effect->TargetA.GetTarget() << "," << effect->TargetB.GetTarget()
                    << " item=" << effect->ItemType << " misc=" << effect->MiscValue
                    << " trigger=" << effect->TriggerSpell << '\n';
    }
}

void LoadZethQuestData()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowSixtyTable(table, "ID IN(10792,10809,10895,30052)");
    ShadowSixtyTable("quest_objectives", "QuestID IN(10792,10809,10895,30052)");
    ShadowSixtyTable("quest_visual_effect", "ID=251645");
    ShadowSixtyTable("creature_queststarter", "quest IN(10792,10895)");
    ShadowSixtyTable("creature_questender", "quest IN(10792,10895)");
    ShadowSixtyTable("creature", "map=530 AND (guid IN(23008,31238,27851,32302,27910,32299,32300,32301,27116,27120,27124,27128) "
        "OR (id=16907 AND areaId=3582))");
    ShadowSixtyTable("gameobject", "map=530 AND guid IN(42801,42804,42805,42806,42807)");
    ShadowSixtyTable("smart_scripts", "(source_type=0 AND entryorguid IN(20813,20814,20815,20816,21170,21173,21182,22401,22402,22403,22404,22405,22406)) "
        "OR (source_type=9 AND entryorguid BETWEEN 2117300 AND 2117303)");
    ShadowSixtyTable("waypoints", "entry IN(21182,22401,22402,22403,2117000,2117001,2117002,2117003,"
        "2240400,2240401,2240402,2240403,2240500,2240501,2240502,2240503,2240600,2240601,2240602)");
    ShadowSixtyTable("creature_loot_template", "Entry=16907 AND Item=31347");
    ShadowSixtyTable("conditions", "(SourceTypeOrReferenceId=1 AND SourceGroup=16907 AND SourceEntry=31347) "
        "OR (SourceTypeOrReferenceId=13 AND SourceEntry IN(35724,36374)) OR (SourceTypeOrReferenceId=17 AND SourceEntry IN(38345,35724,36374))");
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
    sObjectMgr->LoadGameobjects();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 1, "The original quest-only torch loot must load");
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
}

void UseZethItem(LootPlayer& player, uint32 entry, uint32 spellId)
{
    Item* item = player.GetItemByEntry(entry);
    auto spell = sSpellMgr->GetSpellInfo(spellId);
    Require(item && item->IsInWorld() && spell, "Original quest item and cast must be available");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = spellId;
    auto const& effects = item->GetTemplate()->Effects;
    auto effect = std::find_if(effects.begin(), effects.end(), [spellId](auto data) { return uint32(data->SpellID) == spellId; });
    Require(effect != effects.end(), "The native item must carry this use effect");
    int32 cooldown = (*effect)->CoolDownMSec;
    int32 categoryCooldown = (*effect)->CategoryCoolDownMSec;
    if (cooldown < 0 && categoryCooldown < 0)
    {
        cooldown = spell->Cooldowns.RecoveryTime;
        categoryCooldown = spell->Cooldowns.CategoryRecoveryTime;
    }
    int32 const wait = std::max({int32(spell->Cooldowns.StartRecoveryTime), cooldown, categoryCooldown, 0});
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, spell->CalcCastTime(&player) + 600);
    Sleep(wait + 250);
    GameTime::UpdateGameTimers();
}

bool LootTorch(LootPlayer& player, Creature& peon)
{
    MovePlayer(player, peon);
    player.DealDamage(&peon, std::max(peon.GetHealth(), peon.GetHealth(&player)));
    Tick(player, 150);
    Require(!peon.IsAlive(), "The real peon must die before its torch can be looted");
    player.SendLoot(peon.GetGUID(), LOOT_CORPSE);
    Loot& loot = peon.IsPersonal() ? player.personalLoot[peon.GetGUID()] : peon.loot;
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    auto torch = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& slot) { return slot.Loot.ItemID == Torch; });
    bool const available = torch != response.Items.end();
    if (available)
    {
        uint32 const before = player.GetItemCount(Torch);
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(loot.GetGUID(), torch->LootListID);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        Require(player.GetItemCount(Torch) == before + 1, "The native corpse slot must store one torch");
    }
    player.GetSession()->DoLootRelease(peon.GetGUID());
    return available;
}

void CheckHordeZeth(bool original)
{
    Map map(HellfireMap, 300, 0, DIFFICULTY_NONE);
    auto& captain = PlacedCreature(map, 22107, 31238);
    LootPlayer player(Session(), map, 10792001, captain.GetPosition());
    InitializePlayer(player, RACE_ORC);
    player.SetLevel(63);
    Accept(player, captain, BurnHorde);
    Require(player.GetQuestStatus(BurnHorde) == QUEST_STATUS_NONE, "Kruush's bounty must be rewarded first");
    Require(!LootTorch(player, PlacedCreature(map, 16907, 12489)), "The peon must not drop a quest torch before acceptance");
    player.SetRewardedQuest(10809);
    Accept(player, captain, BurnHorde);
    Require(player.GetQuestStatus(BurnHorde) == QUEST_STATUS_INCOMPLETE, "Darkhowl must accept the original Horde quest");
    if (original)
    {
        Require(!player.HasQuestForItem(Torch) && !LootTorch(player, PlacedCreature(map, 16907, 12490)),
            "The original quest must show the missing native torch eligibility");
        std::cout << "EXPECTED_BROKEN 10792 the accepted quest could not expose a quest-only torch from a real peon\n";
        return;
    }

    Require(player.HasQuestForItem(Torch), "An accepted attempt must be eligible to loot torches");
    uint32 nextPeon = 12490;
    for (; nextPeon <= 12510 && player.GetItemCount(Torch) < 4; ++nextPeon)
        LootTorch(player, PlacedCreature(map, 16907, nextPeon));
    Require(player.GetItemCount(Torch) == 4, "Four original torches must be obtainable through native corpse loot");
    auto& forge = PlacedObject(map, 42801);
    Require(forge.GetEntry() == 300116, "The installed forge focus must be loaded");
    MovePlayer(player, captain);
    UseZethItem(player, Torch, 38345);
    Require(player.GetItemCount(Torch) == 4 && !player.HasItemCount(BurningTorch), "Using a torch away from the forge must preserve it");
    MovePlayer(player, forge);
    UseZethItem(player, Torch, 38345);
    Require(player.GetItemCount(Torch) == 3 && player.GetItemCount(BurningTorch) == 1, "The original forge must convert one torch");
    Abandon(player, BurnHorde);
    Require(!player.HasItemCount(Torch) && !player.HasItemCount(BurningTorch), "Abandonment must remove both forms of the quest torch");
    Accept(player, captain, BurnHorde);
    Require(player.GetQuestStatus(BurnHorde) == QUEST_STATUS_INCOMPLETE, "Darkhowl must allow another attempt");
    for (; nextPeon <= 12510 && player.GetItemCount(Torch) < 4; ++nextPeon)
        LootTorch(player, PlacedCreature(map, 16907, nextPeon));
    Require(player.GetItemCount(Torch) == 4, "A new attempt must be able to loot four live peon torches");
    MovePlayer(player, forge);
    for (uint32 count = 1; count <= 4; ++count)
    {
        UseZethItem(player, Torch, 38345);
        Require(player.GetItemCount(Torch) == 4 - count && player.GetItemCount(BurningTorch) == count,
            "Native forge casting must consume one torch and create one burning torch");
    }
    MovePlayer(player, captain);
    UseZethItem(player, BurningTorch, 35724);
    Require(player.GetItemCount(BurningTorch) == 4, "Missing a building must preserve the burning torch");

    for (auto [entry, guid] : std::array<std::pair<uint32, uint32>,4>{{{20813,27116},{20815,27124},{20816,27128},{20814,27120}}})
    {
        auto& marker = PlacedCreature(map, entry, guid);
        Require(dynamic_cast<SmartAI*>(marker.AI()) != nullptr, "The exact building credit actor must run SmartAI");
        MovePlayer(player, marker);
        uint32 const before = player.GetItemCount(BurningTorch);
        UseZethItem(player, BurningTorch, 35724);
        std::cout << "CASE building=" << entry << " credit=" << player.GetQuestObjectiveData(BurnHorde, entry)
            << " distance=" << player.GetDistance(&marker) << " torches=" << player.GetItemCount(BurningTorch) << std::endl;
        Require(player.GetQuestObjectiveData(BurnHorde, entry) == 1 && player.GetItemCount(BurningTorch) + 1 == before,
            "A native throw must consume one actual torch and give the matching building credit");
    }
    Require(player.GetQuestStatus(BurnHorde) == QUEST_STATUS_COMPLETE, "All four buildings must complete the original quest");
    Reward(player, captain, BurnHorde);
    std::cout << "PASS 10792 native peon loot, forge conversion, four building casts and turn-in\n";
}

void CheckAllianceZeth()
{
    Map map(HellfireMap, 300, 0, DIFFICULTY_NONE);
    auto& commander = PlacedCreature(map, 19409, 23008);
    PlacedCreature(map, 21173, 27851);
    PlacedCreature(map, 21173, 32302);
    LootPlayer player(Session(), map, 10895001, commander.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(63);
    Accept(player, commander, BurnAlliance);
    Require(player.GetQuestStatus(BurnAlliance) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Beacon) == 1,
        "Dabir'ee must supply one original smoke beacon");
    UseZethItem(player, Beacon, 36374);
    Require(!player.GetQuestObjectiveData(BurnAlliance, 22401), "A beacon away from a tower must not credit the quest");
    for (auto [entry, markerGuid, focusGuid] : std::array<std::tuple<uint32,uint32,uint32>,4>{
        {{21182,27910,42806},{22401,32299,42807},{22402,32300,42804},{22403,32301,42805}}})
    {
        auto& marker = PlacedCreature(map, entry, markerGuid);
        auto& focus = PlacedObject(map, focusGuid);
        Require(focus.GetEntry() == 300120 && dynamic_cast<SmartAI*>(marker.AI()) != nullptr,
            "Each real tower must have its installed focus and credit actor");
        MovePlayer(player, focus);
        UseZethItem(player, Beacon, 36374);
        auto spell = sSpellMgr->GetSpellInfo(36374);
        float const range = spell->GetMaxRange(spell->IsPositive());
        std::cout << "CASE tower=" << entry << " credit=" << player.GetQuestObjectiveData(BurnAlliance, entry)
            << " distance=" << player.GetDistance(&marker) << " nativeRange=" << range
            << " LOS=" << player.IsWithinLOSInMap(&marker) << " focusDistance=" << player.GetDistance(&focus)
            << " focusSpawned=" << focus.isSpawned() << " markerAlive=" << marker.IsAlive()
            << " samePhase=" << player.InSamePhase(&marker)
            << " smoke=" << bool(focus.FindNearestGameObject(184661, 12.0f))
            << " fire=" << bool(marker.FindNearestGameObject(183816, 15.0f)) << std::endl;
        Require(player.GetQuestObjectiveData(BurnAlliance, entry) == 1 && player.GetItemCount(Beacon) == 1,
            "Each focus and marker must credit one tower through the actual reusable beacon spell");
        Require(focus.FindNearestGameObject(184661, 12.0f) && marker.FindNearestGameObject(183816, 15.0f),
            "The native smoke beacon and marker fire must be published");
    }
    Require(player.GetQuestStatus(BurnAlliance) == QUEST_STATUS_COMPLETE, "All four towers must complete the original quest");
    Reward(player, commander, BurnAlliance);
    Require(!player.HasItemCount(Beacon), "Dabir'ee must take back the supplied beacon");
    std::cout << "PASS 10895 native beacon focus, four tower credits, smoke/fire objects and turn-in\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool closeLogin = false;
    bool closeCharacters = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        if (sConfigMgr->GetBoolDefault("NativeLevelSixtyRoutes.ZethGorCatalog", false))
            PrintZethCatalog();
        else
        {
            Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
            auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
            auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
            Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
                chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private level-sixty fixture databases");
            LoginDatabase.SetConnectionInfo(login, 1, 1);
            Require(!LoginDatabase.Open(), "Private login pool failed to open");
            closeLogin = true;
            Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
            CharacterDatabase.SetConnectionInfo(chars, 1, 1);
            Require(!CharacterDatabase.Open(), "Private character pool failed to open");
            closeCharacters = true;
            Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
            bool const zeth = sConfigMgr->GetBoolDefault("NativeLevelSixtyRoutes.ZethGorBurn", false);
            uint32 const mapId = zeth ? HellfireMap : BoreanMap;
            dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{mapId,{}}});
            MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{mapId,{}}});
            HashMapHolder<Player>::SetSize(32);
            HashMapHolder<GameObject>::SetSize(32);
            GameTime::UpdateGameTimers();
            if (zeth)
            {
                LoadZethQuestData();
                bool const original = sConfigMgr->GetBoolDefault("NativeLevelSixtyRoutes.ZethGorBaseline", false);
                CheckHordeZeth(original);
                if (!original)
                    CheckAllianceZeth();
            }
            else
            {
                LoadCullerQuestData();
                bool const original = sConfigMgr->GetBoolDefault("NativeLevelSixtyRoutes.CullerBaseline", false);
                CheckCuller(RACE_HUMAN, true, original);
                CheckCuller(RACE_ORC, false, original);
            }
        }
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    if (closeCharacters)
        CharacterDatabase.Close();
    if (closeLogin)
        LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
