#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "QuestPackets.h"
#include "SpellPackets.h"

namespace
{
constexpr uint32 DarkMinistry = 27979, MountainLord = 27986, Combine = 88259, Tripetricine = 62828;
constexpr uint32 Hansel = 14627, HanselSpawn = 178312;
constexpr uint32 Ministers[][3] = {{47309,178903,62825}, {47310,178916,62823}, {47311,178863,62824}};

void LoadSpherules()
{
    auto quests = WorldDatabase.Query(
#include "NativeSearingGorgeSpherules.inc"
    );
    Require(quests && quests->GetRowCount() == 2, "The original Dark Ministry and its follow-up must exist");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(MountainLord + 1);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        auto objective = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u", quest->Id);
        Require(bool(addon), "The original spherule quest addon is required");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->Id == DarkMinistry)
        {
            Require(objective && objective->GetRowCount() == 1 && objective->Fetch()[4].GetUInt32() == Tripetricine,
                "The actual Tripetricine must remain the only delivery objective");
            quest->LoadQuestObjective(objective->Fetch());
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        }
        else
        {
            Require(quest->PrevQuestID == DarkMinistry, "The original handoff must follow Dark Ministry");
            quest->prevQuests.push_back(DarkMinistry);
        }
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(178312,178903,178916,178863)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27979,27986)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=27979");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(47309,47310,47311)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sWorld->setRate(RATE_DROP_ITEM_NORMAL, sConfigMgr->GetFloatDefault("Rate.Drop.Item.Normal", 1));
    sWorld->setRate(RATE_DROP_ITEM_POOR, sConfigMgr->GetFloatDefault("Rate.Drop.Item.Poor", 1));
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() >= 3, "The three native corpse tables must load");
}

void UseSpherule(LootPlayer& player, uint32 entry)
{
    auto* tool = player.GetItemByEntry(entry);
    Require(tool && tool->IsInWorld() && player.CanUseItem(tool) == EQUIP_ERR_OK, "The real reagent item must be carried");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = tool->GetGUID();
    use.bagIndex = tool->GetBagSlot();
    use.slot = tool->GetSlot();
    use.Cast.SpellID = Combine;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = player.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 4000);
}

void CheckSpherules(Races race, uint64 guid)
{
    Map map(0, 300, 0, DIFFICULTY_NONE);
    auto actor = [&](uint32 entry, uint32 spawn)
    {
        auto data = sObjectMgr->GetCreatureData(spawn);
        Require(data && data->id == entry && data->mapid == 0, "An original Searing Gorge actor placement is missing");
        map.LoadGrid(data->posX, data->posY);
        auto creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, entry, spawn));
        Require(creature && creature->GetZoneId() == 51, "The original actor must spawn in Searing Gorge");
        return creature;
    };
    auto giver = actor(Hansel, HanselSpawn);
    auto session = new WorldSession(0, "Spherule probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, guid, giver->GetPosition());
    player.SetLevel(50);
    player.SetRace(race);
    player.setFactionForRace(race);
    player.InitDisplayIds();
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    auto move = [&](Creature const& target)
    {
        map.PlayerRelocation(&player, target.GetPositionX() + 1, target.GetPositionY(), target.GetPositionZ(), target.GetOrientation());
    };
    auto accept = [&](uint32 quest)
    {
        move(*giver);
        WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        accept.QuestGiverGUID = giver->GetGUID();
        accept.QuestID = quest;
        session->HandleQuestGiverAcceptQuest(accept);
    };
    accept(MountainLord);
    Require(player.GetQuestStatus(MountainLord) == QUEST_STATUS_NONE, "The real follow-up requires the Dark Ministry reward");
    accept(DarkMinistry);
    Require(player.GetQuestStatus(DarkMinistry) == QUEST_STATUS_INCOMPLETE, "Hansel failed to offer the real Dark Ministry quest");
    auto collect = [&](uint32 entry, uint32 spawn, uint32 reagent, bool withPet)
    {
        auto minister = actor(entry, spawn);
        Require(player.HasQuestForItem(reagent), "Original source metadata does not admit a needed reagent");
        for (unsigned attempt = 0; attempt < 16 && !player.HasItemCount(reagent); ++attempt)
        {
            move(*minister);
            if (!minister->IsAlive())
            {
                minister->RemoveCorpse(false);
                minister->Respawn();
            }
            Require(minister->IsAlive(), "Original Minister must be alive before the actual kill");
            if (withPet)
            {
                LootPet pet(player, map);
                pet.SetOwnerGUID(ObjectGuid::Empty);
                player.SetMinion(&pet, true);
                pet.SetOwnerGUID(player.GetGUID());
                pet.setFaction(player.getFaction());
                player.DealDamage(minister, 1);
                pet.DealDamage(minister, std::max(minister->GetHealth(), minister->GetHealth(&pet)));
                player.SetMinion(&pet, false);
            }
            else
                player.DealDamage(minister, std::max(minister->GetHealth(), minister->GetHealth(&player)));
            Require(minister->getDeathState() == CORPSE, "An actual original Minister death must provide the corpse");
            WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
            open.Unit = minister->GetGUID();
            session->HandleLootUnit(open);
            Require(player.GetLootGUID() == minister->GetGUID() && minister->isTappedBy(&player),
                "The actual kill must let the eligible player open the corpse");
            // The corpse sends its shared quest loot in addition to the player's personal loot response.
            Loot& loot = minister->loot;
            WorldPackets::Loot::LootResponse response;
            loot.BuildLootResponse(response, &player, ALL_PERMISSION);
            for (auto const& slot : response.Items)
                if (slot.Loot.ItemID == reagent)
                {
                    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                    take.Loot.emplace_back(loot.GetGUID(), slot.LootListID);
                    session->HandleAutostoreLootItemOpcode(take);
                }
            session->DoLootRelease(minister->GetGUID());
        }
        Require(player.GetItemCount(reagent) == 1 && !player.HasQuestForItem(reagent), "The named corpse must yield exactly its original spherule");
    };
    collect(Ministers[0][0], Ministers[0][1], Ministers[0][2], false);
    UseSpherule(player, Ministers[0][2]);
    Require(player.GetItemCount(Ministers[0][2]) == 1 && !player.HasItemCount(Tripetricine), "Native spell must preserve a spherule when other reagents are missing");
    collect(Ministers[1][0], Ministers[1][1], Ministers[1][2], true);
    collect(Ministers[2][0], Ministers[2][1], Ministers[2][2], false);
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
    {
        if (player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            continue;
        ItemPosCountVec destination;
        Require(player.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, destination, 25, 1) == EQUIP_ERR_OK &&
            player.StoreNewItem(destination, 25, true), "Could not fill the actual backpack before combining the reagents");
    }
    UseSpherule(player, Ministers[2][2]);
    for (auto const& minister : Ministers)
        Require(player.GetItemCount(minister[2]) == 1, "A full-bag spell failure must leave the genuine reagents available for retry");
    Require(!player.HasItemCount(Tripetricine), "A full bag must reject the native item-creation spell");
    player.DestroyItemCount(25, 1, true);
    UseSpherule(player, Ministers[2][2]);
    for (auto const& minister : Ministers)
        Require(!player.HasItemCount(minister[2]), "The original combination must consume every actual reagent");
    Require(player.GetItemCount(Tripetricine) == 1 && player.GetQuestStatus(DarkMinistry) == QUEST_STATUS_COMPLETE,
        "The actual combination must store one Tripetricine and complete Dark Ministry");
    move(*giver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = giver->GetGUID();
    reward.QuestID = DarkMinistry;
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(DarkMinistry) && !player.HasItemCount(Tripetricine), "Hansel must consume the actual combined item at reward");
    accept(MountainLord);
    Require(player.GetQuestStatus(MountainLord) == QUEST_STATUS_COMPLETE, "The actual handoff to Mountain-Lord Rendan failed to open");
    std::cout << "PASS Dark Ministry genuine deaths, pet final blow, three actual corpse loots, full-bag retry, native combination, reward and follow-up for faction " << unsigned(race) << '\n';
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
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages did not load");
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Native reward must use the isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadSpherules();
        CheckSpherules(RACE_HUMAN, 2797901);
        CheckSpherules(RACE_ORC, 2797902);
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
