#define NATIVE_CREATURE_QUEST_LOOT_SUPPORT_ONLY
#include "NativeNetherstormMarkaru.cpp"
#include "GossipData.h"
#include "NPCPackets.h"
#include "Spell.h"
#include "../../src/server/scripts/Outland/netherstorm_dimensius.h"

void AddSC_netherstorm_dabiri();
void AddSC_netherstorm_dimensius();

struct SaeedVictoryHistoryTag { using Type = CreatureTextRepeatMap CreatureTextMgr::*; friend Type Access(SaeedVictoryHistoryTag); };
template struct FixtureAccess<SaeedVictoryHistoryTag, &CreatureTextMgr::mTextRepeatMap>;

namespace
{
namespace Ultris = NetherstormDimensius;
constexpr uint32 Dabiri = 20907, Prerequisite = 10438;

void LoadDimensius(char const* migration, char const* consumeMigration, char const* victoryMigration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowQuestLootTable(table, "ID IN(10437,10438,10439,30052)");
    ShadowQuestLootTable("quest_objectives", "QuestID IN(10437,10438,10439,30052)");
    ShadowQuestLootTable("quest_visual_effect", "ID=251645");
    ShadowQuestLootTable("creature_queststarter", "quest IN(10438,10439,30052)");
    ShadowQuestLootTable("creature_questender", "quest IN(10438,10439,30052)");
    ShadowQuestLootTable("creature_template", "entry IN(299,19554,20899,20907,20984,20985,21780,21783,21805)");
    ShadowQuestLootTable("creature", "guid IN(23634,27268,27376,27377,27378,27379,29681,29682,29763,29764,29765,29766)");
    ShadowQuestLootTable("creature_loot_template", "Entry=19554");
    ShadowQuestLootTable("creature_text", "CreatureID IN(19554,20907,20985,21805)");
    ShadowQuestLootTable("gossip_menu", "MenuID IN(8172,8228,8230)");
    ShadowQuestLootTable("gossip_menu_option", "MenuID IN(8172,8228,8230)");
    ShadowQuestLootTable("smart_scripts", "source_type=0 AND entryorguid IN(19554,20899,20985,-23634,-27379)");
    if (migration)
        ApplyQuestLootMigration(migration);
    if (consumeMigration)
    {
        ShadowQuestLootTable("conditions", "SourceEntry=37422 AND SourceTypeOrReferenceId IN(13,17)");
        ShadowQuestLootTable("spell_script_names", "spell_id=37422");
        ApplyQuestLootMigration(consumeMigration);
    }
    if (victoryMigration)
        ApplyQuestLootMigration(victoryMigration);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 3, "The original Dimensius loot rows must load");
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
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    if (consumeMigration)
    {
        sConditionMgr->LoadConditions();
        sScriptDataStore->LoadSpellScriptNames();
    }
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_netherstorm_dabiri();
    if (migration)
        AddSC_netherstorm_dimensius();
    sScriptMgr->SwapScriptContext(true);
    if (consumeMigration)
        sScriptDataStore->ValidateSpellScripts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    for (uint32 spell : {15496u, 35517u, 37396u, 37397u, 37399u, 37405u, 37409u, 37412u, 37450u, 37500u})
        Require(sSpellMgr->GetSpellInfo(spell), "Each encounter spell must exist in the 26972 catalog");
}

void Prepare(LootPlayer& player)
{
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    player.SetMaxHealth(1000000);
    player.SetHealth(1000000);
    player.GetMotionMaster()->Initialize();
    player.SetClientControl(&player, true);
}

void Greet(LootPlayer& player, Creature& captain)
{
    MovePlayer(player, captain);
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = captain.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void Select(LootPlayer& player, Creature& captain, uint32 menu)
{
    Greet(player, captain);
    Require(player.PlayerTalkClass->GetGossipMenu().GetMenuId() == menu && player.PlayerTalkClass->GetGossipMenu().GetMenuItemCount() == 1,
        "Captain Saeed must expose the correct original choice for this stage");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = captain.GetGUID();
    select.GossipID = menu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void Advance(Map& map, Creature& captain, Creature& boss, std::vector<Creature*> const& allies, LootPlayer& leader, LootPlayer& member,
    uint32 duration, bool follow)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        if (follow && elapsed % 1000 == 0)
        {
            MovePlayer(leader, captain);
            if (&member != &leader)
                MovePlayer(member, captain);
        }
        captain.Update(100);
        boss.Update(100);
        if (boss.IsAlive() && boss.GetDisplayId() == boss.GetNativeDisplayId())
        {
            std::list<Creature*> feeders;
            boss.GetCreatureListWithEntryInGrid(feeders, Ultris::SpawnOfDimensius, 35.0f);
            for (Creature* feeder : feeders)
                feeder->Update(100);
        }
        for (Creature* ally : allies)
            ally->Update(100);
        (map.*Access(ManaforgeMoveQueueTag{}))();
        map.RemoveAllObjectsInRemoveList();
        Tick(leader, 100);
        if (&member != &leader)
            Tick(member, 100);
    }
}

void CheckDimensius(bool baseline, bool consume, bool victory)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& dabiri = PlacedCreature(map, Dabiri, 27268);
    auto& captain = PlacedCreature(map, Ultris::Saeed, Ultris::SaeedSpawn);
    auto& boss = PlacedCreature(map, Ultris::Dimensius, Ultris::BossSpawn);
    Position const camp = captain.GetHomePosition();
    LootPlayer player(Session(), map, 10439001, dabiri.GetPosition());
    Prepare(player);
    Accept(player, dabiri, Ultris::QuestId);
    Require(player.GetQuestStatus(Ultris::QuestId) == QUEST_STATUS_NONE, "On Nethery Wings must gate the offer");
    player.SetRewardedQuest(Prerequisite);
    Accept(player, dabiri, Ultris::QuestId);
    Require(player.GetQuestStatus(Ultris::QuestId) == QUEST_STATUS_INCOMPLETE, "Dabiri must offer the native quest");
    if (baseline)
    {
        Greet(player, captain);
        Require(!player.PlayerTalkClass->GetGossipMenu().GetMenuItemCount() && boss.HasFlag(UNIT_FIELD_FLAGS, Ultris::Protected),
            "The original captain offers no expedition and the boss cannot engage");
        std::cout << "COUNTERFACTUAL original Dimensius has no Saeed selection and the boss is protected\n";
        return;
    }

    std::vector<Creature*> allies;
    for (Ultris::ActorSpawn const& spawn : Ultris::Escort)
        allies.push_back(&PlacedCreature(map, spawn.Entry, spawn.Spawn));

    LootPlayer member(Session(), map, 10439002, dabiri.GetPosition());
    LootPlayer outsider(Session(), map, 10439003, dabiri.GetPosition());
    for (auto* participant : {&member, &outsider})
    {
        Prepare(*participant);
        participant->SetRewardedQuest(Prerequisite);
        Accept(*participant, dabiri, Ultris::QuestId);
    }
    MovePlayer(member, captain);
    MovePlayer(outsider, boss);
    auto const initialHealth = boss.GetHealth();
    outsider.DealDamage(&boss, 10000);
    Require(boss.GetHealth() == initialHealth && boss.GetDisplayId() == 20011, "A player cannot damage the dormant boss");
    if (consume)
        Require(boss.CastSpell(&outsider, Ultris::Consume, false) == SPELL_FAILED_BAD_TARGETS,
            "Consume cannot start on the dormant boss");

    MovePlayer(player, captain);
    sScriptMgr->OnGossipSelect(&player, &captain, GOSSIP_SENDER_MAIN, Ultris::StartAttack);
    Require(!player.GetQuestObjectiveData(Ultris::QuestId, Ultris::Saeed), "The second choice must reject selection at camp");
    Select(player, captain, Ultris::CaptainMenu);
    Advance(map, captain, boss, allies, player, member, 4000, true);
    Require(captain.GetExactDist(&camp) > 5.0f, "The first choice starts the real march");
    Abandon(player, Ultris::QuestId);
    Advance(map, captain, boss, allies, player, member, 13000, false);
    Require(captain.GetExactDist(&camp) < 2.0f && boss.HasFlag(UNIT_FIELD_FLAGS, Ultris::Protected),
        "Abandoning during movement must return the expedition without activating Dimensius");

    MovePlayer(player, dabiri);
    Accept(player, dabiri, Ultris::QuestId);
    Group party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(Ultris::QuestId, 0);
    for (auto* participant : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = participant->GetGUID();
        slot.Class = participant->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        participant->SetGroup(&party, 0);
    }
    struct GroupCleanup { LootPlayer& Leader; LootPlayer& Member; ~GroupCleanup() { Leader.SetGroup(nullptr); Member.SetGroup(nullptr); } } cleanup{player, member};
    MovePlayer(member, captain);
    Select(player, captain, Ultris::CaptainMenu);
    Require(player.GetQuestObjectiveData(Ultris::QuestId, Ultris::Saeed) == 1 &&
        member.GetQuestObjectiveData(Ultris::QuestId, Ultris::Saeed) == 1 && !outsider.GetQuestObjectiveData(Ultris::QuestId, Ultris::Saeed),
        "The first selection must credit the eligible nearby party exactly once");

    Advance(map, captain, boss, allies, player, member, 130000, true);
    std::cout << "Dimensius midpoint distance=" << captain.GetExactDist(&Ultris::Route[15]) << '\n';
    Require(captain.GetExactDist(&Ultris::Route[15]) < 4.0f && boss.HasFlag(UNIT_FIELD_FLAGS, Ultris::Protected),
        "Saeed must stop at the entrance and await the second choice");
    Greet(outsider, captain);
    Require(!outsider.PlayerTalkClass->GetGossipMenu().GetMenuItemCount(), "An outsider cannot order the expedition to attack");
    Select(member, captain, Ultris::CaptainReadyMenu);
    Advance(map, captain, boss, allies, player, member, 14000, true);
    std::cout << "Dimensius fight flags=" << boss.GetUInt32Value(UNIT_FIELD_FLAGS) << " captain alive=" << captain.IsAlive()
        << " captain distance from point 18=" << captain.GetExactDist(&Ultris::Route.back()) << '\n';
    Require(!boss.HasFlag(UNIT_FIELD_FLAGS, Ultris::Protected) && boss.GetDisplayId() == boss.GetNativeDisplayId(),
        "Only the second choice and actual arrival can release the original boss");
    MovePlayer(outsider, boss);
    auto const beforeOutsideHit = boss.GetHealth();
    outsider.DealDamage(&boss, 10000000);
    Require(boss.IsAlive() && boss.GetHealth() == beforeOutsideHit, "An unrelated player cannot end the expedition");
    if (consume)
    {
        MovePlayer(player, boss);
        MovePlayer(member, boss);
        Require(outsider.CastSpell(&captain, Ultris::Consume, false) == SPELL_FAILED_BAD_TARGETS,
            "The spell is restricted to the original boss");
        Position decoyLocation = boss.GetPosition();
        boss.MovePositionToFirstCollision(decoyLocation, 3.0f, 0.0f);
        auto* decoy = dabiri.SummonCreature(21805, decoyLocation, TEMPSUMMON_TIMED_DESPAWN, 120000);
        Require(decoy, "The fixture needs a nearby soldier from outside the expedition");
        uint64 const decoyHealth = decoy->GetHealth();
        player.DealDamage(&boss, 20000);
        Spell* casting = nullptr;
        for (uint32 elapsed = 0; elapsed < 30000; elapsed += 100)
        {
            Advance(map, captain, boss, allies, player, member, 100, false);
            casting = boss.GetCurrentSpell(CURRENT_GENERIC_SPELL);
            if (casting && casting->GetSpellInfo()->Id == Ultris::Consume)
                break;
        }
        Require(casting && casting->GetSpellInfo()->Id == Ultris::Consume && boss.IsAlive(),
            "Dimensius must attempt Consume in ordinary combat before feeding");
        std::vector<uint64> healthBefore;
        for (Creature* soldier : allies)
            healthBefore.push_back(soldier->GetHealth());
        Advance(map, captain, boss, allies, player, member, 1000, false);
        unsigned affected = 0;
        for (std::size_t i = 0; i < allies.size(); ++i)
            if (allies[i]->GetHealth() < healthBefore[i])
            {
                ++affected;
                std::cout << "Dimensius Consume hit expedition soldier " << allies[i]->GetEntry() << '\n';
            }
        Require(affected == 1 && decoy->GetHealth() == decoyHealth &&
            player.GetQuestStatus(Ultris::QuestId) == QUEST_STATUS_INCOMPLETE,
            "Consume must damage the enlisted soldier while leaving the unrelated soldier and quest counters intact");
        decoy->DespawnOrUnsummon();
    }
    MovePlayer(player, boss);
    MovePlayer(member, boss);
    auto const damage = uint32(std::ceil(double(boss.GetHealth(&player)) * 0.4 * std::max(1.0f, boss.GetHealthMultiplierForTarget(&player))));
    player.DealDamage(&boss, damage);
    Require(boss.IsAlive() && boss.HealthBelowPct(75), "Actual eligible combat damage must start the feeding stage");
    Advance(map, captain, boss, allies, player, member, 500, true);
    std::list<Creature*> spawns;
    boss.GetCreatureListWithEntryInGrid(spawns, Ultris::SpawnOfDimensius, 35.0f);
    Require(spawns.size() == 4, "The health transition must summon four real adds exactly once");
    Advance(map, captain, boss, allies, player, member, 5200, true);
    auto hasRain = [&] { return std::any_of(Ultris::ShadowRain.begin(), Ultris::ShadowRain.end(), [&](uint32 spell) { return boss.HasAura(spell); }); };
    std::cout << "Dimensius feeding=" << boss.HasAura(37450) << " shadow rain=" << hasRain()
        << " captain alive=" << captain.IsAlive() << " boss health=" << boss.GetHealth() << '\n';
    Require(boss.HasAura(37450) && hasRain(), "The real adds must feed the boss while Shadow Rain is active");
    for (Creature* feeder : spawns)
    {
        MovePlayer(player, *feeder);
        Defeat(*feeder, player, player);
    }
    Require(!hasRain() && !boss.HasAura(37450), "Defeating the feeding adds must end Shadow Rain and restore the boss's ordinary combat");
    MovePlayer(player, boss);
    MovePlayer(member, boss);
    ResearchPet pet(player, map);
    pet.setFaction(player.getFaction());
    Defeat(boss, player, pet);
    Tick(member, 500);
    Require(player.GetQuestStatus(Ultris::QuestId) == QUEST_STATUS_COMPLETE && member.GetQuestStatus(Ultris::QuestId) == QUEST_STATUS_COMPLETE &&
        outsider.GetQuestStatus(Ultris::QuestId) == QUEST_STATUS_INCOMPLETE, "A pet final blow must credit the actual eligible group");
    auto victorySpeakers = [&]
    {
        auto const& history = sCreatureTextMgr->*Access(SaeedVictoryHistoryTag{});
        return std::count_if(allies.begin(), allies.end(), [&](Creature const* ally)
        {
            auto const it = history.find(ally->GetGUIDLow());
            return ally->GetEntry() == Ultris::ProtectorateAvenger && ally->IsAlive() &&
                it != history.end() && it->second.contains(0);
        });
    };
    Require(victorySpeakers() == 0, "An expedition soldier cannot speak the victory line before the actual boss defeat");
    Advance(map, captain, boss, allies, player, member, 2900, false);
    Require(victorySpeakers() == 0 && captain.GetExactDist(&camp) >= 2.0f, "The original victory delay must elapse before speech or return");
    Advance(map, captain, boss, allies, player, member, 200, false);
    Require(victorySpeakers() == (victory ? 1 : 0) && captain.GetExactDist(&camp) >= 2.0f,
        "One surviving enlisted Avenger speaks and the expedition stays until the return delay");
    Advance(map, captain, boss, allies, player, member, 4000, false);
    Require(captain.GetExactDist(&camp) < 2.0f, "Victory must return the expedition to camp");
    for (Creature const* ally : allies)
        if (ally->IsAlive())
        {
            Position const home = ally->GetHomePosition();
            Require(ally->GetExactDist(&home) < 2.0f, "Each surviving enlisted soldier must return to its own post");
        }
    MovePlayer(player, dabiri);
    MovePlayer(member, dabiri);
    Reward(player, dabiri, Ultris::QuestId);
    Reward(member, dabiri, Ultris::QuestId);
    Require(player.GetQuestRewardStatus(Ultris::QuestId) && member.GetQuestRewardStatus(Ultris::QuestId), "Both eligible players can turn their quest in");

    Respawn(boss);
    Require(boss.GetDisplayId() == 20011 && boss.HasFlag(UNIT_FIELD_FLAGS, Ultris::Protected), "The next expedition starts with a dormant boss");
    Select(outsider, captain, Ultris::CaptainMenu);
    Advance(map, captain, boss, allies, outsider, outsider, 130000, true);
    Select(outsider, captain, Ultris::CaptainReadyMenu);
    Advance(map, captain, boss, allies, outsider, outsider, 14000, true);
    MovePlayer(outsider, boss);
    Defeat(boss, outsider, outsider);
    Require(outsider.GetQuestStatus(Ultris::QuestId) == QUEST_STATUS_COMPLETE &&
        outsider.GetQuestObjectiveData(Ultris::QuestId, Ultris::Dimensius) == 1, "A solo player can finish with one actual killing blow after a new expedition");
    Advance(map, captain, boss, allies, outsider, outsider, 7100, false);
    Require(captain.GetExactDist(&camp) < 2.0f, "The solo expedition must also return to camp");
    MovePlayer(outsider, dabiri);
    Reward(outsider, dabiri, Ultris::QuestId);
    std::cout << "PASS Dimensius native gossip, movement, restart, four adds, pet/group credit and Dabiri turn-in\n";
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Dimensius databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.0f);
        sWorld->setFloatConfig(CONFIG_LISTEN_RANGE_SAY, 25.0f);
        sWorld->setFloatConfig(CONFIG_THREAT_RADIUS, 60.0f);
        HashMapHolder<Player>::SetSize(64);
        GameTime::UpdateGameTimers();
        auto const* migration = std::getenv("LEGION_DIMENSIUS_MIGRATION");
        auto const* consumeMigration = std::getenv("LEGION_DIMENSIUS_CONSUME_MIGRATION");
        auto const* victoryMigration = std::getenv("LEGION_DIMENSIUS_VICTORY_MIGRATION");
        LoadDimensius(migration, consumeMigration, victoryMigration);
        CheckDimensius(!migration, consumeMigration, victoryMigration);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}
