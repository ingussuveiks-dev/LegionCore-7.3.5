#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#undef BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "LootPackets.h"
#include "MapInstanced.h"
#include <fstream>

void AddSC_instance_razorfen_kraul();

namespace
{
constexpr uint32 Agamaggan = 26906;
constexpr uint32 Charge = 26905;
constexpr uint32 Heart = 5793;
constexpr uint32 Charlga = 4421;

Creature& OriginalActor(LootPlayer& player, uint32 entry, uint64 guid)
{
    auto& map = *player.GetMap();
    auto placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "The original Razorfen actor is missing");
    map.LoadGrid(placement->posX, placement->posY);
    Move(player, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto* actor = player.FindNearestCreature(entry, 10.0f);
    Require(actor && actor->IsAlive() && actor->GetDBTableGUIDLow() == guid, "The original Razorfen actor did not publish");
    return *actor;
}

struct KraulPet : LootPet
{
    KraulPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
    }
};

bool LootHeart(LootPlayer& player, Creature& boss, bool petKill)
{
    if (!boss.IsAlive())
    {
        boss.Respawn(true, 0);
        boss.Respawn(false, 0);
        Require(boss.IsAlive(), "The original boss did not respawn for the next private loot trial");
    }
    Move(player, boss.GetPosition());
    auto strike = [&boss](Unit& killer)
    {
        double const damage = std::ceil(double(boss.GetHealth(&killer)) * boss.GetHealthMultiplierForTarget(&killer)) + 1.0;
        Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "Charlga's original combat scaling was invalid");
        killer.DealDamage(&boss, uint32(damage));
    };
    if (petKill)
    {
        KraulPet pet(player, *player.GetMap());
        pet.Relocate(boss.GetPosition());
        strike(pet);
    }
    else
        strike(player);
    player.Unit::Update(200);
    Require(!boss.IsAlive(), "The original Charlga did not die from real damage");

    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = boss.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    if (player.GetLootGUID() != boss.GetGUID())
        return false;

    for (Loot* loot : {&boss.loot, player.GetPersonalLoot(boss.GetGUID())})
    {
        if (!loot || player.HasItemCount(Heart))
            continue;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, ALL_PERMISSION);
        auto heart = std::find_if(response.Items.begin(), response.Items.end(),
            [](auto const& item) { return item.Loot.ItemID == Heart; });
        if (heart == response.Items.end())
            continue;
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(loot->GetGUID(), heart->LootListID);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        Require(player.GetItemCount(Heart) == 1, "The native loot slot did not deliver the one acquired heart");
    }
    if (player.GetLootGUID() == boss.GetGUID())
        player.GetSession()->DoLootRelease(boss.GetGUID());
    return player.HasItemCount(Heart);
}

void CheckHeart()
{
    char const* migration = std::getenv("LEGION_RAZORFEN_HEART_MIGRATION");
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(26900,26905,26906)");
    LoadBarrensQuests(query.c_str(), 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(379530,379591)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(26905,26906)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(26905,26906)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=4421");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=47");
    if (migration && *migration)
    {
        auto shadow = WorldDatabase.Query("SHOW CREATE TABLE creature_loot_template");
        Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The heart trial needs a private loot table");
        std::ifstream contents(migration);
        Require(bool(contents), "The Razorfen Heart migration could not be opened");
        for (std::string statement; std::getline(contents, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadInstanceTemplate();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_razorfen_kraul();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    Require(loaded.count(Charlga), "Charlga's original loot table did not load");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{47,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{47,{}}});

    auto row = WorldDatabase.Query("SELECT Chance,QuestRequired,MinCount,MaxCount FROM creature_loot_template WHERE Entry=4421 AND Item=5793 AND Reference=0");
    Require(row && row->GetRowCount() == 1 && row->Fetch()[1].GetBool() && row->Fetch()[2].GetUInt8() == 1 &&
        row->Fetch()[3].GetUInt8() == 1, "The original heart needs one quest-only direct loot row");
    float const chance = row->Fetch()[0].GetFloat();
    Require(migration ? chance == 100.f : chance > 0.f && chance < 100.f, "The selected loot row did not have the expected drop rule");
    std::cout << "POINT Razorfen Heart loot chance=" << chance << '\n';

    MapInstanced parent(47, 300);
    InstanceMap map(47, 300, 2690500, DIFFICULTY_NORMAL, &parent);
    map.CreateInstanceData(nullptr);
    Require(map.GetInstanceScript(), "The original Razorfen Kraul instance script did not load");
    auto placement = sObjectMgr->GetCreatureData(379591);
    Require(placement, "The original Spirit of Agamaggan is missing");
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    LootPlayer player(KeepSession(map, "Razorfen Heart collector"), map, 6601996,
        {placement->posX, placement->posY, placement->posZ, placement->orientation});
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(33);
    auto& spirit = OriginalActor(player, 44415, 379591);
    auto& boss = OriginalActor(player, Charlga, 379530);
    Move(player, spirit.GetPosition());
    Accept(player, spirit, Charge);
    Require(!player.IsActiveQuest(Charge), "The spirit offered Agamaggan's Charge before Agamaggan's reward");
    Require(!LootHeart(player, boss, false), "A player without the quest could loot its actual heart");
    player.SetRewardedQuest(Agamaggan);
    Move(player, spirit.GetPosition());
    Accept(player, spirit, Charge);
    Require(player.GetQuestStatus(Charge) == QUEST_STATUS_INCOMPLETE, "The original spirit did not offer the heart quest after its prerequisite");

    if (!migration)
    {
        bool missed = false;
        for (uint32 attempt = 0; attempt < 30 && !missed; ++attempt)
        {
            Require(player.GetQuestStatus(Charge) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(Heart),
                "A loot trial did not begin with a still eligible player missing the heart");
            missed = !LootHeart(player, boss, attempt % 2 != 0);
            if (!missed)
                player.DestroyItemCount(Heart, 1, true);
        }
        Require(missed && player.GetQuestStatus(Charge) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(Heart),
            "The original sub-100 percent drop did not reproduce on the real Charlga");
        std::cout << "EXPECTED COUNTERFACTUAL the genuine quest loot failed to provide the heart after an eligible Charlga death\n";
    }
    else
    {
        Require(LootHeart(player, boss, horde) && player.GetQuestStatus(Charge) == QUEST_STATUS_COMPLETE,
            "The eligible Charlga death did not award the actual quest heart and complete the objective");
        Move(player, spirit.GetPosition());
        Reward(player, spirit, Charge);
        Require(player.GetQuestRewardStatus(Charge) && !player.HasItemCount(Heart),
            "The original Spirit of Agamaggan did not accept and consume the heart");
        std::cout << "PASS gated Razorfen Heart, real " << (horde ? "pet" : "player") << " kill, native looting and Spirit of Agamaggan reward\n";
    }
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHeart, false); }
