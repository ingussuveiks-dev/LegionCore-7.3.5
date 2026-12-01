#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main
#include "ConditionMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "LootPackets.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_desolace();

namespace
{
constexpr uint32 Prior = 14257;
constexpr uint32 GoingDeepQuest = 14260;
constexpr uint32 WetterQuest = 14264;
constexpr uint32 DeepQuest = 14268;
constexpr uint32 MysteryQuest = 14282;
constexpr uint32 Charm = 49064;
constexpr uint32 Trident = 49088;
constexpr uint32 Staff = 49092;
constexpr uint32 Fragment = 49102;
constexpr uint32 Engravings = 49104;
constexpr uint32 Female = 68165;
constexpr uint32 Male = 68086;
constexpr uint32 Breath = 68121;
constexpr uint32 Servant = 35842;
constexpr uint32 ServantCredit = 35843;
constexpr uint32 Servants[] = {175429, 173483, 175451, 173940, 173480, 175456};
constexpr uint32 RubblePiles[] = {54252, 54261, 54267, 54276};

struct SlitherbladePet : LootPet
{
    SlitherbladePet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadSlitherblade(bool original)
{
    auto quests = WorldDatabase.Query(
#include "NativeSlitherblade.inc"
    );
    Require(quests && quests->GetRowCount() == 6, "Native Slitherblade chain missing");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(MysteryQuest + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = MysteryQuest + 1;
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", quest->Id);
        Require(addon && objectives, "Original quests and objectives required");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->PrevQuestID && quest->Id != Prior)
            quest->prevQuests.push_back(quest->PrevQuestID);
        do { quest->LoadQuestObjective(objectives->Fetch()); } while (objectives->NextRow());
        quest->SetSpecialFlag(quest->Id >= DeepQuest ? QUEST_SPECIAL_FLAGS_DELIVER : QUEST_SPECIAL_FLAGS_KILL);
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(173493,175794,173589,175429,173483,175451,173940,173480,175456)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(14260,14264,14268,14282)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(14260,14264,14268,14282)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(35842,4713)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(54252,54261,54267,54276)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(27556,195659)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(35773,35842)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=10680");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=10680");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID=14801");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=15 AND SourceGroup=10680) OR (SourceTypeOrReferenceId=22 AND SourceEntry=35773) OR (SourceTypeOrReferenceId=13 AND SourceEntry=68182)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(68086,68165,68167,68121,68182)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_linked_spell AS SELECT * FROM legion_world.spell_linked_spell WHERE ABS(spell_trigger) IN(68086,68165,68167,68121,68210)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sSpellMgr->LoadSpellLinked();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original Naga loot did not load");
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() > 0, "The original fragment loot did not load");
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    if (!original)
        AddSC_desolace();
    sScriptMgr->SwapScriptContext(true);
    sConditionMgr->LoadConditions();
    sScriptDataStore->ValidateSpellScripts();
}

Position NagaPosition(uint32 guid)
{
    auto actor = sObjectMgr->GetCreatureData(guid);
    Require(actor && actor->mapid == 1 && actor->zoneId == 405, "Original Desolace actor placement missing");
    return {actor->posX, actor->posY, actor->posZ, actor->orientation};
}

void UseNagaItem(LootPlayer& player, uint32 entry, uint32 spell)
{
    Item* item = player.GetItemByEntry(entry);
    Require(item && item->IsInWorld(), "Native quest item required");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = spell;
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 1600);
}

void CheckSlitherblade(bool original, uint8 race, uint8 gender)
{
    Map desolace(1, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Slitherblade probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, desolace, 1426000 + race, NagaPosition(173493));
    player.SetRace(race);
    player.SetGender(gender);
    player.setFactionForRace(race);
    player.SetLevel(30);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    player.UpdateZone(405, player.GetAreaId());
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Prior);

    auto move = [&](uint32 guid, uint32 entry)
    {
        Position location = NagaPosition(guid);
        desolace.LoadGrid(location.GetPositionX(), location.GetPositionY());
        desolace.PlayerRelocation(&player, location.GetPositionX(), location.GetPositionY(), location.GetPositionZ(), location.GetOrientation());
        player.UpdateZone(405, player.GetAreaId());
        auto actor = desolace.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, entry, guid));
        Require(actor && actor->IsAlive(), "Original actor missing in native Desolace grid");
        return actor;
    };
    auto accept = [&](uint32 quest, Creature* actor)
    {
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestID = quest;
        packet.QuestGiverGUID = actor->GetGUID();
        session->HandleQuestGiverAcceptQuest(packet);
        Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Native giver did not admit its quest");
    };
    auto reward = [&](uint32 quest, Creature* actor)
    {
        auto info = sQuestDataStore->GetQuestTemplate(quest);
        std::cout << "CASE reward quest=" << quest << " status=" << player.GetQuestStatus(quest)
            << " receiver=" << actor->hasInvolvedQuest(quest) << " interact=" << player.CanInteractWithQuestGiver(actor)
            << " canReward=" << player.CanRewardQuest(info, false) << std::endl;
        WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        packet.QuestID = quest;
        packet.QuestGiverGUID = actor->GetGUID();
        packet.ItemChoiceID = info->RewardChoiceItemId[0];
        if (!packet.ItemChoiceID && info->PackageID)
        {
            if (auto rewards = sDB2Manager.GetQuestPackageItems(info->PackageID))
                for (auto item : *rewards)
                    if (player.CanSelectQuestPackageItem(item))
                    {
                        packet.ItemChoiceID = item->ItemID;
                        break;
                    }
            if (!packet.ItemChoiceID)
                if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(info->PackageID); fallback && !fallback->empty())
                    packet.ItemChoiceID = fallback->front()->ItemID;
            Require(packet.ItemChoiceID != 0, "The client needs an eligible selection from the native quest reward package");
        }
        session->HandleQuestGiverChooseReward(packet);
        Require(player.GetQuestRewardStatus(quest), "Native receiver did not reward its completed quest");
    };
    auto kill = [&](Creature* victim, Unit& killer)
    {
        killer.DealDamage(victim, std::max(victim->GetHealth(), victim->GetHealth(&killer)));
        Tick(player, 100);
        Require(!victim->IsAlive(), "Expected actual combat death before checking the objective");
    };

    accept(GoingDeepQuest, move(173493, 35773));
    UseNagaItem(player, Charm, 68167);
    uint32 const disguise = gender == GENDER_FEMALE || original ? Female : Male;
    std::cout << "CASE race=" << unsigned(race) << " gender=" << unsigned(player.getGender()) << " male=" << player.HasAura(Male)
        << " female=" << player.HasAura(Female) << " breath=" << player.HasAura(Breath) << " status=" << player.GetQuestStatus(GoingDeepQuest) << std::endl;
    Require(player.HasAura(disguise) && player.HasAura(Breath) && player.GetQuestStatus(GoingDeepQuest) == QUEST_STATUS_COMPLETE,
        "The native charm must really apply the Naga disguise and action bar before completion");
    auto valishj = move(175794, 35827);
    reward(GoingDeepQuest, valishj);
    accept(WetterQuest, valishj);
    Require(player.HasItemCount(Trident, 1), "Valishj must provide the real trident");

    player.RemoveAurasDueToSpell(disguise);
    Require(!player.HasAura(Breath), "Removing the disguise did not clear its action bar aura");
    kill(move(Servants[0], Servant), player);
    auto progress = [&] { return player.GetQuestObjectiveData(WetterQuest, ServantCredit); };
    if (original)
    {
        Require(progress() == 1, "Unrestricted original SmartAI did not reproduce an undisguised kill credit");
        std::cout << "EXPECTED_BROKEN the original Servant death grants credit with the disguise removed\n";
        return;
    }
    Require(progress() == 0 && player.HasItemCount(Charm, 1), "Undisguised death produced credit or Going Deep consumed the reusable charm");
    auto cooldown = player.GetSpellCooldownDelay(68167);
    std::this_thread::sleep_for(std::chrono::milliseconds(uint32(cooldown * 1000.0) + 100));
    GameTime::UpdateGameTimers();
    UseNagaItem(player, Charm, 68167);
    Require(player.HasAura(disguise) && player.HasAura(Breath), "The retained item did not restore the disguise");
    kill(move(173589, 4713), player);
    Require(!progress(), "Naga Breath credited a different underwater creature");

    SlitherbladePet pet(player, desolace);
    for (unsigned index = 1; index < std::size(Servants); ++index)
    {
        auto victim = move(Servants[index], Servant);
        if (index == 3)
        {
            Position location = NagaPosition(Servants[index]);
            desolace.CreatureRelocation(&pet, location.GetPositionX(), location.GetPositionY(), location.GetPositionZ(), location.GetOrientation());
            desolace.MoveAllCreaturesInMoveList();
        }
        Unit* killer = index == 3 ? static_cast<Unit*>(&pet) : &player;
        kill(victim, *killer);
        Require(progress() == int32(index), "Each disguised death must yield exactly one native credit, including the pet final blow");
    }
    Require(player.GetQuestStatus(WetterQuest) == QUEST_STATUS_COMPLETE, "Five guarded deaths did not complete Wetter Than Wet");
    move(175794, 35827);
    reward(WetterQuest, valishj);
    Require(!player.HasItemCount(Trident, 1) && player.HasAura(disguise) && player.HasAura(Breath),
        "Wetter Than Wet must consume the trident and retain the disguise for Deep Impact");
    if (player.GetQuestStatus(DeepQuest) == QUEST_STATUS_NONE)
        accept(DeepQuest, valishj);
    Require(player.HasItemCount(Staff, 1), "The next native offer did not provide the staff for Deep Impact");
    Tick(player, 200);
    Require(player.HasAura(68181) && player.HasActiveSpell(68182), "The native staff and override action must survive quest acceptance");

    for (unsigned index = 0; index < std::size(RubblePiles); ++index)
    {
        uint32 const guid = RubblePiles[index];
        auto placement = sObjectMgr->GetGOData(guid);
        Require(placement && placement->id == 195652, "Shatter Rubble needs the actual underwater piles at the surveyed sites");
        desolace.LoadGrid(placement->posX, placement->posY);
        desolace.PlayerRelocation(&player, placement->posX, placement->posY, placement->posZ + 0.6f, placement->orientation);
        player.UpdateZone(405, player.GetAreaId());
        player.SetInWater(true);
        Require(!player.FindNearestGameObject(195659, 5.0f), "A loose guaranteed fragment was present before shattering the pile");
        auto pile = desolace.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, 195652, guid));
        std::cout << "CASE rubble placement " << guid << " found=" << bool(pile) << " exact phase=" << (pile && player.InSamePhase(pile))
            << " los=" << (pile && player.IsWithinLOSInMap(pile)) << " active=" << player.GetQuestStatus(DeepQuest)
            << " area=" << player.GetAreaId() << " range=" << sSpellMgr->GetSpellInfo(68182)->GetMaxRange(true, &player) << std::endl;
        WorldPackets::Spells::CastSpell shatter{WorldPacket(CMSG_CAST_SPELL)};
        shatter.Cast.SpellID = 68182;
        session->HandleCastSpellOpcode(shatter);
        Tick(player, 1100);
        GameObject* fragment = player.FindNearestGameObject(195659, 5.0f);
        std::cout << "CASE rubble " << guid << " staff aura=" << player.HasAura(68181)
            << " published=" << bool(fragment) << std::endl;
        Require(fragment && fragment->HasQuestObjectScope() && fragment->GetOwnerGUID() == player.GetGUID(),
            "The actual cast must expose a private fragment bound to this accepted attempt");
        fragment->Update(10);
        player.SendLoot(fragment->GetGUID(), LOOT_CORPSE);
        Loot* loot = fragment->IsPersonal() ? &player.personalLoot[fragment->GetGUID()] : &fragment->loot;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, ALL_PERMISSION);
        std::cout << "CASE fragment loot state=" << unsigned(fragment->getLootState()) << " live=" << fragment->isSpawned()
            << " active item=" << player.HasQuestForItem(Fragment) << " default=" << fragment->isSpawnedByDefault()
            << " opened=" << (player.GetLootGUID() == fragment->GetGUID()) << " entries=" << response.Items.size() << std::endl;
        auto item = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& slot) { return slot.Loot.ItemID == Fragment; });
        Require(item != response.Items.end(), "The guaranteed native fragment loot is missing");
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(loot->GetGUID(), item->LootListID);
        session->HandleAutostoreLootItemOpcode(take);
        Require(player.GetItemCount(Fragment, false) == index + 1, "A real fragment should be stored once through the native loot packet");
        session->DoLootRelease(fragment->GetGUID());
        desolace.RemoveAllObjectsInRemoveList();
        GameTime::UpdateGameTimers();
    }
    UseNagaItem(player, Fragment, 68201);
    Require(player.HasItemCount(Engravings, 1) && player.GetQuestStatus(DeepQuest) == QUEST_STATUS_COMPLETE,
        "Combining real fragment loot did not create the engravings or complete Deep Impact");
    auto korrah = move(173493, 35773);
    reward(DeepQuest, korrah);
    if (player.GetQuestStatus(MysteryQuest) == QUEST_STATUS_NONE)
    {
        WorldPackets::Quest::QuestGiverAcceptQuest next{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        next.QuestID = MysteryQuest;
        next.QuestGiverGUID = korrah->GetGUID();
        session->HandleQuestGiverAcceptQuest(next);
    }
    Require(player.HasItemCount(Engravings, 1) && player.GetQuestStatus(MysteryQuest) == QUEST_STATUS_COMPLETE,
        "The native follow-up must reprovision the required engravings after Deep Impact consumes them");
    reward(MysteryQuest, korrah);
    Tick(player, 1200);
    Require(!player.HasItemCount(Engravings, 1) && !player.HasItemCount(Charm, 1) && !player.HasAura(disguise) && !player.HasAura(Breath),
        "Mystery Solved turn-in must consume the real engravings and finish the disguise route");
    std::cout << "PASS Slitherblade race=" << unsigned(race) << " disguise=" << disguise
        << " item cast, five guarded actual deaths, rubble loot, engraving creation and final Korrah turn-in\n";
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
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Native turn-in requires isolated character data");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeSlitherblade.Baseline", false);
        LoadSlitherblade(original);
        CheckSlitherblade(original, RACE_BLOODELF, GENDER_MALE);
        if (!original)
            CheckSlitherblade(false, RACE_HUMAN, GENDER_FEMALE);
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
