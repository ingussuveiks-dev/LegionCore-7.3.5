#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include "GameObjectAI.h"
#include "QuestItemObjectUse.h"

void AddSC_blades_edge_mountains();
struct ObeliskGroupGuidTag { using Type = ObjectGuid Group::*; friend Type Access(ObeliskGroupGuidTag); };
template struct FixtureAccess<ObeliskGroupGuidTag, &Group::m_guid>;
struct ObeliskCooldownTag { using Type = time_t GameObject::*; friend Type Access(ObeliskCooldownTag); };
template struct FixtureAccess<ObeliskCooldownTag, &GameObject::m_cooldownTime>;

namespace
{
constexpr uint32 Outland = 530, QuestId = 10821, Prerequisite = 10820, Communicator = 185165;
constexpr uint32 Doomcryer = 19963, Key = 31536, OpenObelisk = 38746, Antelarion = 22127;
constexpr std::array<uint32,5> ObeliskSpawns{11318,11320,11321,11322,11323};

void LoadObelisks()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(10819,10820,10821,10910,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(10819,10820,10821,10910,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=530 AND guid IN(31313,12998)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=530 "
        "AND guid IN(11275,11318,11320,11321,11322,11323)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(10819,10910)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=10821");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE quest IN(10820,10821)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE quest IN(10819,10820)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(10819,10820,10821,10910) OR SourceTypeOrReferenceId=17 AND SourceEntry IN(38738,38746)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(16952,19963)");
    // Keep the original gated loot row and make only its chance deterministic for the test.
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Entry=16952 AND Item=31536");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=10819");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET NextQuestID=0 WHERE ID=10910");
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID=10910");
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
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0 && LootTemplates_Creature.HaveLootFor(16952) &&
        LootTemplates_Creature.HaveLootFor(Doomcryer), "Load the original guardian and boss loot sources");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_blades_edge_mountains();
    sScriptMgr->SwapScriptContext(true);
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
}

void AcceptObeliskQuest(LootPlayer& player, GameObject& communicator)
{
    MovePlayer(player, communicator);
    Require(communicator.GetEntry() == Communicator && communicator.hasQuest(QuestId), "Use the original Forge Camp questgiver");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = QuestId;
    accept.QuestGiverGUID = communicator.GetGUID();
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
}

void ClickObelisk(LootPlayer& player, GameObject& obelisk)
{
    MovePlayer(player, obelisk);
    WorldPackets::GameObject::GameObjectUse click{WorldPacket(CMSG_GAME_OBJ_USE)};
    click.Guid = obelisk.GetGUID();
    player.GetSession()->HandleGameObjectUse(click);
    Tick(player, sSpellMgr->GetSpellInfo(OpenObelisk)->CalcCastTime(&player) + 600);
}

void UseKey(LootPlayer& player, GameObject& obelisk)
{
    MovePlayer(player, obelisk);
    Item* key = player.GetItemByEntry(Key);
    Require(key, "A tested key use requires an actual carried key");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = key->GetGUID();
    use.bagIndex = key->GetBagSlot();
    use.slot = key->GetSlot();
    use.Cast.SpellID = OpenObelisk;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, OpenObelisk, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
    use.Cast.Target.Unit = obelisk.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, sSpellMgr->GetSpellInfo(OpenObelisk)->CalcCastTime(&player) + 600);
}

void AbandonObelisks(LootPlayer& player)
{
    WorldPackets::Quest::QuestLogRemoveQuest cancel{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    cancel.Entry = player.FindQuestSlot(QuestId);
    player.GetSession()->HandleQuestLogRemoveQuest(cancel);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "The original abandon packet must cancel the attempt");
}

void LootGuardKey(LootPlayer& player, Creature& guard)
{
    MovePlayer(player, guard);
    player.DealDamage(&guard, std::max(guard.GetHealth(), guard.GetHealth(&player)));
    Require(!guard.IsAlive(), "The placed Anger Guard must actually die before its key can be looted");
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = guard.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    WorldPackets::Loot::LootResponse response;
    guard.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    for (auto const& drop : response.Items)
        if (drop.Loot.ItemID == Key)
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({guard.loot.GetGUID(), drop.LootListID});
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
        }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = guard.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    Require(player.GetItemCount(Key) == 1, "The original Anger Guard loot must grant one carried key to the active quest");
}

void CheckObelisks(bool original)
{
    Map map(Outland, 300, 0, DIFFICULTY_NONE);
    Group party;
    GameObject& comm = PlacedObject(map, 11275);
    std::array<GameObject*,5> obelisks;
    for (size_t i = 0; i != obelisks.size(); ++i)
    {
        obelisks[i] = &PlacedObject(map, ObeliskSpawns[i]);
        obelisks[i]->Update(5000);
        Require(obelisks[i]->GetGoType() == GAMEOBJECT_TYPE_GOOBER && obelisks[i]->GetGOInfo()->GetLockId() == 1722,
            "All five actual placements must retain the native key lock");
    }
    LootPlayer owner(Session(), map, 10821001, comm.GetPosition());
    LootPlayer outsider(Session(), map, 10821002, comm.GetPosition());
    InitializePlayer(owner, RACE_HUMAN);
    InitializePlayer(outsider, RACE_ORC);
    for (LootPlayer* player : {&owner,&outsider})
    {
        player->SetLevel(70);
        AcceptObeliskQuest(*player, comm);
        Require(player->GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "The preceding Communicator quest must gate the offer");
        player->SetRewardedQuest(Prerequisite);
        AcceptObeliskQuest(*player, comm);
        Require(player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The original Communicator must accept the offered quest");
    }
    auto findDoomcryer = [&]() -> Creature* { return obelisks[3]->FindNearestCreature(Doomcryer, 50.0f); };
    for (size_t i = 0; i < obelisks.size(); ++i)
        ClickObelisk(i < 2 ? owner : outsider, *obelisks[i]);
    if (original)
    {
        Require(!owner.HasItemCount(Key) && !outsider.HasItemCount(Key) && findDoomcryer(),
            "The old keyless clicks from unrelated quest players must reproduce the shared-state summon");
        std::cout << "EXPECTED_BROKEN 10821 five keyless clicks split between unrelated players summon Doomcryer\n";
        return;
    }
    Require(!findDoomcryer() && obelisks.front()->GetGoState() == GO_STATE_READY,
        "Neither player may activate a native obelisk without an actual key");

    LootGuardKey(owner, PlacedCreature(map, 16952, 12998));
    owner.AddItem(Key, 4);
    outsider.AddItem(Key, 5);
    MovePlayer(owner, *obelisks[0]);
    WorldPackets::GameObject::GameObjReportUse report{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
    report.Guid = obelisks[0]->GetGUID();
    owner.GetSession()->HandleGameobjectReportUse(report);
    Require(owner.GetItemCount(Key) == 5 && obelisks[0]->GetGoState() == GO_STATE_READY,
        "Report-use must not consume a key or activate the obelisk");
    UseKey(owner, *obelisks[0]);
    Require(owner.GetItemCount(Key) == 4 && obelisks[0]->getLootState() == GO_ACTIVATED,
        "The real key item use must consume exactly one key and activate its target");
    ClickObelisk(owner, *obelisks[0]);
    Require(owner.GetItemCount(Key) == 4, "Clicking an already active obelisk must not consume another key");
    for (size_t i = 1; i < obelisks.size(); ++i)
        ClickObelisk(i < 2 ? owner : outsider, *obelisks[i]);
    Require(owner.GetItemCount(Key) == 3 && outsider.GetItemCount(Key) == 2 && !findDoomcryer(),
        Trinity::StringFormat("Unrelated attempts after five clicks: owner keys=%u outsider keys=%u boss=%u",
            owner.GetItemCount(Key), outsider.GetItemCount(Key), unsigned(bool(findDoomcryer()))).c_str());
    AbandonObelisks(outsider);
    for (GameObject* obelisk : obelisks)
        obelisk->Update(200);
    Require(obelisks[0]->getLootState() == GO_ACTIVATED && obelisks[4]->getLootState() == GO_READY,
        "Abandoning must clear only obelisks from the canceled attempt");
    Require(obelisks[0]->GetGOInfo()->GetAutoCloseTime() == 600, "Keep the original 600-second obelisk duration");
    obelisks[0]->*Access(ObeliskCooldownTag{}) = GameTime::GetGameTime() - 1;
    obelisks[0]->Update(5000);
    Require(obelisks[0]->getLootState() == GO_JUST_DEACTIVATED && !findDoomcryer(),
        "A timed-out original obelisk must no longer contribute to the summon");
    obelisks[0]->Update(5000);
    obelisks[0]->Respawn();
    obelisks[0]->Update(5000);
    AbandonObelisks(owner);
    for (GameObject* obelisk : obelisks)
    {
        obelisk->Update(200);
        Require(obelisk->getLootState() == GO_READY && obelisk->GetGoState() == GO_STATE_READY,
            "Canceled activations must leave the original obelisks usable for a fresh attempt");
    }

    LootPlayer member(Session(), map, 10821003, comm.GetPosition());
    InitializePlayer(member, RACE_HUMAN);
    member.SetLevel(70);
    member.SetRewardedQuest(Prerequisite);
    party.*Access(ObeliskGroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(1000, QuestId);
    for (LootPlayer* player : {&owner,&member})
    {
        AcceptObeliskQuest(*player, comm);
        Require(player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The Communicator must accept a fresh attempt");
        player->AddItem(Key, 5);
        Group::MemberSlot slot;
        slot.Guid = player->GetGUID();
        slot.Class = player->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        player->SetGroup(&party, 0);
    }
    for (size_t i = 0; i < obelisks.size(); ++i)
    {
        ClickObelisk(i < 3 ? owner : member, *obelisks[i]);
        if (i < obelisks.size() - 1)
            Require(!findDoomcryer(), "The party must activate all five distinct originals");
    }
    Creature* boss = findDoomcryer();
    Require(boss && boss->IsAlive() && owner.GetQuestObjectiveData(QuestId, Doomcryer) == 0 &&
        member.GetQuestObjectiveData(QuestId, Doomcryer) == 0, "The five keys summon the living enemy without awarding death credit");
    MovePlayer(owner, *boss);
    MovePlayer(member, *boss);
    {
        ResearchPet pet(owner, map);
        pet.setFaction(owner.getFaction());
        pet.DealDamage(boss, std::max(boss->GetHealth(), boss->GetHealth(&pet)));
    }
    Tick(owner, 500);
    Tick(member, 500);
    Require(!boss->IsAlive() && owner.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && member.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "The pet's actual finishing blow must complete the original kill objective for the eligible group");
    auto& wildlord = PlacedCreature(map, Antelarion, 31313);
    Reward(owner, wildlord, QuestId);
    Reward(member, wildlord, QuestId);
    owner.SetGroup(nullptr);
    member.SetGroup(nullptr);
    std::cout << "PASS 10821 Anger Guard loot, key use, five obelisks, unrelated and grouped players, expiry, abandonment, pet kill and turn-in\n";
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private obelisk fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Outland,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Outland,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(1024);
        GameTime::UpdateGameTimers();
        LoadObelisks();
        CheckObelisks(sConfigMgr->GetBoolDefault("NativeLegionObelisks.Original", false));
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
