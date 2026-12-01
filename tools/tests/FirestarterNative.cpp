#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main
#include "GossipData.h"
#include "GossipDef.h"
#include "NPCPackets.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"

void AddSC_desolace();

namespace
{
constexpr uint32 Palace = 14195;
constexpr uint32 Fire = 14196;
constexpr uint32 Rider = 14198;
constexpr uint32 Runestone = 195445;
constexpr uint32 Gem = 48110;
constexpr uint32 Disciple = 35384;
constexpr uint32 Wispy = 35386;
constexpr uint32 Seething = 35392;
constexpr uint32 Sargeron = 603;
constexpr uint32 DiscipleSpawns[] = {176329, 176287, 176328, 176294, 176280, 176285, 176299};

struct FirestarterPet : LootPet
{
    FirestarterPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadFirestarter(bool original)
{
    auto quests = WorldDatabase.Query(
#include "NativeFirestarter.inc"
    );
    Require(quests && quests->GetRowCount() == 3, "The Sargeron chain is missing");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(Rider + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = Rider + 1;
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMinRepValue,"
            "RequiredMaxRepFaction,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", quest->Id);
        Require(addon && objectives, "Original Sargeron quest requirements missing");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->PrevQuestID && quest->Id != Palace)
            quest->prevQuests.push_back(quest->PrevQuestID);
        do { quest->LoadQuestObjective(objectives->Fetch()); } while (objectives->NextRow());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(173517,176329,176287,176328,176294,176280,176285,176299)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_addon AS SELECT * FROM legion_world.creature_addon WHERE guid IN(173517,176329,176287,176328,176294,176280,176285,176299)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(35382,35384,35386)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(53941,53977)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE quest IN(14195,14196,14198)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE quest IN(14195,14196,14198)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=67410");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=67404");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=35384");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=9821");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID=13584");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadCreatureAddons();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Original Disciple loot did not load");
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    if (!original)
        AddSC_desolace();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

void UseGem(LootPlayer& player)
{
    Item* item = player.GetItemByEntry(Gem);
    Require(item && item->IsInWorld(), "Native item use requires the carried vortex gem");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = 67410;
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 1600);
}

Creature* FindVortex(LootPlayer& owner)
{
    for (ObjectGuid const& guid : *owner.GetSummonList(Wispy))
        if (Creature* vortex = ObjectAccessor::GetCreature(owner, guid); vortex && vortex->IsAlive())
            return vortex;
    return nullptr;
}

void CheckFirestarter(bool original)
{
    Map desolace(1, 300, 0, DIFFICULTY_NONE);
    Position arrival(75.4201f, 892.451f, 143.13f, 0.0f);
    auto session = new WorldSession(0, "Firestarter probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, desolace, 1419601, arrival);
    player.SetRace(RACE_BLOODELF);
    player.setFactionForRace(RACE_BLOODELF);
    player.SetLevel(30);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    player.UpdateZone(405, Sargeron);

    auto placed = sObjectMgr->GetGOData(53977);
    Require(placed && placed->id == Runestone, "The Runestone's real DB placement is required");
    desolace.LoadGrid(placed->posX, placed->posY);
    auto anchor = desolace.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, 35382, 173517));
    auto runestone = desolace.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Runestone, 53977));
    Require(anchor, "Actual palace marker missing");
    Require(runestone && runestone->hasInvolvedQuest(Palace) && runestone->hasQuest(Fire), "The Runestone did not load its actual quest relations");
    auto palace = sQuestDataStore->GetQuestTemplate(Palace);
    player.AddQuest(palace, nullptr);
    anchor->AI()->MoveInLineOfSight_Safe(&player);
    if (original)
    {
        Require(player.GetQuestStatus(Palace) == QUEST_STATUS_INCOMPLETE, "Original palace trigger unexpectedly credited arrival");
        std::cout << "EXPECTED_BROKEN the original arrival marker does not credit the player and has no Firestarter transition\n";
        return;
    }
    Require(player.GetQuestStatus(Palace) == QUEST_STATUS_COMPLETE, "The original palace marker did not acknowledge a nearby player");
    auto move = [&](Position const& where)
    {
        desolace.LoadGrid(where.GetPositionX(), where.GetPositionY());
        desolace.PlayerRelocation(&player, where.GetPositionX(), where.GetPositionY(), where.GetPositionZ(), where.GetOrientation());
        player.UpdateZone(405, Sargeron);
    };
    move(runestone->GetPosition());
    player.RewardQuest(palace, 0, runestone, false);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = Fire;
    accept.QuestGiverGUID = runestone->GetGUID();
    std::cout << "CASE stone GUID=" << runestone->GetGUIDLow() << " map lookup=" << bool(desolace.GetGameObject(runestone->GetGUID()))
        << " distance=" << runestone->GetExactDist(&player) << " interact=" << player.CanInteractWithQuestGiver(runestone)
        << " take=" << player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Fire), false) << std::endl;
    session->HandleQuestGiverAcceptQuest(accept);
    std::cout << "CASE palace rewarded=" << player.GetQuestRewardStatus(Palace) << " fire status=" << player.GetQuestStatus(Fire)
        << " gem=" << player.HasItemCount(Gem, 1) << " gaze=" << player.HasAura(67404) << " terrain area=" << player.GetAreaId() << std::endl;
    Require(player.GetQuestStatus(Fire) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Gem, 1) && player.HasAura(67404),
        "The active Firestarter should provide a gem and reveal the Disciples in Sargeron");

    auto replacement = [&]()
    {
        runestone->Use(&player);
        auto const& menu = player.PlayerTalkClass->GetGossipMenu().GetMenuItems();
        auto option = std::find_if(menu.begin(), menu.end(), [](auto const& item) { return item.second.Action == 67432; });
        return option == menu.end() ? -1 : int32(option->first);
    };
    Require(replacement() < 0, "The Runestone offered a second carried gem");
    player.DestroyItemCount(Gem, 1, true);
    int32 option = replacement();
    Require(option >= 0, "The real Runestone did not offer to replace the lost gem");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = runestone->GetGUID();
    select.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    select.GossipIndex = option;
    session->HandleGossipSelectOption(select);
    Require(player.HasItemCount(Gem, 1) && replacement() < 0, "The real replacement selection did not restore exactly one gem");

    UseGem(player);
    auto vortex = FindVortex(player);
    Require(vortex && vortex->HasQuestObjectScope() && vortex->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == 67410,
        "The gem should summon the matched, owned Wispy Vortex");

    FirestarterPet pet(player, desolace);
    for (unsigned index = 0; index < std::size(DiscipleSpawns); ++index)
    {
        auto data = sObjectMgr->GetCreatureData(DiscipleSpawns[index]);
        Require(data && data->id == Disciple, "The seven original combat targets are required");
        Position contact(data->posX + 1.0f, data->posY, data->posZ, data->orientation);
        move(contact);
        auto victim = desolace.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Disciple, DiscipleSpawns[index]));
        Require(victim && victim->IsAlive() && victim->HasAura(67406), "The original Disciple must be alive and invisible without the reflection");
        desolace.CreatureRelocation(vortex, contact.GetPositionX(), contact.GetPositionY(), contact.GetPositionZ(), contact.GetOrientation());
        if (index == 3)
            desolace.CreatureRelocation(&pet, contact.GetPositionX(), contact.GetPositionY(), contact.GetPositionZ(), contact.GetOrientation());
        desolace.MoveAllCreaturesInMoveList();
        Unit* killer = index == 3 ? static_cast<Unit*>(&pet) : &player;
        killer->DealDamage(victim, std::max(victim->GetHealth(), victim->GetHealth(killer)));
        std::cout << "CASE Disciple " << DiscipleSpawns[index] << " health=" << victim->GetHealth()
            << " distance=" << vortex->GetExactDist(victim) << " objective=" << player.GetQuestObjectiveData(Fire, Seething) << std::endl;
        Require(!victim->IsAlive() && player.GetQuestObjectiveData(Fire, Seething) == (index == 6 ? 1 : 0),
            "Firestarter must credit exactly after seven actual deaths, including the owner's pet kill");
    }
    Require(player.GetQuestStatus(Fire) == QUEST_STATUS_COMPLETE, "The native spell did not complete Firestarter");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = Fire;
    reward.QuestGiverGUID = player.GetGUID();
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(Fire) && !player.HasItemCount(Gem, 1), "The real remote turn-in did not consume the gem");
    std::cout << "PASS real palace marker, runestone acceptance, quest-area sight, seven deaths with the native gem, and journal reward\n";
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
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages were not loaded");
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "The reward requires an isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeFirestarter.Baseline", false);
        LoadFirestarter(original);
        CheckFirestarter(original);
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
