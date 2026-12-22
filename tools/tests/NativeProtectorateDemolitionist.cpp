#define NATIVE_CREATURE_QUEST_LOOT_SUPPORT_ONLY
#include "NativeNetherstormMarkaru.cpp"

#include "ProtectorateDemolition.h"

void AddSC_netherstorm();

namespace
{
using namespace ProtectorateDemolition;

constexpr uint32 Ameer = 20482, AmeerSpawn = 26133, Predecessor = 10405, Successor = 10408;
constexpr uint32 NexusStalker = 20474;

void LoadEscortData(char const* migration)
{
    Require(migration, "The escort regression requires the staged migration");
    LoadQuestLootFixture(ArchonWrapping, nullptr, {}, {}, NexusStalker);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowQuestLootTable("creature_template", "1=1");
    ApplyQuestLootMigration(migration);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    auto const installed = WorldDatabase.Query("SELECT ScriptName FROM creature_template WHERE entry=20802");
    Require(installed && installed->Fetch()[0].GetString() == "npc_protectorate_demolitionist",
        "The replay must register the delegate through the actual template");
    auto* demo = const_cast<CreatureTemplate*>(sObjectMgr->GetCreatureTemplate(Demolitionist));
    Require(demo, "The original Demolitionist template must exist");
    demo->ScriptID = sObjectMgr->GetScriptId("npc_protectorate_demolitionist");
    Require(demo->ScriptID, "The fixture must load the delegate's real script name");

    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_netherstorm();
    sScriptMgr->SwapScriptContext(true);
    sSmartWaypointMgr->LoadFromDB();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
}

Creature* FindActor(LootPlayer& player)
{
    for (auto const& guid : *player.GetSummonList(Demolitionist))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && creature->IsAlive() &&
            !creature->IsDespawn() && !creature->IsQuestObjectExpired())
            return creature;
    return nullptr;
}

Creature& AcceptEscort(LootPlayer& player, Creature& giver)
{
    MovePlayer(player, giver);
    Accept(player, giver, QuestId);
    Creature* actor = nullptr;
    for (uint32 elapsed = 0; elapsed < 4000 && !actor; elapsed += 100)
    {
        Tick(player, 100);
        actor = FindActor(player);
    }
    if (!actor)
        std::cerr << "Acceptance status " << unsigned(player.GetQuestStatus(QuestId)) << ", summon aura " << player.HasAura(SummonSpell)
            << ", spell cooldown " << player.HasSpellCooldown(SummonSpell)
            << ", global cooldown " << player.GetGlobalCooldownMgr().HasGlobalCooldown(sSpellMgr->GetSpellInfo(SummonSpell)) << '\n';
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && actor && actor->ToTempSummon() &&
        actor->ToTempSummon()->GetSummonerGUID() == player.GetGUID(), "Ameer must summon an escort for the accepting player");
    auto scope = actor->GetQuestObjectScope().lock();
    Require(scope && scope->Owner == player.GetGUID() && scope->CancellationReceipt() == player.GetQuestCancellationReceipt(QuestId),
        "Only the original owner may bind the actor to this accepted attempt");
    return *actor;
}

std::vector<Creature*> FindAmbushers(Creature& actor)
{
    std::list<Creature*> creatures;
    actor.GetCreatureListWithEntryInGrid(creatures, NexusStalker, 60.0f);
    std::vector<Creature*> result;
    for (Creature* creature : creatures)
        if (TempSummon* summon = creature->ToTempSummon(); summon && summon->GetSummonerGUID() == actor.GetGUID())
            result.push_back(creature);
    return result;
}

void Step(Creature& actor, LootPlayer& player, uint32 diff)
{
    Map& map = *player.GetMap();
    actor.Update(diff);
    (map.*Access(ManaforgeMoveQueueTag{}))();
    for (Creature* creature : FindAmbushers(actor))
        creature->Update(diff);
    Tick(player, diff);
}

std::vector<Creature*> ReachAmbush(Creature& actor, LootPlayer& player)
{
    for (uint32 elapsed = 0; elapsed < 180000; elapsed += 100)
    {
        if (elapsed % 1000 == 0)
            MovePlayer(player, actor);
        Step(actor, player, 100);
        Require(actor.IsAlive() && !actor.IsDespawn(), "A followed actor must remain alive through the approach");
        auto attackers = FindAmbushers(actor);
        if (!attackers.empty())
        {
            Require(attackers.size() == 2 && actor.GetUInt32Value(UNIT_FIELD_EMOTE_STATE) == EMOTE_STATE_WORK &&
                player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Two actual ambushers must attack during planting before any credit");
            auto scope = actor.GetQuestObjectScope().lock();
            for (auto* attacker : attackers)
                Require(attacker->IsAlive() && attacker->GetQuestObjectScope().lock() == scope &&
                    attacker->getVictim() == &actor, "Each attacker must belong to this escort and engage the Demolitionist");
            return attackers;
        }
    }
    throw std::runtime_error("The original waypoint path failed to reach its defense encounter");
}

void CheckEscort()
{
    Map map(ProtectorateDemolition::MapId, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, Ameer, AmeerSpawn);
    Group group;
    LootPlayer player(Session(), map, 10406001, giver.GetPosition());
    LootPlayer member(Session(), map, 10406002, giver.GetPosition());
    LootPlayer visitor(Session(), map, 10406003, giver.GetPosition());
    for (auto* participant : {&player, &member, &visitor})
    {
        InitializePlayer(*participant, RACE_HUMAN);
        participant->SetLevel(68);
        Accept(*participant, giver, QuestId);
        Require(participant->GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "The wrapping quest must gate acceptance");
        participant->SetRewardedQuest(Predecessor);
    }
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(10406, 0);
    player.SetGroup(&group, 0);
    member.SetGroup(&group, 0);
    struct GroupCleanup
    {
        LootPlayer& Owner;
        LootPlayer& Member;
        ~GroupCleanup()
        {
            Owner.SetGroup(nullptr);
            Member.SetGroup(nullptr);
        }
    } groupCleanup{player, member};

    Creature& foreignEscort = AcceptEscort(visitor, giver);
    Creature& memberEscort = AcceptEscort(member, giver);
    Creature& abandoned = AcceptEscort(player, giver);
    Require(abandoned.GetGUID() != memberEscort.GetGUID() && abandoned.GetGUID() != foreignEscort.GetGUID(),
        "Concurrent quest acceptances must have their own actors");
    player.CastSpell(&player, SummonSpell, true);
    Require(FindActor(player) == &abandoned && player.GetSummonList(Demolitionist)->size() == 1,
        "A repeated spell cannot replace or duplicate the current attempt");
    auto const cancelled = player.GetQuestCancellationReceipt(QuestId);
    Abandon(player, QuestId);
    map.RemoveAllObjectsInRemoveList();
    Require(cancelled->load(std::memory_order_acquire) && !FindActor(player) && !player.HasAura(SummonSpell),
        "Abandonment must cancel the prior escort scope and clear its summon aura");

    Creature& lost = AcceptEscort(player, giver);
    auto attackers = ReachAmbush(lost, player);
    auto const lostGuid = lost.GetGUID();
    attackers.front()->DealDamage(&lost, lost.GetHealth() + 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Tick(player, 100);
    map.RemoveAllObjectsInRemoveList();
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_FAILED && !map.GetCreature(lostGuid) &&
        member.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && visitor.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
        !player.HasAura(SummonSpell), "Escort death must fail only its owner and release the attempt for retry");
    Abandon(player, QuestId);

    Creature& escorted = AcceptEscort(player, giver);
    attackers = ReachAmbush(escorted, player);
    std::array<ObjectGuid, 2> defeated{attackers[0]->GetGUID(), attackers[1]->GetGUID()};
    MovePlayer(member, escorted);
    MovePlayer(visitor, escorted);
    Require(!visitor.canSeeOrDetect(&escorted) && !visitor.canSeeOrDetect(attackers.front()),
        "An unrelated accepted player must not see the owner's escort or ambush");
    ResearchPet pet(player, map);
    pet.setFaction(player.getFaction());
    MovePlayer(player, *attackers[0]);
    Defeat(*attackers[0], player, pet);
    MovePlayer(player, *attackers[1]);
    Defeat(*attackers[1], player, player);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Defeating the attackers early must not finish the planting work");

    for (uint32 elapsed = 0; elapsed < 60000 && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE; elapsed += 100)
    {
        if (elapsed % 1000 == 0)
        {
            for (auto* nearby : {&player, &member, &visitor})
                MovePlayer(*nearby, escorted);
        }
        Step(escorted, player, 100);
    }
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && member.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE &&
        visitor.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && escorted.GetPositionY() > 2340.0f,
        "Only the present owner and eligible party member may complete at the retreat point");
    for (auto guid : defeated)
    {
        map.RemoveAllObjectsInRemoveList();
        Require(!map.GetCreature(guid), "The successful escort must remove its own ambushers");
    }
    Reward(player, giver, QuestId);
    Require(giver.hasQuest(Successor) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Successor), false),
        "Ameer must offer Nexus-King Salhadaar after actual turn-in");
    std::cout << "PASS native escort, two Nexus-Stalkers, pet and player kills, death, abandonment, retry, scoped group credit and Ameer reward\n";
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
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Demolitionist databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{ProtectorateDemolition::MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{ProtectorateDemolition::MapId,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadEscortData(std::getenv("LEGION_PROTECTORATE_DEMOLITION_MIGRATION"));
        CheckEscort();
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
