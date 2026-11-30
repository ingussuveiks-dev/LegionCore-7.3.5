#define main SupplyChestsProbeMain
#include "QuestSupplyChestsNative.cpp"
#undef main

#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"
#include <chrono>
#include <thread>

struct FoulwealdScriptTickTag { using Type = void (Map::*)(); friend Type Access(FoulwealdScriptTickTag); };
template struct FixtureAccess<FoulwealdScriptTickTag, &Map::ScriptsProcess>;

namespace
{
constexpr uint32 Defense = 13989;
constexpr uint32 Previous = 26480;
constexpr uint32 Adornment = 26481;
constexpr uint32 TruePower = 26482;
constexpr uint32 Krolg = 3897;
constexpr uint32 KrolgSpawn = 113877;
constexpr uint32 Rod = 46739;
constexpr uint32 Disguise = 65622;
constexpr uint32 Skull = 5388;
constexpr uint32 Bloodtooth = 3696;
constexpr uint32 BloodtoothSpawn = 112499;
constexpr uint32 Banner = 46777;
constexpr uint32 Plant = 65740;
constexpr uint32 Focus = 300131;
constexpr uint32 FocusSpawn = 75907;
constexpr uint32 Planted = 195143;
constexpr uint32 Murgut = 12918;
constexpr uint32 AttackerEntries[] = {3743, 3749, 3750, Murgut};

Quest const* LoadFoulweald()
{
    auto rows = WorldDatabase.Query(
#include "NativeFoulwealdDefense.inc"
    );
    Require(rows && rows->GetRowCount() == 4, "The original Foulweald quest and adjacent offers are required");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(TruePower + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(13989,26480,26481,26482)");
    Require(addons && addons->GetRowCount() == 4, "Missing native quest addons");
    do
    {
        auto fields = addons->Fetch();
        auto quest = quests[fields[0].GetUInt32()];
        quest->LoadQuestTemplateAddon(fields);
        auto previous = uint32(std::abs(quest->PrevQuestID));
        if (previous && previous < quests.size() && quests[previous])
            quest->prevQuests.push_back(quest->PrevQuestID);
    } while (addons->NextRow());
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged FROM quest_objectives WHERE QuestID=13989");
    Require(objective && objective->GetRowCount() == 1 && objective->Fetch()[4].GetUInt32() == Murgut && objective->Fetch()[5].GetUInt32() == 1,
        "The genuine Chief Murgut objective is required");
    auto quest = quests[Defense];
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    Require(quest->SourceItemId == Banner, "Krolg must provision the original Bloodtooth Banner");
    auto adornment = quests[Adornment];
    auto items = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=26481 ORDER BY StorageIndex");
    Require(items && items->GetRowCount() == 2, "A New Adornment must require both original items");
    for (uint32 item : {Skull, Rod})
    {
        auto fields = items->Fetch();
        Require(fields[2].GetUInt8() == QUEST_OBJECTIVE_ITEM && fields[4].GetUInt32() == item && fields[5].GetUInt32() == 1,
            "A New Adornment item objective changed");
        adornment->LoadQuestObjective(fields);
        items->NextRow();
    }
    adornment->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    auto cast = sSpellMgr->GetSpellInfo(Plant);
    Require(cast && cast->CastingReq.RequiresSpellFocus == 1063 && cast->GetEffect(EFFECT_0)->MiscValue == Planted &&
        cast->GetEffect(EFFECT_1)->Effect == SPELL_EFFECT_SEND_EVENT && cast->GetEffect(EFFECT_1)->MiscValue == 6721,
        "The original grounded banner and event 6721 are required");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=113877 AND id=3897");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE id=3897 AND quest IN(13989,26481,26482)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE id=3897 AND quest IN(13989,26481)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(75907,36630,36631)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts AS SELECT * FROM legion_world.event_scripts WHERE id=6721");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(3743,3749,3750,12918)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadEventScripts();
    auto& name = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto original = name;
    name += " WHERE Entry IN(3743,3750,12918) OR (Entry=3696 AND Item=5388)";
    auto count = (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    name = original;
    Require(count >= 4, "The original creature loot used by the waves and the Ran Bloodtooth skull must be loaded");
    return quest;
}

void CastItem(LootPlayer& player, uint32 entry, uint32 spell)
{
    auto item = player.GetItemByEntry(entry);
    auto info = sSpellMgr->GetSpellInfo(spell);
    Require(item && info, "Expected the real item and native spell");
    WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
    packet.bagIndex = item->GetBagSlot();
    packet.slot = item->GetSlot();
    packet.itemGUID = item->GetGUID();
    packet.Cast.SpellID = spell;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, spell, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_UNIT;
    packet.Cast.Target.Unit = player.GetGUID();
    if (spell == Plant)
    {
        TriggerCastData castData;
        castData.castItem = item;
        Spell check(&player, info, castData);
        check.m_targets = SpellCastTargets(&player, packet.Cast);
        auto admission = check.CheckCast(true);
        std::cout << "CASE native banner admission=" << unsigned(admission) << " area=" << player.GetCurrentAreaID()
            << " cast time=" << info->CalcCastTime(&player) << '\n';
    }
    player.GetSession()->HandleUseItemOpcode(packet);
    Tick(player, info->CalcCastTime(&player) + 500);
}

void SetUpHunter(LootPlayer& player)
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
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());
    GiveSupply(player, Rod, 1);
    CastItem(player, Rod, Disguise);
    Require(player.HasAura(Disguise), "The original disguise must admit interaction with Krolg");
}

void CheckDefense(Quest const* quest)
{
    auto giverSpawn = sObjectMgr->GetCreatureData(KrolgSpawn);
    auto ground = sObjectMgr->GetGOData(FocusSpawn);
    Require(giverSpawn && ground && ground->mapid == 1 && ground->id == Focus, "The original Krolg and Foulweald mound must be placed");
    Position hut{giverSpawn->posX, giverSpawn->posY, giverSpawn->posZ, giverSpawn->orientation};
    Position mound{ground->posX, ground->posY, ground->posZ, ground->orientation};
    Map ashenvale(1, 300, 0, DIFFICULTY_NONE);
    LootPlayer owner(SupplySession(), ashenvale, 1398901, hut);
    SetUpHunter(owner);
    auto krolg = ashenvale.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Krolg, KrolgSpawn));
    Require(krolg && krolg->hasQuest(Defense) && krolg->hasInvolvedQuest(Defense), "Both real Krolg relations are required");
    const_cast<RewardedQuestSet&>(owner.getRewardedQuests()).insert(Previous);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = Defense;
    accept.QuestGiverGUID = krolg->GetGUID();
    owner.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(owner.IsActiveQuest(Defense) && owner.HasItemCount(Banner, 1), "Krolg did not provision the actual banner");

    auto findPlantedBanner = [&]() -> GameObject*
    {
        std::list<GameObject*> objects;
        owner.GetGameObjectListWithEntryInGrid(objects, Planted, 15.0f);
        for (auto object : objects)
            if (!object->GetDBTableGUIDLow() && object->GetSpellId() == Plant && object->isSpawned())
                return object;
        return nullptr;
    };
    CastItem(owner, Banner, Plant);
    Require(!findPlantedBanner() && owner.GetQuestStatus(Defense) == QUEST_STATUS_INCOMPLETE, "The item placed a banner far from the real mound");
    SupplyMove(owner, mound);
    owner.UpdateZone(owner.GetZoneId(), owner.GetAreaId());
    GameTime::UpdateGameTimers();
    std::list<GameObject*> moundObjects;
    owner.GetGameObjectListWithEntryInGrid(moundObjects, Focus, 20.0f);
    for (auto object : moundObjects)
        std::cout << "CASE mound " << object->GetDBTableGUIDLow() << " in-world=" << object->IsInWorld() << " spawned=" << object->isSpawned() << '\n';
    CastItem(owner, Banner, Plant);
    auto planted = findPlantedBanner();
    Require(planted, "The actual Bloodtooth Banner did not appear at the real Foulweald mound");
    std::cout << "CASE exact native focus and Bloodtooth Banner owner=" << bool(planted->GetOwnerGUID())
        << ", waiting for the authored event waves" << std::endl;

    uint32 waves = 0;
    auto finish = std::chrono::steady_clock::now() + std::chrono::seconds(188);
    while (std::chrono::steady_clock::now() < finish && owner.GetQuestStatus(Defense) == QUEST_STATUS_INCOMPLETE)
    {
        GameTime::UpdateGameTimers();
        (ashenvale.*Access(FoulwealdScriptTickTag{}))();
        for (uint32 entry : AttackerEntries)
        {
            std::list<Creature*> attackers;
            owner.GetCreatureListWithEntryInGrid(attackers, entry, 100.0f);
            for (auto attacker : attackers)
            {
                auto summon = attacker->ToTempSummon();
                if (!summon || summon->GetSummonerGUID() != owner.GetGUID() || !summon->IsAlive())
                    continue;
                summon->LowerPlayerDamageReq(uint32(summon->GetMaxHealth()));
                summon->SetLootRecipient(&owner);
                if (entry == Murgut)
                {
                    Require(owner.GetQuestObjectiveData(Defense, Murgut) == 0 && findPlantedBanner(),
                        "The boss needs a living encounter and must not credit before defeat");
                    LootPet pet(owner, ashenvale);
                    pet.Kill(summon, false);
                }
                else
                {
                    ++waves;
                    owner.Kill(summon, false);
                }
            }
        }
        Tick(owner, 250);
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    std::cout << "CASE defeated normal attackers=" << waves << " Murgut credit=" << owner.GetQuestObjectiveData(Defense, Murgut)
        << " quest status=" << unsigned(owner.GetQuestStatus(Defense)) << '\n';
    Require(waves == 17 && owner.GetQuestStatus(Defense) == QUEST_STATUS_COMPLETE && owner.GetQuestObjectiveData(Defense, Murgut) == 1,
        "The authored 17 attackers and actual Murgut pet kill did not provide exactly one objective");
    SupplyMove(owner, hut);
    if (!owner.HasAura(Disguise))
        CastItem(owner, Rod, Disguise);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = Defense;
    reward.QuestGiverGUID = krolg->GetGUID();
    if (auto choices = sDB2Manager.GetQuestPackageItems(quest->PackageID))
        for (auto choice : *choices)
            if (owner.CanSelectQuestPackageItem(choice))
            {
                reward.ItemChoiceID = choice->ItemID;
                break;
            }
    if (!reward.ItemChoiceID)
        if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
            reward.ItemChoiceID = fallback->front()->ItemID;
    Require(reward.ItemChoiceID && owner.CanInteractWithQuestGiver(krolg), "The native Krolg reward requires a package choice and the disguise");
    owner.GetSession()->HandleQuestGiverChooseReward(reward);
    auto follow = sQuestDataStore->GetQuestTemplate(Adornment);
    std::cout << "CASE Krolg reward=" << owner.GetQuestRewardStatus(Defense) << " banner=" << owner.HasItemCount(Banner, 1)
        << " linked=" << (owner.GetNextQuest(krolg->GetGUID(), quest) == follow) << " eligible=" << owner.CanTakeQuest(follow, false)
        << " disguise=" << owner.HasAura(Disguise) << std::endl;
    Require(owner.GetQuestRewardStatus(Defense) && !owner.HasItemCount(Banner, 1) &&
        owner.HasItemCount(reward.ItemChoiceID, 1) && owner.GetNextQuest(krolg->GetGUID(), quest) == follow && owner.CanTakeQuest(follow, false),
        "Krolg did not accept the native defense and unlock A New Adornment");
    std::cout << "PASS all 17 authored attackers, pet defeat of Chief Murgut, quest reward and the following offer\n";
}

Position ReadBloodtoothCamp()
{
    auto boss = WorldDatabase.Query("SELECT position_x,position_y,position_z,orientation FROM creature "
        "WHERE guid=112499 AND id=3696 AND map=1 AND zoneId=331 AND areaId=2357");
    Require(boss && boss->GetRowCount() == 1, "The original Ran Bloodtooth placement is required");
    auto point = boss->Fetch();
    return {point[0].GetFloat(), point[1].GetFloat(), point[2].GetFloat(), point[3].GetFloat()};
}

void CheckAdornment(Position const& camp, bool baseline)
{
    auto quest = sQuestDataStore->GetQuestTemplate(Adornment);
    auto lootRow = WorldDatabase.Query("SELECT Chance FROM creature_loot_template WHERE Entry=3696 AND Item=5388 AND QuestRequired=1");
    Require(lootRow && lootRow->GetRowCount() == 1, "The original Ran Bloodtooth loot row is required");
    auto chance = lootRow->Fetch()[0].GetFloat();
    Require(baseline ? chance > 97.6f && chance < 100.0f && !quest->ItemDrop[0] :
        chance == 100.0f && quest->ItemDrop[0] == Skull && quest->ItemDropQuantity[0] == 1,
        "The guaranteed loot or abandonment cleanup does not match the selected data");
    auto giver = sObjectMgr->GetCreatureData(KrolgSpawn);
    Require(giver, "The original Krolg placement is required");
    Position hut{giver->posX, giver->posY, giver->posZ, giver->orientation};
    Map ashenvale(1, 301, 0, DIFFICULTY_NONE);
    LootPlayer owner(SupplySession(), ashenvale, 2648101, hut);
    SetUpHunter(owner);
    auto krolg = ashenvale.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Krolg, KrolgSpawn));
    Require(krolg && krolg->hasQuest(Adornment) && krolg->hasInvolvedQuest(Adornment), "Both Krolg quest relations are required");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = Adornment;
    accept.QuestGiverGUID = krolg->GetGUID();
    owner.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(!owner.IsActiveQuest(Adornment), "Krolg offered A New Adornment before the defense reward");
    const_cast<RewardedQuestSet&>(owner.getRewardedQuests()).insert(Defense);
    auto acceptQuest = [&]
    {
        SupplyMove(owner, hut);
        owner.GetSession()->HandleQuestGiverAcceptQuest(accept);
        Require(owner.GetQuestStatus(Adornment) == QUEST_STATUS_INCOMPLETE && owner.GetItemCount(Rod, false) == 1,
            "A New Adornment must accept from Krolg and require more than the carried Rod");
    };
    acceptQuest();
    if (baseline)
    {
        GiveSupply(owner, Skull, 1);
        AbandonSupply(owner, Adornment);
        Require(owner.HasItemCount(Skull, 1), "The stock abandonment omission did not reproduce");
        std::cout << "EXPECTED_BROKEN the below-100% skull is also retained when abandoning\n";
        return;
    }

    auto takeSkull = [&](bool petKill)
    {
        SupplyMove(owner, camp);
        Actor ran(&ashenvale, Bloodtooth, BloodtoothSpawn, camp);
        Require(ashenvale.AddToMap(static_cast<Creature*>(&ran)), "Ran Bloodtooth did not enter the map");
        ran.LowerPlayerDamageReq(uint32(ran.GetMaxHealth()));
        ran.SetLootRecipient(&owner);
        if (petKill)
        {
            LootPet pet(owner, ashenvale);
            pet.Kill(&ran, false);
        }
        else
            owner.Kill(&ran, false);
        WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
        open.Unit = ran.GetGUID();
        owner.GetSession()->HandleLootUnit(open);
        WorldPackets::Loot::LootResponse loot;
        ran.loot.BuildLootResponse(loot, &owner, ALL_PERMISSION);
        auto skull = std::find_if(loot.Items.begin(), loot.Items.end(), [](auto const& item) { return item.Loot.ItemID == Skull; });
        Require(ran.isDead(false) && skull != loot.Items.end() && skull->Quantity == 1, "Ran Bloodtooth did not yield exactly one skull");
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.push_back({ran.loot.GetGUID(), skull->LootListID});
        owner.GetSession()->HandleAutostoreLootItemOpcode(take);
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = ran.GetGUID();
        owner.GetSession()->HandleLootRelease(close);
        owner.RemoveLoot(ran.GetGUID());
        Require(owner.GetItemCount(Skull, false) == 1 && owner.GetQuestStatus(Adornment) == QUEST_STATUS_COMPLETE,
            "The actual skull and the original Rod did not complete A New Adornment");
    };
    takeSkull(true);
    AbandonSupply(owner, Adornment);
    Require(!owner.HasItemCount(Skull, 1) && owner.GetItemCount(Rod, false) == 1, "Abandonment must clear only the skull");
    acceptQuest();
    takeSkull(false);
    SupplyMove(owner, hut);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = Adornment;
    reward.QuestGiverGUID = krolg->GetGUID();
    owner.GetSession()->HandleQuestGiverChooseReward(reward);
    auto next = sQuestDataStore->GetQuestTemplate(TruePower);
    Require(owner.GetQuestRewardStatus(Adornment) && !owner.HasItemCount(Skull, 1) && !owner.HasItemCount(Rod, 1) &&
        owner.GetNextQuest(krolg->GetGUID(), quest) == next && owner.CanTakeQuest(next, false),
        "Krolg did not take both real items and unlock True Power of the Rod");
    std::cout << "PASS Ran Bloodtooth pet and player loot, abandonment and reacceptance, Krolg hand-in and the next offer\n";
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
        bool adornment = sConfigMgr->GetBoolDefault("NativeFoulweald.Adornment", false);
        auto camp = adornment ? ReadBloodtoothCamp() : Position{};
        auto defense = LoadFoulweald();
        if (adornment)
            CheckAdornment(camp, sConfigMgr->GetBoolDefault("NativeFoulweald.AdornmentBaseline", false));
        else
            CheckDefense(defense);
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
