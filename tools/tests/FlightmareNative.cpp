#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

void AddSC_the_barrens();

namespace
{
constexpr uint32 QuestId = 24631;
constexpr uint32 Hook = 50031;
constexpr uint32 HookShot = 70885;
constexpr uint32 Gryphon = 37978;
constexpr uint32 Mercenary = 37977;
constexpr ObjectGuid::LowType TomusaSpawn = 90830;

void LoadFlightmare()
{
    auto rows = WorldDatabase.Query(
#include "NativeFlightmare.inc"
    );
    Require(rows && rows->GetRowCount() == 2, "Flightmare and its next quest must be present");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(24633);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(rows->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=24631 ORDER BY StorageIndex");
    Require(objectives && objectives->GetRowCount() == 2, "Expected the dismounted rider and hook objectives");
    do
        indexed[QuestId]->LoadQuestObjective(objectives->Fetch());
    while (objectives->NextRow());
    indexed[QuestId]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_DELIVER);
    auto addon = WorldDatabase.Query("SELECT PrevQuestID FROM quest_template_addon WHERE ID=24632");
    Require(addon && addon->Fetch()[0].GetUInt32() == QuestId, "The following quest is not linked to Flightmare");
    indexed[24632]->prevQuests.push_back(addon->Fetch()[0].GetInt32());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=90830 OR id=37978");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(37977,37978)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=37978");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=37978");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(37977,37978)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry=70885");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(24631,24632)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=24631");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry=37977";
    auto loaded = (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    loot = original;
    Require(loaded > 0, "The mercenary's ordinary loot did not load");
}

void Move(Map& map, LootPlayer& player, Position const& position)
{
    map.PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
}

void CheckFlightmare()
{
    auto start = sObjectMgr->GetCreatureData(TomusaSpawn);
    Require(start && start->id == 37909 && start->mapid == 1, "Tomusa's original placement is unavailable");
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Flightmare native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, QuestId, {start->posX, start->posY, start->posZ, start->orientation});
    auto otherSession = new WorldSession(0, "Flightmare outsider", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer outsider(otherSession, map, QuestId + 1, player.GetPosition());
    outsider.SetRace(RACE_ORC);
    outsider.setFactionForRace(RACE_ORC);
    outsider.SetLevel(40);
    player.SetRace(RACE_ORC);
    player.setFactionForRace(RACE_ORC);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    player.SetLevel(40);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    auto tomusa = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, start->id, TomusaSpawn));
    Require(tomusa && tomusa->hasQuest(QuestId) && tomusa->hasInvolvedQuest(QuestId), "Tomusa does not offer and receive Flightmare");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = QuestId;
    accept.QuestGiverGUID = tomusa->GetGUID();
    session->HandleQuestGiverAcceptQuest(accept);
    auto quest = sQuestDataStore->GetQuestTemplate(QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Hook, 1, false),
        "The original accept packet did not grant Tomusa's Hook");
    auto placements = WorldDatabase.Query("SELECT guid FROM creature WHERE id=37978 ORDER BY guid");
    Require(placements && placements->GetRowCount() >= 5, "Five original Triumph War Gryphons are required");
    for (uint32 count = 0; count < 5; ++count, placements->NextRow())
    {
        auto guid = placements->Fetch()[0].GetUInt32();
        auto spawn = sObjectMgr->GetCreatureData(guid);
        map.LoadGrid(spawn->posX, spawn->posY);
        auto gryphon = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Gryphon, guid));
        Require(gryphon && gryphon->IsAlive() && gryphon->GetVehicleKit(), "The original flying vehicle did not spawn");
        auto vehicle = gryphon->GetVehicleKit();
        auto tick = [&](Creature* rider, uint32 duration)
        {
            for (uint32 elapsed = 0; elapsed < duration; elapsed += 50)
            {
                gryphon->Update(50);
                if (rider)
                    rider->Update(50);
                player.Unit::Update(50);
                map.MoveAllCreaturesInMoveList();
            }
        };
        std::list<Creature*> riders;
        gryphon->GetCreatureListWithEntryInGrid(riders, Mercenary, 5.0f);
        Creature* rider = nullptr;
        for (Creature* candidate : riders)
            if (auto summon = candidate->ToTempSummon(); summon && summon->GetSummonerGUID() == gryphon->GetGUID() && summon->IsAlive())
            {
                rider = candidate;
                break;
            }
        tick(rider, 300);
        Require(rider && rider == vehicle->GetPassenger(0) && rider->GetVehicleBase() == gryphon,
            "The original seat does not contain its live Wildhammer passenger");
        float departureZ = gryphon->GetPositionZ();
        Move(map, player, gryphon->GetNearPosition(4.0f, 0.0f));
        if (count == 0)
        {
            Move(map, outsider, player.GetPosition());
            Require(outsider.CastSpell(gryphon, HookShot, false) != SPELL_CAST_OK && gryphon->IsAlive(),
                "A player outside Flightmare could hook down the gryphon");
            Require(player.CastSpell(rider, HookShot, false) != SPELL_CAST_OK && rider->GetVehicleBase() == gryphon,
                "Hook Shot accepted the seated mercenary instead of the gryphon");
        }
        auto item = player.GetItemByEntry(Hook);
        WorldPackets::Spells::ItemUse hook{WorldPacket(CMSG_USE_ITEM)};
        hook.bagIndex = item->GetBagSlot();
        hook.slot = item->GetSlot();
        hook.itemGUID = item->GetGUID();
        hook.Cast.SpellID = HookShot;
        hook.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, HookShot, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
        hook.Cast.Target.Flags = TARGET_FLAG_UNIT;
        hook.Cast.Target.Unit = gryphon->GetGUID();
        session->HandleUseItemOpcode(hook);
        tick(rider, 4000);
        std::cout << "CASE Flightmare guid=" << guid << " flyingZ=" << departureZ << " riderZ=" << rider->GetPositionZ()
            << " vehicleAlive=" << gryphon->IsAlive() << " seated=" << (rider->GetVehicleBase() != nullptr)
            << " riderAlive=" << rider->IsAlive() << std::endl;
        Require(!gryphon->IsAlive() && rider->IsAlive() && !rider->GetVehicleBase(), "Hook Shot did not unseat a living mercenary");
        Require(!rider->IsFlying() && std::abs(rider->GetPositionZ() - rider->GetHeight(rider->GetPositionX(), rider->GetPositionY(), rider->GetPositionZ(), true, 80.0f)) < 1.0f,
            "The mercenary never reached a grounded combat position");
        Require(player.GetQuestObjectiveData(QuestId, Mercenary) == count, "Hook Shot awarded credit before the mercenary died");
        Move(map, player, rider->GetPosition());
        rider->LowerPlayerDamageReq(uint32(rider->GetMaxHealth()));
        rider->SetLootRecipient(&player);
        if (count == 0)
        {
            LootPet pet(player, map);
            pet.setFaction(player.getFaction());
            pet.Kill(rider, false);
        }
        else
            player.Kill(rider, false);
        Tick(player, 1000);
        Require(player.GetQuestObjectiveData(QuestId, Mercenary) == count + 1, "A real rider death did not award Flightmare credit");
    }
    Require(player.CanRewardQuest(quest, false), "Five mercenary deaths did not complete Flightmare");
    Move(map, player, tomusa->GetPosition());
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = QuestId;
    reward.QuestGiverGUID = tomusa->GetGUID();
    if (quest->m_rewChoiceItemsCount)
        reward.ItemChoiceID = quest->RewardChoiceItemId[0];
    else if (auto choices = sDB2Manager.GetQuestPackageItems(quest->PackageID))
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
    Require(player.GetQuestRewardStatus(QuestId) && !player.HasItemCount(Hook, 1, false) &&
        player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(24632), false), "Tomusa's native reward or follow-up failed");
    std::cout << "PASS five original gryphons, grounded mercenaries, player and pet credit, Tomusa reward and follow-up\n";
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
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_the_barrens();
        sScriptMgr->SwapScriptContext(true);
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Flightmare fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadFlightmare();
        CheckFlightmare();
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
