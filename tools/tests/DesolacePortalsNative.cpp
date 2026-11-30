#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "GameObjectPackets.h"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"

void AddSC_desolace();

namespace
{
constexpr uint32 Hand = 14547;
constexpr uint32 Opening = 18762;
constexpr uint32 Guardian = 11937;
constexpr uint32 Portals[][2] = {{177398, 54201}, {177399, 54200}, {177400, 54199}};

void LoadPortals()
{
    auto quests = WorldDatabase.Query(
#include "NativeDesolacePortals.inc"
    );
    Require(quests && quests->GetRowCount() == 2, "Both faction quests must exist");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(14375);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        Require(addon && addon->Fetch()[4].GetInt32() == 0, "Both colocated questgivers must offer the quest directly");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u", quest->Id);
        Require(objectives && objectives->GetRowCount() == 1 && objectives->Fetch()[4].GetUInt32() == Guardian &&
            objectives->Fetch()[5].GetUInt32() == 6, "The original six guardian deaths are required");
        quest->LoadQuestObjective(objectives->Fetch());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(173504,173392)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(54199,54200,54201)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid=11937");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(5581,14374)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(5581,14374)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSmartScriptMgr->LoadSmartAIFromDB();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry=11937";
    auto loaded = (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    loot = original;
    Require(loaded > 0, "The guardian's common loot was unavailable");
}

void SetUp(LootPlayer& player, uint8 race)
{
    player.SetRace(race);
    player.setFactionForRace(race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    player.SetLevel(40);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
}

void Move(Map& map, LootPlayer& player, Position const& position)
{
    map.PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
}

void UseHand(LootPlayer& player, GameObject& portal)
{
    auto item = player.GetItemByEntry(Hand);
    Require(item, "The accepted quest's Hand of Iruxos must be carried");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.itemGUID = item->GetGUID();
    use.Cast.SpellID = Opening;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, Opening, portal.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
    use.Cast.Target.Unit = portal.GetGUID();
    GameTime::UpdateGameTimers();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 5500);
    portal.Update(10000);
}

Creature* FindGuardian(LootPlayer& player)
{
    std::list<Creature*> guardians;
    player.GetCreatureListWithEntryInGrid(guardians, Guardian, 12.0f);
    Creature* result = nullptr;
    for (Creature* guardian : guardians)
        if (auto summon = guardian->ToTempSummon(); summon && summon->GetSummonerGUID() == player.GetGUID() &&
            summon->IsAlive() && !summon->IsQuestObjectExpired())
        {
            Require(!result, "A single portal admitted two living guardians");
            result = summon;
        }
    return result;
}

void CheckFaction(uint32 questId, uint32 giverGuid, uint8 race)
{
    auto spawn = sObjectMgr->GetCreatureData(giverGuid);
    Require(spawn && spawn->mapid == 1, "The faction questgiver is missing");
    Map map(1, 300, 0, DIFFICULTY_NONE);
    Group group;
    auto session = new WorldSession(0, "Portal native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    auto visitorSession = new WorldSession(0, "Portal bystander", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, questId, {spawn->posX, spawn->posY, spawn->posZ, spawn->orientation});
    LootPlayer visitor(visitorSession, map, questId + 1, player.GetPosition());
    SetUp(player, race);
    SetUp(visitor, race);
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, spawn->id, giverGuid));
    Require(giver && giver->hasQuest(questId) && giver->hasInvolvedQuest(questId), "The original NPC must offer and receive the quest");
    auto quest = sQuestDataStore->GetQuestTemplate(questId);

    auto accept = [&](LootPlayer& recipient)
    {
        Move(map, recipient, giver->GetPosition());
        WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        request.QuestID = questId;
        request.QuestGiverGUID = giver->GetGUID();
        recipient.GetSession()->HandleQuestGiverAcceptQuest(request);
        Require(recipient.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE && recipient.HasItemCount(Hand, 1, false),
            "The original questgiver did not start the quest and supply the Hand");
    };
    auto getPortal = [&](uint32 index)
    {
        auto record = sObjectMgr->GetGOData(Portals[index][1]);
        Require(record && record->id == Portals[index][0], "Original portal placement missing");
        Move(map, player, {record->posX, record->posY, record->posZ, record->orientation});
        map.LoadGrid(record->posX, record->posY);
        auto portal = player.FindNearestGameObject(record->id, 4.0f);
        std::cout << "CASE portal spawn=" << Portals[index][1] << " mode=" << unsigned(map.GetSpawnMode())
            << " area=" << player.GetAreaId() << " loaded=" << bool(portal) << std::endl;
        Require(portal && portal->GetDBTableGUIDLow() == Portals[index][1], "The original placed portal did not load");
        portal->Update(10000);
        return portal;
    };

    accept(player);
    auto first = getPortal(0);
    Move(map, player, first->GetPosition());
    Move(map, visitor, first->GetPosition());
    first->Use(&player);
    Require(!FindGuardian(player) && first->getLootState() == GO_READY,
        "Direct use bypassed the Hand's completed cast");
    WorldPackets::GameObject::GameObjectUse click{WorldPacket(CMSG_GAME_OBJ_USE)};
    click.Guid = first->GetGUID();
    visitorSession->HandleGameObjectUse(click);
    Require(!FindGuardian(visitor), "A visitor without the quest opened a portal");
    UseHand(player, *first);
    auto abandonedGuardian = FindGuardian(player);
    Require(abandonedGuardian && !player.GetQuestObjectiveData(questId, Guardian), "Opening granted credit or failed to start the fight");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(questId);
    session->HandleQuestLogRemoveQuest(abandon);
    first->Update(10000);
    Require(abandonedGuardian->IsQuestObjectExpired() && first->getLootState() == GO_READY &&
        !player.HasItemCount(Hand, 1, false), "Abandonment retained a live encounter, closed portal or stale hand");
    player.RemoveArenaSpellCooldowns();
    accept(player);
    accept(visitor);
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(questId, 0);
    for (auto member : {&player, &visitor})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        member->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);

    for (uint32 count = 0; count < 6; ++count)
    {
        auto portal = getPortal(count % 3);
        if (!portal->isSpawned())
        {
            portal->Respawn();
            portal->Update(10000);
        }
        Move(map, player, portal->GetPosition());
        if (count == 0)
            Move(map, visitor, portal->GetPosition());
        UseHand(player, *portal);
        auto guardian = FindGuardian(player);
        Require(guardian && guardian->HasQuestObjectScope() && portal->getLootState() == GO_ACTIVATED,
            "The native open-lock cast did not publish an active scoped guardian");
        Require(player.GetQuestObjectiveData(questId, Guardian) == count, "The portal awarded credit before the fight");
        if (count == 0)
        {
            UseHand(player, *portal);
            Require(FindGuardian(player) == guardian, "Repeated use replaced the live guardian");
        }
        guardian->LowerPlayerDamageReq(uint32(guardian->GetMaxHealth()));
        guardian->SetLootRecipient(&player);
        if (count == 0)
        {
            LootPet pet(player, map);
            pet.setFaction(player.getFaction());
            pet.Kill(guardian, false);
        }
        else
            player.Kill(guardian, false);
        Tick(player, 1000);
        portal->Update(10000);
        Require(!guardian->IsAlive() && player.GetQuestObjectiveData(questId, Guardian) == count + 1,
            "A guardian's real death did not record exactly one player objective");
        if (count == 0)
        {
            Tick(visitor, 1000);
            Require(visitor.GetQuestObjectiveData(questId, Guardian) == 1, "The nearby eligible party member lost native credit");
            player.SetGroup(nullptr);
            visitor.SetGroup(nullptr);
            sGroupMgr->RemoveGroup(&group);
        }
    }

    Require(player.CanRewardQuest(quest, false), "Six real guardian deaths did not qualify for reward");
    Move(map, player, giver->GetPosition());
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = questId;
    reward.QuestGiverGUID = giver->GetGUID();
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
    Require(player.GetQuestRewardStatus(questId) && !player.HasItemCount(Hand, 1, false), "Native faction reward or Hand cleanup failed");
    std::cout << "PASS Portals " << questId << " genuine Hand, abandonment, retry, six guardian deaths, party/pet credit and native reward\n";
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
        AddSC_desolace();
        sScriptMgr->SwapScriptContext(true);
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Desolace fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadPortals();
        CheckFaction(5581, 173504, RACE_ORC);
        CheckFaction(14374, 173392, RACE_HUMAN);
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
