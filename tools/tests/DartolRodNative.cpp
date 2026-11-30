#define main SupplyChestsProbeMain
#include "QuestSupplyChestsNative.cpp"
#undef main

#include "GossipData.h"
#include "GossipDef.h"
#include "NPCPackets.h"
#include "SpellPackets.h"

void AddSC_ashenvale();

namespace
{
constexpr uint32 Possum = 26478;
constexpr uint32 ReturnToRaene = 26479;
constexpr uint32 DartolRod = 26480;
constexpr uint32 Murgut = 13989;
constexpr uint32 Technique = 46720;
constexpr uint32 Pommel = 5519;
constexpr uint32 Rod = 46739;
constexpr uint32 Feign = 65535;
constexpr uint32 Furbolg = 65622;
constexpr uint32 Shaeldryn = 3916;
constexpr uint32 Raene = 3691;
constexpr uint32 Krolg = 3897;
constexpr uint32 ShaeldrynSpawn = 113883;
constexpr uint32 KrolgSpawn = 113877;

void LoadDartolInputs()
{
    auto rows = WorldDatabase.Query(
#include "NativeDartolRod.inc"
    );
    Require(rows && rows->GetRowCount() == 5, "The original five quest templates are required");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(DartolRod + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle "
        "FROM quest_template_addon WHERE ID IN(13989,26477,26478,26479,26480)");
    Require(addons && addons->GetRowCount() == 5, "Missing native source-item and prerequisite records");
    do
    {
        auto fields = addons->Fetch();
        auto quest = quests[fields[0].GetUInt32()];
        quest->LoadQuestTemplateAddon(fields);
        auto previous = uint32(std::abs(quest->PrevQuestID));
        if (previous && previous < quests.size() && quests[previous])
            quest->prevQuests.push_back(quest->PrevQuestID);
    } while (addons->NextRow());
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN(13989,26478,26479)");
    Require(objectives && objectives->GetRowCount() >= 3, "Missing original Pommel, assembled rod or native follow-up objective");
    do
    {
        auto fields = objectives->Fetch();
        quests[fields[1].GetUInt32()]->LoadQuestObjective(fields);
    } while (objectives->NextRow());
    quests[Possum]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    quests[ReturnToRaene]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE guid IN(113877,113883) OR (id=3691 AND map=1 AND zoneId=331)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(13989,26478,26479,26480)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(26478,26479,26480)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=3897");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sGossipDataStore->LoadGossipMenuItems();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_ashenvale();
    sScriptMgr->SwapScriptContext(true);
    auto& name = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto original = name;
    name += " WHERE Entry=195111 AND Item=5519 AND QuestRequired=1";
    auto count = (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    name = original;
    Require(count == 1, "The original Oso chest loot failed to load");
    sQuestDataStore->LoadGameObjectForQuests();
}

void UseQuestItem(LootPlayer& player, uint32 entry, uint32 spell)
{
    auto item = player.GetItemByEntry(entry);
    Require(item, "The actual source item is required");
    auto info = sSpellMgr->GetSpellInfo(spell);
    Require(info && player.CanUseItem(item) == EQUIP_ERR_OK, "The actual spell and usable source item are required");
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

void CheckDartol(bool baseline)
{
    auto placement = WorldDatabase.Query("SELECT spawntimesecs,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
        "FROM gameobject WHERE guid=36593 AND id=195111 AND map=1 AND zoneId=331 AND areaId=427");
    auto raenePlacements = WorldDatabase.Query("SELECT guid FROM creature WHERE id=3691 AND map=1 AND zoneId=331");
    Require(placement && placement->GetRowCount() == 1 && raenePlacements && raenePlacements->GetRowCount() == 1,
        "The original Oso chest and Raene placement are required");
    auto fields = placement->Fetch();
    Placement stock{195111, 36593, fields[0].GetUInt32(),
        {fields[1].GetFloat(), fields[2].GetFloat(), fields[3].GetFloat(), fields[4].GetFloat()},
        {fields[5].GetFloat(), fields[6].GetFloat(), fields[7].GetFloat(), fields[8].GetFloat()}};
    auto raeneSpawn = raenePlacements->Fetch()[0].GetUInt32();
    auto where = [](uint32 guid)
    {
        auto spawn = sObjectMgr->GetCreatureData(guid);
        Require(spawn, "The original NPC must have a world position");
        return Position{spawn->posX, spawn->posY, spawn->posZ, spawn->orientation};
    };
    auto tower = where(ShaeldrynSpawn);
    auto astranaar = where(raeneSpawn);
    auto hut = where(KrolgSpawn);
    Map ashenvale(1, 300, 0, DIFFICULTY_NONE);
    LootPlayer owner(SupplySession(), ashenvale, 2647801, tower);
    LootPlayer outsider(SupplySession(), ashenvale, 2647802, stock.position);
    for (auto player : {&owner, &outsider})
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
    auto shaeldryn = ashenvale.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Shaeldryn, ShaeldrynSpawn));
    SupplyMove(owner, astranaar);
    auto raene = ashenvale.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Raene, raeneSpawn));
    SupplyMove(owner, hut);
    auto krolg = ashenvale.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Krolg, KrolgSpawn));
    Require(shaeldryn && raene && krolg && krolg->hasInvolvedQuest(DartolRod), "The original three actors are required");

    Supply chest(ashenvale, stock);
    Require(chest.GetGOInfo()->GetLockId() == 43 && !outsider.HasItemCount(Pommel, 1), "The original Oso lock is required");
    auto loot = WorldDatabase.Query("SELECT Chance FROM gameobject_loot_template WHERE Entry=195111 AND Item=5519 AND QuestRequired=1");
    Require(loot && loot->GetRowCount() == 1, "The original Oso quest loot row is required");
    auto chance = loot->Fetch()[0].GetFloat();
    Require(baseline ? chance > 99.0f && chance < 100.0f : chance == 100.0f, "The Oso chest loot chance does not match the baseline or repair");
    OpenSupply(outsider, chest);
    auto possum = sQuestDataStore->GetQuestTemplate(Possum);
    if (baseline)
    {
        Require(outsider.GetLootGUID() == chest.GetGUID() && chest.loot.isLooted() && owner.CanInteractWithQuestGiver(krolg) &&
            !owner.HasAura(Furbolg) && possum->ItemDrop[0] == 0,
            "The original empty chest, neutral Krolg, or omitted Pommel cleanup did not reproduce");
        ReleaseSupply(outsider, chest);
        std::cout << "EXPECTED_BROKEN outside chest activation, missing Pommel cleanup, and neutral Krolg without the Rod\n";
        return;
    }
    Require(chest.getLootState() == GO_READY && outsider.GetLootGUID() != chest.GetGUID(), "An outsider exhausted Oso's chest");
    const_cast<RewardedQuestSet&>(owner.getRewardedQuests()).insert(26477);
    auto accept = [&](uint32 quest, Creature* actor)
    {
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestID = quest;
        packet.QuestGiverGUID = actor->GetGUID();
        owner.GetSession()->HandleQuestGiverAcceptQuest(packet);
        Require(owner.IsActiveQuest(quest), "The original questgiver acceptance failed");
    };
    auto reward = [&](uint32 quest, Creature* actor, uint32 choice = 0)
    {
        WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        packet.QuestID = quest;
        packet.ItemChoiceID = choice;
        packet.QuestGiverGUID = actor->GetGUID();
        owner.GetSession()->HandleQuestGiverChooseReward(packet);
    };
    auto recoverPommel = [&]
    {
        OpenSupply(owner, chest);
        Require(TakeSupply(owner, chest, Pommel), "The original Oso chest did not provide its guaranteed Iron Pommel");
        ReleaseSupply(owner, chest);
    };
    SupplyMove(owner, tower);
    accept(Possum, shaeldryn);
    SupplyMove(owner, stock.position);
    owner.UpdateZone(owner.GetZoneId(), owner.GetAreaId());
    UseQuestItem(owner, Technique, Feign);
    Require(owner.HasAura(Feign), "The original optional Playing Possum aura did not apply");
    owner.RemoveAurasDueToSpell(Feign);
    recoverPommel();
    AbandonSupply(owner, Possum);
    Require(!owner.HasItemCount(Pommel, 1) && !owner.HasItemCount(Technique, 1), "Abandonment retained a temporary quest item");
    chest.Rearm();
    SupplyMove(owner, tower);
    accept(Possum, shaeldryn);
    SupplyMove(owner, stock.position);
    recoverPommel();
    SupplyMove(owner, tower);
    auto package = sDB2Manager.GetQuestPackageItems(possum->PackageID);
    Require(package, "The original reward choices must be loaded");
    uint32 choice = 0;
    for (auto item : *package)
        if (owner.CanSelectQuestPackageItem(item))
        {
            choice = item->ItemID;
            break;
        }
    Require(choice, "No native Playing Possum reward was available for this character");
    reward(Possum, shaeldryn, choice);
    Require(owner.GetQuestRewardStatus(Possum) && owner.HasItemCount(choice, 1), "The native package reward failed");
    accept(ReturnToRaene, shaeldryn);
    SupplyMove(owner, astranaar);
    reward(ReturnToRaene, raene);
    Require(owner.GetQuestRewardStatus(ReturnToRaene), "Raene did not accept the assembled rod");
    accept(DartolRod, raene);
    SupplyMove(owner, hut);
    owner.UpdateZone(owner.GetZoneId(), owner.GetAreaId());
    Require(!owner.CanInteractWithQuestGiver(krolg) && krolg->IsHostileTo(&owner), "Krolg did not require the disguise");
    reward(DartolRod, krolg);
    Require(!owner.GetQuestRewardStatus(DartolRod), "Human-form packet turn-in bypassed the Rod");
    Actor otherAttacker(&ashenvale, 12918, 2648002, hut);
    Actor sameFaction(&ashenvale, 34618, 2648003, hut);
    Require(ashenvale.AddToMap(static_cast<Creature*>(&otherAttacker)) && otherAttacker.Attack(&owner, true),
        "The unrelated hostile faction did not engage for the regression");
    Require(ashenvale.AddToMap(static_cast<Creature*>(&sameFaction)) && sameFaction.Attack(&owner, true),
        "The second furbolg did not engage for the regression");
    Require((krolg->getVictim() == &owner || krolg->Attack(&owner, true)) && owner.getAttackers()->count(krolg) == 1 &&
        owner.getAttackers()->count(&sameFaction) == 1 && owner.getAttackers()->count(&otherAttacker) == 1,
        "Both furbolgs and the unrelated faction must be attacking before the cast");
    UseQuestItem(owner, Rod, Furbolg);
    auto reaction = owner.GetReputationMgr().GetForcedRankIfAny(575);
    Require(owner.HasAura(Furbolg) && reaction && *reaction == REP_FRIENDLY && owner.CanInteractWithQuestGiver(krolg),
        "The native furbolg form did not allow speaking to Krolg");
    Require(!krolg->getVictim() && !owner.getAttackers()->count(krolg) && !sameFaction.getVictim() && !owner.getAttackers()->count(&sameFaction) &&
        otherAttacker.getVictim() == &owner && owner.getAttackers()->count(&otherAttacker) == 1,
        "The forced reaction must stop only opponents of the affected faction");
    otherAttacker.CombatStop();
    reward(DartolRod, krolg);
    Require(owner.GetQuestRewardStatus(DartolRod) && owner.GetNextQuest(krolg->GetGUID(), sQuestDataStore->GetQuestTemplate(DartolRod)) ==
        sQuestDataStore->GetQuestTemplate(Murgut), "The original hand-in or Murgut continuation did not follow the disguise");
    bool originalRemoval = sConfigMgr->GetBoolDefault("NativeDartolRod.RetentionBaseline", false);
    Require(owner.HasItemCount(Rod, 1) == !originalRemoval, "The native turn-in must retain the original Rod for A New Adornment");
    if (originalRemoval)
        std::cout << "EXPECTED_BROKEN Krolg consumes the original Rod still required by A New Adornment\n";
    owner.RemoveAurasDueToSpell(Furbolg);
    Require(!owner.CanInteractWithQuestGiver(krolg), "Krolg stayed friendly after removing the form");
    if (!originalRemoval)
    {
        SupplyMove(owner, astranaar);
        WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        hello.Unit = raene->GetGUID();
        owner.GetSession()->HandleGossipHelloOpcode(hello);
        auto& menu = owner.PlayerTalkClass->GetGossipMenu();
        auto replacementOption = [&]
        {
            for (auto const& [index, option] : menu.GetMenuItems())
                if (option.Sender == raeneSpawn && option.Action == Rod)
                    return int32(index);
            return int32(-1);
        };
        Require(replacementOption() < 0, "Raene advertised a duplicate of the carried Rod");
        owner.DestroyItemCount(Rod, 1, true);
        owner.GetSession()->HandleGossipHelloOpcode(hello);
        WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
        select.GossipUnit = raene->GetGUID();
        select.GossipID = menu.GetMenuId();
        select.GossipIndex = replacementOption();
        Require(select.GossipIndex >= 0, "Raene did not offer an ordinary replacement for old affected characters");
        owner.GetSession()->HandleGossipSelectOption(select);
        owner.GetSession()->HandleGossipSelectOption(select);
        Require(owner.GetItemCount(Rod, false) == 1 && !owner.GetQuestRewardStatus(26481),
            "Replacement duplicated the Rod or granted later progression");
        std::cout << "PASS kept the original Rod at turn-in and recovered one missing copy from Raene\n";
    }
    std::cout << "PASS Oso's chest, Feign Death, Raene's delivery, native disguise, both affected attackers, and Krolg hand-in\n";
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
        LoadDartolInputs();
        CheckDartol(sConfigMgr->GetBoolDefault("NativeDartolRod.Baseline", false));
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
