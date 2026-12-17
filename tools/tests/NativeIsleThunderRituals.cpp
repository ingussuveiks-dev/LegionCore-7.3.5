#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GroupMgr.h"
#include "ItemEnchantmentMgr.h"

void AddSC_isle_thunder_rituals();

namespace
{
constexpr uint32 Isle = 1064;
constexpr uint32 SettingTheTrap = 32708;
constexpr uint32 StalkingSecrets = 32707;
constexpr uint32 RitualStoneItem = 94221;
constexpr uint32 PerformRitual = 138054;
constexpr uint32 RitualCredit = 70514;
constexpr uint32 EchoOfKros = 69341;

struct Location
{
    uint32 Guid;
    uint32 Stone;
    uint32 Champion;
    uint32 ChampionCredit;
};

constexpr Location Locations[] =
{
    {218595, 70203, EchoOfKros, 69471},
    {219742, 70197, 69767, 69339},
    {14578531, 70196, 69749, 69339},
    {14578513, 69770, 69339, 69339},
    {217388, 70204, 69633, 69471},
    {217477, 70201, 69471, 69471},
    {219204, 70199, 69396, 69347},
    {14578537, 70198, 70080, 69347},
    {14578538, 70200, 69347, 69347},
    {567341, 70614, 69396, 69347}
};

class RitualPet : public LootPet
{
public:
    RitualPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

Creature& LoadActor(Map& map, uint32 guid, uint32 entry)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry && spawn->mapid == Isle, "The original ritual actor placement is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Isle, entry, guid));
    Require(actor && actor->IsAlive(), "The ritual actor did not load");
    return *actor;
}

void Click(LootPlayer& player, Creature const& stone)
{
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = stone.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
    Advance(player, 8000);
}

Creature* FindChampion(Creature& stone, uint32 entry)
{
    std::list<Creature*> nearby;
    stone.GetCreatureListWithEntryInGrid(nearby, entry, 65.0f);
    for (Creature* actor : nearby)
        if (TempSummon* summon = actor->ToTempSummon(); actor->IsAlive() && summon && summon->GetSummonerGUID() == stone.GetGUID())
            return actor;
    return nullptr;
}

void Defeat(LootPlayer& player, Creature& champion, bool petFinisher)
{
    Move(player, champion.GetPosition());
    if (petFinisher)
    {
        RitualPet pet(player, *champion.GetMap());
        pet.DealDamage(&champion, std::max(champion.GetHealth(), champion.GetHealth(&pet)));
    }
    else
        player.DealDamage(&champion, std::max(champion.GetHealth(), champion.GetHealth(&player)));

    Require(!champion.IsAlive(), "The actual champion did not die from the finishing blow");
}

void AddStones(Player& player, uint32 count)
{
    Require(player.AddItem(RitualStoneItem, count), "Could not supply the fixture's carried Shan'ze Ritual Stones");
}

void PrepareQuest(LootPlayer& player, Creature& giver, uint32 weekly)
{
    Accept(player, giver, weekly);
    Accept(player, giver, SettingTheTrap);
    Require(player.GetQuestStatus(weekly) == QUEST_STATUS_NONE &&
        player.GetQuestStatus(SettingTheTrap) == QUEST_STATUS_NONE, "Taran Zhu offered a quest before its prerequisite");
    Accept(player, giver, StalkingSecrets);
    AddStones(player, 3);
    Require(player.GetQuestStatus(StalkingSecrets) == QUEST_STATUS_COMPLETE, "The item objective did not complete");
    Reward(player, giver, StalkingSecrets);
    Advance(player, 8000);
    Require(player.GetQuestRewardStatus(StalkingSecrets), "The original questgiver did not reward Secrets");
    Accept(player, giver, SettingTheTrap);
    Require(player.GetQuestStatus(SettingTheTrap) == QUEST_STATUS_INCOMPLETE, "Setting the Trap did not unlock");
}

void CheckFaction(Map& map, uint8 race, uint32 weekly, uint32 identity)
{
    auto& giver = LoadActor(map, 219716, 70160);
    LootPlayer main(KeepSession(map, "Isle ritual initiator"), map, identity, giver.GetPosition());
    LootPlayer member(KeepSession(map, "Isle ritual companion"), map, identity + 1, giver.GetPosition());
    auto weeklyOtherFaction = weekly == 32640 ? 32641u : 32640u;
    for (auto player : {&main, &member})
    {
        PrepareVisitor(*player, race);
        player->SetLevel(110);
        PrepareQuest(*player, giver, weekly);
    }

    main.SetName("ThunderRitual");
    member.SetName("ThunderCompanion");
    for (auto player : {&main, &member})
        sWorld->AddCharacterInfo(player->GetGUID(), player->GetSession()->GetAccountId(), player->GetName(),
            GENDER_MALE, player->getRace(), player->getClass(), player->getLevel());
    auto group = std::make_unique<Group>();
    Require(group->Create(&main), "Could not create the isolated ritual party");
    sGroupMgr->AddGroup(group.get());
    std::unique_ptr<Group, decltype([](Group* party) { party->Disband(true); })> party(group.release());
    Require(party->AddMember(&member), "Could not add the nearby ritual party member");

    auto& stone = LoadActor(map, Locations[0].Guid, Locations[0].Stone);
    auto beforeDistance = main.GetItemCount(RitualStoneItem);
    Click(main, stone);
    Require(main.GetItemCount(RitualStoneItem) == beforeDistance && !FindChampion(stone, EchoOfKros),
        "A distant spellclick spent stones or summoned Echo of Kros");
    Move(main, stone.GetPosition());
    Move(member, stone.GetPosition());
    main.DestroyItemCount(RitualStoneItem, main.GetItemCount(RitualStoneItem), true);
    AddStones(main, 2);
    auto beforeTooFew = main.GetItemCount(RitualStoneItem);
    Click(main, stone);
    std::cout << "SITE short cost check start=" << beforeTooFew << " end=" << main.GetItemCount(RitualStoneItem)
        << " boss=" << (FindChampion(stone, EchoOfKros) != nullptr)
        << " reagent=" << sSpellMgr->GetSpellInfo(PerformRitual)->Reagents.Reagent[0] << '/'
        << sSpellMgr->GetSpellInfo(PerformRitual)->Reagents.ReagentCount[0] << '\n';
    Require(main.GetItemCount(RitualStoneItem) == 2 && !FindChampion(stone, EchoOfKros),
        "A player with only two stones started a ritual");
    AddStones(main, 4);
    Click(main, stone);
    auto* kros = FindChampion(stone, EchoOfKros);
    Require(kros && main.GetItemCount(RitualStoneItem) == 3, "The ritual did not summon Echo of Kros and spend three stones");
    Click(main, stone);
    Require(main.GetItemCount(RitualStoneItem) == 3 && FindChampion(stone, EchoOfKros) == kros,
        "Occupied stone spent items or created another champion");
    for (auto player : {&main, &member})
        Require(player->GetQuestObjectiveData(SettingTheTrap, RitualCredit) == 1 &&
            !player->GetQuestObjectiveData(SettingTheTrap, EchoOfKros), "Summon milestone did not credit the eligible party exactly once");
    Move(member, kros->GetPosition());
    Defeat(main, *kros, race == RACE_ORC);
    for (auto player : {&main, &member})
    {
        Advance(*player, 1000);
        Require(player->GetQuestStatus(SettingTheTrap) == QUEST_STATUS_COMPLETE &&
            player->GetQuestObjectiveData(SettingTheTrap, EchoOfKros) == 1, "The native Kros kill did not finish Setting the Trap");
        Move(*player, giver.GetPosition());
        Reward(*player, giver, SettingTheTrap);
        Advance(*player, 1000);
        Require(player->GetQuestRewardStatus(SettingTheTrap), "Taran Zhu did not give the Setting the Trap reward");
        Accept(*player, giver, weeklyOtherFaction);
        Accept(*player, giver, weekly);
        Require(player->GetQuestStatus(weeklyOtherFaction) == QUEST_STATUS_NONE &&
            player->GetQuestStatus(weekly) == QUEST_STATUS_INCOMPLETE, "The correct faction's weekly did not unlock");
        player->CastSpell(player, 139912, true);
        Advance(*player, 1000);
        Require(player->GetQuestStatus(weekly) == QUEST_STATUS_INCOMPLETE, "The tracking spell skipped the three champion objectives");
    }

    for (auto const& ritual : Locations)
    {
        auto& current = LoadActor(map, ritual.Guid, ritual.Stone);
        Move(main, current.GetPosition());
        Move(member, current.GetPosition());
        uint32 const before = main.GetItemCount(RitualStoneItem);
        AddStones(main, 3);
        Click(main, current);
        Creature* champion = FindChampion(current, ritual.Champion);
        std::cout << "SITE stone " << ritual.Guid << " expects champion " << ritual.Champion
            << " actual " << (champion ? champion->GetEntry() : 0) << '\n';
        Require(champion && main.GetItemCount(RitualStoneItem) == before,
            "The original stone did not summon its champion for exactly three stones");
        Move(member, champion->GetPosition());
        Defeat(main, *champion, ritual.Guid % 2 == 0);
        for (auto player : {&main, &member})
        {
            Advance(*player, 1000);
            std::cout << "SITE credit " << ritual.ChampionCredit << " for " << player->GetName() << " = "
                << player->GetQuestObjectiveData(weekly, ritual.ChampionCredit) << '\n';
            Require(player->GetQuestObjectiveData(weekly, ritual.ChampionCredit) == 1,
                "The native defeat did not give its category to the eligible party");
        }
    }

    for (auto player : {&main, &member})
    {
        Require(player->GetQuestStatus(weekly) == QUEST_STATUS_COMPLETE, "The three champion categories did not complete the weekly");
        Move(*player, giver.GetPosition());
        Reward(*player, giver, weekly);
        Require(player->IsQuestWeekRewarded(weekly), "Taran Zhu did not grant the weekly reward");
        Accept(*player, giver, weekly);
        Require(player->FindQuestSlot(weekly) == MAX_QUEST_LOG_SIZE, "The weekly was accepted a second time before reset");
    }
    std::cout << "PASS Setting the Trap and Champions of the Thunder King through the native reward for " << weekly << '\n';
}

void CheckRituals()
{
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_isle_thunder_rituals();
    sScriptMgr->SwapScriptContext(true);
    auto info = sSpellMgr->GetSpellInfo(PerformRitual);
    auto misc = info->GetMisc(DIFFICULTY_NONE);
    Require(misc->MiscData.Speed == 0.f && !misc->MiscData.LaunchDelay &&
        !info->HasAttribute(SPELL_ATTR4_HAS_DELAY), "The cast must hit before its native reagent charge");
    for (auto const& [spell, name] : {std::pair{PerformRitual, "spell_isle_thunder_perform_ritual"},
             std::pair{139912u, "spell_isle_thunder_weekly_tracking"}})
    {
        auto id = sObjectMgr->GetScriptId(name);
        Require(id && sScriptMgr->GetSpellScriptLoader(id), "The native ritual spell loader was not registered");
        auto bindings = sScriptDataStore->GetSpellScriptsBounds(spell);
        Require(std::any_of(bindings.first, bindings.second, [id](auto const& row)
            { return row.second.first == id && row.second.second; }), "The native ritual spell binding is missing");
    }

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(32640,32641,32707,32708) ORDER BY ID");
    LoadBarrensQuests(sql.c_str(), 4);
    for (uint32 id : {32640u, 32641u})
    {
        auto flags = WorldDatabase.PQuery("SELECT SpecialFlags FROM quest_template_addon WHERE ID=%u", id);
        Require(flags && (flags->Fetch()[0].GetUInt32() & QUEST_SPECIAL_FLAGS_REPEATABLE),
            "The weekly missing its native repeatable flag");
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id))->SetSpecialFlag(QUEST_SPECIAL_FLAGS_REPEATABLE);
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1064 "
        "AND (guid=219716 OR id IN(69770,70196,70197,70198,70199,70200,70201,70203,70204,70614))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=13 AND SourceEntry=138054");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(32640,32641,32707,32708)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(32640,32641,32707,32708)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Isle,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Isle,{}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 14578600);
    sObjectMgr->LoadTrinityStrings();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sAchievementMgr->LoadCriteriaList();
    auto& table = LootTemplates_Creature.*Access(LootTableNameTag{});
    std::string const original = table;
    table += " WHERE Entry IN(69767,69749,69339,69633,69471,69341,69347,70080,69396)";
    auto const loaded = (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    table = original;
    Require(loaded >= 9, "The native champion loot rows did not load");

    {
        Map map(Isle, 320, 0, DIFFICULTY_NONE);
        CheckFaction(map, RACE_HUMAN, 32640, 4);
    }
    {
        Map map(Isle, 320, 0, DIFFICULTY_NONE);
        CheckFaction(map, RACE_ORC, 32641, 12);
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRituals, false); }
