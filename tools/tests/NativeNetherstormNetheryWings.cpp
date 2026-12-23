#define NATIVE_CREATURE_QUEST_LOOT_SUPPORT_ONLY
#include "NativeNetherstormMarkaru.cpp"
#include "Group.h"
#include "NPCPackets.h"
#include "SpellPackets.h"
#include <chrono>
#include <thread>

void AddSC_netherstorm_dabiri();
void AddSC_npc_taxi();
struct WingsGroupGuidTag { using Type = ObjectGuid Group::*; friend Type Access(WingsGroupGuidTag); };
template struct FixtureAccess<WingsGroupGuidTag, &Group::m_guid>;

namespace
{
constexpr uint32 Wings = 10438, Prerequisite = 10437, FollowUp = 10439;
constexpr uint32 Dabiri = 20907, Drake = 20903, Conduit = 20899;
constexpr uint32 Disruptor = 29778, Bomb = 35734, Focus = 184643, TaxiPath = 627;
constexpr std::array<uint32, 4> FocusSpawns{420638, 420639, 420640, 420641};

void LoadWings(char const* migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string const quests = "(10437,10438,10439,30052)";
    for (auto table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowQuestLootTable(table, "ID IN" + quests);
    ShadowQuestLootTable("quest_objectives", "QuestID IN" + quests);
    ShadowQuestLootTable("quest_visual_effect", "ID=251645");
    ShadowQuestLootTable("creature_queststarter", "quest IN" + quests);
    ShadowQuestLootTable("creature_questender", "quest IN" + quests);
    ShadowQuestLootTable("creature", "guid IN(27266,27267,27268)");
    ShadowQuestLootTable("creature_template", "entry IN(20899,20903,20907,299)");
    ShadowQuestLootTable("creature_text", "CreatureID=20907");
    // Keep an unrelated watch post object in both fixtures so the original
    // missing focus can be tested without an empty-table loader error.
    WorldDatabase.DirectExecute("SET @nethery_control_go := (SELECT MIN(guid) FROM gameobject WHERE map=530 AND zoneId=3523 AND id<>184643)");
    ShadowQuestLootTable("gameobject_template", "entry=184643 OR entry=(SELECT id FROM gameobject WHERE guid=@nethery_control_go)");
    ShadowQuestLootTable("gameobject", "guid=@nethery_control_go OR id=184643 OR guid IN(420638,420639,420640,420641)");
    ShadowQuestLootTable("smart_scripts", "source_type=0 AND entryorguid IN(20899,-27266)");
    ShadowQuestLootTable("conditions", "SourceEntry=35734 AND SourceTypeOrReferenceId IN(13,17)");
    if (migration)
        ApplyQuestLootMigration(migration);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sCreatureTextMgr->LoadCreatureTexts();
    sConditionMgr->LoadConditions();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_netherstorm_dabiri();
    AddSC_npc_taxi();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();

    Require(sSpellMgr->GetSpellInfo(Bomb)->CastingReq.RequiresSpellFocus == 1421 &&
        sTaxiPathStore.LookupEntry(TaxiPath) && sTaxiPathNodesByPath[TaxiPath].size() == 20,
        "The matched item spell and 20-node flight must be present");
}

void PlacePlayer(LootPlayer& player, Position const& position)
{
    player.GetMap()->PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(),
        position.GetPositionZ(), position.GetOrientation());
}

SpellCastResult CastItem(LootPlayer& player)
{
    auto* item = player.GetItemByEntry(Disruptor);
    Require(item, "The test must use the actual carried Disruptor");
    SpellCastTargets targets;
    targets.SetCaster(&player);
    return player.CastSpell(targets, sSpellMgr->GetSpellInfo(Bomb), nullptr, TRIGGERED_NONE, item);
}

void UseDisruptor(LootPlayer& player)
{
    auto* item = player.GetItemByEntry(Disruptor);
    Require(item, "The actual item must still be carried during the flight");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Bomb;
    player.GetSession()->HandleUseItemOpcode(use);
}

void SelectFlight(LootPlayer& player, Creature& drake)
{
    MovePlayer(player, drake);
    player.PlayerTalkClass->ClearMenus();
    Require(sScriptMgr->OnGossipHello(&player, &drake) && player.PlayerTalkClass->GetGossipMenu().GetMenuItemCount() == 1,
        "The original drake must offer its route to a player carrying the quest item");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = drake.GetGUID();
    select.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    Require(player.isInFlight() && player.GetMotionMaster()->GetCurrentMovementGeneratorType() == FLIGHT_MOTION_TYPE,
        "The normal drake gossip packet must start the native flight movement");
}

void CheckWings(bool baseline)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& dabiri = PlacedCreature(map, Dabiri, 27268);
    auto& drake = PlacedCreature(map, Drake, 27267);
    auto& conduit = PlacedCreature(map, Conduit, 27266);
    LootPlayer player(Session(), map, 10438001, dabiri.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    player.GetMotionMaster()->Initialize();
    player.SetClientControl(&player, true);
    Accept(player, dabiri, Wings);
    Require(player.GetQuestStatus(Wings) == QUEST_STATUS_NONE, "Recipe for Destruction must gate the original offer");
    player.SetRewardedQuest(Prerequisite);
    Accept(player, dabiri, Wings);
    Require(player.GetQuestStatus(Wings) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Disruptor) == 1 &&
        player.GetItemByEntry(Disruptor)->GetSpellCharges() == -30, "Dabiri must provide the authentic 30-charge item");

    Position const pass{3931.23f, 1998.43f, 388.046f}; // Native path 627 point 7.
    PlacePlayer(player, pass);
    if (baseline)
    {
        Require(CastItem(player) == SPELL_FAILED_REQUIRES_SPELL_FOCUS && conduit.IsAlive() &&
            player.GetItemByEntry(Disruptor)->GetSpellCharges() == -30, "The missing world focus must reject the authentic item without consuming charges");
        std::cout << "COUNTERFACTUAL original Nethery Wings has no focus in the native flight window\n";
        return;
    }

    std::array<GameObject*, 4> focuses;
    for (std::size_t index = 0; index < FocusSpawns.size(); ++index)
    {
        focuses[index] = &PlacedObject(map, FocusSpawns[index]);
        Require(focuses[index]->GetEntry() == Focus && focuses[index]->GetGOInfo()->spellFocus.spellFocusType == 1421,
            "All four world placements must retain the original spell-focus ID");
    }
    Require(conduit.GetReactState() == REACT_PASSIVE && !conduit.isRegeneratingHealth(),
        "The conduit must remain passive and retain bombing damage");
    MovePlayer(player, dabiri);
    Require(CastItem(player) == SPELL_FAILED_REQUIRES_SPELL_FOCUS, "An out-of-range item use must still fail at the watch post");

    Abandon(player, Wings);
    Require(!player.HasItemCount(Disruptor), "The provided item must be cleaned up on abandonment");
    sScriptMgr->OnGossipSelect(&player, &dabiri, 1, 1001);
    Tick(player, 1500);
    Require(!player.HasItemCount(Disruptor), "A stale replacement option must refuse an abandoned quest");
    sScriptMgr->OnGossipSelect(&player, &drake, 1, 1001);
    Require(!player.isInFlight(), "A stale drake choice must refuse an abandoned quest");
    Accept(player, dabiri, Wings);
    auto* item = player.GetItemByEntry(Disruptor);
    Require(item, "Reacceptance must provide the original device");
    player.DestroyItem(item->GetBagSlot(), item->GetSlot(), true);
    sScriptMgr->OnGossipSelect(&player, &drake, 1, 1001);
    Require(!player.isInFlight(), "The drake must also refuse a missing Disruptor on an accepted quest");
    MovePlayer(player, dabiri);
    sScriptMgr->OnGossipSelect(&player, &dabiri, 1, 1001);
    for (unsigned tick = 0; tick < 25; ++tick)
    {
        dabiri.Update(100);
        Tick(player, 100);
    }
    Require(player.GetItemCount(Disruptor) == 1, "The original replacement spell must replace a spent or missing device");

    int32 const initialCharges = player.GetItemByEntry(Disruptor)->GetSpellCharges();
    SelectFlight(player, drake);
    for (uint32 elapsed = 0; elapsed < 90000 && player.isInFlight(); elapsed += 100)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        GameTime::UpdateGameTimers();
        Tick(player, 100);
        conduit.Update(100);
        if (conduit.IsAlive() && conduit.GetExactDist(&player) < 70.0f && !player.HasSpellCooldown(Bomb) &&
            std::any_of(focuses.begin(), focuses.end(), [&](GameObject const* focus) { return focus->GetExactDist(&player) < 46.0f; }))
            UseDisruptor(player);
    }
    int32 const shots = player.GetItemByEntry(Disruptor)->GetSpellCharges() - initialCharges;
    std::cout << "Nethery Wings flight shots=" << shots << " conduit health=" << conduit.GetHealth()
        << " quest=" << player.GetQuestStatus(Wings) << " player z=" << player.GetPositionZ() << '\n';
    Require(shots > 1 && !conduit.IsAlive(), "Repeated native item-use packets during flight must destroy the original conduit");
    Require(!player.isInFlight() && player.GetExactDist(&drake) < 20.0f, "The original taxi must land back at the watch post");
    Tick(player, 500);
    Require(player.GetQuestStatus(Wings) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Wings, Conduit) == 1,
        "Only the real conduit death must complete the original objective");
    Reward(player, dabiri, Wings);
    Require(!player.HasItemCount(Disruptor) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(FollowUp), false),
        "The original reward must remove the device and reveal Dimensius");
    Respawn(conduit);
    Require(conduit.IsAlive() && conduit.GetReactState() == REACT_PASSIVE && !conduit.isRegeneratingHealth(),
        "The next player's original conduit must respawn in its proper state");
    Require(player.AddItem(Disruptor, 1), "The fixture needs an unrelated old copy of the device");
    PlacePlayer(player, pass);
    // The completed quest is independent of the preceding flight's item cooldown.
    player.RemoveSpellCooldown(Bomb, false);
    auto const result = CastItem(player);
    if (result != SPELL_FAILED_CASTER_AURASTATE)
        std::cout << "Unexpected post-reward cast result " << result << '\n';
    Require(result == SPELL_FAILED_CASTER_AURASTATE && conduit.IsAlive() &&
        player.GetItemByEntry(Disruptor)->GetSpellCharges() == -30, "An old device cannot bomb the conduit after the quest ends");

    LootPlayer owner(Session(), map, 10438002, dabiri.GetPosition());
    LootPlayer member(Session(), map, 10438003, dabiri.GetPosition());
    LootPlayer outsider(Session(), map, 10438004, dabiri.GetPosition());
    for (auto* participant : {&owner, &member, &outsider})
    {
        InitializePlayer(*participant, RACE_HUMAN);
        participant->SetLevel(70);
        participant->SetRewardedQuest(Prerequisite);
        Accept(*participant, dabiri, Wings);
        Require(participant->GetQuestStatus(Wings) == QUEST_STATUS_INCOMPLETE, "Each player must actually accept the quest");
        MovePlayer(*participant, conduit);
    }

    PlacePlayer(owner, pass);
    owner.SetClientControl(&owner, true);
    owner.Mount(drake.GetDisplayId());
    auto const healthBeforeBomb = conduit.GetHealth();
    UseDisruptor(owner);
    for (unsigned tick = 0; tick < 25; ++tick)
    {
        Tick(owner, 100);
        conduit.Update(100);
    }
    std::cout << "Nethery Wings mounted=" << owner.IsMounted() << " charges=" << owner.GetItemByEntry(Disruptor)->GetSpellCharges()
        << " conduit health=" << healthBeforeBomb << '/' << conduit.GetHealth() << '\n';
    Require(owner.IsMounted() && !owner.isInFlight() && conduit.IsAlive() && conduit.GetHealth() < healthBeforeBomb &&
        owner.GetItemByEntry(Disruptor)->GetSpellCharges() == -29, "An ordinary mounted player must also be able to bomb the conduit");
    owner.Dismount();
    MovePlayer(owner, conduit);

    Group group;
    group.*Access(WingsGroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(Wings, 0);
    for (auto* participant : {&owner, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = participant->GetGUID();
        slot.Class = participant->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        participant->SetGroup(&group, 0);
    }
    struct GroupCleanup
    {
        LootPlayer& Owner;
        LootPlayer& Member;
        ~GroupCleanup() { Owner.SetGroup(nullptr); Member.SetGroup(nullptr); }
    } groupCleanup{owner, member};
    ResearchPet pet(owner, map);
    pet.setFaction(owner.getFaction());
    Defeat(conduit, owner, pet);
    Tick(member, 500);
    Require(owner.GetQuestStatus(Wings) == QUEST_STATUS_COMPLETE && owner.GetQuestObjectiveData(Wings, Conduit) == 1 &&
        member.GetQuestStatus(Wings) == QUEST_STATUS_COMPLETE && member.GetQuestObjectiveData(Wings, Conduit) == 1 &&
        outsider.GetQuestStatus(Wings) == QUEST_STATUS_INCOMPLETE && !outsider.GetQuestObjectiveData(Wings, Conduit),
        "A real one-hit pet kill must preserve native owner and eligible party credit");
    std::cout << "PASS Nethery Wings actual offer, replacement, taxi, item charges, conduit death, turn-in and follow-up\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = EXIT_SUCCESS;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native strings did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Nethery Wings databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(64);
        HashMapHolder<GameObject>::SetSize(64);
        GameTime::UpdateGameTimers();
        auto const* migration = std::getenv("LEGION_NETHERY_WINGS_MIGRATION");
        LoadWings(migration);
        CheckWings(!migration);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
