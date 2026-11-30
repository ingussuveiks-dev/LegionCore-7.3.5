#define main SupplyChestsProbeMain
#include "QuestSupplyChestsNative.cpp"
#undef main

#include "GossipData.h"
#include "GossipDef.h"
#include "NPCPackets.h"
#include "OtaWenUprising.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"

void AddSC_ashenvale();

namespace
{
using namespace OtaWenUprising;
constexpr uint32 Previous = 26481;
constexpr uint32 Krolg = 3897;
constexpr uint32 KrolgSpawn = 113877;
constexpr uint32 Raene = 3691;
constexpr uint32 RaeneSpawn = 112498;

Quest const* LoadTruePower(bool baseline)
{
    auto rows = WorldDatabase.Query(
#include "NativeTruePowerOfTheRod.inc"
    );
    Require(rows && rows->GetRowCount() == 2, "The original quest and predecessor are required");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(QuestId + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    auto quest = quests[QuestId];
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=26482");
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=26482");
    Require(addon && objectives && objectives->GetRowCount() == 1 && objectives->Fetch()[0].GetUInt32() == 251990 &&
        objectives->Fetch()[4].GetUInt32() == (baseline ? Raene : Credit) && objectives->Fetch()[5].GetUInt32() == 1,
        "Expected the original objective slot and the selected credit");
    quest->LoadQuestTemplateAddon(addon->Fetch());
    quest->prevQuests.push_back(Previous);
    quest->LoadQuestObjective(objectives->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    Require(quest->SourceItemId == Rod && quest->PrevQuestID == Previous, "The real preceding quest and modified Rod are required");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(112437,113877,112498)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=26482");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=26482");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(10537,10538,10539)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(10537,10539)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID IN(14575,14576,14577)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!baseline)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_ashenvale();
        sScriptMgr->SwapScriptContext(true);
    }
    return quest;
}

void UseRod(LootPlayer& player, uint32 entry, uint32 spell)
{
    auto item = player.GetItemByEntry(entry);
    auto info = sSpellMgr->GetSpellInfo(spell);
    Require(item && info, "The appropriate original Rod and spell must be present");
    WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
    packet.bagIndex = item->GetBagSlot();
    packet.slot = item->GetSlot();
    packet.itemGUID = item->GetGUID();
    packet.Cast.SpellID = spell;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, spell, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_UNIT;
    packet.Cast.Target.Unit = player.GetGUID();
    player.GetSession()->HandleUseItemOpcode(packet);
    Tick(player, info->CalcCastTime(&player) + 500);
}

void CheckTruePower(Quest const* quest, bool baseline)
{
    auto position = [](uint32 guid)
    {
        auto data = sObjectMgr->GetCreatureData(guid);
        Require(data && data->mapid == 1, "One of the original actors is absent");
        return Position{data->posX, data->posY, data->posZ, data->orientation};
    };
    auto hut = position(KrolgSpawn);
    auto cage = position(OtaSpawn);
    auto tower = position(RaeneSpawn);
    Map ashenvale(1, 300, 0, DIFFICULTY_NONE);
    LootPlayer owner(SupplySession(), ashenvale, 2648201, hut);
    LootPlayer visitor(SupplySession(), ashenvale, 2648202, cage);
    for (auto player : {&owner, &visitor})
    {
        player->SetRace(RACE_NIGHTELF);
        player->setFactionForRace(RACE_NIGHTELF);
        player->SetLevel(28);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
        player->InitDisplayIds();
        player->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        player->GetReputationMgr().LoadFromDB({});
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
    }
    owner.UpdateZone(owner.GetZoneId(), owner.GetAreaId());
    const_cast<RewardedQuestSet&>(owner.getRewardedQuests()).insert(Previous);
    GiveSupply(owner, 46739, 1);
    UseRod(owner, 46739, 65622);
    Require(owner.HasAura(65622), "The previous quest's Rod must admit Krolg's final offer");
    auto krolg = ashenvale.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Krolg, KrolgSpawn));
    Require(krolg && krolg->hasQuest(QuestId), "The actual Krolg final offer is missing");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = QuestId;
    accept.QuestGiverGUID = krolg->GetGUID();
    owner.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(owner.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && owner.HasItemCount(Rod, 1), "Krolg did not provision the original modified Rod");
    owner.DestroyItemCount(46739, 1, true);

    SupplyMove(owner, cage);
    owner.UpdateZone(owner.GetZoneId(), owner.GetAreaId());
    auto ota = ashenvale.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Ota, OtaSpawn));
    Require(ota && ota->GetAreaId() == 420, "Ota's original cage placement is missing");
    auto& menu = owner.PlayerTalkClass->GetGossipMenu();
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = ota->GetGUID();
    owner.GetSession()->HandleGossipHelloOpcode(hello);
    Require(menu.GetMenuId() != 10537 && !menu.GetItem(0), "The old Rod offered Ota's uprising");
    UseRod(owner, Rod, Disguise);
    Require(owner.HasAura(Disguise), "The real modified Rod did not give the furbolg form");
    owner.GetSession()->HandleGossipHelloOpcode(hello);
    if (baseline)
    {
        Require(menu.GetMenuId() != 10537 && !menu.GetItem(0) && !owner.HasAura(Reveal), "The disconnected stock Ota menu did not reproduce");
        std::cout << "EXPECTED_BROKEN genuine Ota and modified Rod have no uprising option or credit\n";
        return;
    }

    Require(menu.GetMenuId() == 10537 && menu.GetItem(0), "The first authored Ota option is absent");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = ota->GetGUID();
    select.GossipIndex = 0;
    select.GossipID = 10537;
    owner.GetSession()->HandleGossipSelectOption(select);
    Require(menu.GetMenuId() == 10539 && menu.GetItem(0) && !owner.HasAura(Reveal) &&
        owner.GetQuestObjectiveData(QuestId, Credit) == 0, "First dialogue must only present the second authored choice");
    select.GossipID = 10539;
    owner.GetSession()->HandleGossipSelectOption(select);
    Require(menu.GetMenuId() == 10538 && !menu.GetItem(0) && owner.HasAura(Reveal) &&
        owner.GetQuestObjectiveData(QuestId, Credit) == 1 && owner.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "The real second conversation did not awaken the uprising");
    for (auto entry : {Rebel, Defender})
    {
        auto const& summons = *owner.GetSummonList(entry);
        Require(summons.size() == 3, "The original uprising cast did not publish all of its actors");
        for (auto const& guid : summons)
        {
            auto actor = ashenvale.GetCreature(guid);
            auto scope = actor ? actor->GetQuestObjectScope().lock() : nullptr;
            Require(actor && actor->HasAura(Hidden) && actor->getVictim() && scope && scope->Owner == owner.GetGUID() &&
                actor->getVictim()->GetQuestObjectScope().lock() == scope && !visitor.canSeeOrDetect(actor),
                "Each uprising participant must fight another actor in the same private quest attempt");
        }
    }
    owner.GetSession()->HandleGossipSelectOption(select);
    Require(owner.GetSummonList(Rebel)->size() == 3 && owner.GetQuestObjectiveData(QuestId, Credit) == 1,
        "Repeating the final dialogue duplicated actors or credit");
    owner.RemoveAurasDueToSpell(Disguise);
    owner.RemoveAurasDueToSpell(65622);
    SupplyMove(owner, tower);
    auto raene = ashenvale.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Raene, RaeneSpawn));
    Require(raene && raene->hasInvolvedQuest(QuestId) && owner.CanRewardQuest(quest, false), "Raene cannot accept the restored uprising and carried Rod");
    owner.DestroyItemCount(Rod, 1, true);
    Require(!owner.CanRewardQuest(quest, false), "The server accepted delivery without the modified Rod");
    GiveSupply(owner, Rod, 1);
    auto choices = sDB2Manager.GetQuestPackageItems(quest->PackageID);
    Require(choices && !choices->empty(), "The original Legion choice package is missing");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = QuestId;
    reward.QuestGiverGUID = raene->GetGUID();
    for (auto item : *choices)
        if (owner.CanSelectQuestPackageItem(item))
        {
            reward.ItemChoiceID = item->ItemID;
            break;
        }
    Require(reward.ItemChoiceID, "No native package item for the probe's character");
    owner.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(owner.GetQuestRewardStatus(QuestId) && owner.HasItemCount(reward.ItemChoiceID, 1) && !owner.HasItemCount(Rod, 1),
        "Raene did not exchange the genuine Rod for the selected quest reward");
    std::cout << "PASS Krolg offer, original Ota pages, private uprising, exactly-once credit and Rod delivery to Raene\n";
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
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages were not loaded");
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "The reward requires the isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(65536);
        GameTime::UpdateGameTimers();
        bool baseline = sConfigMgr->GetBoolDefault("NativeTruePowerOfTheRod.Baseline", false);
        CheckTruePower(LoadTruePower(baseline), baseline);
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
