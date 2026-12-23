#define NETHERSTORM_SOCRETHAR_PACKAGE_SUPPORT_ONLY
#include "NativeNetherstormSocretharPackage.cpp"
#include "GridNotifiersImpl.h"
#include "MovementPackets.h"
#include "NetherstormSocretharAldor.h"
#include "NPCPackets.h"
#include "ObjectVisitors.hpp"

void AddSC_netherstorm_socrethar_aldor();

namespace
{
namespace Aldor = NetherstormSocretharAldor;
constexpr uint32 Boss = 20132, BossSpawn = 25273, Kaylaan = 20794, KaylaanSpawn = 27049;
constexpr uint32 Adyen = 18537, Orelis = 19466, Karja = 19467, IshanahSpawn = 20469;
constexpr uint32 Prerequisite = 10410, AldorReputation = 932;
Position const Landing{4802.63f, 3775.42f, 210.53f, 5.49f};
Position const Overlord{4778.46f, 3455.36f, 104.13f, 0.79f};

void LoadAldor(char const* migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string const quests = "(10189,10193,10194,10197,10198,10200,10202,10328,10329,10330,10338,10341,"
        "10365,10380,10381,10407,10409,10410,10431,10432,10507,10508,10509,10652,11039,30052)";
    for (auto table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowQuestLootTable(table, "ID IN" + quests);
    ShadowQuestLootTable("quest_objectives", "QuestID IN" + quests);
    ShadowQuestLootTable("quest_visual_effect", "ID=251645");
    ShadowQuestLootTable("creature_queststarter", "quest IN" + quests);
    ShadowQuestLootTable("creature_questender", "quest IN" + quests);
    ShadowQuestLootTable("creature", "guid IN(20461,20469,20467,25273,27049,410409) OR id=23491");
    ShadowQuestLootTable("creature_template", "entry IN(18530,18537,18538,19466,19467,20132,20794,20929,20930,23491,299)");
    ShadowQuestLootTable("creature_loot_template", "Entry IN(20132,20929,20930)");
    ShadowQuestLootTable("item_loot_template", "Entry=30260");
    ShadowQuestLootTable("gameobject_template", "entry IN(184604,184605)");
    ShadowQuestLootTable("smart_scripts", "source_type=0 AND entryorguid IN(20132,23491,-25273)");
    ShadowQuestLootTable("conditions", "SourceEntry IN(35596,35598,35599,35600,36314)");
    ShadowQuestLootTable("spell_script_names", "spell_id IN(35596,35598,35599,35600)");

    auto const* shieldMigration = std::getenv("LEGION_SOCRETHAR_PROTECTION_MIGRATION");
    auto const* packageMigration = std::getenv("LEGION_SOCRETHAR_PACKAGE_MIGRATION");
    Require(shieldMigration && packageMigration, "The previously released protection and package updates are required");
    ApplyQuestLootMigration(shieldMigration);
    ApplyQuestLootMigration(packageMigration);
    if (migration)
        ApplyQuestLootMigration(migration);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellTargetPositions();
    sConditionMgr->LoadConditions();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    if (migration)
        AddSC_netherstorm_socrethar_aldor();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original corpse loot must load");
    std::set<uint32> lootIds;
    LootTemplates_Item.LoadAndCollectLootIds(lootIds);
    Require(lootIds.count(Package), "The original Scryer package must load");
}

Creature* SceneActor(Creature& anchor, uint32 entry)
{
    std::list<Creature*> actors;
    anchor.GetCreatureListWithEntryInGrid(actors, entry, 235.0f);
    for (Creature* actor : actors)
        if (actor->IsAlive() && !actor->IsDespawn() && actor->ToTempSummon() &&
            actor->ToTempSummon()->GetSummonerGUID() == anchor.GetGUID())
            return actor;
    return nullptr;
}

void Relocate(LootPlayer& player, Position const& position)
{
    player.GetMap()->PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(),
        position.GetPositionZ(), position.GetOrientation());
}

void NotifyArrival(LootPlayer& player)
{
    Trinity::AIRelocationNotifier notifier(player);
    Trinity::VisitNearbyObject(&player, player.GetVisibilityRange(), notifier);
}

void TakePortal(LootPlayer& player, bool toSeat)
{
    Relocate(player, toSeat ? Overlord : Landing);
    player.SetClientControl(&player, true);
    uint32 const spell = toSeat ? 35743 : 35744;
    Item* stone = player.GetItemByEntry(Stone);
    Require(stone && player.CastSpell(&player, spell, true, stone) == SPELL_CAST_OK,
        "The existing Stone portal spell must create the original portal on this side");
    Tick(player, 400);
    GameObject* portal = player.GetGameObject(spell);
    Require(portal && portal->GetEntry() == (toSeat ? 184604 : 184605), "The proper native portal was not published");
    MovePlayer(player, *portal);
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = portal->GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
    Tick(player, 700);
    Require(player.IsBeingTeleportedNear(), "The original portal must initiate a same-map transfer");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    Require(!player.HasPendingTeleport() && player.GetExactDist(toSeat ? &Landing : &Overlord) < 1.0f,
        "Native teleport acknowledgement must arrive at the actual portal destination");
}

void Advance(Creature& trigger, Creature& boss, LootPlayer& player, uint32 duration)
{
    Map& map = *trigger.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        trigger.Update(100);
        boss.Update(100);
        for (auto entry : {Adyen, Orelis, Karja, 20929u, 20930u, Kaylaan, Aldor::Ishanah})
            if (Creature* actor = SceneActor(trigger, entry))
                actor->Update(100);
        (map.*Access(ManaforgeMoveQueueTag{}))();
        map.RemoveAllObjectsInRemoveList();
        Tick(player, 100);
    }
}

void AcceptAldor(LootPlayer& player, Creature& ishanah)
{
    Accept(player, ishanah, Aldor::Quest);
    Require(player.GetQuestStatus(Aldor::Quest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Stone) == 1,
        "The original Aldor quest must accept and give its Stone");
}

void SelectAdyen(LootPlayer& player, Creature& adyen)
{
    MovePlayer(player, adyen);
    Require(sScriptMgr->OnGossipHello(&player, &adyen) && player.PlayerTalkClass->GetGossipMenu().GetMenuItemCount() == 1,
        "The expedition Adyen must offer the one original readiness choice");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = adyen.GetGUID();
    select.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void CheckAldor(bool baseline)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& receiver = PlacedCreature(map, Aldor::Ishanah, IshanahSpawn);
    auto& boss = PlacedCreature(map, Boss, BossSpawn);
    auto& outsideKaylaan = PlacedCreature(map, Kaylaan, KaylaanSpawn);
    LootPlayer player(Session(), map, 10409001, receiver.GetPosition());
    LootPlayer member(Session(), map, 10409002, receiver.GetPosition());
    LootPlayer visitor(Session(), map, 10409003, receiver.GetPosition());
    for (auto* participant : {&player, &member, &visitor})
    {
        InitializePlayer(*participant, RACE_HUMAN);
        participant->SetLevel(70);
        participant->SetMaxHealth(1000000);
        participant->SetHealth(1000000);
        participant->GetReputationMgr().SetReputation(sFactionStore.LookupEntry(AldorReputation), 9000);
    }
    Accept(player, receiver, Aldor::Quest);
    Require(!player.HasItemCount(Stone), "Aldor admission must preserve Ishanah's Help");
    for (auto* participant : {&player, &member})
    {
        participant->SetRewardedQuest(Prerequisite);
        AcceptAldor(*participant, receiver);
    }

    if (baseline)
    {
        Relocate(player, Landing);
        Require(!sObjectMgr->GetCreatureData(Aldor::TriggerSpawn) && !map.GetCreature(Aldor::TriggerGuid()),
            "The old landing must lack the original supporting event trigger");
        Require(receiver.hasInvolvedQuest(Aldor::Quest) && outsideKaylaan.IsAlive(), "Original Shattrath and outdoor actors must exist");
        std::cout << "COUNTERFACTUAL original Aldor landing has no support encounter\n";
        return;
    }

    auto& trigger = PlacedCreature(map, Aldor::Trigger, Aldor::TriggerSpawn);
    Relocate(visitor, Landing);
    NotifyArrival(visitor);
    Require(!SceneActor(trigger, Adyen), "A nearby outsider must not start the Aldor event");

    Group group;
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(10409, 0);
    for (auto* participant : {&player, &member})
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
    } groupCleanup{player, member};

    auto offer = [&]() -> Creature&
    {
        TakePortal(player, true);
        NotifyArrival(player);
        Relocate(member, Landing);
        NotifyArrival(member);
        Creature* adyen = SceneActor(trigger, Adyen);
        Require(adyen && SceneActor(trigger, Orelis) && SceneActor(trigger, Karja), "All three real support actors must appear");
        Require(adyen->IsInPersonnalVisibilityList(player.GetGUID()) && adyen->IsInPersonnalVisibilityList(member.GetGUID()) &&
            !adyen->IsInPersonnalVisibilityList(visitor.GetGUID()), "The party can see its support actors without exposing them to visitors");
        return *adyen;
    };

    Creature& first = offer();
    SelectAdyen(player, first);
    Require(boss.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) && outsideKaylaan.ShouldHideFor(player.GetGUID()) &&
        !outsideKaylaan.ShouldHideFor(visitor.GetGUID()), "Adyen's actual selection must protect the staged fight and its actors");
    Abandon(player, Aldor::Quest);
    Advance(trigger, boss, player, 6500);
    Require(!SceneActor(trigger, Adyen) && !boss.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) &&
        !outsideKaylaan.ShouldHideFor(player.GetGUID()), "Abandonment must release the boss and restore the original placement");
    AcceptAldor(player, receiver);

    SelectAdyen(player, offer());
    MovePlayer(player, receiver);
    MovePlayer(member, receiver);
    Advance(trigger, boss, player, 6500);
    Require(!SceneActor(trigger, Adyen) && !boss.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE),
        "A party that leaves the island must be able to return and start a fresh attempt");

    Creature& leader = offer();
    SelectAdyen(player, leader);
    unsigned waves = 0;
    bool subdued = false;
    for (uint32 elapsed = 0; elapsed < 320000 && boss.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE); elapsed += 500)
    {
        Advance(trigger, boss, player, 500);
        Require(SceneActor(trigger, Adyen), "The authored route ended before the boss was released");
        if (Creature* enemy = SceneActor(trigger, 20929); enemy || (enemy = SceneActor(trigger, 20930)))
        {
            ++waves;
            MovePlayer(player, *enemy);
            Defeat(*enemy, player, player);
        }
        if (Creature* kaylaan = SceneActor(trigger, Kaylaan); !subdued && kaylaan && player.IsValidAttackTarget(kaylaan))
        {
            MovePlayer(player, *kaylaan);
            ResearchPet pet(player, map);
            pet.setFaction(player.getFaction());
            pet.DealDamage(kaylaan, 10000000);
            Require(kaylaan->IsAlive() && kaylaan->HealthBelowPct(26), "A pet one-hit must subdue Kaylaan at the living threshold");
            subdued = true;
            Require(boss.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) && player.GetQuestStatus(Aldor::Quest) == QUEST_STATUS_INCOMPLETE,
                "Kaylaan's threshold cannot award victory or skip Ishanah");
        }
    }
    Creature* kaylaan = SceneActor(trigger, Kaylaan);
    Creature* ishanah = SceneActor(trigger, Aldor::Ishanah);
    Require(waves == 3 && subdued && kaylaan && kaylaan->HasAura(29266) && ishanah && !ishanah->HasAura(29266),
        "The real three waves, Kaylaan, Ishanah and resurrection must precede the boss release");
    Require(!ishanah->hasInvolvedQuest(Aldor::Quest) && boss.IsAlive() && !boss.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE),
        "Ishanah must wait for actual boss death before offering the field turn-in");
    for (auto* participant : {&player, &member, &visitor})
        MovePlayer(*participant, boss);
    ResearchPet pet(player, map);
    pet.setFaction(player.getFaction());
    Defeat(boss, player, pet);
    Tick(member, 500);
    std::cout << "Socrethar native death owner=" << player.GetQuestStatus(Aldor::Quest)
        << '/' << player.GetQuestObjectiveData(Aldor::Quest, Boss)
        << " member=" << member.GetQuestStatus(Aldor::Quest) << '/' << member.GetQuestObjectiveData(Aldor::Quest, Boss) << '\n';
    Require(player.GetQuestStatus(Aldor::Quest) == QUEST_STATUS_COMPLETE && member.GetQuestStatus(Aldor::Quest) == QUEST_STATUS_COMPLETE &&
        visitor.GetQuestStatus(Aldor::Quest) == QUEST_STATUS_NONE, "Native pet killing-blow credit must reach the eligible party");
    Require(ishanah->hasInvolvedQuest(Aldor::Quest) && !ishanah->hasQuest(Aldor::Quest), "The field Ishanah must allow only the original turn-in");
    Reward(player, *ishanah, Aldor::Quest);
    Reward(member, *ishanah, Aldor::Quest);
    Advance(trigger, boss, player, 155000);
    Require(!SceneActor(trigger, Aldor::Ishanah) && !outsideKaylaan.ShouldHideFor(player.GetGUID()), "Victory cleanup must despawn only encounter actors");
    std::cout << "PASS Socrethar Aldor real escort, ambushes, pet subdual, Ishanah, boss death, party turn-in, abandonment and cleanup\n";
}

void CheckScryer()
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& trigger = PlacedCreature(map, Aldor::Trigger, Aldor::TriggerSpawn);
    auto& boss = PlacedCreature(map, Boss, BossSpawn);
    auto& giver = PlacedCreature(map, Vorenthal, VorenthalSpawn);
    LootPlayer player(Session(), map, 10409010, giver.GetPosition());
    InitializePlayer(player, RACE_ORC);
    player.SetLevel(70);
    player.SetMaxHealth(1000000);
    player.SetHealth(1000000);
    player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(Scryers), 9000);
    player.SetRewardedQuest(BoundForGlory);
    Accept(player, giver, TurningPoint);
    OpenPackage(player, true, true);
    Relocate(player, Landing);
    NotifyArrival(player);
    Require(!SceneActor(trigger, Adyen), "Turning Point cannot start the Aldor escort");
    MovePlayer(player, boss);
    boss.AI()->MoveInLineOfSight_Safe(&player);
    Advance(trigger, boss, player, 3500);
    player.SetOrientation(player.GetAngle(&boss));
    auto* orb = player.GetItemByEntry(Presence);
    Require(orb && player.CastSpell(&boss, 36314, false, orb) == SPELL_CAST_OK, "The shared boss must still accept the original Presence cast");
    Tick(player, 1500);
    Require(boss.HasAura(36314), "The Scryer orb must actually weaken Socrethar");
    Defeat(boss, player, player);
    TakePortal(player, false);
    Reward(player, giver, TurningPoint);
    std::cout << "PASS Socrethar Aldor regression preserved independent Scryer Presence, native kill and original reward\n";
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Aldor databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
        sWorld->setFloatConfig(CONFIG_LISTEN_RANGE_SAY, sConfigMgr->GetFloatDefault("ListenRange.Say", 25.0f));
        HashMapHolder<Player>::SetSize(64);
        GameTime::UpdateGameTimers();
        auto const* migration = std::getenv("LEGION_SOCRETHAR_ALDOR_MIGRATION");
        LoadAldor(migration);
        CheckAldor(!migration);
        if (migration)
            CheckScryer();
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
