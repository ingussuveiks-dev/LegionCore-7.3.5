#define DRAENOR_LEVELING_COMBAT_SUPPORT_ONLY
#include "NativeDraenorLevelingCombat.cpp"

void AddSC_gorgrond_seedbearer_torch();

namespace
{
constexpr uint32 Seedbearer = 82392;
constexpr uint32 Torch = 114967;
constexpr uint32 TorchSpell = 169216;
constexpr uint32 BurnSpell = 167108;
constexpr uint32 CorpsePose = 159474;
constexpr uint64 FirstCorpse = 384210;

std::vector<Route> const SeedbearerRoutes{
    {35035, RACE_ORC, 92, 301833, 301833, {35880}, {Seedbearer}, Seedbearer},
    {35664, RACE_HUMAN, 92, 343639, 343640, {35686}, {Seedbearer}, Seedbearer},
};

struct RemoveTorch
{
    DungeonPlayer& Player;

    ~RemoveTorch()
    {
        if (uint32 count = Player.GetItemCount(Torch))
            Player.DestroyItemCount(Torch, count, true);
    }
};

void LoadBurnContent()
{
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon "
        "WHERE entry=82392");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names "
        "WHERE spell_id IN (167108,169216)");
    if (char const* migration = std::getenv("LEGION_SEEDBEARERS_SQL"))
    {
        auto shadow = WorldDatabase.Query("SHOW CREATE TABLE spell_script_names");
        Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
            "The Torch migration requires a connection-local script table");
        std::ifstream input(migration);
        Require(bool(input), "The Torch migration is missing");
        std::stringstream sql;
        for (std::string line; std::getline(input, line);)
            if (!line.starts_with("--"))
                sql << line << '\n';
        for (unsigned pass = 0; pass < 2; ++pass)
        {
            std::istringstream statements(sql.str());
            for (std::string statement; std::getline(statements, statement, ';');)
                if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
}

bool UseTorch(DungeonPlayer& player, Creature& target)
{
    Item* torch = player.GetItemByEntry(Torch);
    Require(torch && torch->GetOwnerGUID() == player.GetGUID(), "Quest did not supply the original Torch");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = torch->GetGUID();
    use.bagIndex = torch->GetBagSlot();
    use.slot = torch->GetSlot();
    use.Cast.SpellID = TorchSpell;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Spell* pending = player.GetCurrentSpell(CURRENT_GENERIC_SPELL);
    return pending && pending->GetSpellInfo()->Id == TorchSpell;
}

void UpdateBurn(DungeonPlayer& player, Map& map, Creature& actor, uint32 duration = 2500)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 50)
    {
        player.Unit::Update(50);
        actor.Update(50);
        map.MoveAllCreaturesInMoveList();
    }
}

void CheckCancelledTorch(DungeonPlayer& player, Map& map, Creature& giver, Creature& corpse, uint32 quest)
{
    Require(!UseTorch(player, giver), "The Torch admitted a creature that is not a Seedbearer corpse");
    UpdateQuestPhase(player, map, corpse);
    Require(UseTorch(player, corpse), "The Torch did not start a valid cast for the interruption check");
    player.InterruptNonMeleeSpells(false, TorchSpell);
    UpdateBurn(player, map, corpse);
    Require(corpse.IsVisible() && !player.GetQuestObjectiveData(quest, Seedbearer), "An interrupted cast burned a corpse");

    Require(UseTorch(player, corpse), "The Torch did not start a valid missile for the abandonment check");
    UpdateBurn(player, map, corpse, 1550);
    Require(!player.IsNonMeleeSpellCast(false) && corpse.IsVisible() && !player.GetQuestObjectiveData(quest, Seedbearer),
        "The abandonment check must run after launch and before the projectile lands");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!player.IsActiveQuest(quest), "The first Torch quest attempt did not abandon");
    UpdateQuestPhase(player, map, giver);
    AcceptAt(player, map, giver, quest);
    UpdateQuestPhase(player, map, corpse);
    UpdateBurn(player, map, corpse);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && corpse.IsVisible() &&
        !player.GetQuestObjectiveData(quest, Seedbearer), "A projectile from the abandoned attempt burned a corpse after reaccepting");
}

void CheckGroupBurn(DungeonPlayer& player, Map& map, Creature& giver, Creature& corpse, Route const& route)
{
    DungeonPlayer member(map, route.Race, player.GetGUIDLow() + 100);
    RemoveTorch inventory{member};
    Prepare(member);
    member.SetLevel(route.Level);
    for (uint32 quest : route.Prerequisites)
        member.SetRewardedQuest(quest);
    UpdateQuestPhase(member, map, giver);
    AcceptAt(member, map, giver, route.Quest);
    Item* torch = member.GetItemByEntry(Torch);
    Require(member.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && torch,
        "The nearby group member must have the same accepted quest");
    UpdateQuestPhase(member, map, corpse);

    player.SetName("TorchBearer");
    member.SetName("TorchMember");
    for (auto* subject : {&player, &member})
        sWorld->AddCharacterInfo(subject->GetGUID(), subject->GetSession()->GetAccountId(), subject->GetName(),
            GENDER_MALE, subject->getRace(), subject->getClass(), route.Level);
    auto group = std::make_unique<Group>();
    Require(group->Create(&player), "Could not create the isolated Seedbearer party");
    sGroupMgr->AddGroup(group.get());
    std::unique_ptr<Group, decltype([](Group* party) { party->Disband(true); })> party(group.release());
    Require(party->AddMember(&member), "Could not add the second player to the Seedbearer party");

    uint32 const before = player.GetQuestObjectiveData(route.Quest, Seedbearer);
    Click(player, corpse);
    Click(member, corpse);
    UpdateBurn(player, map, corpse);
    Require(!corpse.IsVisible() && player.GetQuestObjectiveData(route.Quest, Seedbearer) == before + 1 &&
        member.GetQuestObjectiveData(route.Quest, Seedbearer) == 1,
        "The same burn must give the nearby party one native credit even if both members click it");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = member.FindQuestSlot(route.Quest);
    member.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!member.HasItemCount(Torch, 1), "Abandoning the group member's quest did not remove the supplied Torch");
}

void CheckSeedbearers(Route const& route, bool baseline)
{
    Map map(Draenor, route.Quest, 0, DIFFICULTY_NONE);
    DungeonPlayer player(map, route.Race, 2620000 + route.Quest * 4 + route.Race);
    RemoveTorch inventory{player};
    Prepare(player);
    player.SetLevel(route.Level);
    auto& giver = FindEnemy(map, route.Giver);
    auto& first = FindEnemy(map, FirstCorpse);

    UpdateQuestPhase(player, map, first);
    Click(player, first);
    UpdateBurn(player, map, first);
    Require(!player.GetQuestObjectiveData(route.Quest, Seedbearer) && first.IsVisible(),
        "A player without the quest consumed the Seedbearer corpse");

    for (uint32 quest : route.Prerequisites)
        player.SetRewardedQuest(quest);
    UpdateQuestPhase(player, map, giver);
    AcceptAt(player, map, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Torch, 1),
        "The original faction offer did not supply the Torch");

    UpdateQuestPhase(player, map, first);
    Require(first.GetEntry() == Seedbearer && first.HasAura(CorpsePose) && player.InSamePhase(&first),
        "The native corpse pose or quest target is missing");
    if (!baseline)
    {
        UpdateQuestPhase(player, map, giver);
        CheckCancelledTorch(player, map, giver, first, route.Quest);
    }
    Require(UseTorch(player, first), "The original Torch did not start its cast on the first corpse");
    UpdateBurn(player, map, first);
    if (baseline)
    {
        Require(!player.GetQuestObjectiveData(route.Quest, Seedbearer) && first.IsVisible(),
            "The expected broken Torch should leave the objective and corpse unchanged");
        std::cout << "EXPECTED COUNTERFACTUAL quest " << route.Quest << " the original Torch did not count the first corpse\n";
        return;
    }
    Require(player.GetQuestObjectiveData(route.Quest, Seedbearer) == 1 && !first.IsVisible(),
        "The original Torch did not burn and count the first corpse");
    Click(player, first);
    UpdateBurn(player, map, first);
    Require(player.GetQuestObjectiveData(route.Quest, Seedbearer) == 1, "A second interaction duplicated the burned corpse");

    for (uint32 count = 1; count <= 4; ++count)
    {
        auto& next = FindEnemy(map, FirstCorpse + count);
        UpdateQuestPhase(player, map, next);
        if (count == 1)
            CheckGroupBurn(player, map, giver, next, route);
        else if (count % 2)
        {
            Click(player, next);
            Click(player, next);
        }
        else
            Require(UseTorch(player, next), "The Torch did not start a cast on another original corpse");
        UpdateBurn(player, map, next);
        Require(player.GetQuestObjectiveData(route.Quest, Seedbearer) == count + 1 && !next.IsVisible(),
            "Seedbearer click or Torch failed to burn exactly one additional corpse");
    }
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "Five distinct corpses did not complete the objective");

    if (route.Race == RACE_HUMAN)
        AcceptAt(player, map, giver, 35693); // The parallel quest activates Erdanii's ridge phase.
    auto& receiver = FindEnemy(map, route.Receiver);
    UpdateQuestPhase(player, map, receiver);
    Require(player.InSamePhase(&receiver), "The original faction receiver was outside the turn-in phase");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = route.Quest;
    reward.QuestGiverGUID = receiver.GetGUID();
    uint64 const before = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    uint64 const after = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(route.Quest) && after > before && player.GetMoney() == after,
        "The original turn-in must award the quest only once");
    std::cout << "PASS quest " << route.Quest << " guarded Torch targets and cancelled casts, burned five individual corpses and earned one reward\n";
}
}

int main(int argc, char** argv)
{
    bool initialized = false;
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        initialized = true;
        auto chars = CharacterDatabase.Query("SELECT DATABASE()");
        auto auth = LoginDatabase.Query("SELECT DATABASE()");
        Require(chars && chars->Fetch()[0].GetString() == "fixture_char" && auth &&
            auth->Fetch()[0].GetString() == "fixture_auth", "Use isolated character and login schemas");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        sSpellMgr->LoadSpellProcEvents();
        sSpellMgr->LoadSpellProcs();
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellThreats();
        std::unordered_map<uint32, std::vector<uint32>> const maps{{Draenor, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        auto fixtureRoutes = SeedbearerRoutes;
        fixtureRoutes.push_back({35693, RACE_HUMAN, 92, 343639, 343640, {35686}, {88169}});
        LoadCombatFixture(fixtureRoutes, true, false, false, {}, {}, nullptr, {}, LoadBurnContent, {BurnSpell, TorchSpell});
        sObjectMgr->LoadCreatureTemplateAddons();
        bool const baseline = std::getenv("LEGION_SEEDBEARERS_BASELINE");
        if (!baseline)
        {
            sObjectMgr->LoadScriptNames();
            sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
            AddSC_gorgrond_seedbearer_torch();
            sScriptMgr->SwapScriptContext(true);
            sScriptDataStore->LoadSpellScriptNames();
            sScriptDataStore->ValidateSpellScripts();
        }
        for (auto const& route : SeedbearerRoutes)
            CheckSeedbearers(route, baseline);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    if (initialized)
    {
        CharacterDatabase.Close();
        LoginDatabase.Close();
        WorldDatabase.Close();
        HotfixDatabase.Close();
        MySQL::Library_End();
    }
    return result;
}
