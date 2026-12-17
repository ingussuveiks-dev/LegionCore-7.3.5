#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "ConditionMgr.h"
#include "GossipDef.h"
#include "ItemEnchantmentMgr.h"
#include "NPCPackets.h"
#include <fstream>

void AddSC_kirthaven_caravan();

namespace
{
constexpr uint32 Menu = 12459, Lookout = 48760, Scout = 41080, Credit = 48762;
constexpr uint32 SomethingBrewed = 28409, BeerRun = 28864;
std::string UpdateFile;

class CaravanVisitor : public LootPlayer
{
public:
    using LootPlayer::LootPlayer;
    ~CaravanVisitor()
    {
        CancelQuestObjects(SomethingBrewed);
        CancelQuestObjects(BeerRun);
        GetMap()->RemoveAllObjectsInRemoveList();
    }
};

class CaravanPet : public LootPet
{
public:
    CaravanPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadInputs()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(28407,28409,28655,28864)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=0 AND guid IN(388461,153769,153340)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID=12459");
    WorldDatabase.DirectExecute("ALTER TABLE gossip_menu ADD PRIMARY KEY(MenuID,TextID)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID=68");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=12459");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=12459");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(28409,28864)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(28409,28864)");

    std::ifstream update(UpdateFile);
    Require(bool(update), "Open the staged Kirthaven caravan migration");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        if (line.back() == ';' || (line.back() == '\r' && line.size() > 1 && line[line.size() - 2] == ';'))
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }
    Require(statement.empty(), "The probe did not consume the full staged migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(28407,28409,28655,28864)");
    LoadBarrensQuests(sql.c_str(), 4);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    auto& lootTable = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const originalTable = lootTable;
    lootTable += " WHERE Entry=41080";
    auto const lootRows = (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    lootTable = originalTable;
    Require(lootRows == 8 && LootTemplates_Creature.HaveLootFor(Scout), "The scout's existing loot rows did not load");
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 14622000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sAchievementMgr->LoadCriteriaList();
    sConditionMgr->LoadConditions();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_kirthaven_caravan();
    sScriptMgr->SwapScriptContext(true);
}

Creature* Actor(Map& map, uint32 entry, uint32 guid)
{
    auto* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->id == entry, "Required Kirthaven actor is missing");
    map.LoadGrid(placement->posX, placement->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, entry, guid));
}

bool Hello(Player& player, Creature const& hammelhand)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = hammelhand.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == Menu && menu.GetItem(0);
}

void Select(Player& player, Creature const& hammelhand)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = hammelhand.GetGUID();
    select.GossipID = Menu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

Creature* FindActor(Player& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* actor = player.GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn())
            return actor;
    return nullptr;
}

void CheckRoute(Map& map, Creature& hammelhand, Creature& giver, uint32 quest, uint32 prerequisite, uint32 aura, uint64 low)
{
    CaravanVisitor player(KeepSession(map, "Kirthaven caravan"), map, low, giver.GetPosition());
    CaravanVisitor companion(KeepSession(map, "Kirthaven caravan companion"), map, low + 1, giver.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    PrepareVisitor(companion, RACE_DWARF);
    player.SetLevel(85);
    companion.SetLevel(85);
    Accept(player, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE, "Quest offered before the original prerequisite");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(prerequisite);
    const_cast<RewardedQuestSet&>(companion.getRewardedQuests()).insert(prerequisite);
    Accept(player, giver, quest);
    Accept(companion, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Could not accept the eligible quest from its original NPC");
    Require(companion.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The companion did not have the same active quest");
    auto const start = hammelhand.GetNearPosition(1.0f, 0.0f);
    Move(player, start);
    Move(companion, start);
    Require(Hello(player, hammelhand), "Native escort dialogue was missing");
    Select(player, hammelhand);
    auto* lookout = FindActor(player, Lookout);
    Require(lookout && lookout->HasQuestObjectScope() && lookout->IsInPersonnalVisibilityList(player.GetGUID()) &&
        player.HasAura(aura, lookout->GetGUID()), "The escort option did not start a private, aura-bound convoy");
    Require(Hello(player, hammelhand), "The actor lost its native gossip while the convoy was active");
    Select(player, hammelhand);
    Require(player.GetSummonList(Lookout)->size() == 1, "A second dialogue created a duplicate convoy");

    player.RemoveAura(aura, lookout->GetGUID());
    for (uint32 i = 0; i < 10 && !lookout->IsDespawn(); ++i)
    {
        lookout->Update(200);
        map.MoveAllCreaturesInMoveList();
    }
    map.RemoveAllObjectsInRemoveList();
    Require(!FindActor(player, Lookout) && !player.GetQuestObjectiveData(quest, Credit), "Canceling the aura neither cleaned up nor preserved incomplete credit");
    Require(Hello(player, hammelhand), "Hammelhand did not allow retry after canceling the escort aura");
    Select(player, hammelhand);
    lookout = FindActor(player, Lookout);
    Require(lookout, "Retry did not start a fresh private escort");

    auto pet = quest == BeerRun ? std::make_unique<CaravanPet>(player, map) : nullptr;
    uint32 killed = 0;
    for (uint32 elapsed = 0; elapsed < 320000 && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE; elapsed += 200)
    {
        if (!lookout->IsInWorld() || lookout->IsDespawn())
            break;
        Move(player, lookout->GetNearPosition(1.5f, 0.0f));
        Move(companion, lookout->GetNearPosition(2.0f, 0.0f));
        lookout->Update(200);
        for (uint32 entry : {48909, 48759})
            for (auto const& guid : *player.GetSummonList(entry))
                if (auto* follower = map.GetCreature(guid))
                    follower->Update(200);
        if (auto* scout = FindActor(player, Scout))
        {
            Require(!player.GetQuestObjectiveData(quest, Credit), "Escort awarded early credit before clearing an ambush");
            Require(scout->HasQuestObjectScope() && scout->IsInPersonnalVisibilityList(player.GetGUID()), "Ambusher escaped the player's quest scope");
            Require(player.IsValidAttackTarget(scout), "The player could not attack the hostile Dragonmaw scout");
            scout->Update(200);
            if (pet)
                pet->DealDamage(scout, 100000000);
            else
                player.DealDamage(scout, 100000000);
            Require(!scout->IsAlive(), "The test final blow did not defeat the ambusher");
            ++killed;
        }
        player.Unit::Update(200);
        map.MoveAllCreaturesInMoveList();
    }
    std::cout << "SITE escort quest=" << quest << " scouts=" << killed << " credit=" << player.GetQuestObjectiveData(quest, Credit)
        << " last=" << lookout->GetPositionX() << ',' << lookout->GetPositionY() << ',' << lookout->GetPositionZ() << '\n';
    Require(killed == 3 && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(quest, Credit) == 1,
        "The surviving convoy did not complete the actual ambush and Kirthaven arrival sequence");
    Require(!player.HasAura(aura, lookout->GetGUID()), "The escort aura survived successful arrival");
    Require(!companion.GetQuestObjectiveData(quest, Credit), "A nearby active player received the private arrival credit");
    Move(player, giver.GetNearPosition(1.0f, 0.0f));
    Reward(player, giver, quest);
    bool rewarded = quest == BeerRun ? player.GetDailyQuestStatus(quest) == QUEST_STATUS_REWARDED : player.GetQuestRewardStatus(quest);
    Require(rewarded && !player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(quest), false),
        "The original quest receiver did not award and lock the completed quest");
    std::cout << "PASS " << quest << " native quest acceptance, escort dialogue, retry, three ambushes, arrival and reward\n";
}

void CheckCaravan()
{
    LoadInputs();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    Map map(0, 331, 0, DIFFICULTY_NONE);
    for (float x = -3250; x <= -2700; x += 125)
        for (float y = -5900; y <= -5000; y += 125)
            map.LoadGrid(x,y);
    auto* hammelhand = Actor(map, 48758, 388461);
    auto* lachlan = Actor(map, 48367, 153769);
    auto* colin = Actor(map, 46591, 153340);
    Require(hammelhand && lachlan && colin, "The caravan's original quest actors did not load");
    CheckRoute(map, *hammelhand, *lachlan, SomethingBrewed, 28407, 91281, 2840900);
    CheckRoute(map, *hammelhand, *colin, BeerRun, 28655, 91282, 2886400);
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, CheckCaravan, false);
}
