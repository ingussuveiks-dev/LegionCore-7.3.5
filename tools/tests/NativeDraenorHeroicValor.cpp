#define IRON_DOCKS_NATIVE_SUPPORT_ONLY
#include "NativeIronDocksFinder.cpp"
#undef IRON_DOCKS_NATIVE_SUPPORT_ONLY

struct ValorInstanceReset
{
    using Type = time_t World::*;
    friend Type Access(ValorInstanceReset);
};
template struct FixtureAccess<ValorInstanceReset, &World::m_NextInstanceDailyReset>;

struct ValorSaveCooldown
{
    using Type = void (Player::*)(CharacterDatabaseTransaction&);
    friend Type Access(ValorSaveCooldown);
};
template struct FixtureAccess<ValorSaveCooldown, &Player::_SaveLfgCooldown>;

struct ValorSaveCurrency
{
    using Type = void (Player::*)(CharacterDatabaseTransaction&);
    friend Type Access(ValorSaveCurrency);
};
template struct FixtureAccess<ValorSaveCurrency, &Player::_SaveCurrency>;

struct ValorLoadCooldown
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(ValorLoadCooldown);
};
template struct FixtureAccess<ValorLoadCooldown, &Player::_LoadLfgCooldown>;

namespace
{
constexpr uint32 Valor = 1191;
constexpr uint32 RandomHeroic = DraenorNumismatics::DraenorRandomHeroic;
constexpr uint32 HeroicIronDocks = 857;
constexpr uint32 FirstReward = 37333;
constexpr uint32 RepeatReward = 37334;

LONG WINAPI ValorCrashTrace(EXCEPTION_POINTERS* error)
{
    auto const imageBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto const address = reinterpret_cast<uintptr_t>(error->ExceptionRecord->ExceptionAddress);
    std::cerr << "Valor probe fault RVA " << std::hex << (address >= imageBase ? address - imageBase : address)
        << std::dec << std::endl;
    return CrashTrace(error);
}

void SaveValor(LootPlayer& player)
{
    auto transaction = CharacterDatabase.BeginTransaction();
    (player.*Access(ValorSaveCooldown{}))(transaction);
    (player.*Access(ValorSaveCurrency{}))(transaction);
    bool saved = false;
    auto commit = CharacterDatabase.AsyncCommitTransaction(transaction);
    commit.AfterComplete([&saved](bool result) { saved = result; });
    for (unsigned attempt = 0; attempt < 300 && !commit.InvokeIfReady(); ++attempt)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    Require(saved, "The native cooldown and currency transaction failed");
}

void PrepareCompletion(LootPlayer& player, ObjectGuid party)
{
    (sLFGMgr->*Access(CoinSelection{}))(player.GetGUID(), { RandomHeroic }, RandomHeroic);
    (sLFGMgr->*Access(CoinQueueState{}))(player.GetGUID(), lfg::LFG_STATE_DUNGEON, RandomHeroic);
    (sLFGMgr->*Access(CoinQueueState{}))(party, lfg::LFG_STATE_DUNGEON, RandomHeroic);
}

void CheckValor(LootPlayer& player, InstanceMap& map, ObjectGuid party)
{
    time_t const now = GameTime::GetGameTime();
    time_t const daily = sWorld->GetNextDailyQuestsResetTime();
    bool const baseline = std::getenv("LEGION_DRAENOR_VALOR_BASELINE");
    Require(player.GetCurrency(Valor) == 100 && player.IsQuestDFRewarded(FirstReward) && player.IsLfgCooldown(RandomHeroic),
        "Real Iron Docks did not award the configured first daily 100 Valor");

    sLFGMgr->FinishDungeon(party, HeroicIronDocks, &map);
    Tick(player, 200);
    Require(player.GetCurrency(Valor) == 100, "Duplicate completion paid extra Valor");

    PrepareCompletion(player, party);
    sLFGMgr->FinishDungeon(party, HeroicIronDocks, &map);
    Tick(player, 200);
    Require(player.GetCurrency(Valor) == 100 && player.IsQuestDFRewarded(RepeatReward),
        "Another heroic on the same day lost the ordinary repeat reward or paid extra Valor");

    SaveValor(player);
    auto rows = CharacterDatabase.PQuery("SELECT dungeonId,respawnTime FROM character_lfg_cooldown WHERE guid=" UI64FMTD,
        player.GetGUIDLow());
    Require(rows && rows->GetRowCount() == 1 && rows->Fetch()[0].GetUInt32() == RandomHeroic &&
        rows->Fetch()[1].GetUInt32() == uint32(baseline ? now + HOUR : daily), "The cooldown record did not use the expected clock");

    player.ResetLootCooldown();
    auto* statement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_PLAYER_LFGCOOLDOWN);
    statement->setUInt64(0, player.GetGUIDLow());
    auto query = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback([&player](PreparedQueryResult rows) {
        (player.*Access(ValorLoadCooldown{}))(std::move(rows));
    });
    for (unsigned attempt = 0; attempt < 300 && !query.InvokeIfReady(); ++attempt)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    Require(player.IsLfgCooldown(RandomHeroic), "Login lost an active cooldown");

    if (baseline)
    {
        GameTime::GameTime = now + HOUR + 1;
        Require(player.IsLfgCooldown(RandomHeroic), "Expected an expired but still present Heroic cooldown");
        PrepareCompletion(player, party);
        sLFGMgr->FinishDungeon(party, HeroicIronDocks, &map);
        Tick(player, 200);
        Require(player.GetCurrency(Valor) == 100, "Expired cooldown did not reproduce the missing daily Valor");
        GameTime::GameTime = now;
        std::cout << "EXPECTED COUNTERFACTUAL expired LFG row blocked the next 100 Valor\n";
        return;
    }

    player.ResetLootCooldown(true);
    Require(player.IsLfgCooldown(RandomHeroic), "Instance reset dropped an active daily cooldown");
    GameTime::GameTime = daily + 1;
    Require(!player.IsLfgCooldown(RandomHeroic), "The daily reset did not release the Heroic reward");
    sWorld->*Access(CoinResetClock{}) = daily + DAY;
    sWorld->*Access(ValorInstanceReset{}) = daily + HOUR;

    Map other(DocksMap, 320, 6649990, DIFFICULTY_HEROIC);
    PrepareCompletion(player, party);
    sLFGMgr->FinishDungeon(party, HeroicIronDocks, &other);
    Tick(player, 200);
    Require(player.GetCurrency(Valor) == 100 && !player.IsLfgCooldown(RandomHeroic),
        "A player in a different copy of the dungeon got the reward or lost the daily claim");

    PrepareCompletion(player, party);
    sLFGMgr->FinishDungeon(party, HeroicIronDocks, &map);
    Tick(player, 200);
    Require(player.GetCurrency(Valor) == 200 && player.IsLfgCooldown(RandomHeroic),
        "The genuine completion on the next day did not award another 100 Valor");
    SaveValor(player);
    auto const balance = CharacterDatabase.PQuery("SELECT total_count FROM character_currency WHERE guid=" UI64FMTD " AND currency=%u",
        player.GetGUIDLow(), Valor);
    Require(balance && balance->Fetch()[0].GetUInt32() == 200, "The two daily Valor rewards were not saved");
    GameTime::GameTime = now;
    sWorld->*Access(CoinResetClock{}) = daily;
    sWorld->*Access(ValorInstanceReset{}) = now + HOUR;
    std::cout << "PASS native first and repeat rewards, persisted clock, exact instance and next-day Valor\n";
}

void CheckDraenorHeroicValor()
{
    SetUnhandledExceptionFilter(ValorCrashTrace);
    auto const* migration = std::getenv("LEGION_IRON_DOCKS_MIGRATION");
    Require(migration, "The fixture needs the released Iron Docks encounter migration");
    LoadDocks(migration);
    auto const now = GameTime::GetGameTime();
    sWorld->*Access(ValorInstanceReset{}) = now + HOUR;
    Map city(0, 320, 0, DIFFICULTY_NONE);
    CheckDocks(city, 6601991, RACE_HUMAN, true, true, false, CheckValor);
    CheckDocks(city, 6601992, RACE_ORC, true, true, true);
    CheckDocks(city, 6601996, RACE_HUMAN, false, true, true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDraenorHeroicValor, false); }
