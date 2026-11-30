#define main SupplyChestsProbeMain
#include "QuestSupplyChestsNative.cpp"
#undef main

#include "GameObjectPackets.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include <tuple>

void AddSC_stonetalon_mountains();

namespace
{
constexpr uint32 Sisters = 25662;
constexpr uint32 Rumble = 25669;
constexpr uint32 Fallowmere = 40896;
constexpr uint32 FallowmereSpawn = 142532;
constexpr uint32 Illiona = 41071;
constexpr uint32 IllionaSpawn = 142949;
constexpr uint32 Captive = 41070;
constexpr uint32 Infantry = 41062;
constexpr uint32 Roktrog = 41063;
constexpr uint32 RegularKey = 55200;
constexpr uint32 IllionaKey = 55213;
constexpr uint32 OpenRegular = 76734;
constexpr uint32 OpenIlliona = 76762;
constexpr uint32 IllionaCage = 203171;
constexpr uint32 CageEntries[] = {203164, 203148, 203154, 203155, 203156};

void LoadRescue()
{
    auto quests = WorldDatabase.Query(
#include "NativeWindshearHuntressCages.inc"
    );
    Require(quests && quests->GetRowCount() == 2, "The original rescue quests are required");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(Rumble + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (quests->NextRow());

    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN(25662,25669) ORDER BY QuestID");
    Require(objectives && objectives->GetRowCount() == 2, "Expected the two original prisoner objectives");
    for (auto [questId, entry, amount] : {std::tuple{Sisters, Captive, 5u}, std::tuple{Rumble, Illiona, 1u}})
    {
        auto row = objectives->Fetch();
        Require(row[1].GetUInt32() == questId && row[4].GetUInt32() == entry && row[5].GetUInt32() == amount,
            "The original prisoner objective changed");
        indexed[questId]->LoadQuestObjective(row);
        objectives->NextRow();
    }
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(25662,25669)");
    Require(addons && addons->GetRowCount() == 2, "Missing original quest addons");
    do
    {
        auto row = addons->Fetch();
        auto quest = indexed[row[0].GetUInt32()];
        quest->LoadQuestTemplateAddon(row);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    } while (addons->NextRow());
    Require(indexed[Rumble]->PrevQuestID == Sisters, "Rumble must follow Free Our Sisters");
    indexed[Rumble]->prevQuests.push_back(Sisters);
    Require(indexed[Sisters]->ItemDrop[3] == RegularKey && indexed[Sisters]->ItemDropQuantity[3] == 5 &&
        indexed[Rumble]->ItemDrop[3] == IllionaKey && indexed[Rumble]->ItemDropQuantity[3] == 1,
        "The original fourth quest item slots must still authorize both keys");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1 AND zoneId=406 "
        "AND (guid IN(142532,142949,240046) OR id=41070)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(25662,25669)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(25662,25669)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1 AND zoneId=406 "
        "AND (id IN(203148,203149,203171) OR id BETWEEN 203154 AND 203167)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
        "WHERE (source_type=0 AND entryorguid IN(41070,41071)) OR (source_type=1 AND entryorguid BETWEEN 203148 AND 203171)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_summon_groups AS SELECT * FROM legion_world.creature_summon_groups "
        "WHERE summonerId=41071 AND summonerType=0 AND groupId=0");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadTempSummons();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSmartScriptMgr->LoadSmartAIFromDB();
    auto& table = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto original = table;
    table += " WHERE (Entry=41062 AND Item=55200) OR (Entry=41063 AND Item=55213)";
    auto count = (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    table = original;
    Require(count == 2, "Both original key loot rows must load");
}

void SetUpPlayer(LootPlayer& player)
{
    player.SetRace(RACE_NIGHTELF);
    player.setFactionForRace(RACE_NIGHTELF);
    player.SetLevel(28);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
}

void Accept(LootPlayer& player, Creature& giver, uint32 quest)
{
    SupplyMove(player, giver);
    WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    packet.QuestID = quest;
    packet.QuestGiverGUID = giver.GetGUID();
    player.GetSession()->HandleQuestGiverAcceptQuest(packet);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The real questgiver did not accept the quest");
}

void Reward(LootPlayer& player, Creature& giver, uint32 questId)
{
    SupplyMove(player, giver);
    WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    packet.QuestID = questId;
    packet.QuestGiverGUID = giver.GetGUID();
    auto quest = sQuestDataStore->GetQuestTemplate(questId);
    if (auto choices = sDB2Manager.GetQuestPackageItems(quest->PackageID))
        for (auto choice : *choices)
            if (player.CanSelectQuestPackageItem(choice))
            {
                packet.ItemChoiceID = choice->ItemID;
                break;
            }
    if (!packet.ItemChoiceID)
        if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
            packet.ItemChoiceID = fallback->front()->ItemID;
    player.GetSession()->HandleQuestGiverChooseReward(packet);
    Require(player.GetQuestRewardStatus(questId), "The real quest reward handler rejected the finished rescue");
}

void Click(LootPlayer& player, GameObject& cage)
{
    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = cage.GetGUID();
    player.GetSession()->HandleGameObjectUse(packet);
    Tick(player, 6000);
}

void UseKey(LootPlayer& player, uint32 key, uint32 spell, GameObject& cage)
{
    auto item = player.GetItemByEntry(key);
    Require(item, "The actual cast item must be carried");
    WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
    packet.bagIndex = item->GetBagSlot();
    packet.slot = item->GetSlot();
    packet.itemGUID = item->GetGUID();
    packet.Cast.SpellID = spell;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, spell, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
    packet.Cast.Target.Unit = cage.GetGUID();
    TriggerCastData castData;
    castData.castItem = item;
    Spell validation(&player, sSpellMgr->GetSpellInfo(spell), castData);
    validation.m_targets = SpellCastTargets(&player, packet.Cast);
    std::cout << "CASE explicit key admission=" << unsigned(validation.CheckCast(true)) << std::endl;
    player.GetSession()->HandleUseItemOpcode(packet);
    Tick(player, 6000);
}

void LootKey(LootPlayer& player, Creature& source, uint32 item, bool petKill)
{
    source.LowerPlayerDamageReq(uint32(source.GetMaxHealth()));
    source.SetLootRecipient(&player);
    if (petKill)
    {
        LootPet pet(player, *player.GetMap());
        pet.setFaction(player.getFaction());
        if (source.GetEntry() == Roktrog)
            Require(pet.IsValidAttackTarget(&source), "The accepting player's pet cannot attack the personal Warlord");
        pet.Kill(&source, false);
    }
    else
        player.Kill(&source, false);
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = source.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    WorldPackets::Loot::LootResponse response;
    source.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    for (auto const& drop : response.Items)
        if (drop.Loot.ItemID == item)
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({source.loot.GetGUID(), drop.LootListID});
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
        }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    player.RemoveLoot(source.GetGUID());
}

std::vector<Creature*> FindOwnedWarlords(LootPlayer& player, Creature& illiona)
{
    std::list<Creature*> nearby;
    illiona.GetCreatureListWithEntryInGrid(nearby, Roktrog, 100.0f);
    std::vector<Creature*> owned;
    for (Creature* actor : nearby)
        if (auto scope = actor->GetQuestObjectScope().lock(); scope && scope->Owner == player.GetGUID() && !actor->IsQuestObjectExpired())
            owned.push_back(actor);
    return owned;
}

void SpeakToIlliona(LootPlayer& player, Creature& illiona)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = illiona.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void CheckRescue(bool baseline, bool bossBaseline)
{
    auto start = sObjectMgr->GetCreatureData(FallowmereSpawn);
    Require(start, "Lord Fallowmere must have his placed Stonetalon spawn");
    Position camp{start->posX, start->posY, start->posZ, start->orientation};
    Map stonetalon(1, 304, 0, DIFFICULTY_NONE);
    LootPlayer owner(SupplySession(), stonetalon, 2566201, camp);
    LootPlayer other(SupplySession(), stonetalon, 2566202, camp);
    SetUpPlayer(owner);
    SetUpPlayer(other);
    auto giver = stonetalon.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Fallowmere, FallowmereSpawn));
    Require(giver && giver->hasQuest(Sisters) && giver->hasInvolvedQuest(Rumble), "The original Fallowmere relations are required");
    Accept(owner, *giver, Sisters);
    Accept(other, *giver, Sisters);

    auto loadCage = [&](uint32 entry) -> GameObject&
    {
        auto rows = WorldDatabase.PQuery("SELECT guid,position_x,position_y,position_z,orientation FROM gameobject WHERE id=%u", entry);
        Require(rows && rows->GetRowCount() == 1, "Each tested cage must have exactly one authentic spawn");
        auto row = rows->Fetch();
        Position location{row[1].GetFloat(), row[2].GetFloat(), row[3].GetFloat(), row[4].GetFloat()};
        SupplyMove(owner, location);
        auto cage = stonetalon.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, entry, row[0].GetUInt32()));
        Require(cage && cage->isSpawned(), "The native cage did not load into its grid");
        cage->Update(10000);
        return *cage;
    };

    if (baseline)
    {
        Require(owner.HasQuestForItem(RegularKey), "Stock quest loot should still admit the original Horde Cage Key");
        auto& cage = loadCage(203148);
        auto captive = stonetalon.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Captive, 142841));
        Require(captive, "Missing the matching Hellcaller Point captive");
        SupplyMove(other, *captive);
        Click(owner, cage);
        Tick(other, 1000);
        std::cout << "CASE stock cage state=" << unsigned(cage.getLootState()) << " flags=" << cage.GetUInt32Value(GAMEOBJECT_FIELD_FLAGS)
            << " opener=" << owner.GetQuestObjectiveData(Sisters, Captive) << " nearer=" << other.GetQuestObjectiveData(Sisters, Captive) << std::endl;
        Require(cage.getLootState() == GO_ACTIVATED && !owner.HasItemCount(RegularKey, 1) && owner.GetQuestObjectiveData(Sisters, Captive) == 0,
            "Stock keyless interaction or missing opener credit did not reproduce");
        std::cout << "EXPECTED_BROKEN direct use opens the keyed cage without a key and fails to credit its opener\n";
        return;
    }

    Require(owner.HasQuestForItem(RegularKey) && !owner.HasQuestForItem(IllionaKey), "Only the accepted rescue may expose its key");
    auto gatherKeys = [&](uint32 count)
    {
        for (uint32 i = 0; i < 40 && owner.GetItemCount(RegularKey, false) < count; ++i)
        {
            Actor infantry(&stonetalon, Infantry, 2566220 + i, camp);
            Require(stonetalon.AddToMap(static_cast<Creature*>(&infantry)), "The correct key-dropping infantry could not enter the map");
            LootKey(owner, infantry, RegularKey, i % 2 == 0);
        }
        Require(owner.GetItemCount(RegularKey, false) == count, "Native infantry loot did not yield the quest keys");
    };
    gatherKeys(1);
    AbandonSupply(owner, Sisters);
    Require(!owner.HasItemCount(RegularKey, 1), "Abandoning Free Our Sisters left a temporary key");
    Accept(owner, *giver, Sisters);
    gatherKeys(5);
    Require(!owner.HasQuestForItem(RegularKey), "Five carried keys must stop further quest key drops");
    uint32 rescued = 0;
    for (uint32 entry : CageEntries)
    {
        auto& cage = loadCage(entry);
        SupplyMove(other, cage);
        Click(other, cage);
        Require(cage.getLootState() == GO_READY && other.GetQuestObjectiveData(Sisters, Captive) == 0,
            "A player without a key opened a cage");
        if (!rescued)
            UseKey(owner, RegularKey, OpenRegular, cage);
        else
            Click(owner, cage);
        std::cout << "CASE cage=" << entry << " state=" << unsigned(cage.getLootState()) << " key=" << owner.GetItemCount(RegularKey, false)
            << " opener=" << owner.GetQuestObjectiveData(Sisters, Captive) << " bystander=" << other.GetQuestObjectiveData(Sisters, Captive) << std::endl;
        Require(cage.getLootState() == GO_ACTIVATED && owner.GetQuestObjectiveData(Sisters, Captive) == ++rescued &&
            owner.GetItemCount(RegularKey, false) == 5 - rescued && other.GetQuestObjectiveData(Sisters, Captive) == 0,
            "The actual opener must receive exactly one rescue and spend exactly one key");
        Click(owner, cage);
        Require(owner.GetQuestObjectiveData(Sisters, Captive) == rescued, "Duplicate interaction repeated a rescue");
    }

    auto& cage = loadCage(IllionaCage);
    auto illiona = stonetalon.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Illiona, IllionaSpawn));
    Require(illiona && illiona->hasInvolvedQuest(Sisters) && illiona->hasQuest(Rumble) && cage.GetGoType() == GAMEOBJECT_TYPE_BUTTON,
        "Illiona and her original keyed button must be available for the handoff");
    Reward(owner, *illiona, Sisters);
    auto staticBoss = stonetalon.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Roktrog, 240046));
    Require(bossBaseline ? staticBoss && staticBoss->IsAlive() : !staticBoss, "Unexpected Warlord placement before Rumble acceptance");
    Require(FindOwnedWarlords(owner, *illiona).empty(), "Roktrog appeared before Illiona started the quest");
    Accept(owner, *illiona, Rumble);
    Require(!owner.HasQuestForItem(RegularKey) && owner.HasQuestForItem(IllionaKey), "Rumble must expose only the original boss key");
    auto owned = FindOwnedWarlords(owner, *illiona);
    if (bossBaseline)
    {
        Require(owned.empty(), "The stock accepting player unexpectedly has a private Roktrog");
        std::cout << "EXPECTED_BROKEN Roktrog is already present before acceptance and Illiona starts no encounter\n";
        return;
    }
    Require(owned.size() == 1, "Illiona must publish one real Warlord when the quest is accepted");
    auto boss = owned.front();
    Require(boss->IsAlive() && boss->ToTempSummon() && boss->ToTempSummon()->GetSummonerGUID() == illiona->GetGUID() &&
        boss->CanTargetQuestObject(&owner) && owner.canSeeOrDetect(boss) && !other.canSeeOrDetect(boss) && boss->getVictim() == &owner,
        "Roktrog must belong to the accepted attempt and begin the real fight");
    SpeakToIlliona(owner, *illiona);
    Require(FindOwnedWarlords(owner, *illiona).size() == 1, "Repeated gossip started a duplicate encounter");
    boss->CombatStop(true);
    SpeakToIlliona(owner, *illiona);
    Require(FindOwnedWarlords(owner, *illiona).size() == 1 && boss->getVictim() == &owner,
        "Illiona did not restart the existing idle encounter after combat stopped");
    AbandonSupply(other, Sisters);
    const_cast<RewardedQuestSet&>(other.getRewardedQuests()).insert(Sisters);
    Accept(other, *illiona, Rumble);
    auto second = FindOwnedWarlords(other, *illiona);
    Require(second.size() == 1 && second.front() != boss && !owner.canSeeOrDetect(second.front()),
        "A second eligible player did not receive an independent encounter");
    auto abandoned = second.front()->GetGUID();
    AbandonSupply(other, Rumble);
    Require(FindOwnedWarlords(other, *illiona).empty() && FindOwnedWarlords(owner, *illiona).size() == 1,
        "Abandonment did not cancel only the matching attempt");
    Accept(other, *illiona, Rumble);
    second = FindOwnedWarlords(other, *illiona);
    Require(second.size() == 1 && second.front()->GetGUID() != abandoned, "A retry reused the cancelled Warlord");
    AbandonSupply(other, Rumble);
    SupplyMove(owner, *boss);
    LootKey(owner, *boss, IllionaKey, true);
    Require(owner.GetItemCount(IllionaKey, false) == 1 && owner.GetQuestStatus(Rumble) == QUEST_STATUS_INCOMPLETE,
        "The boss's death must yield the key and leave the actual release pending");
    SupplyMove(owner, cage);
    Click(owner, cage);
    Require(cage.getLootState() == GO_ACTIVATED && owner.GetQuestObjectiveData(Rumble, Illiona) == 1 && !owner.HasItemCount(IllionaKey, 1),
        "Only opening Illiona's cage should finish the rescue and consume its key");
    Reward(owner, *giver, Rumble);
    Require(FindOwnedWarlords(owner, *illiona).empty(), "The rewarded attempt kept its Roktrog encounter");
    std::cout << "PASS five key uses, scoped Roktrog acceptance, independent retry, pet key loot, Illiona release and both turn-ins\n";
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
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "The reward needs the isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(65536);
        GameTime::UpdateGameTimers();
        LoadRescue();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_stonetalon_mountains();
        sScriptMgr->SwapScriptContext(true);
        CheckRescue(sConfigMgr->GetBoolDefault("NativeWindshearCages.Baseline", false),
            sConfigMgr->GetBoolDefault("NativeWindshearCages.BossBaseline", false));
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
