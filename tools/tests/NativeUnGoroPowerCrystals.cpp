#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectModel.h"
#include "LootPackets.h"

namespace
{
constexpr uint32 Quest = 24720;
constexpr uint32 Collie = 9117;

struct Color
{
    uint32 Node;
    uint32 Crystal;
};

constexpr Color Colors[] = {{164658, 11184}, {164659, 11185}, {164660, 11186}, {164661, 11188}};

void LoadCrystals()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=176976");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=24720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=24720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry BETWEEN 164658 AND 164661");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND zoneId=490 AND id BETWEEN 164658 AND 164661");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry BETWEEN 164658 AND 164661");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID=24720");
    LoadBarrensQuests(query.c_str(), 1);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 180000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 56000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    LootIdSet loaded;
    LootTemplates_Gameobject.LoadAndCollectLootIds(loaded);
    Require(loaded.size() == std::size(Colors), "One of the original power crystal loot templates did not load");
}

void GatherColor(Map& map, LootPlayer& player, Color const& color)
{
    auto const* lock = sLockStore.LookupEntry(43);
    Require(lock, "The original crystal deposit lock did not load");
    uint32 opening = 0;
    for (uint32 candidate : {3365, 6247, 6478, 8386})
        if (auto const* spell = sSpellMgr->GetSpellInfo(candidate))
            if (auto const* effect = spell->GetEffect(EFFECT_0); effect && effect->Effect == SPELL_EFFECT_OPEN_LOCK)
                for (uint8 index = 0; index < 8; ++index)
                    if (lock->Type[index] == LOCK_KEY_SKILL && lock->Index[index] == effect->MiscValue && !lock->Skill[index])
                        opening = candidate;
    Require(opening, "The native spell for opening the crystal lock did not load");
    auto placements = WorldDatabase.Query(("SELECT guid FROM gameobject WHERE id=" + std::to_string(color.Node) + " ORDER BY guid").c_str());
    Require(placements && placements->GetRowCount() >= 7, "The original crystal deposits did not load");
    do
    {
        uint32 const low = placements->Fetch()[0].GetUInt32();
        auto const* placement = sObjectMgr->GetGOData(low);
        Require(placement, "A native crystal placement did not load");
        map.LoadGrid(placement->posX, placement->posY);
        auto* deposit = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, color.Node, low));
        Require(deposit && deposit->GetGOInfo()->GetLockId() == 43, "The original crystal deposit did not publish");
        deposit->Update(10000);
        Move(player, deposit->GetPosition());
        Require(player.CastSpell(deposit, opening, false) == SPELL_CAST_OK, "The native crystal lock spell failed");
        Advance(player, 6000);
        Require(player.GetLootGUID() == deposit->GetGUID(), "The crystal lock did not open a loot window");
        Loot* loot = deposit->IsPersonal() ? player.GetPersonalLoot(deposit->GetGUID()) : &deposit->loot;
        Require(loot, "The original deposit did not generate its loot");
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, ALL_PERMISSION);
        auto crystal = std::find_if(response.Items.begin(), response.Items.end(),
            [&color](auto const& item) { return item.Loot.ItemID == color.Crystal; });
        Require(crystal != response.Items.end(), "The actual crystal loot had the wrong color");
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(loot->GetGUID(), crystal->LootListID);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        if (player.GetLootGUID() == deposit->GetGUID())
            player.GetSession()->DoLootRelease(deposit->GetGUID());
    } while (player.GetItemCount(color.Crystal) < 7 && placements->NextRow());
    Require(player.GetItemCount(color.Crystal) >= 7, "Seven original crystals of this color could not be collected");
}

void CheckCrystals()
{
    LoadCrystals();
    Map map(1, 0, 0, DIFFICULTY_NONE);
    auto* collie = Spawn(map, Collie, 176976);
    LootPlayer player(KeepSession(map, "Un'Goro power crystals"), map, 6601923, collie->GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(54);
    Accept(player, *collie, Quest);
    Require(collie->hasQuest(Quest) && collie->hasInvolvedQuest(Quest) && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE,
        "The original subzone actor did not offer the crystal quest");
    for (Color const& color : Colors)
    {
        Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "The objective completed with a color missing");
        GatherColor(map, player, color);
    }
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE, "The four original colors did not complete the quest");
    uint32 before[std::size(Colors)] = {};
    for (size_t index = 0; index != std::size(Colors); ++index)
        before[index] = player.GetItemCount(Colors[index].Crystal);
    Move(player, collie->GetPosition());
    Reward(player, *collie, Quest);
    Require(player.GetQuestRewardStatus(Quest), "The original questgiver did not issue the reward");
    for (size_t index = 0; index != std::size(Colors); ++index)
        Require(player.GetItemCount(Colors[index].Crystal) == before[index] - 7, "The reward did not consume exactly seven of a native color");
    std::cout << "PASS original offer, gathering seven of all four colors, and J.D. Collie reward\n";
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCrystals, false); }
