#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "AreaTriggerData.h"
#include "GameObjectModel.h"
#include "LootPackets.h"
#include "MiscPackets.h"

void AddSC_areatrigger_scripts();

namespace
{
constexpr uint32 Fare = 24731;
constexpr uint32 Scent = 24732;
constexpr uint32 Bait = 24733;
constexpr uint32 Mate = 9683;
constexpr uint32 Meat = 11504;
constexpr uint32 Gland = 11509;

void LoadHunt()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(176502,178052,178053,178054,178055)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=55281");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(24731,24732,24733)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(24731,24732,24733)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=9683 AND Item=11509");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=11460 AND Item=11504");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(24731,24732,24733)");
    LoadBarrensQuests(query.c_str(), 3);
    sObjectMgr->LoadScriptNames();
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
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_areatrigger_scripts();
    sScriptMgr->SwapScriptContext(true);

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 180000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 56000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    Require(loaded.count(Mate), "Ravasaur Pheromone Gland loot did not load");
    loaded.clear();
    LootTemplates_Gameobject.LoadAndCollectLootIds(loaded);
    Require(loaded.count(11460), "Fresh Threshadon Carcass loot did not load");
    for (auto rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE})
        sWorld->setRate(rate, 1000.f);
}

void EnterNest(LootPlayer& player, uint32 nest, bool entered)
{
    WorldPackets::Misc::AreaTrigger packet{WorldPacket(CMSG_AREA_TRIGGER)};
    packet.AreaTriggerID = nest;
    packet.Entered = entered;
    packet.FromClient = true;
    player.GetSession()->HandleAreaTrigger(packet);
}

void MoveToNest(Map& map, LootPlayer& player, uint32 nest)
{
    auto const* trigger = sAreaTriggerStore.LookupEntry(nest);
    Require(trigger && trigger->ContinentID == 1, "The original nest trigger did not load");
    map.LoadGrid(trigger->Pos.X, trigger->Pos.Y);
    Move(player, Position(trigger->Pos.X, trigger->Pos.Y, trigger->Pos.Z));
    Require(player.IsInAreaTriggerRadius(trigger), "The probe did not enter the native nest radius");
}

void TakeItem(LootPlayer& player, ObjectGuid source, uint32 itemId, Loot* common)
{
    Require(player.GetLootGUID() == source, "The source did not open its loot window");
    for (auto* loot : {common, player.GetPersonalLoot(source)})
        if (loot)
        {
            WorldPackets::Loot::LootResponse response;
            loot->BuildLootResponse(response, &player, ALL_PERMISSION);
            for (auto const& item : response.Items)
                if (item.Loot.ItemID == itemId)
                {
                    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                    take.Loot.emplace_back(loot->GetGUID(), item.LootListID);
                    player.GetSession()->HandleAutostoreLootItemOpcode(take);
                    if (player.GetLootGUID() == source)
                        player.GetSession()->DoLootRelease(source);
                    return;
                }
        }
    Require(false, "The expected quest item was missing from the real loot response");
}

struct HuntPet : LootPet
{
    HuntPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
    }
};

void KillAndLoot(LootPlayer& player, Creature& mate, Unit& hitter)
{
    double const damage = std::ceil(double(mate.GetHealth(&hitter)) * mate.GetHealthMultiplierForTarget(&hitter)) + 1;
    Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "Invalid mate damage");
    hitter.DealDamage(&mate, uint32(damage));
    Tick(player, 200);
    Require(!mate.IsAlive(), "The real mate survived the final blow");
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = mate.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    TakeItem(player, mate.GetGUID(), Gland, &mate.loot);
}

void CheckHunt()
{
    LoadHunt();
    bool const baseline = std::getenv("LEGION_LARKORWI_SCENT_BASELINE") != nullptr;
    Map map(1, 0, 0, DIFFICULTY_NONE);
    auto* torwa = Spawn(map, 9619, 176502);
    LootPlayer player(KeepSession(map, "Un'Goro Lar'korwi hunt"), map, 6601920, torwa->GetPosition());
    PrepareVisitor(player, baseline ? RACE_HUMAN : RACE_ORC);
    player.SetLevel(54);

    MoveToNest(map, player, 1726);
    EnterNest(player, 1726, true);
    Require(!player.FindNearestCreature(Mate, 15.f), "An unaccepted hunt disturbed a nest");
    Move(player, torwa->GetPosition());
    Accept(player, *torwa, Scent);
    Require(!player.IsActiveQuest(Scent), "Scent ignored its actual Fare prerequisite");
    Accept(player, *torwa, Fare);
    Require(player.GetQuestStatus(Fare) == QUEST_STATUS_INCOMPLETE, "Torwa did not offer Fare");

    auto const* carcassData = sObjectMgr->GetGOData(55281);
    Require(carcassData && carcassData->id == 166863, "The original fresh carcass was missing");
    map.LoadGrid(carcassData->posX, carcassData->posY);
    auto* carcass = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, 166863, 55281));
    Require(carcass, "The original fresh carcass did not publish");
    carcass->Update(10000);
    Move(player, carcass->GetPosition());
    auto const* lock = sLockStore.LookupEntry(carcass->GetGOInfo()->GetLockId());
    Require(lock && lock->ID == 93, "The original fresh carcass opening lock did not load");
    uint32 opening = 0;
    for (uint32 candidate : {6477, 178964})
        if (auto const* spell = sSpellMgr->GetSpellInfo(candidate))
            if (auto const* effect = spell->GetEffect(EFFECT_0); effect && effect->Effect == SPELL_EFFECT_OPEN_LOCK)
                for (uint8 index = 0; index < 8; ++index)
                    if (lock->Type[index] == LOCK_KEY_SKILL && lock->Index[index] == effect->MiscValue && !lock->Skill[index])
                        opening = candidate;
    Require(opening, "The original fresh carcass opening spell did not match the published lock");
    auto const castResult = player.CastSpell(carcass, opening, false);
    std::cout << "Fresh carcass opening spell " << opening << ", result=" << castResult << '\n';
    Require(castResult == SPELL_CAST_OK, "The native fresh carcass opening cast failed");
    Advance(player, 6000);
    TakeItem(player, carcass->GetGUID(), Meat, &carcass->loot);
    Require(player.GetQuestStatus(Fare) == QUEST_STATUS_COMPLETE && player.GetItemCount(Meat) == 1, "The original carcass did not complete Fare");
    Move(player, torwa->GetPosition());
    Reward(player, *torwa, Fare);
    Require(player.GetQuestRewardStatus(Fare) && !player.HasItemCount(Meat), "Torwa did not consume the fresh carcass item");
    Accept(player, *torwa, Scent);
    Require(player.GetQuestStatus(Scent) == QUEST_STATUS_INCOMPLETE, "Torwa did not offer Scent after Fare");
    EnterNest(player, 1726, true);
    Require(!player.FindNearestCreature(Mate, 15.f), "A distant enter planted a creature");
    MoveToNest(map, player, 1726);
    EnterNest(player, 1726, false);
    Require(!player.FindNearestCreature(Mate, 15.f), "Leaving a nest summoned a mate");
    EnterNest(player, 1726, true);
    auto* mate = player.FindNearestCreature(Mate, 15.f);
    if (baseline)
    {
        Require(!mate && !player.HasItemCount(Gland), "The pre-fix nest failure did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL the actual Fare works, but the active Scent never disturbed the nest\n";
    }
    else
    {
        Require(mate && mate->ToTempSummon() && mate->ToTempSummon()->GetSummonerGUID() == player.GetGUID(), "1726 did not summon the real mate");
        EnterNest(player, 1726, true);
        std::list<Creature*> mates;
        player.GetCreatureListWithEntryInGrid(mates, Mate, 15.f);
        Require(mates.size() == 1 && mates.front() == mate, "Repeated entry created a duplicate living mate");
        KillAndLoot(player, *mate, player);
        Require(player.GetItemCount(Gland) == 1 && player.GetQuestStatus(Scent) == QUEST_STATUS_INCOMPLETE, "One gland completed the quest");

        MoveToNest(map, player, 1740);
        EnterNest(player, 1740, true);
        auto* second = player.FindNearestCreature(Mate, 15.f);
        Require(second && second != mate && second->ToTempSummon(), "A second native nest did not summon a mate");
        HuntPet pet(player, map);
        KillAndLoot(player, *second, pet);
        Require(player.GetItemCount(Gland) == 2 && player.GetQuestStatus(Scent) == QUEST_STATUS_COMPLETE, "The pet's last hit did not produce the second gland");
        Move(player, torwa->GetPosition());
        Reward(player, *torwa, Scent);
        Require(player.GetQuestRewardStatus(Scent) && !player.HasItemCount(Gland), "Torwa did not consume both glands on reward");
        Accept(player, *torwa, Bait);
        Require(player.IsActiveQuest(Bait) && player.GetItemCount(11568) == 1, "Bait did not become available with the actual pouch");
        std::cout << "PASS Fare and Scent rewards, two original nests, player/pet corpse loot and the Bait offer\n";
    }
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHunt, false); }
