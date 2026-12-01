#define main ClassWeaponOfferProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main

#include "GossipDef.h"
#include "NPCPackets.h"
#include "SpellPackets.h"

void AddSC_zangarmarsh();

namespace
{
constexpr uint32 Messenger = 9803, Reagents = 9801, Elixir = 24428, Disguise = 32038, Response = 24573;
constexpr uint32 Ahuurn = 18003, Kuruti = 18197, ZangarmarshMap = 530;

void LoadFeralfen()
{
    auto quests = WorldDatabase.Query(
#include "NativeFeralfenMessenger.inc"
    );
    Require(quests && quests->GetRowCount() == 2, "Both original Feralfen quests must load");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(Messenger + 1);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        Require(bool(addon), "Original quest addon is missing");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->PrevQuestID)
            quest->prevQuests.push_back(quest->PrevQuestID);
        if (quest->Id == Messenger)
        {
            Require(quest->PrevQuestID == Reagents && quest->SourceItemId == Elixir && quest->SourceItemIdCount == 1,
                "The original prerequisite and supplied elixir are required");
            auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
                "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", quest->Id);
            Require(objectives && objectives->GetRowCount() == 2, "Both original item objectives must load");
            for (uint32 expected : {Response, Elixir})
            {
                auto row = objectives->Fetch();
                Require(row[2].GetUInt8() == QUEST_OBJECTIVE_ITEM && row[4].GetUInt32() == expected && row[5].GetUInt32() == 1,
                    "The original items and counts are required");
                quest->LoadQuestObjective(row);
                objectives->NextRow();
            }
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        }
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(17482,18749)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(9801,9803)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(9801,9803)");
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
}

void CheckFeralfen(bool original)
{
    Map map(ZangarmarshMap, 300, 0, DIFFICULTY_NONE);
    auto placer = [&](uint32 entry, uint32 guid)
    {
        auto data = sObjectMgr->GetCreatureData(guid);
        Require(data && data->id == entry && data->mapid == map.GetId(), "Original Feralfen placement is required");
        map.LoadGrid(data->posX, data->posY);
        auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
        Require(actor, "The original NPC did not enter its grid");
        return actor;
    };
    auto giver = placer(Ahuurn, 17482);
    auto elder = placer(Kuruti, 18749);
    auto session = new WorldSession(0, "Feralfen native test", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, 4029803, giver->GetPosition());
    player.SetRace(RACE_DRAENEI);
    player.setFactionForRace(RACE_DRAENEI);
    player.SetLevel(60);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (auto field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    auto move = [&](Creature const& actor)
    {
        auto p = actor.GetPosition();
        map.PlayerRelocation(&player, p.GetPositionX(), p.GetPositionY(), p.GetPositionZ(), p.GetOrientation());
        player.UpdateZone(player.GetZoneId(), player.GetAreaId());
    };
    auto accept = [&]
    {
        move(*giver);
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestGiverGUID = giver->GetGUID();
        packet.QuestID = Messenger;
        session->HandleQuestGiverAcceptQuest(packet);
    };
    auto hello = [&]
    {
        WorldPackets::NPC::Hello packet{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        packet.Unit = elder->GetGUID();
        session->HandleGossipHelloOpcode(packet);
    };
    auto& menu = player.PlayerTalkClass->GetGossipMenu();
    auto select = [&](uint32 stage)
    {
        WorldPackets::NPC::GossipSelectOption packet{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
        packet.GossipUnit = elder->GetGUID();
        packet.GossipID = menu.GetMenuId();
        packet.GossipIndex = stage;
        session->HandleGossipSelectOption(packet);
    };
    auto spell = sSpellMgr->GetSpellInfo(Disguise);
    Require(spell && sDB2Manager.GetAreasForGroup(55) == std::vector<uint32>{3668}, "The original area and disguise catalog is required");
    auto drink = [&]
    {
        Item* item = player.GetItemByEntry(Elixir);
        Require(item && item->IsInWorld(), "The real elixir must be in carried inventory");
        WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
        packet.itemGUID = item->GetGUID();
        packet.bagIndex = item->GetBagSlot();
        packet.slot = item->GetSlot();
        packet.Cast.SpellID = Disguise;
        packet.Cast.Target.Flags = TARGET_FLAG_UNIT;
        packet.Cast.Target.Unit = player.GetGUID();
        session->HandleUseItemOpcode(packet);
        Tick(player, std::max(1500u, spell->CalcCastTime(&player) + 1000));
    };

    Require(giver->hasQuest(Messenger) && giver->hasInvolvedQuest(Messenger) &&
        elder->GetCreatureTemplate()->ScriptID, "The original NPC relations and Kuruti script must load");
    accept();
    Require(player.GetQuestStatus(Messenger) == QUEST_STATUS_NONE, "The preceding reagent quest must gate the offer");
    player.SetRewardedQuest(Reagents);
    accept();
    Require(player.GetQuestStatus(Messenger) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Elixir) == 1,
        "Original acceptance must issue one elixir");
    drink();
    Require(!player.HasAura(Disguise), "The native elixir must be rejected outside its area group");
    move(*elder);
    hello();
    Require(menu.Empty() && !player.HasItemCount(Response), "Kuruti must not offer quest dialogue without the disguise");
    drink();
    Require(player.HasAura(Disguise) && player.GetItemCount(Elixir) == 1, "Native disguise and reusable elixir are required");
    hello();
    Require(bool(menu.GetItem(0)), "The native disguise must open the introductory option");
    auto abandon = [&]
    {
        WorldPackets::Quest::QuestLogRemoveQuest packet{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        packet.Entry = player.FindQuestSlot(Messenger);
        session->HandleQuestLogRemoveQuest(packet);
    };
    if (original)
    {
        select(0);
        select(0);
        select(0);
        Require(player.GetItemCount(Response) == 1, "The original repeated option must reproduce the stale selection");
        abandon();
        Require(player.GetQuestStatus(Messenger) == QUEST_STATUS_NONE && player.HasItemCount(Response),
            "The original route must reproduce the retained response after abandonment");
        std::cout << "EXPECTED_BROKEN 9803 the original option index advanced every stage and abandonment retained the response\n";
        return;
    }

    select(0);
    Require(!menu.GetItem(0) && menu.GetItem(1), "The second native menu must use its own option index");
    select(0);
    Require(menu.GetItem(1) && !player.HasItemCount(Response), "A repeated first option advanced the conversation");
    select(1);
    Require(bool(menu.GetItem(2)), "The final conversation option was not offered");
    player.RemoveAurasDueToSpell(Disguise);
    select(2);
    Require(!player.HasItemCount(Response), "An expired disguise received the response");
    drink();
    Require(player.HasAura(Disguise), "The reusable elixir could not restore the disguise");
    hello();
    select(0);
    select(1);
    Require(bool(menu.GetItem(2)), "The dialogue could not restart after the disguise expired");

    uint8 freeSlot = NULL_SLOT;
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
        if (!player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            ItemPosCountVec position;
            Require(player.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, position, 2589, 1) == EQUIP_ERR_OK &&
                player.StoreNewItem(position, 2589, true), "The fixture could not fill a backpack slot");
            freeSlot = slot;
        }
    Require(freeSlot != NULL_SLOT, "The fixture needs an item to remove after the full-bag check");
    select(2);
    Require(menu.GetItem(2) && !player.HasItemCount(Response), "A full backpack lost the final option or granted the response");
    player.DestroyItem(INVENTORY_SLOT_BAG_0, freeSlot, true);
    select(2);
    Require(player.GetItemCount(Response) == 1 && player.GetQuestStatus(Messenger) == QUEST_STATUS_COMPLETE,
        "Kuruti must provide the response exactly once and complete the original objectives");
    select(2);
    Require(player.GetItemCount(Response) == 1, "Repeated final selection duplicated the response");

    abandon();
    Require(player.GetQuestStatus(Messenger) == QUEST_STATUS_NONE && !player.HasItemCount(Elixir) && !player.HasItemCount(Response),
        "Abandonment retained quest inventory");
    hello();
    Require(menu.Empty(), "The lingering disguise must not offer quest dialogue after abandonment");
    player.DestroyItemCount(2589, player.GetItemCount(2589), true);
    player.RemoveAurasDueToSpell(Disguise);
    accept();
    move(*elder);
    drink();
    Require(player.HasAura(Disguise), "The original disguise could not be reapplied after reaccepting");
    hello();
    select(0);
    select(1);
    select(2);
    Require(player.GetItemCount(Response) == 1, "The real dialogue could not be retried after abandonment");
    move(*giver);
    auto quest = sQuestDataStore->GetQuestTemplate(Messenger);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = giver->GetGUID();
    reward.QuestID = Messenger;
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
    Require(player.GetQuestRewardStatus(Messenger) && !player.HasItemCount(Response) && !player.HasItemCount(Elixir),
        "Anchorite Ahuurn did not reward the quest and consume both native items");
    std::cout << "PASS 9803 native elixir area gate, three gossip steps, expired disguise, full bags, abandonment, retry and turn-in\n";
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Feralfen fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{530,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{530,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_zangarmarsh();
        sScriptMgr->SwapScriptContext(true);
        LoadFeralfen();
        CheckFeralfen(sConfigMgr->GetBoolDefault("NativeFeralfenMessenger.Original", false));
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
