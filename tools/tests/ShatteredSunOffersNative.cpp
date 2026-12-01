#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include "MovementPackets.h"

namespace
{
constexpr uint32 MagistrixQuest = 11526, SunfuryQuest = 11877, LegionScroll = 34420, LegionPortal = 45038, AttackPlans = 35231;

void LoadShatteredSun()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(11526,11550,11877,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(11526,11877,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=530 "
        "AND guid IN(8719,42295,42718,21046,21047)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=530 AND guid=42733");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(11526,11877)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(11526,11877)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry=18853 AND Reference=0");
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
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original Sunfury corpse loot must load");
}

void UseScroll(LootPlayer& player)
{
    auto item = player.GetItemByEntry(LegionScroll);
    auto info = sSpellMgr->GetSpellInfo(LegionPortal);
    Require(item && item->IsInWorld() && info, "The native portal use requires the genuine Captured Legion Scroll");
    WaitForItem(player, LegionPortal);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = LegionPortal;
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, info->CalcCastTime(&player) + 600);
}

void CheckMagistrix(Map& map, bool original)
{
    auto& theris = PlacedCreature(map, 24967, 8719);
    auto& seyla = PlacedCreature(map, 24937, 42718);
    LootPlayer player(Session(), map, 11526001, theris.GetPosition());
    InitializePlayer(player, RACE_ORC);
    player.SetLevel(69);
    Accept(player, theris, MagistrixQuest);
    Require(player.GetQuestStatus(MagistrixQuest) == QUEST_STATUS_NONE, "The Missing Magistrix must require level 70");
    player.SetLevel(70);
    Accept(player, theris, MagistrixQuest);
    if (original)
    {
        Require(player.GetQuestStatus(MagistrixQuest) == QUEST_STATUS_NONE && !player.HasItemCount(LegionScroll),
            "The original intro prerequisite must block this genuine offer");
        std::cout << "EXPECTED_BROKEN 11526 unavailable Isle introduction blocks the quest\n";
        return;
    }

    Require(player.GetQuestStatus(MagistrixQuest) != QUEST_STATUS_NONE && player.HasItemCount(LegionScroll) &&
        !player.GetQuestRewardStatus(11550), "Theris must offer the quest and original scroll without the obsolete introduction");
    UseScroll(player);
    Require(!player.IsBeingTeleported() && player.HasItemCount(LegionScroll), "The original spell focus must reject a remote scroll use");
    auto& focus = PlacedObject(map, 42733);
    Require(focus.GetEntry() == 300156 && focus.GetGOInfo()->spellFocus.spellFocusType == 1484, "Expected the original Legion portal focus");
    MovePlayer(player, focus);
    UseScroll(player);
    Require(player.IsBeingTeleportedNear() && player.GetTeleportDest().GetExactDist(833.319f, 2512.91f, 292.2f) < 0.1f,
        "The genuine scroll must send the original Kil'jaeden destination");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    Require(!player.IsBeingTeleported() && player.GetExactDist(833.319f, 2512.91f, 292.2f) < 0.1f &&
        player.IsWithinDistInMap(&seyla, 60.0f), "The client acknowledgement must land at the real destination near Seyla");
    Reward(player, seyla, MagistrixQuest);
    Require(!player.HasItemCount(LegionScroll), "Seyla must take the original scroll at reward");
    std::cout << "PASS 11526 level gate, remote scroll failure, actual portal transfer and acknowledgement, and Seyla reward\n";
}

void LootPlans(LootPlayer& player, Creature& elf, Unit& killer)
{
    MovePlayer(player, elf);
    killer.DealDamage(&elf, std::max(elf.GetHealth(), elf.GetHealth(&killer)));
    Tick(player, 150);
    Require(!elf.IsAlive() && !player.HasItemCount(AttackPlans), "The plans must still require the genuine corpse loot");
    player.SendLoot(elf.GetGUID(), LOOT_CORPSE);
    Loot& loot = elf.IsPersonal() ? player.personalLoot[elf.GetGUID()] : elf.loot;
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    auto plan = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& item) { return item.Loot.ItemID == AttackPlans; });
    Require(plan != response.Items.end(), "An eligible Sunfury corpse must expose the actual plans");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot.GetGUID(), plan->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.HasItemCount(AttackPlans) && player.GetQuestStatus(SunfuryQuest) == QUEST_STATUS_COMPLETE,
        "Looting the plans must satisfy the original daily objective");
    player.GetSession()->DoLootRelease(elf.GetGUID());
}

void CheckSunfury(Map& map, bool original)
{
    auto& torvos = PlacedCreature(map, 25140, 42295);
    LootPlayer player(Session(), map, 11877001, torvos.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    Require(!LootTemplates_Creature.HaveQuestLootForPlayer(18853, &player), "Unrelated players cannot loot the quest-only plans");
    Accept(player, torvos, SunfuryQuest);
    if (original)
    {
        Require(player.GetQuestStatus(SunfuryQuest) == QUEST_STATUS_NONE && !player.GetQuestRewardStatus(11550),
            "The original intro prerequisite must block Torvos's daily");
        std::cout << "EXPECTED_BROKEN 11877 unavailable Isle introduction blocks the daily\n";
        return;
    }
    Require(player.GetQuestStatus(SunfuryQuest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestRewardStatus(11550),
        "Torvos's daily must be available to a level 70 character");
    for (Rates rate : {RATE_DROP_ITEM_POOR,RATE_DROP_ITEM_NORMAL,RATE_DROP_ITEM_UNCOMMON,RATE_DROP_ITEM_RARE,
        RATE_DROP_ITEM_EPIC,RATE_DROP_ITEM_LEGENDARY,RATE_DROP_ITEM_ARTIFACT})
        sWorld->setRate(rate, 1000.0f);
    auto& first = PlacedCreature(map, 18853, 21046);
    MovePlayer(player, first);
    {
        ResearchPet pet(player, map);
        pet.setFaction(player.getFaction());
        LootPlans(player, first, pet);
    }
    Abandon(player, SunfuryQuest);
    Require(!player.HasItemCount(AttackPlans) && !LootTemplates_Creature.HaveQuestLootForPlayer(18853, &player),
        "Abandonment must remove the plans and disable quest corpse loot");
    Accept(player, torvos, SunfuryQuest);
    Require(player.GetQuestStatus(SunfuryQuest) == QUEST_STATUS_INCOMPLETE, "A new attempt must need a new copy of the plans");
    auto& second = PlacedCreature(map, 18853, 21047);
    LootPlans(player, second, player);
    MovePlayer(player, torvos);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = SunfuryQuest;
    reward.QuestGiverGUID = torvos.GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(!player.HasItemCount(AttackPlans) && player.HasItemCount(35232) &&
        player.GetDailyQuestStatus(SunfuryQuest) == QUEST_STATUS_REWARDED, "Torvos must reward and consume the real plans");
    std::cout << "PASS 11877 original pet and player corpse loot, abandonment, retry, and daily reward\n";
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Shattered Sun fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(1024);
        GameTime::UpdateGameTimers();
        LoadShatteredSun();
        Map map(MapId, 300, 0, DIFFICULTY_NONE);
        bool const original = sConfigMgr->GetBoolDefault("NativeShatteredSunOffers.Original", false);
        CheckMagistrix(map, original);
        CheckSunfury(map, original);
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
