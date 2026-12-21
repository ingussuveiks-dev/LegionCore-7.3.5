// Slumber Fog on the actual private-fixture Stormwind encounter.
#define IMPOSTER_RETURN_NATIVE_SUPPORT_ONLY
#include "NativeImposterReturn.cpp"
#include "AreaTrigger.h"
#include <array>

namespace
{
constexpr uint32 Fog = 217003;
constexpr uint32 SummonCloud = 217012;
constexpr uint32 Cloud = 109134;
constexpr uint32 CloudAura = 217018;
constexpr uint32 CloudArea = 7520;
constexpr uint32 Sleep = 217017;

void CheckSlumber(bool finishFight)
{
    auto const* summon = sSpellMgr->GetSpellInfo(SummonCloud);
    Require(summon && summon->GetEffect(EFFECT_0, DIFFICULTY_NONE)->MiscValue == Cloud,
        "The matching Slumber Cloud summon record did not load");
    auto const* area = sAreaTriggerDataStore->GetAreaTriggerInfo(CloudArea);
    Require(area && area->spellId == CloudAura && area->actions.size() == 2, "The original Slumber Fog area actions are absent");

    Map map(0, 0, 0, DIFFICULTY_NONE);
    map.LoadGrid(-8729.74f, 309.946f);
    map.LoadGrid(-8702.96f, 314.622f);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Disguise, UpperSpawn));
    Require(actor && actor->AI(), "The real Stormwind encounter is absent");
    std::array<std::unique_ptr<WorldSession>, 6> sessions;
    std::array<std::unique_ptr<RolePlayer>, 6> players;
    for (unsigned index = 0; index < players.size(); ++index)
    {
        sessions[index] = std::make_unique<WorldSession>(0, "Private Slumber fixture", std::shared_ptr<WorldSocket>{}, SEC_PLAYER,
            6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, std::unordered_map<uint8, int64>{});
        players[index] = std::make_unique<RolePlayer>(*sessions[index], map, 361458 + index, actor->GetNearPosition(1.0f, 0), RACE_HUMAN);
    }
    auto& player = *players[0];
    auto& unaccepted = *players[4];
    auto& foreignPhase = *players[5];
    for (unsigned index : {0, 1, 2, 3, 5})
        players[index]->Accept(true);
    foreignPhase.SetPhaseId({1}, false);

    player.Attack(actor, true);
    actor->AI()->AttackStart(&player);
    if (!std::getenv("LEGION_IMPOSTER_SLUMBER_BASELINE"))
        Require(actor->CastSpell(&player, Fog, false) != SPELL_CAST_OK, "The disguised actor admitted Slumber Fog");
    player.DealDamage(actor, uint32(actor->GetMaxHealth()), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Pump(*actor, ShieldWindup + ArrivalCheckWait);
    Require(actor->GetEntry() == Revealed, "Detheroc did not reach his ordinary reveal");
    for (auto const& target : players)
        target->Move(actor->GetNearPosition(1.0f, 0));

    // The pinned counterfactual has no SmartAI cast row. Call the original cast
    // directly in that run to exercise the old force-cast ownership.
    bool const baseline = std::getenv("LEGION_IMPOSTER_SLUMBER_BASELINE");
    if (baseline)
        Require(actor->CastSpell(&player, Fog, false) == SPELL_CAST_OK, "The authored primary Fog cast did not start");
    bool sawNativeCast = false;
    for (unsigned elapsed = 0; elapsed < (baseline ? 2300u : 25000u); elapsed += 50)
    {
        Pump(*actor, 50);
        for (auto const& target : players)
            target->Unit::Update(50);
        if (auto* casting = actor->GetCurrentSpell(CURRENT_GENERIC_SPELL); casting && casting->GetSpellInfo()->Id == Fog)
        {
            Require(casting->GetCastTime() == 2000, "Slumber Fog skipped its native two-second cast");
            sawNativeCast = true;
        }
        if (!actor->GetSummonList(Cloud)->empty())
            break;
    }
    std::list<Creature*> clouds;
    actor->GetCreatureListWithEntryInGrid(clouds, Cloud, 30.f);
    std::cout << "Slumber cloud candidates=" << clouds.size() << ", Detheroc ownership="
        << actor->GetSummonList(Cloud)->size() << ", target ownership=" << player.GetSummonList(Cloud)->size() << '\n';
    Require(sawNativeCast && clouds.size() == 3 && actor->GetSummonList(Cloud)->size() == 3,
        "The forced cloud summons did not belong to Detheroc or the three-target cap failed");
    std::set<ObjectGuid> anchors;
    for (Creature* cloud : clouds)
    {
        auto* summon = cloud->ToTempSummon();
        ObjectGuid const anchor = cloud->GetTargetGUID();
        Require(summon && summon->GetSummonerGUID() == actor->GetGUID() && cloud->HasPhaseId(Phase) &&
            anchor != unaccepted.GetGUID() && anchor != foreignPhase.GetGUID() && anchors.insert(anchor).second &&
            cloud->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonCloud,
            "A cloud escaped its encounter, chose an invalid player or reused the same anchor");
    }
    for (auto const& target : players)
        Require(target->GetSummonList(Cloud)->empty(), "A targeted player owned one of Detheroc's clouds");

    for (unsigned elapsed = 0; elapsed < 1300; elapsed += 50)
        for (Creature* cloud : clouds)
            cloud->Update(50);
    auto* cloud = clouds.front();
    auto* trigger = cloud->GetAreaObject(CloudAura);
    Require(trigger && trigger->GetRealEntry() == CloudArea && cloud->HasAura(CloudAura),
        "The stationary cloud did not publish its native sleep area");
    player.Move(trigger->GetPosition());
    foreignPhase.Move(trigger->GetPosition());
    trigger->Update(500);
    Require(player.HasAura(Sleep, cloud->GetGUID()) && !foreignPhase.HasAura(Sleep),
        "The native area failed to put its actual occupant to sleep or affected a foreign phase");

    auto const* properties = sSummonPropertiesStore.LookupEntry(summon->GetEffect(EFFECT_0, DIFFICULTY_NONE)->MiscValueB);
    auto* independent = unaccepted.SummonCreature(Cloud, unaccepted.GetPosition(), unaccepted.GetGUID(),
        TEMPSUMMON_TIMED_DESPAWN, 60000, SummonCloud, properties);
    Require(independent && independent->GetSummonerGUID() == unaccepted.GetGUID(), "The independent cloud did not spawn");
    ObjectGuid const independentGuid = independent->GetGUID();
    ObjectGuid const originalCloud = cloud->GetGUID();
    ObjectGuid const originalArea = trigger->GetGUID();
    if (finishFight)
    {
        player.RemoveAurasDueToSpell(Sleep, originalCloud);
        Require(independent->CastSpell(&player, Sleep, true) == SPELL_CAST_OK && player.HasAura(Sleep, independentGuid),
            "Cannot verify cleanup against the same sleep effect from another cloud");
        player.DealDamage(actor, uint32(actor->GetMaxHealth()), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Require(!actor->IsAlive() && player.GetQuestObjectiveData(Imposter, Credit) == 1,
            "Actual Detheroc death did not keep its native quest credit");
    }
    else
    {
        player.RemoveActiveQuest(Imposter);
        Pump(*actor, 50);
        Require(actor->IsInEvadeMode() && !player.GetQuestObjectiveData(Imposter, Credit),
            "The abandoned cast did not move to evade without credit");
    }
    map.RemoveAllObjectsInRemoveList();
    Require(actor->GetSummonList(Cloud)->empty() && !map.GetAreaTrigger(originalArea) &&
        !player.HasAura(Sleep, originalCloud) && player.HasAura(Sleep, independentGuid) == finishFight &&
        map.GetCreature(independentGuid), "Cleanup escaped the exact clouds or left the native sleep active");
    std::cout << "PASS Slumber Fog native three-target cast, sleep, and " << (finishFight ? "death" : "evade") << " cleanup\n";
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializePrivateImposterFixture(argc, argv);
        ImposterReturnFixture::LoadScope(true);
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 100.f);
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
        HashMapHolder<Conversation>::SetSize(20000);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {1220, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckSlumber(false);
        CheckSlumber(true);
        ImposterReturnFixture::CheckCombatSpells();
        CheckDefeat(RACE_HUMAN, Finisher::Player);
        CheckDefeat(RACE_ORC, Finisher::Pet);
        CheckDefeat(RACE_HUMAN, Finisher::Guardian);
        ImposterReturnFixture::CheckRoute(RACE_HUMAN, ImposterReturnFixture::Route::Shaw, 361461);
        ImposterReturnFixture::CheckRoute(RACE_ORC, ImposterReturnFixture::Route::Independent, 361462);
        ImposterReturnFixture::CheckRoute(RACE_HUMAN, ImposterReturnFixture::Route::Abandoned, 361463);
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
