// Real Shaw gossip packets, stock return spell, worldport acknowledgement,
// Taoshi proximity and ordinary turn-in on the isolated private database.
#define IMPOSTER_DETHEROC_NATIVE_SUPPORT_ONLY
#include "NativeImposterDetheroc.cpp"
#include "AreaTriggerData.h"
#include "Conversation.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "NPCPackets.h"
#include "QuestPackets.h"
#include "Spell.h"

namespace ImposterReturnFixture
{
constexpr uint32 Dalaran = 1220;
constexpr uint32 ShawMenu = 20161;
constexpr uint32 ShawVictoryText = 29986;
constexpr uint32 Shaw = 111313;
constexpr uint32 Taoshi = 98100;
constexpr uint32 TaoshiCredit = 112266;
constexpr uint32 ShawCredit = 111313;
constexpr uint32 ReturnSpell = 221776;
constexpr uint32 TaoshiSpawn = 272985;

void ReplayMigration(char const* filename)
{
    Require(filename, "Missing a private world fixture migration");
    std::ifstream input(filename);
    Require(bool(input), "Cannot open the fixture migration");
    for (std::string statement; std::getline(input, statement, ';');)
        if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
}

void LoadScope(bool includeFog = false)
{
    if (auto const* released = std::getenv("LEGION_IMPOSTER_RELEASED_SQL"))
    {
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        ShadowTable("gossip_menu", "MenuID IN(20090,20161)");
        ShadowTable("gossip_menu_option", "MenuID IN(20090,20161)");
        ShadowTable("creature_queststarter", "id IN(98100,111313) OR quest IN(37494,37689)");
        ShadowTable("creature_questender", "id IN(98100,111313) OR quest IN(37494,37689)");
        std::filesystem::path const migrations(released);
        ::LoadScope(migrations, {migrations / "2026_12_26_09_stormwind_imposter_jasper_sap.sql",
            migrations / "2026_12_26_10_stormwind_imposter_arthur_huwe.sql", migrations / "2026_12_26_11_stormwind_imposter_sloan.sql",
            migrations / "2026_12_26_12_stormwind_imposter_renzik.sql"});
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        sObjectMgr->LoadItemTemplateAddon();
        sObjectMgr->LoadNPCText();
        sGossipDataStore->LoadGossipMenu();
        sGossipDataStore->LoadGossipMenuItems();
        sQuestDataStore->LoadCreatureQuestRelations();
        sQuestDataStore->LoadCreatureInvolvedRelations();
        sConditionMgr->LoadConditions();
        return;
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowTable("creature_template", "entry IN(98100,109134,111307,111192,111313,111321)");
    ShadowTable("creature", "guid IN(272985,11711849,11711850,11711851)");
    ShadowTable("creature_text", "CreatureID IN(98100,111307,111192)");
    ShadowTable("smart_scripts", "source_type=0 AND entryorguid IN(98100,109134,111307,111192,111313)");
    ShadowTable("spell_target_position", "id IN(221088,221758,221760,221776)");
    ShadowTable("spell_script_names", "spell_id IN(217003,221311,221776)");
    ShadowTable("conversation_creature", "entry IN(3183,3186)");
    ShadowTable("conversation_actor", "entry IN(3183,3186)");
    ShadowTable("conversation_data", "entry IN(3183,3186)");
    ShadowTable("conditions", "SourceTypeOrReferenceId IN(14,15) AND SourceGroup IN(20090,20161)");
    ShadowTable("gossip_menu", "MenuID IN(20090,20161)");
    ShadowTable("gossip_menu_option", "MenuID IN(20090,20161)");
    ShadowTable("creature_queststarter", "id IN(98100,111313) OR quest IN(37494,37689)");
    ShadowTable("creature_questender", "id IN(98100,111313) OR quest IN(37494,37689)");
    ShadowTable("areatrigger_template", "entry IN(2104,7520)");
    ShadowTable("areatrigger_data", "entry IN(2104,7520)");
    ShadowTable("areatrigger_actions", "entry IN(2104,7520)");
    ShadowTable("areatrigger_scripts", "entry IN(2104,7520)");
    WorldDatabase.DirectExecute("INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES (221311,'spell_stormwind_imposter_grapple')");
    ReplayMigration(std::getenv("LEGION_IMPOSTER_DETHEROC_RELEASED_MIGRATION"));
    auto const* candidate = std::getenv("LEGION_IMPOSTER_RETURN_MIGRATION");
    ReplayMigration(candidate);
    ReplayMigration(candidate);
    if (auto const* combat = std::getenv("LEGION_IMPOSTER_COMBAT_MIGRATION"))
    {
        ReplayMigration(combat);
        ReplayMigration(combat);
    }
    if (auto const* poison = std::getenv("LEGION_IMPOSTER_POISON_MIGRATION"))
    {
        ReplayMigration(poison);
        ReplayMigration(poison);
    }
    if (includeFog)
        if (auto const* fog = std::getenv("LEGION_IMPOSTER_SLUMBER_MIGRATION"))
        {
            ReplayMigration(fog);
            ReplayMigration(fog);
        }
    auto const bindings = WorldDatabase.Query("SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=98100 AND source_type=0");
    Require(bindings && bindings->Fetch()[0].GetUInt32() == 3, "The retained Taoshi starter and reward actions are missing");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_stormwind_city();
    sScriptMgr->SwapScriptContext(true);
    DisableMgr::LoadDisables();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::AreaTrigger, 100000);
    sAreaTriggerDataStore->LoadAreaTriggerActionsAndData();
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sConversationDataStore->LoadConversationData();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sObjectMgr->LoadCreatures();
}

void CheckCombatSpells()
{
    constexpr uint32 FanOfKnives = 96098;
    constexpr uint32 DeadlyPoison = 3583;
    constexpr uint32 CarrionSwarm = 219616;
    constexpr uint32 MindBlast = 225427;
    Map map(0, 0, 0, DIFFICULTY_NONE);
    map.LoadGrid(-8729.74f, 309.946f);
    map.LoadGrid(-8702.96f, 314.622f);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Disguise, UpperSpawn));
    Require(actor && actor->IsAlive() && actor->AI(), "The scoped combat actor did not load");
    WorldSession playerSession(0, "Detheroc combat fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession observerSession(0, "Detheroc foreign phase fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    RolePlayer player(playerSession, map, 361464, actor->GetNearPosition(1.0f, 0), RACE_HUMAN);
    RolePlayer observer(observerSession, map, 361465, player.GetPosition(), RACE_HUMAN);
    observer.SetPhaseId({1}, false);
    player.Accept(true);
    player.Attack(actor, true);
    actor->AI()->AttackStart(&player);

    bool const checkPoison = std::getenv("LEGION_IMPOSTER_CHECK_POISON");
    if (checkPoison)
    {
        // Keep the genuine victim beyond short spell range through the first attempted cast.
        // Returning to the original floor must allow the normal SmartAI cast retry.
        Position const close = player.GetPosition();
        actor->AddUnitState(UNIT_STATE_ROOT);
        player.Move(Position(close.GetPositionX() - 20.f, close.GetPositionY(), close.GetPositionZ(), close.GetOrientation()));
        for (unsigned elapsed = 0; elapsed < 9500; elapsed += 50)
        {
            Pump(*actor, 50);
            auto const* spell = actor->GetCurrentSpell(CURRENT_GENERIC_SPELL);
            Require(!spell || spell->GetSpellInfo()->Id != DeadlyPoison, "Deadly Poison started against an out-of-range victim");
        }
        Require(actor->isInCombat() && !player.HasAura(DeadlyPoison), "An out-of-range attempt reset the fight or applied poison");
        player.Move(close);
        actor->ClearUnitState(UNIT_STATE_ROOT);
    }

    // Let the disguised phase run past both revealed timers before crossing the threshold.
    uint64 const disguisedHealth = player.GetHealth();
    bool sawPoison = false;
    for (unsigned elapsed = 0; elapsed < 14500; elapsed += 50)
    {
        Pump(*actor, 50);
        Spell const* spell = actor->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        uint32 const cast = spell ? spell->GetSpellInfo()->Id : 0;
        Require(!cast || cast == FanOfKnives || cast == DeadlyPoison, "The disguise used a revealed attack");
        if (cast == DeadlyPoison)
        {
            Require(spell->GetCastTime() == 2000 && spell->m_targets.GetUnitTarget() == &player,
                "Deadly Poison did not preserve its cast time and combat target");
            sawPoison = true;
        }
    }
    Require(player.GetHealth() < disguisedHealth, "The original disguised combat cast did not reach the player");
    if (checkPoison)
    {
        Aura const* poison = player.GetAura(DeadlyPoison, actor->GetGUID());
        Require(sawPoison && poison && poison->GetMaxDuration() == 15000 && !observer.HasAura(DeadlyPoison),
            "The disguised Shaw did not apply his 15-second poison only to the actual victim");
        std::cout << "PASS disguised Shaw cast and applied native Deadly Poison\n";
    }
    player.DealDamage(actor, uint32(actor->GetMaxHealth()), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Pump(*actor, ShieldWindup + ArrivalCheckWait);
    Require(actor->GetEntry() == Revealed, "Actual teleport did not reach the revealed phase");

    player.Move(actor->GetNearPosition(1.0f, 0));
    observer.Move(player.GetPosition());
    uint64 const observerHealth = observer.GetHealth();
    unsigned completedSwarms = 0;
    unsigned mindBlasts = 0;
    uint32 previousCast = 0;
    for (unsigned elapsed = 0; elapsed < 34500; elapsed += 50)
    {
        Pump(*actor, 50);
        player.Unit::Update(50);
        Spell const* spell = actor->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        uint32 const cast = spell ? spell->GetSpellInfo()->Id : 0;
        if (previousCast == CarrionSwarm && cast != CarrionSwarm)
        {
            Require(player.HasAura(CarrionSwarm, actor->GetGUID()), "The native Swarm cone did not apply its own periodic aura");
            ++completedSwarms;
        }
        if (cast == CarrionSwarm && previousCast != CarrionSwarm)
            Require(spell->GetCastTime() == 3500, "Swarm skipped the native 3.5-second cast");
        if (cast == MindBlast && previousCast != MindBlast)
        {
            Require(spell->GetCastTime() == 1500 && spell->m_targets.GetUnitTarget() == &player,
                "Mind Blast missed its native cast time or active victim");
            ++mindBlasts;
        }
        Require(cast != FanOfKnives && cast != DeadlyPoison, "A disguised attack was cast after the reveal");
        previousCast = cast;
    }
    Require(completedSwarms >= 2 && mindBlasts >= 2, "The original revealed attacks did not repeat");
    Require(observer.GetHealth() == observerHealth && !observer.HasAura(CarrionSwarm),
        "A revealed attack reached the bystander in a foreign phase");
    Require(!player.GetQuestObjectiveData(Imposter, Credit), "An ordinary combat spell granted defeat credit");
    std::cout << "PASS Detheroc combat casts, conal periodic aura, repeat, and phase isolation\n";
}

struct ReturnSession
{
    explicit ReturnSession(Map& source, uint32 account)
        : Session(account, "Private Imposter return fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}),
          Destination(*sMapMgr->CreateBaseMap(Dalaran))
    {
        Destination.SetMapStop();
        auto*& thread = sMapMgr->_mapThreads[Dalaran];
        if (thread && thread->joinable())
            thread->join();
        delete thread;
        thread = nullptr;
        auto& sessions = const_cast<SessionMap&>(sWorld->GetAllSessions());
        Require(sessions.emplace(Session.GetAccountId(), WorldSessionPtr(&Session, [](WorldSession*) {})).second,
            "The native worldport requires its test-owned session");
        Session.SetMap(&source);
    }

    ~ReturnSession()
    {
        WorldSessionPtr queued;
        if (Arrival)
        {
            while (Arrival->addSessQueue.next(queued))
                queued.reset();
            Arrival->m_sessions.erase(Session.GetAccountId());
        }
        const_cast<SessionMap&>(sWorld->GetAllSessions()).erase(Session.GetAccountId());
        Session.SetMap(nullptr);
    }

    void PrepareArrival(Player& player)
    {
        Arrival = sMapMgr->CreateMap(Dalaran, &player);
        Require(Arrival, "The real Dalaran destination could not be created");
        if (Arrival != &Destination)
        {
            Require(Destination.CanCreatedZone(), "The Dalaran fixture did not own the destination instance");
            // Native teleport queues the session on the zone, not its base
            // map. Join that fixture worker before sending the real packet.
            static_cast<MapInstanced&>(Destination).StopInstance();
        }
    }

    WorldSession Session;
    Map& Destination;
    Map* Arrival = nullptr;
};

bool OpenOption(RolePlayer& player, Creature& shaw)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = shaw.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == ShawMenu && menu.GetItem(0);
}

void SelectOption(RolePlayer& player, Creature& shaw, uint32 option)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = shaw.GetGUID();
    select.GossipID = ShawMenu;
    select.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(select);
}

void Reward(RolePlayer& player, Creature& taoshi, Player const& companion, bool taoshiBaseline)
{
    auto rewardScenes = [&]()
    {
        std::vector<Conversation*> scenes;
        for (uint32 low = 0; low < 20000; ++low)
            if (auto* conversation = HashMapHolder<Conversation>::FindLow(low);
                conversation && conversation->GetMap() == player.GetMap() &&
                conversation->GetCasterGUID() == player.GetGUID() && conversation->GetEntry() == 3186)
                scenes.push_back(conversation);
        return scenes;
    };
    Require(rewardScenes().empty(), "Taoshi announced the reward before the player accepted it");

    Quest const* quest = sQuestDataStore->GetQuestTemplate(Imposter);
    Require(quest && quest->RewardTitleId && player.CanRewardQuest(quest, false), "The original Taoshi title reward is unavailable");
    auto const* title = sCharTitlesStore.LookupEntry(quest->RewardTitleId);
    Require(title && !player.HasTitle(title), "The fixture must start without the original title");
    WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    packet.QuestGiverGUID = taoshi.GetGUID();
    packet.QuestID = Imposter;
    for (uint32 item : quest->RewardChoiceItemId)
        if (item)
        {
            packet.ItemChoiceID = item;
            break;
        }
    if (!packet.ItemChoiceID && quest->PackageID)
    {
        if (auto const* items = sDB2Manager.GetQuestPackageItems(quest->PackageID))
            for (auto const* item : *items)
                if (player.CanSelectQuestPackageItem(item))
                {
                    packet.ItemChoiceID = item->ItemID;
                    break;
                }
        if (!packet.ItemChoiceID)
            if (auto const* fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
                packet.ItemChoiceID = fallback->front()->ItemID;
    }
    Require(taoshi.hasInvolvedQuest(Imposter) && player.CanInteractWithQuestGiver(&taoshi),
        "The real Taoshi must be reachable and involved in the quest");
    Require(packet.ItemChoiceID, "The original reward package has no selectable item");
    uint32 const before = player.GetItemCount(packet.ItemChoiceID);
    player.GetSession()->HandleQuestGiverChooseReward(packet);
    Require(player.GetQuestRewardStatus(Imposter) && player.HasTitle(title) && player.GetItemCount(packet.ItemChoiceID) > before,
        Trinity::StringFormat(
        "The Taoshi turn-in did not grant the original title, result %u title %u mask %u package %u choice %d",
        unsigned(player.GetQuestRewardStatus(Imposter)), title->ID, title->MaskID, quest->PackageID, packet.ItemChoiceID).c_str());
    uint32 const rewardedCount = player.GetItemCount(packet.ItemChoiceID);
    auto scenes = rewardScenes();
    Require(scenes.size() == 1, "The native reward must publish one Taoshi conversation");
    Conversation* scene = scenes.front();
    auto const* speaker = scene->GetCreature(0);
    Require(speaker && speaker->GuidLow == taoshi.GetGUID().GetLowPart() &&
        speaker->GuidHight == taoshi.GetGUID().GetHighPart() && scene->GetLine(0) && scene->GetLine(0)->id == 6717 &&
        scene->GetLine(3) && scene->GetLine(3)->id == 6720,
        "The reward conversation must use the real Taoshi and the original opening and closing lines");
    Require(!scene->CanNeverSee2(&player), "The reward recipient cannot see Taoshi's scene");
    if (taoshiBaseline)
    {
        Require(scene->IsInPersonnalVisibilityList(companion.GetGUID()) && !scene->CanNeverSee2(&companion),
            "The previous build already kept the reward scene personal");
        std::cout << "COUNTERFACTUAL Taoshi's reward scene was also visible to the other party member\n";
    }
    else
        Require(scene->CanNeverSee2(&companion), "Taoshi's reward scene reached a party member without a reward");

    player.GetSession()->HandleQuestGiverChooseReward(packet);
    Require(player.GetItemCount(packet.ItemChoiceID) == rewardedCount && rewardScenes() == scenes,
        "Replayed turn-in duplicated the reward or republished the original scene");
    scene->Remove();
    player.GetMap()->RemoveAllObjectsInRemoveList();
}

enum class Route { Shaw, Independent, Abandoned };

void DrainReturnFixtureWrites()
{
    auto drain = [](auto& database)
    {
        bool ready = false;
        auto receipt = database.AsyncQuery("SELECT DATABASE()").WithCallback([&ready](QueryResult result)
        {
            ready = bool(result);
        });
        auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (!receipt.InvokeIfReady() && std::chrono::steady_clock::now() < deadline)
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        Require(ready, "The isolated return database did not finish its asynchronous writes");
    };
    drain(CharacterDatabase);
    drain(LoginDatabase);
}

void DefeatForShaw(RolePlayer& player, Creature& shaw, uint8 race, bool baseline)
{
    auto* boss = player.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Disguise, UpperSpawn));
    Require(boss && boss->IsAlive(), "The real upstairs disguise is missing");
    float const upperZ = shaw.GetPositionZ();
    player.Move(boss->GetNearPosition(1.f, 0.f));
    Require(player.Attack(boss, true), "The Rogue could not pull the disguise");
    boss->AI()->AttackStart(&player);
    uint32 const maximum = uint32(boss->GetMaxHealth());
    player.DealDamage(boss, maximum, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Pump(*boss, 50 + ShieldWindup + ArrivalCheckWait);
    Require(boss->GetEntry() == Revealed && boss->IsAlive() && shaw.GetPositionZ() < upperZ - 5.f,
        "The genuine reveal must move Shaw and Detheroc to the lower floor");
    player.Move(shaw.GetNearPosition(1.f, 0.f));
    Require(!OpenOption(player, shaw) && (baseline || player.PlayerTalkClass->GetGossipMenu().GetMenuId() != ShawMenu),
        "Shaw published the victory menu during the lower-floor fight");

    uint32 finishingDamage = 0;
    if (race == RACE_ORC)
    {
        DungeonPet pet(player, *player.GetMap());
        pet.SetPhaseId({Phase}, false);
        pet.*Access(InnPetControlTag{}) = true;
        finishingDamage = pet.DealDamage(boss, maximum, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }
    else
        finishingDamage = player.DealDamage(boss, maximum, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);

    Require(!boss->IsAlive() && player.GetQuestObjectiveData(Imposter, Credit) == 1 &&
        !shaw.getVictim() && shaw.GetPositionZ() < upperZ - 5.f,
        Trinity::StringFormat("Actual death result: damage %u, alive %u, health %llu, credit %u, Shaw target %u, combat %u, floor %f, player phase %u, evade %u",
            finishingDamage, unsigned(boss->IsAlive()), static_cast<unsigned long long>(boss->GetHealth()),
            player.GetQuestObjectiveData(Imposter, Credit), unsigned(shaw.getVictim() != nullptr), unsigned(shaw.isInCombat()),
            shaw.GetPositionZ(), unsigned(player.HasPhaseId(Phase)), unsigned(boss->IsInEvadeMode())).c_str());

    auto findFinale = [&]() -> Conversation*
    {
        for (uint32 low = 0; low < 20000; ++low)
            if (auto* conversation = HashMapHolder<Conversation>::FindLow(low);
                conversation && conversation->GetMap() == player.GetMap() &&
                conversation->GetCasterGUID() == player.GetGUID() && conversation->GetEntry() == 3183)
                return conversation;
        return nullptr;
    };
    if (baseline)
    {
        Require(!findFinale(), "The previous build already published the finale on a direct finishing hit");
        std::cout << "COUNTERFACTUAL the direct finishing hit skipped the spoken finale\n";
        return;
    }

    Conversation* finale = findFinale();
    auto const* shawSpeaker = finale ? finale->GetCreature(2) : nullptr;
    auto const* lastLine = finale ? finale->GetLine(2) : nullptr;
    Require(shawSpeaker && shawSpeaker->GuidLow == shaw.GetGUID().GetLowPart() &&
        shawSpeaker->GuidHight == shaw.GetGUID().GetHighPart() && lastLine && lastLine->id == 6708,
        "The direct finishing hit did not publish the real Shaw and his native return cue");
    finale->Remove();
    player.GetMap()->RemoveAllObjectsInRemoveList();
    boss->AI()->JustDied(&player);
    Require(!findFinale() && player.GetQuestObjectiveData(Imposter, Credit) == 1,
        "Repeated death handling replayed the recovered finale or changed the credit");
}

void CheckRoute(uint8 race, Route route, uint32 low, bool baseline = false, bool taoshiBaseline = false)
{
    Map source(0, 0, 0, DIFFICULTY_NONE);
    source.LoadGrid(-8727.15f, 308.177f);
    auto* shaw = source.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Shaw, ShawSpawn));
    Require(shaw && shaw->IsAlive(), "The real Shaw placement did not load");
    ReturnSession trip(source, low);
    RolePlayer player(trip.Session, source, low, shaw->GetNearPosition(1.f, 0.f), race);
    Require(!OpenOption(player, *shaw), "Shaw exposed a return without the quest");
    if (baseline)
    {
        Require(player.PlayerTalkClass->GetGossipMenu().GetMenuId() == ShawMenu &&
            player.GetGossipTextId(ShawMenu, shaw) == ShawVictoryText,
            "The previous build already hid the premature victory dialogue");
        std::cout << "COUNTERFACTUAL Shaw opened the victory text without Detheroc credit\n";
        player.Accept(true);
        player.SetPhaseId({Phase}, false);
        DefeatForShaw(player, *shaw, race, true);
        return;
    }

    Require(player.PlayerTalkClass->GetGossipMenu().GetMenuId() != ShawMenu,
        "Shaw published the victory text without the quest");
    player.Accept(true);
    player.SetPhaseId({Phase}, false);
    Require(!OpenOption(player, *shaw) && player.PlayerTalkClass->GetGossipMenu().GetMenuId() != ShawMenu,
        "Shaw published the victory text before Detheroc was defeated");
    if (route == Route::Shaw)
        DefeatForShaw(player, *shaw, race, false);
    else
        player.KilledMonsterCredit(Credit);
    Require(player.GetQuestObjectiveData(Imposter, Credit) == 1, "The victory was not recorded before the return");
    Require(player.CastSpell(&player, ReturnSpell, true) != SPELL_CAST_OK && !player.HasPendingTeleport(),
        "The return spell accepted a cast without the actual Shaw source");

    auto const* landing = sSpellMgr->GetSpellTargetPosition(ReturnSpell);
    Require(landing && landing->target_mapId == Dalaran, "The original Dalaran landing is missing");
    trip.PrepareArrival(player);
    if (route == Route::Independent)
    {
        Require(player.SafeTeleport(Dalaran, landing->target_X, landing->target_Y, landing->target_Z, landing->target_Orientation),
            "The alternate Dalaran route did not start");
    }
    else
    {
        Require(OpenOption(player, *shaw) && player.GetGossipTextId(ShawMenu, shaw) == ShawVictoryText,
            "Shaw did not publish the original title and option immediately after victory");
        Position const nextToShaw = player.GetPosition();
        player.Move(shaw->GetNearPosition(15.f, 0.f));
        SelectOption(player, *shaw, 0);
        Require(!player.HasPendingTeleport(), "A stale open menu allowed selection from out of range");
        player.Move(nextToShaw);
        Require(OpenOption(player, *shaw), "Shaw did not reopen the option after returning to range");
        SelectOption(player, *shaw, 1);
        Require(!player.HasPendingTeleport(), "A different option requested the original transfer");
        SelectOption(player, *shaw, 0);
    }
    Require(player.IsBeingTeleportedFar() && player.GetTeleportMap() == trip.Arrival && player.GetTeleportDest().GetMapId() == Dalaran &&
        player.GetTeleportDest().GetExactDist(landing->target_X, landing->target_Y, landing->target_Z) < 0.1f &&
        !player.GetQuestObjectiveData(Imposter, ShawCredit), Trinity::StringFormat(
            "Stock return state, route %u far %u pending %u map %u optional %u",
            unsigned(route), unsigned(player.IsBeingTeleportedFar()), unsigned(player.HasPendingTeleport()),
            player.GetTeleportDest().GetMapId(), player.GetQuestObjectiveData(Imposter, ShawCredit)).c_str());

    if (route == Route::Abandoned)
        player.RemoveActiveQuest(Imposter);
    player.GetSession()->HandleWorldPortAck();
    Require(player.IsInWorld() && player.GetMapId() == Dalaran && !player.HasPendingTeleport() &&
        player.GetQuestObjectiveData(Imposter, ShawCredit) == unsigned(route == Route::Shaw),
        "The actual Dalaran acknowledgement lost the selected credit or granted it to an unrelated arrival");
    player.GetSession()->HandleWorldPortAck();
    Require(player.GetQuestObjectiveData(Imposter, ShawCredit) == unsigned(route == Route::Shaw), "Replaying an acknowledgement changed the credit");

    Require(!player.GetQuestObjectiveData(Imposter, TaoshiCredit), "The loading point granted proximity credit before reaching Taoshi");
    auto const* placement = sObjectMgr->GetCreatureData(TaoshiSpawn);
    Require(placement && placement->mapid == Dalaran && placement->id == Taoshi, "The original Taoshi placement data is missing");
    player.GetMap()->LoadGrid(placement->posX, placement->posY);
    player.Move({placement->posX + 1.f, placement->posY, placement->posZ, placement->orientation});
    auto* taoshi = player.FindNearestCreature(Taoshi, 10.f);
    Require(taoshi && taoshi->GetDBTableGUIDLow() == TaoshiSpawn && taoshi->AI(), "The actual Chamber of Shadows receiver did not load");
    taoshi->AI()->MoveInLineOfSight_Safe(&player);
    taoshi->AI()->MoveInLineOfSight_Safe(&player);
    if (route == Route::Abandoned)
        Require(!player.GetQuestObjectiveData(Imposter, TaoshiCredit) && player.GetQuestStatus(Imposter) == QUEST_STATUS_NONE,
            "The native receiver advanced the abandoned route");
    else
    {
        Require(player.GetQuestObjectiveData(Imposter, TaoshiCredit) == 1 && player.GetQuestStatus(Imposter) == QUEST_STATUS_COMPLETE,
            "The real receiver did not acknowledge a completed victory route");
        WorldSession companionSession(0, "Private Taoshi dialogue witness", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false,
            AT_AUTH_FLAG_NONE, {});
        RolePlayer companion(companionSession, *player.GetMap(), 361465, player.GetPosition(), race);
        companion.SetPhaseId(player.GetPhases(), false);
        ScopedParty party({&player, &companion});
        Reward(player, *taoshi, companion, taoshiBaseline);
        Require(!companion.GetQuestRewardStatus(Imposter) && !companion.GetQuestObjectiveData(Imposter, TaoshiCredit),
            "A companion shared another player's reward or arrival credit");
    }
    // Both fixture pools use one async worker. Let arrival and reward saves
    // finish before destroying this route's session and constructing the next.
    DrainReturnFixtureWrites();
    std::cout << "PASS Imposter native Dalaran acknowledgement and Taoshi route " << unsigned(route) << '\n';
}
}

#ifndef IMPOSTER_RETURN_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializePrivateImposterFixture(argc, argv);
        auto const auth = LoginDatabase.Query("SELECT DATABASE(), @@port");
        auto const world = WorldDatabase.Query("SELECT @@port");
        Require(auth && world && auth->Fetch()[0].GetString() == "fixture_auth" &&
            auth->Fetch()[1].GetUInt32() == world->Fetch()[0].GetUInt32() && auth->Fetch()[1].GetUInt32() != 3306,
            "Native arrival can update the last-played character only in the private auth schema");
        LoginDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        ImposterReturnFixture::LoadScope(std::getenv("LEGION_IMPOSTER_SLUMBER_MIGRATION") != nullptr);
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 100.f);
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
        HashMapHolder<Conversation>::SetSize(20000);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {1220, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        if (std::getenv("LEGION_IMPOSTER_SHAW_DIALOG_BASELINE"))
            ImposterReturnFixture::CheckRoute(RACE_HUMAN, ImposterReturnFixture::Route::Shaw, 361461, true);
        else if (std::getenv("LEGION_IMPOSTER_TAOSHI_REWARD_BASELINE"))
            ImposterReturnFixture::CheckRoute(RACE_ORC, ImposterReturnFixture::Route::Independent, 361462, false, true);
        else
        {
            if (std::getenv("LEGION_IMPOSTER_CHECK_COMBAT"))
                ImposterReturnFixture::CheckCombatSpells();
            CheckDefeat(RACE_HUMAN, Finisher::Player);
            CheckDefeat(RACE_ORC, Finisher::Pet);
            CheckDefeat(RACE_HUMAN, Finisher::Guardian);
            ImposterReturnFixture::CheckRoute(RACE_HUMAN, ImposterReturnFixture::Route::Shaw, 361461);
            ImposterReturnFixture::CheckRoute(RACE_ORC, ImposterReturnFixture::Route::Independent, 361462);
            ImposterReturnFixture::CheckRoute(RACE_HUMAN, ImposterReturnFixture::Route::Abandoned, 361463);
            ImposterReturnFixture::CheckRoute(RACE_ORC, ImposterReturnFixture::Route::Shaw, 361464);
        }
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; result = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
#endif
