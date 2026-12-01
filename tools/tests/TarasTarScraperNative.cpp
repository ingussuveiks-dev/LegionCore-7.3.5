#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_ungoro_crater();

namespace
{
constexpr uint32 StickyQuest = 24737, RareQuest = 24699;
constexpr uint32 Scraper = 50742, RareScraper = 50746, StickyTar = 11834, RareTar = 50374;
constexpr uint32 Scrape = 71969, ScrapeRare = 71978;
constexpr uint32 TaraSpawn = 176515, RareSpawn = 178028;
constexpr uint32 TarSpawns[] = {176581, 177498, 177523, 177048, 177299, 177508, 177650, 177143};

struct ScraperProbePet : LootPet
{
    ScraperProbePet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadTarQuests(bool original)
{
    auto quests = WorldDatabase.Query(
#include "NativeTarasTarScraper.inc"
    );
    Require(quests && quests->GetRowCount() == 2, "Both native tar quests must exist");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(StickyQuest + 1);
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
        Require(addon && objective && objective->GetRowCount() == 1, "Original tar quest requirements must load");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->PrevQuestID)
            quest->prevQuests.push_back(quest->PrevQuestID);
        quest->LoadQuestObjective(objective->Fetch());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE guid IN(176515,178028,176581,177498,177523,177048,177299,177508,177650,177143)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
        "WHERE entryorguid IN(6517,6518,6519,6527,38307) AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(24699,24737)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(24699,24737)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(71969,71978)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(6517,6518,6519,6527,38307)");
    if (original)
        WorldDatabase.DirectExecute("DELETE FROM spell_script_names WHERE ScriptName='spell_taras_tar_scraper'");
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
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() >= 4, "Original tar beasts' loot must load");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_ungoro_crater();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

void UseScraper(LootPlayer& player, Creature& target, bool rare = false)
{
    uint32 const spell = rare ? ScrapeRare : Scrape;
    Item* item = player.GetItemByEntry(rare ? RareScraper : Scraper);
    Require(item && item->IsInWorld() && player.CanUseItem(item) == EQUIP_ERR_OK, "The actually carried quest scraper is required");
    player.RemoveSpellCooldown(spell);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(spell));
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = spell;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 4000);
}

void CheckTarQuests(bool original)
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto actor = [&](uint32 guid)
    {
        auto data = sObjectMgr->GetCreatureData(guid);
        Require(data && data->mapid == 1, "An original Un'Goro actor placement is missing");
        map.LoadGrid(data->posX, data->posY);
        auto creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, data->id, guid));
        Require(creature && creature->GetZoneId() == 490, "The original actor must spawn in Un'Goro Crater");
        return creature;
    };
    auto tara = actor(TaraSpawn);
    auto session = [] { return new WorldSession(0, "Tar scraper probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    LootPlayer player(session(), map, 2473701, tara->GetPosition());
    LootPlayer visitor(session(), map, 2473702, tara->GetPosition());
    for (LootPlayer* tester : {&player, &visitor})
    {
        tester->SetLevel(55);
        tester->SetRace(RACE_HUMAN);
        tester->setFactionForRace(RACE_HUMAN);
        tester->InitDisplayIds();
        tester->GetReputationMgr().LoadFromDB({});
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            tester->SetFloatValue(field, 1.0f);
    }
    auto move = [&](LootPlayer& tester, Creature& destination)
    {
        map.PlayerRelocation(&tester, destination.GetPositionX() + 1, destination.GetPositionY(), destination.GetPositionZ(), 0.0f);
        tester.UpdateZone(490, tester.GetAreaId());
    };
    auto accept = [&](LootPlayer& tester, uint32 quest)
    {
        move(tester, *tara);
        WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        accept.QuestGiverGUID = tara->GetGUID();
        accept.QuestID = quest;
        tester.GetSession()->HandleQuestGiverAcceptQuest(accept);
    };
    auto reward = [&](uint32 quest, uint32 tool)
    {
        move(player, *tara);
        Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && tara->hasInvolvedQuest(quest), "Tara must see the actual completed quest");
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestGiverGUID = tara->GetGUID();
        reward.QuestID = quest;
        auto templ = sQuestDataStore->GetQuestTemplate(quest);
        if (templ->RewardChoiceItemId[0])
            reward.ItemChoiceID = templ->RewardChoiceItemId[0];
        else if (templ->PackageID)
        {
            if (auto choices = sDB2Manager.GetQuestPackageItems(templ->PackageID))
                for (auto choice : *choices)
                    if (player.CanSelectQuestPackageItem(choice))
                    {
                        reward.ItemChoiceID = choice->ItemID;
                        break;
                    }
            if (!reward.ItemChoiceID)
                if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(templ->PackageID); fallback && !fallback->empty())
                    reward.ItemChoiceID = fallback->front()->ItemID;
            Require(reward.ItemChoiceID, "The original Gormashh reward package requires a real selection");
        }
        player.GetSession()->HandleQuestGiverChooseReward(reward);
        if (!player.GetQuestRewardStatus(quest) || player.HasItemCount(tool))
            throw std::runtime_error("Native reward or scraper cleanup failed for quest " + std::to_string(quest) +
                " with choice " + std::to_string(reward.ItemChoiceID));
    };
    accept(player, RareQuest);
    Require(player.GetQuestStatus(RareQuest) == QUEST_STATUS_NONE, "Gormashh must wait for Super Sticky's reward");
    accept(player, StickyQuest);
    Require(player.GetQuestStatus(StickyQuest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Scraper), "Tara did not issue her original scraper");
    move(player, *tara);
    UseScraper(player, *tara);
    if (original)
    {
        Require(player.GetItemCount(StickyTar) == 1 && tara->IsAlive(), "Original scraper must create tar from a living unrelated actor");
        std::cout << "EXPECTED_BROKEN the original scraper creates native tar while aimed at living Tara\n";
        return;
    }
    Require(!player.HasItemCount(StickyTar), "The scraper extracted tar from a living unrelated actor");
    auto first = actor(TarSpawns[0]);
    move(player, *first);
    UseScraper(player, *first);
    Require(!player.HasItemCount(StickyTar), "A living tar elemental gave quest credit");
    accept(visitor, StickyQuest);
    Require(visitor.HasItemCount(Scraper), "The second native player must carry her own scraper");
    move(visitor, *first);

    for (unsigned index = 0; index < std::size(TarSpawns); ++index)
    {
        auto source = actor(TarSpawns[index]);
        move(player, *source);
        if (index == 0)
        {
            ScraperProbePet pet(player, map);
            pet.DealDamage(source, std::max(source->GetHealth(), source->GetHealth(&pet)));
        }
        else if (index == 1)
        {
            move(visitor, *source);
            Group party;
            party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(24737, 0);
            for (auto member : {&player, &visitor})
            {
                Group::MemberSlot slot;
                slot.Guid = member->GetGUID();
                slot.Class = member->getClass();
                const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
                member->SetGroup(&party, 0);
            }
            sGroupMgr->AddGroup(&party);
            player.DealDamage(source, std::max(source->GetHealth(), source->GetHealth(&player)));
            UseScraper(visitor, *source);
            UseScraper(visitor, *source);
            player.SetGroup(nullptr);
            visitor.SetGroup(nullptr);
            sGroupMgr->RemoveGroup(&party);
            Require(visitor.GetItemCount(StickyTar) == 1, "A nearby eligible teammate must receive one independent sample");
        }
        else
            player.DealDamage(source, std::max(source->GetHealth(), source->GetHealth(&player)));
        Require(source->getDeathState() == CORPSE && source->isTappedBy(&player), "The real player or pet kill did not leave an eligible corpse");
        if (index == 0)
        {
            UseScraper(visitor, *source);
            Require(!visitor.HasItemCount(StickyTar), "An unrelated player harvested the owner's corpse");
            for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
            {
                if (player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    continue;
                ItemPosCountVec destination;
                Require(player.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, destination, 25, 1) == EQUIP_ERR_OK &&
                    player.StoreNewItem(destination, 25, true), "Could not fill the actual backpack");
            }
            UseScraper(player, *source);
            Require(!player.HasItemCount(StickyTar) && source->getDeathState() == CORPSE, "Full-bag use consumed the target or awarded phantom tar");
            auto filler = player.GetItemByEntry(25);
            Require(filler, "An actual backpack slot must be freed");
            player.DestroyItem(filler->GetBagSlot(), filler->GetSlot(), true);
        }
        UseScraper(player, *source);
        Require(player.GetItemCount(StickyTar) == index + 1 && source->getDeathState() == CORPSE,
            "The native spell did not store exactly one sample from the genuine corpse");
        UseScraper(player, *source);
        Require(player.GetItemCount(StickyTar) == index + 1, "One corpse provided duplicate tar to the same player");
    }
    reward(StickyQuest, Scraper);
    player.DestroyItemCount(25, player.GetItemCount(25), true);
    accept(player, RareQuest);
    Require(player.GetQuestStatus(RareQuest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(RareScraper), "Tara's reward did not unlock the original rare scraper");
    auto gormashh = actor(RareSpawn);
    move(player, *gormashh);
    UseScraper(player, *gormashh, true);
    Require(!player.HasItemCount(RareTar), "Gormashh provided tar before dying");
    move(player, *first);
    UseScraper(player, *first, true);
    Require(!player.HasItemCount(RareTar), "An ordinary tar corpse provided Gormashh's sample");
    move(player, *gormashh);
    gormashh->AI()->AttackStart(&player);
    Require(gormashh->getVictim() == &player, "The restored Gormashh AI must engage the real player");
    player.DealDamage(gormashh, std::max(gormashh->GetHealth(), gormashh->GetHealth(&player)));
    UseScraper(player, *gormashh, true);
    Require(player.GetItemCount(RareTar) == 1, "Native corpse use did not store Gormashh's single sample");
    reward(RareQuest, RareScraper);
    std::cout << "PASS Tara's actual two offers, living and wrong targets, pet and group taps, full-bag retry, all eight genuine samples and both native rewards\n";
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
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeTarasTarScraper.Baseline", false);
        LoadTarQuests(original);
        CheckTarQuests(original);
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
