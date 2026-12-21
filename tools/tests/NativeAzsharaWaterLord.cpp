#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 HotWater = 14324, Sponge = 49176, SummonLord = 68422, Lord = 36130, Globe = 49174;
constexpr uint32 Stone = 195711, StoneSpawn = 35174;

class WaterLordPet : public LootPet
{
public:
    WaterLordPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        m_ControlledByPlayer = true;
    }
};

void LoadHotWater()
{
    std::string const quests = "(14323,14324,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid=99620");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND guid=35174");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195711");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,36130)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=36130 AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId=13 AND SourceEntry IN(66301,68422)) OR (SourceTypeOrReferenceId=19 AND SourceEntry=14324)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 9);
    LoadMulgoreActors();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
}

void UseSponge(LootPlayer& player, uint32 castCounter)
{
    auto const* item = player.GetItemByEntry(Sponge);
    Require(item, "Ergll must provide the real Engorged Azshari Sea Sponge");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = SummonLord;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, SummonLord, castCounter, SPELL_CAST_TYPE_NORMAL);
    player.GetSession()->HandleUseItemOpcode(use);
    for (uint32 step = 0; step < 20; ++step)
        Tick(player, 250);
}

Creature& CallWaterLord(LootPlayer& player, GameObject& stone, uint32 castCounter)
{
    VisitMulgore(player, stone);
    stone.Update(10000);
    auto ready = [&] { return !player.HasSpellCooldown(SummonLord) && !player.GetGlobalCooldownMgr().HasGlobalCooldown(sSpellMgr->GetSpellInfo(SummonLord)); };
    for (uint32 step = 0; step < 1500 && !ready(); ++step)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        GameTime::UpdateGameTimers();
    }
    Require(ready(), "The item must respect its native cooldown before it can summon another Lord");
    UseSponge(player, castCounter);
    std::list<Creature*> targets;
    stone.GetCreatureListWithEntryInGrid(targets, Lord, 30.0f);
    targets.remove_if([&player](Creature const* target)
        { return !target->IsAlive() || !target->ToTempSummon() || target->ToTempSummon()->GetSummonerGUID() != player.GetGUID(); });
    Require(targets.size() == 1, "The real focus stone and sponge must summon a living Scalding Water Lord");
    return *targets.front();
}

void LootGlobe(LootPlayer& player, Creature& lord, Unit& finisher)
{
    VisitMulgore(player, lord);
    if (&finisher != &player)
        finisher.NearTeleportTo(player.GetPosition());
    auto const damage = uint32(std::ceil(double(lord.GetHealth(&finisher)) * std::max(1.0f, lord.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&lord, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(lord.isDead() && lord.GetLootRecipient() == &player, "A real death must belong to the eligible player or pet owner");
    Tick(player, 200);
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = lord.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    WorldPackets::Loot::LootResponse response;
    lord.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    auto const entry = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& row) { return row.Loot.ItemID == Globe; });
    Require(entry != response.Items.end(), "The native corpse must provide the Globe of Boiling Water");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({lord.loot.GetGUID(), entry->LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(Globe) == 1, "The native loot action must store the globe");
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = lord.GetGUID();
    player.GetSession()->HandleLootRelease(release);
}

void CheckHotWater()
{
    LoadHotWater();
    Map map(1, 391, 0, DIFFICULTY_NONE);
    auto& ergll = *Spawn(map, 35142, 99620);
    auto const* placement = sObjectMgr->GetGOData(StoneSpawn);
    Require(placement && placement->id == Stone, "The real Stone of the Scalding Water Lords must be placed");
    map.LoadGrid(placement->posX, placement->posY);
    auto* stone = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Stone, StoneSpawn));
    Require(stone && stone->GetGOInfo()->spellFocus.spellFocusType == 1633, "The real native spell focus must be loaded");

    LootPlayer player(KeepSession(map, "Scalding Water Lord hunter"), map, 361415, ergll.GetPosition());
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(20);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    player.SetRewardedQuest(14323);
    VisitMulgore(player, ergll);
    Accept(player, ergll, HotWater);
    Require(player.GetQuestStatus(HotWater) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Sponge) == 1, "Ergll must offer the native follow-up after Absorbent");
    UseSponge(player, 1);
    Require(!player.HasSpellCooldown(SummonLord), "The sponge must reject an attempt out of reach of its original focus");

    auto& lord = CallWaterLord(player, *stone, 2);
    LootGlobe(player, lord, player);
    Require(player.GetQuestStatus(HotWater) == QUEST_STATUS_COMPLETE, "The globe and the original sponge must complete the quest");
    Abandon(player, HotWater);
    Require(!player.GetItemCount(Globe) && !player.GetItemCount(Sponge), "Abandonment must remove both the globe and the sponge");

    VisitMulgore(player, ergll);
    Accept(player, ergll, HotWater);
    auto& retry = CallWaterLord(player, *stone, 3);
    WaterLordPet pet(player, map);
    LootGlobe(player, retry, pet);
    VisitMulgore(player, ergll);
    Reward(player, ergll, HotWater);
    Require(player.GetQuestRewardStatus(HotWater) && !player.GetItemCount(Globe) && !player.GetItemCount(Sponge),
        "Ergll must accept the actual owner loot and consume the globe and sponge");
    std::cout << "PASS Full of Hot Water native focus, summon, player and pet loot, abandonment and Ergll reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHotWater, false); }
