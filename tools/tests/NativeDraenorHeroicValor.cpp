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

void CheckPersistedValor(LootPlayer const& player, uint32 amount, time_t deadline)
{
    for (unsigned attempt = 0; attempt < 300; ++attempt)
    {
        auto balance = CharacterDatabase.PQuery("SELECT c.total_count,COALESCE(l.respawnTime,0) FROM character_currency c "
            "LEFT JOIN character_lfg_cooldown l ON c.guid=l.guid AND l.dungeonId=%u WHERE c.guid=" UI64FMTD " AND c.currency=%u",
            RandomHeroic, player.GetGUIDLow(), Valor);
        if (balance && balance->Fetch()[0].GetUInt32() == amount && balance->Fetch()[1].GetUInt32() == uint32(deadline))
            return;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    Require(false, "The persisted daily currency and cooldown do not match the native reward");
}

void ReloadValorCooldown(LootPlayer& player)
{
    player.ResetLootCooldown();
    auto* statement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_PLAYER_LFGCOOLDOWN);
    statement->setUInt64(0, player.GetGUIDLow());
    auto query = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback([&player](PreparedQueryResult rows) {
        (player.*Access(ValorLoadCooldown{}))(std::move(rows));
    });
    for (unsigned attempt = 0; attempt < 300; ++attempt)
    {
        if (query.InvokeIfReady())
            return;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    Require(false, "The native login query did not finish");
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

    if (std::getenv("LEGION_DRAENOR_VALOR_ATOMIC_BASELINE"))
    {
        CheckPersistedValor(player, 100, 0);
        ReloadValorCooldown(player);
        Require(!player.IsLfgCooldown(RandomHeroic), "The old reward should have saved currency without the cooldown");
        PrepareCompletion(player, party);
        sLFGMgr->FinishDungeon(party, HeroicIronDocks, &map);
        Tick(player, 200);
        Require(player.GetCurrency(Valor) == 200, "Reloading the old state did not reproduce a second same-day reward");
        CheckPersistedValor(player, 200, 0);
        std::cout << "EXPECTED COUNTERFACTUAL reloading a saved first reward reopened 100 Valor on the same day\n";
        return;
    }

    sLFGMgr->FinishDungeon(party, HeroicIronDocks, &map);
    Tick(player, 200);
    Require(player.GetCurrency(Valor) == 100, "Duplicate completion paid extra Valor");

    PrepareCompletion(player, party);
    sLFGMgr->FinishDungeon(party, HeroicIronDocks, &map);
    Tick(player, 200);
    Require(player.GetCurrency(Valor) == 100 && player.IsQuestDFRewarded(RepeatReward),
        "Another heroic on the same day lost the ordinary repeat reward or paid extra Valor");

    if (baseline)
        SaveValor(player);
    CheckPersistedValor(player, 100, baseline ? now + HOUR : daily);
    ReloadValorCooldown(player);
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

    PrepareCompletion(player, party);
    sLFGMgr->FinishDungeon(party, HeroicIronDocks, &map);
    Tick(player, 200);
    Require(player.GetCurrency(Valor) == 100 && player.IsQuestDFRewarded(RepeatReward),
        "A native cooldown reload reopened the same-day reward");
    CheckPersistedValor(player, 100, daily);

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
    CheckPersistedValor(player, 200, daily + DAY);
    GameTime::GameTime = now;
    sWorld->*Access(CoinResetClock{}) = daily;
    sWorld->*Access(ValorInstanceReset{}) = now + HOUR;
    std::cout << "PASS native first and repeat rewards, currency and cooldown saved together, exact instance and next-day Valor\n";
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
