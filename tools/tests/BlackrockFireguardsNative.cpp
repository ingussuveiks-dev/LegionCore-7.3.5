#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main

#include "CreatureTextMgr.h"
#include "ItemEnchantmentMgr.h"
#include "MapInstanced.h"
#include "SpellPackets.h"
#include <optional>

void AddSC_blackrock_depths();
void AddSC_instance_blackrock_depths();

namespace
{
constexpr uint32 Dungeon = 230, Totem = 64312, FreeSpirit = 90292, Essence = 48516;
constexpr uint32 Sources[] = {253559, 253560, 253299, 253304, 253302, 253609};

struct FireguardPet : LootPet
{
    FireguardPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

struct FireguardParty
{
    FireguardParty(LootPlayer& player, LootPlayer& partner, uint32 quest) : Members{&player, &partner}
    {
        Party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(quest, 0);
        for (auto member : Members)
        {
            Group::MemberSlot slot;
            slot.Guid = member->GetGUID();
            slot.Class = member->getClass();
            const_cast<Group::MemberSlotList&>(Party.GetMemberSlots()).push_back(slot);
            member->SetGroup(&Party, 0);
        }
        sGroupMgr->AddGroup(&Party);
    }

    ~FireguardParty()
    {
        for (auto member : Members)
            member->SetGroup(nullptr);
        sGroupMgr->RemoveGroup(&Party);
    }

    Group Party;
    std::array<LootPlayer*, 2> Members;
};

void LoadFireguards(bool original)
{
    auto quests = WorldDatabase.Query(
#include "NativeBlackrockFireguards.inc"
    );
    Require(quests && quests->GetRowCount() == 4, "Both original Fireguard quests and introductions must load");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(28466);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        Require(bool(addon), "Original Fireguard quest addon is missing");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->PrevQuestID)
        {
            quest->prevQuests.push_back(quest->PrevQuestID);
            auto objective = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
                "FROM quest_objectives WHERE QuestID=%u", quest->Id);
            Require(objective && objective->GetRowCount() == 1 && objective->Fetch()[4].GetUInt32() == Essence &&
                objective->Fetch()[5].GetUInt32() == 6, "Original six Fireguard essence objectives must load");
            quest->LoadQuestObjective(objective->Fetch());
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
        }
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(82211,265692,94454,264799,253559,253560,253299,253304,253302,253609,253540)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(28287,28301,28401,28465)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(28287,28301,28401,28465)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=230");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(8909,8910,8911,8920)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=90292");
    if (original)
    {
        WorldDatabase.DirectExecute("DELETE FROM spell_script_names WHERE spell_id=90292 AND ScriptName='spell_blackrock_free_fireguard'");
        for (auto entry : {8909, 8910, 8911})
            const_cast<CreatureTemplate*>(sObjectMgr->GetCreatureTemplate(entry))->ScriptID = 0;
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Ordinary Blackrock Depths combat loot must load");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_blackrock_depths();
    AddSC_instance_blackrock_depths();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

void CheckFireguards(Races race, bool original)
{
    bool const horde = race == RACE_TROLL;
    uint32 const introduction = horde ? 28301 : 28287;
    uint32 const questId = horde ? 28465 : 28401;
    Map city(horde ? 1 : 0, 300, 0, DIFFICULTY_NONE);
    MapInstanced parent(Dungeon, 300);
    InstanceMap dungeon(Dungeon, 300, questId, DIFFICULTY_NORMAL, &parent);
    dungeon.CreateInstanceData(nullptr);
    Require(dungeon.GetInstanceScript(), "Probe requires a real Blackrock Depths instance");
    auto actor = [&](Map& map, uint32 spawn)
    {
        auto data = sObjectMgr->GetCreatureData(spawn);
        Require(data && data->mapid == map.GetId(), "An original Fireguard route placement is missing");
        map.LoadGrid(data->posX, data->posY);
        Creature* result = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), data->id, spawn));
        auto missing = "The original route spawn " + std::to_string(spawn) + " did not publish";
        Require(result && result->GetDBTableGUIDLow() == spawn, missing.c_str());
        return result;
    };
    auto starter = actor(city, horde ? 94454 : 82211);
    auto trainer = actor(city, horde ? 264799 : 265692);
    auto session = [] { return new WorldSession(0, "Fireguard probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    LootPlayer player(session(), city, uint64(questId) * 100 + 1, starter->GetPosition());
    LootPlayer partner(session(), city, uint64(questId) * 100 + 2, starter->GetPosition());
    auto const quest = sQuestDataStore->GetQuestTemplate(questId);
    auto accept = [](LootPlayer& tester, Creature& giver, uint32 id)
    {
        WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        request.QuestGiverGUID = giver.GetGUID();
        request.QuestID = id;
        tester.GetSession()->HandleQuestGiverAcceptQuest(request);
    };
    auto reward = [](LootPlayer& tester, Creature& giver, uint32 id, uint32 item)
    {
        WorldPackets::Quest::QuestGiverChooseReward response{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        response.QuestGiverGUID = giver.GetGUID();
        response.QuestID = id;
        response.ItemChoiceID = item;
        tester.GetSession()->HandleQuestGiverChooseReward(response);
    };
    for (auto tester : {&player, &partner})
    {
        tester->SetLevel(50);
        tester->SetRace(race);
        tester->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_SHAMAN);
        tester->setFactionForRace(race);
        tester->InitDisplayIds();
        tester->GetReputationMgr().LoadFromDB({});
        for (auto field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            tester->SetFloatValue(field, 1.0f);
        accept(*tester, *starter, introduction);
        Require(tester->GetQuestStatus(introduction) == QUEST_STATUS_COMPLETE, "The original shaman introduction must be accepted");
        PlacePlayer(*tester, city, trainer->GetPosition());
        reward(*tester, *trainer, introduction, 0);
        accept(*tester, *trainer, questId);
        Require(tester->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE && tester->GetItemCount(Totem) == 1,
            "The real faction trainer must start Slaves of the Firelord and provide its totem");
    }

    auto dungeonActor = [&](uint32 spawn)
    {
        auto data = sObjectMgr->GetCreatureData(spawn);
        Require(data && data->mapid == Dungeon, "Original dungeon spawn data is missing");
        PlacePlayer(player, dungeon, {data->posX, data->posY, data->posZ, data->orientation});
        std::list<Creature*> found;
        player.GetCreatureListWithEntryInGrid(found, data->id, 5.0f);
        for (auto creature : found)
            if (creature->GetDBTableGUIDLow() == spawn)
                return creature;
        throw std::runtime_error("Original dungeon spawn " + std::to_string(spawn) + " did not publish");
    };
    auto first = dungeonActor(Sources[0]);
    Position approach = first->GetNearPosition(1.0f, 0.0f);
    PlacePlayer(player, dungeon, approach);
    PlacePlayer(partner, dungeon, approach);
    auto count = [questId](LootPlayer const& tester) { return tester.GetQuestObjectiveData(questId, Essence); };
    auto use = [](LootPlayer& tester, Creature& target)
    {
        Item* item = tester.GetItemByEntry(Totem);
        Require(item && item->IsInWorld(), "The real carried totem is required");
        tester.RemoveSpellCooldown(FreeSpirit);
        tester.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(FreeSpirit));
        WorldPackets::Spells::ItemUse cast{WorldPacket(CMSG_USE_ITEM)};
        cast.itemGUID = item->GetGUID();
        cast.bagIndex = item->GetBagSlot();
        cast.slot = item->GetSlot();
        cast.Cast.SpellID = FreeSpirit;
        cast.Cast.Target.Flags = TARGET_FLAG_UNIT;
        cast.Cast.Target.Unit = target.GetGUID();
        tester.GetSession()->HandleUseItemOpcode(cast);
        Tick(tester, 3000);
    };
    use(player, *first);
    if (original)
    {
        Require(first->IsAlive() && count(player) == 1, "Counterfactual must reproduce credit from a living Fireguard");
        std::cout << "PASS expected-broken baseline: the original totem granted credit from a living Fireguard\n";
        return;
    }
    Require(first->IsAlive() && !count(player) && player.GetSummonList(Essence)->empty(), "A live target must give neither essence nor credit");

    auto otherElemental = dungeonActor(253540);
    PlacePlayer(player, dungeon, otherElemental->GetNearPosition(1.0f, 0.0f));
    player.DealDamage(otherElemental, std::max(otherElemental->GetHealth(), otherElemental->GetHealth(&player)));
    Require(otherElemental->getDeathState() == CORPSE, "An unrelated native corpse is required for the negative check");
    use(player, *otherElemental);
    Require(!count(player) && player.GetSummonList(Essence)->empty(), "The totem must reject other elemental corpses");

    std::optional<FireguardParty> party;
    for (unsigned index = 0; index < std::size(Sources); ++index)
    {
        auto source = dungeonActor(Sources[index]);
        approach = source->GetNearPosition(1.0f, 0.0f);
        PlacePlayer(player, dungeon, approach);
        PlacePlayer(partner, dungeon, approach);
        if (index % 2)
        {
            FireguardPet pet(player, dungeon);
            pet.SetOwnerGUID(ObjectGuid::Empty);
            player.SetMinion(&pet, true);
            pet.SetOwnerGUID(player.GetGUID());
            pet.setFaction(player.getFaction());
            pet.DealDamage(source, std::max(source->GetHealth(), source->GetHealth(&pet)));
            player.SetMinion(&pet, false);
        }
        else
            player.DealDamage(source, std::max(source->GetHealth(), source->GetHealth(&player)));
        Require(source->getDeathState() == CORPSE && count(player) == index, "Original death must precede essence release without awarding it");
        if (!index)
        {
            player.CastSpell(source, FreeSpirit, true);
            Tick(player, 3000);
            Require(!count(player) && player.GetSummonList(Essence)->empty(), "A bare cast must not substitute for the carried totem");
            use(partner, *source);
            Require(!count(partner) && partner.GetSummonList(Essence)->empty(), "A player outside the tapped group must not use the corpse");
            party.emplace(player, partner, questId);
        }
        use(player, *source);
        auto const& summons = *player.GetSummonList(Essence);
        Require(!summons.empty() && count(player) == index + 1 && count(partner) == index + 1,
            "Original corpse must publish an essence and award eligible group credit exactly once");
        auto spirit = dungeon.GetCreature(summons.back());
        Require(spirit && spirit->ToTempSummon() && spirit->ToTempSummon()->GetSummonerGUID() == player.GetGUID() &&
            spirit->GetDistance(source) < 3.0f, "The real essence actor must appear at the original corpse");
        use(partner, *source);
        Require(count(player) == index + 1 && count(partner) == index + 1 && partner.GetSummonList(Essence)->empty(),
            "A group member must not harvest the same corpse twice");
        auto spiritGuid = spirit->GetGUID();
        spirit->Update(10001);
        dungeon.RemoveAllObjectsInRemoveList();
        Require(dungeon.GetCreature(spiritGuid) == nullptr, "The native ten-second spirit must expire without affecting the credited corpse");
    }
    for (auto tester : {&player, &partner})
    {
        tester->SetGroup(nullptr);
        PlacePlayer(*tester, city, trainer->GetPosition());
        auto choices = sDB2Manager.GetQuestPackageItems(quest->PackageID);
        Require(choices && tester->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE, "Six distinct corpses must finish the quest with its original reward package");
        uint32 choice = 0;
        for (auto item : *choices)
            if (tester->CanSelectQuestPackageItem(item))
            {
                choice = item->ItemID;
                break;
            }
        Require(choice != 0, "Native Shaman reward is missing");
        reward(*tester, *trainer, questId, choice);
        Require(tester->GetQuestRewardStatus(questId) && tester->GetItemCount(choice) == 1 && !tester->HasItemCount(Totem),
            "Actual turn-in must give the original reward and remove the quest totem");
    }
    std::cout << "PASS " << questId << " native trainer, six Fireguard essences from all three entries, direct-pet kills, group and reward\n";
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
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Native reward requires the isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}},{230,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}},{230,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeBlackrockFireguards.Baseline", false);
        LoadFireguards(original);
        CheckFireguards(RACE_DWARF, original);
        CheckFireguards(RACE_TROLL, original);
        CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
        std::cerr << error.what() << '\n';
        return 1;
    }
}
