#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "LootPackets.h"

namespace
{
constexpr uint32 MapId = 1116, Shards = 33066, Portents = 33112, Heart = 33168, Forge = 33114;

void LoadGulvar()
{
    LoadBarrensQuests(
#include "NativeGulvarSoulShards.inc"
        , 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(307784,307786,307871,307917,400829,400831)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(33066,33168,33114)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(33066,33168,33114)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(72647,72674,72677,77488) AND Item IN(106986,109186,109187,109205)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400832);
    HashMapHolder<Pet>::SetSize(10000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 4, "The original Gul'var quest loot rows did not load");
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature& Actor(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry && spawn->mapid == map.GetId(), "An original Gul'var placement is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(actor && actor->IsAlive(), "The original Gul'var actor failed to load");
    return *actor;
}

void LootQuestItem(LootPlayer& player, Creature& enemy, uint32 item, bool petKill, bool expected = true)
{
    Move(player, enemy.GetPosition());
    for (uint8 attempt = 0; attempt < 8 && !player.HasItemCount(item, 1, false); ++attempt)
    {
        if (!enemy.IsAlive())
        {
            enemy.RemoveCorpse(false);
            enemy.Respawn(false);
        }
        Require(enemy.IsAlive(), "The original enemy could not respawn");
        enemy.LowerPlayerDamageReq(uint32(enemy.GetMaxHealth()));
        enemy.SetLootRecipient(&player);
        if (petKill)
        {
            LootPet pet(player, *enemy.GetMap());
            pet.Kill(&enemy, false);
        }
        else
            player.Kill(&enemy, false);
        Require(enemy.getDeathState() == CORPSE, "The quest source did not leave its native corpse");

        WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
        open.Unit = enemy.GetGUID();
        player.GetSession()->HandleLootUnit(open);
        WorldPackets::Loot::LootResponse response;
        enemy.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
        for (auto const& slot : response.Items)
            if (slot.Loot.ItemID == item)
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.push_back({enemy.loot.GetGUID(), slot.LootListID});
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                break;
            }

        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = enemy.GetGUID();
        player.GetSession()->HandleLootRelease(close);
        player.RemoveLoot(enemy.GetGUID());
        if (!expected)
            break;
    }
    Require(player.HasItemCount(item, 1, false) == expected, "The native quest loot did not respect acquisition eligibility");
}

void CheckGulvar()
{
    LoadGulvar();
    Map map(MapId, 421, 0, DIFFICULTY_NONE);
    if (sConfigMgr->GetBoolDefault("NativeGulvarSoulShards.Baseline", false))
    {
        Require(!sObjectMgr->GetCreatureData(400831) && sQuestDataStore->GetQuestTemplate(Heart)->prevQuests.empty(),
            "The original absence of the projection or prerequisite was not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: Khadgar's original turn-in projection is missing and Heart on Fire has no predecessor\n";
        return;
    }

    auto& khadgar = Actor(map, 77184, 400829);
    auto& projection = Actor(map, 77417, 400831);
    auto const& site = projection.GetPosition();
    float const floor = map.GetHeight(site.GetPositionX(), site.GetPositionY(), site.GetPositionZ() + 4.0f, true, 30.0f);
    if (std::abs(floor - site.GetPositionZ()) > 1.0f)
        std::cerr << "Native Khadgar projection floor=" << floor << '\n';
    Require(std::abs(floor - site.GetPositionZ()) < 1.0f, "The projection is not at usable Gul'var terrain");

    LootPlayer player(KeepSession(map, "Gul'var soul shard visitor"), map, 8311, khadgar.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(94);
    Accept(player, khadgar, Shards);
    Require(player.GetQuestStatus(Shards) == QUEST_STATUS_NONE, "Khadgar skipped Ominous Portents");
    auto& hagra = Actor(map, 72677, 307786);
    LootQuestItem(player, hagra, 109186, false, false);
    Move(player, khadgar.GetPosition());
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Portents);
    Accept(player, khadgar, Shards);
    Require(player.GetQuestStatus(Shards) == QUEST_STATUS_INCOMPLETE, "Khadgar did not offer Soul Shards of Summoning");
    Move(player, projection.GetPosition());
    Accept(player, projection, Heart);
    Require(player.GetQuestStatus(Heart) == QUEST_STATUS_NONE, "The projection offered Heart on Fire before the shards");

    LootQuestItem(player, hagra, 109186, false);
    LootQuestItem(player, Actor(map, 72674, 307784), 109187, true);
    Require(player.GetQuestStatus(Shards) == QUEST_STATUS_INCOMPLETE, "Two shards completed the three-source quest");
    LootQuestItem(player, Actor(map, 72647, 307917), 106986, false);
    Require(player.GetQuestStatus(Shards) == QUEST_STATUS_COMPLETE, "The three genuine shards did not complete their quest");
    Move(player, projection.GetPosition());
    Reward(player, projection, Shards);
    Accept(player, projection, Heart);
    Require(player.GetQuestRewardStatus(Shards) && player.GetQuestStatus(Heart) == QUEST_STATUS_INCOMPLETE,
        "The original projection did not reward the shards and open Heart on Fire");
    Accept(player, projection, Forge);
    Require(player.GetQuestStatus(Forge) == QUEST_STATUS_NONE, "The projection offered the forge before the heart");

    LootQuestItem(player, Actor(map, 77488, 307871), 109205, true);
    Require(player.GetQuestStatus(Heart) == QUEST_STATUS_COMPLETE, "Krosnis's actual loot did not complete Heart on Fire");
    Move(player, projection.GetPosition());
    Reward(player, projection, Heart);
    Accept(player, projection, Forge);
    Require(player.GetQuestRewardStatus(Heart) && player.GetQuestStatus(Forge) == QUEST_STATUS_INCOMPLETE,
        "The original projection did not reward the heart and open Forging the Soul Trap");
    std::cout << "PASS native Gul'var sources, player and pet loot, both original projection rewards, and the next quest gate\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckGulvar);
}
