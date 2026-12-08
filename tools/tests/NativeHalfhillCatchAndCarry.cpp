#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "GameObject.h"
#include "GameObjectModel.h"
#include "QuestPackets.h"
#include "ScriptsData.h"
#include "SpellPackets.h"

void AddSC_valley_of_the_four_winds();

namespace
{
constexpr uint32 QuestId = 33022;
constexpr uint32 Bag = 102372;
constexpr uint32 CatchAura = 146349;
constexpr uint32 CarryAura = 146357;
constexpr uint32 Credit = 72900;
Position const Court{-559.395f, 633.704f, 138.228f};
Position const WagonBed{-471.882f, 542.465f, 149.44f};

void LoadGranary(std::string const& migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(33021,33022)");
    ShadowWorldTable("quest_template_addon", "ID IN(33021,33022)");
    ShadowWorldTable("quest_objectives", "QuestID IN(33021,33022)");
    ShadowWorldTable("creature", "map=870 AND guid IN(206640,207128,366248)");
    ShadowWorldTable("creature_questender", "id=64231 AND quest=33022");
    ShadowWorldTable("gameobject", "map=870 AND guid=76180");
    ShadowWorldTable("spell_script_names", "spell_id=146349 OR ScriptName LIKE 'spell_sunsong%'");
    if (!migration.empty())
    {
        // Earlier Sunsong migrations already supply these registrations in the deployed database.
        WorldDatabase.DirectExecute(
            "INSERT IGNORE INTO spell_script_names(spell_id,ScriptName) VALUES "
            "(115344,'spell_sunsong_ranch_till_and_plant'),(115347,'spell_sunsong_ranch_till_and_plant'),"
            "(111108,'spell_sunsong_ranch_water'),(115063,'spell_sunsong_ranch_harvest'),"
            "(111003,'spell_sunsong_scallion_bed'),(123388,'spell_sunsong_scallion_bed'),"
            "(123389,'spell_sunsong_scallion_bed'),(123375,'spell_sunsong_harvest_scallions')");
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "NativeHalfhillCartQuests.inc"
        " WHERE ID IN(33021,33022) ORDER BY ID"
        , 2);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 366249);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 76181);
    sObjectMgr->LoadGameobjects();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellPrcoCheck();
    if (!migration.empty())
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_valley_of_the_four_winds();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
    LoadGameObjectModelList(sWorld->GetDataPath());
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{870,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{870,{}}});
}

void Begin(LootPlayer& player)
{
    player.SetRewardedQuest(33021);
    auto const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
    Require(quest && player.CanTakeQuest(quest, false), "The original granary quest is not admissible");
    player.AddQuestAndCheckCompletion(quest, nullptr);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.GetItemByEntry(Bag),
        "Accepting Catch and Carry did not issue the original bag");
}

void Enter(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(90);
    player.SetSkill(SKILL_COOKING, 1, 600, 600);
    Require(player.GetUnitBeingMoved() == &player, "The fixture cannot use its own bag");
    Require(player.GetAreaId() == 5982, "Native granary area was not loaded");
}

void ActivateBag(LootPlayer& player)
{
    Item* bag = player.GetItemByEntry(Bag);
    Require(bag, "The original granary bag is absent");
    auto const* spell = sSpellMgr->GetSpellInfo(CatchAura);
    uint32 waited = 0;
    while ((player.HasSpellCooldown(CatchAura) || player.GetGlobalCooldownMgr().HasGlobalCooldown(spell)) && waited < 10000)
    {
        Sleep(100);
        waited += 100;
        GameTime::UpdateGameTimers();
    }
    Require(!player.HasSpellCooldown(CatchAura) && !player.GetGlobalCooldownMgr().HasGlobalCooldown(spell),
        "The original bag cooldown did not expire");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = bag->GetGUID();
    use.bagIndex = bag->GetBagSlot();
    use.slot = bag->GetSlot();
    use.Cast.SpellID = CatchAura;
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, 200);
    Require(player.HasAura(CatchAura), "The native item-use packet did not ready the catching bag");
}

uint8 Carried(LootPlayer& player)
{
    if (Aura* aura = player.GetAura(CarryAura, player.GetGUID()))
        return aura->GetStackAmount();
    return 0;
}

void Reach(LootPlayer& player, Position const& point)
{
    player.GetMap()->PlayerRelocation(&player, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ(), point.GetOrientation());
}

void Catch(LootPlayer& player, uint8 count)
{
    Reach(player, Court);
    for (uint32 time = 0; time < 80000 && Carried(player) < count; time += 100)
        Advance(player, 100);
    std::cout << "DATA expected " << uint32(count) << " carried " << uint32(Carried(player)) <<
        " bag aura " << player.HasAura(CatchAura) << " area " << player.GetAreaId() << '\n';
    Require(Carried(player) == count, "The real bag did not catch the expected number of sacks");
}

void Abandon(LootPlayer& player)
{
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(QuestId);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Advance(player, 100);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE && !Carried(player) && !player.HasAura(CatchAura),
        "Abandonment retained grain or its active attempt");
}

void CheckGranary()
{
    auto const migration = sConfigMgr->GetStringDefault("HalfhillGranary.Migration", "");
    LoadGranary(migration);
    Map map(870, 300, 0, DIFFICULTY_NONE);
    map.LoadGrid(Court.GetPositionX(), Court.GetPositionY());
    map.LoadGrid(WagonBed.GetPositionX(), WagonBed.GetPositionY());
    auto const* roof = sObjectMgr->GetCreatureData(206640);
    auto const* dropoff = sObjectMgr->GetCreatureData(207128);
    auto const* market = sObjectMgr->GetCreatureData(366248);
    Require(roof && dropoff && market, "The original granary creature spawn records did not load");
    map.LoadGrid(roof->posX, roof->posY);
    map.LoadGrid(dropoff->posX, dropoff->posY);
    auto const* thrower = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(870, 66205, 206640));
    auto const* receiver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(870, 73309, 207128));
    auto const* wagon = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(870, 213756, 76180));
    Require(thrower, "The original roof vandal did not load");
    Require(receiver, "The original wagon receiver did not load");
    Require(wagon, "The original wagon did not load");

    LootPlayer customer(KeepSession(map, "Granary cook"), map, 33022, Court);
    Enter(customer, RACE_HUMAN);
    Begin(customer);
    customer.AddClient(thrower->GetGUID());
    ActivateBag(customer);
    std::cout << "DATA activated original item\n";
    Require(customer.HasAura(CatchAura), "The native item-use packet did not ready the catching bag");
    if (migration.empty())
    {
        Advance(customer, 15000);
        Reach(customer, WagonBed);
        Advance(customer, 500);
        Require(!Carried(customer) && !customer.GetQuestObjectiveData(QuestId, Credit), "The unbound baseline did not reproduce");
        std::cout << "BASELINE original bag readied but could neither catch nor deliver grain\n";
        return;
    }

    LootPlayer other(KeepSession(map, "Another granary cook"), map, 33023, Court);
    Enter(other, RACE_ORC);
    Begin(other);
    other.AddClient(thrower->GetGUID());
    Require(!Carried(other), "A second accepted quest inherited the first player's grain");

    Require(!Carried(customer), "The bag collected before the missile reached the court");
    Catch(customer, 1);
    std::cout << "DATA first landing\n";
    Require(!customer.GetQuestObjectiveData(QuestId, Credit) && !Carried(other),
        "Catching alone granted delivery credit or grain to another player");

    DamageInfo absorbed(&other, &customer, 1, nullptr, SPELL_SCHOOL_MASK_NORMAL, DIRECT_DAMAGE, 1);
    absorbed.AbsorbDamage(1);
    other.ProcDamageAndSpell(&customer, 0, PROC_FLAG_TAKEN_DAMAGE, PROC_EX_ABSORB, &absorbed);
    Require(!Carried(customer) && customer.HasAura(CatchAura), "A fully absorbed hit did not spill the sacks");
    Catch(customer, 1);
    std::cout << "DATA caught another sack after fully absorbed damage\n";
    DamageInfo damage(&other, &customer, 1, nullptr, SPELL_SCHOOL_MASK_NORMAL, DIRECT_DAMAGE, 1);
    other.ProcDamageAndSpell(&customer, 0, PROC_FLAG_TAKEN_DAMAGE, PROC_EX_NORMAL_HIT, &damage);
    Require(!Carried(customer) && customer.HasAura(CatchAura), "Real damage did not spill the sacks while keeping the bag ready");

    Catch(customer, 1);
    customer.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_MOUNT);
    Advance(customer, 100);
    Require(!Carried(customer) && !customer.HasAura(CatchAura), "Mounting retained grain or its catch aura");
    customer.RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_MOUNT);

    ActivateBag(customer);
    std::cout << "DATA reactivated after mounting\n";
    Catch(customer, 1);
    Abandon(customer);
    Begin(customer);
    Require(!customer.GetQuestObjectiveData(QuestId, Credit), "Abandoned grain counted on a new attempt");
    ActivateBag(customer);
    std::cout << "DATA reactivated after abandonment\n";

    customer.RemoveClient(thrower->GetGUID());
    Advance(customer, 15000);
    Require(!Carried(customer), "An unavailable thrower granted grain");
    customer.AddClient(thrower->GetGUID());

    for (uint32 delivery = 1; delivery <= 4; ++delivery)
    {
        Catch(customer, 5);
        Advance(customer, 15000);
        Require(Carried(customer) == 5, "The authored five-sack carrying limit was exceeded");
        Reach(customer, {-471.882f, 542.465f, 147.648f});
        Advance(customer, 200);
        Require(Carried(customer) == 5, "Standing below the wagon deposited grain");
        Reach(customer, WagonBed);
        Advance(customer, 200);
        Require(!Carried(customer) && customer.GetQuestObjectiveData(QuestId, Credit) == int32(5 * delivery),
            "The original wagon did not deliver the number of sacks actually carried");
        Advance(customer, 1000);
        Require(customer.GetQuestObjectiveData(QuestId, Credit) == int32(5 * delivery) &&
            !other.GetQuestObjectiveData(QuestId, Credit), "A wagon revisit duplicated or propagated the owner's receipts");
    }
    Require(customer.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE &&
        customer.CanRewardQuest(sQuestDataStore->GetQuestTemplate(QuestId), false),
        "Twenty delivered sacks did not qualify the original quest for reward");

    map.LoadGrid(market->posX, market->posY);
    auto const* sungshin = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(870, 64231, 366248));
    Require(sungshin, "The original Halfhill quest receiver did not load");
    Reach(customer, sungshin->GetPosition());
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = sungshin->GetGUID();
    reward.QuestID = QuestId;
    customer.GetSession()->HandleQuestGiverChooseReward(reward);
    Advance(customer, 1500);
    Require(customer.GetQuestStatus(QuestId) == QUEST_STATUS_REWARDED && customer.HasSpell(145038) &&
        !customer.GetItemByEntry(Bag) && !customer.HasAura(CatchAura), "Sungshin did not accept the quest, teach the recipe or clear the bag");
    std::cout << "PASS original item and actors, personal landing, damage, mount, cancellation, wagon and Sungshin's recipe reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckGranary, false); }
