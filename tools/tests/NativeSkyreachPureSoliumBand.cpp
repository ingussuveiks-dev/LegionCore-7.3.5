#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "GroupMgr.h"
#include <fstream>

void AddSC_boss_high_sage_viryx();

namespace
{
constexpr uint32 Draenor = 1116, SkyreachMap = 1209;
constexpr uint32 Call = 35988, Spires = 36157, Task = 35989, Band = 114780;
constexpr uint32 Khadgar = 83823, Viryx = 76266;
constexpr uint64 KhadgarSpawn = 14620011, ViryxSpawn = 256816;
constexpr uint32 PlayerBase = 361570;

void LoadSkyreachBand(char const* update)
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(35988,35989,36157,39018)");
    LoadBarrensQuests(sql.c_str(), 4);
    auto addons = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(35988,35989,36157,39018)");
    Require(addons && addons->GetRowCount() == 4, "Missing original ring quest add-ons");
    do
    {
        auto* fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(fields);
        if (auto* next = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(quest->NextQuestID)))
            next->prevQuests.push_back(int32(quest->GetQuestId()));
    } while (addons->NextRow());
    const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(Spires))->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(14620011,256816)");
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,spawntimesecs) "
        "SELECT 14620011,83823,1116,6662,7157,3168,754,81.32,3.8,120 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620011)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(36157,35989)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(36157,35989)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=1209");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters WHERE entry BETWEEN 1698 AND 1701");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE personal_loot_template SELECT * FROM legion_world.personal_loot_template WHERE entry=76266");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=76266");
    auto privateLoot = WorldDatabase.Query("SHOW CREATE TABLE creature_loot_template");
    Require(privateLoot && privateLoot->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Band migration must use a temporary loot table");
    if (update)
    {
        std::ifstream input(update);
        Require(bool(input), "The staged Pure Solium Band migration is missing");
        std::string statement((std::istreambuf_iterator<char>(input)), {});
        WorldDatabase.DirectExecute(statement.c_str());
        WorldDatabase.DirectExecute(statement.c_str());
    }
    auto receipt = WorldDatabase.Query("SELECT Chance FROM creature_loot_template WHERE Entry=76266 AND Item=114780 "
        "AND Currency=0 AND Reference=0 AND QuestRequired=1 AND LootMode=7 AND GroupId=0 AND MinCount=1 AND MaxCount=1");
    Require(receipt && receipt->GetRowCount() == 1 && std::abs(receipt->Fetch()[0].GetFloat() - (update ? 100.f : 1.315f)) < .0001f,
        "Unexpected native Corpse-to-Band loot row");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_skyreach();
    AddSC_boss_high_sage_viryx();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadInstanceTemplate();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAreaTriggerDataStore->LoadAreaTriggerTeleports();
    sLFGMgr->LoadLFGDungeons(true);
    sObjectMgr->LoadInstanceEncounters();
    sObjectMgr->LoadPersonalLootTemplate();
    LootIdSet loot;
    LootTemplates_Creature.LoadAndCollectLootIds(loot);

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 14620100);
    ObjectAccessor::SetGuidSize(HighGuid::Player, PlayerBase + 100);
    HashMapHolder<Pet>::SetSize(100);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(361570000);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{Draenor, {}}, {SkyreachMap, {}}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

bool TakeBand(LootPlayer& player, Creature& boss, bool fullBags = false)
{
    auto const prior = player.GetItemCount(Band);
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = boss.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    if (player.GetLootGUID() != boss.GetGUID())
        return false;
    bool available = false;
    for (auto* loot : {&boss.loot, player.GetPersonalLoot(boss.GetGUID())})
    {
        if (!loot)
            continue;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, ALL_PERMISSION);
        auto const slot = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& item) { return item.Loot.ItemID == Band; });
        if (slot == response.Items.end())
            continue;
        available = true;
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
        if (fullBags)
        {
            FillCoinBags(player);
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            Require(player.GetItemCount(Band) == 0 && player.GetQuestStatus(Spires) == QUEST_STATUS_INCOMPLETE,
                "A full backpack must leave the genuine quest item available");
            player.DestroyItemCount(25, player.GetItemCount(25), true);
        }
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        break;
    }
    if (player.GetLootGUID() == boss.GetGUID())
        player.GetSession()->DoLootRelease(boss.GetGUID());
    Require(player.GetItemCount(Band) == prior + unsigned(available), "Ordinary corpse loot did not store the ring once");
    return available;
}

void CheckSkyreachBand(Map& talador, Creature& khadgar, Difficulty difficulty, uint8 race, bool fixed)
{
    auto const instanceId = 3615700 + unsigned(difficulty);
    auto const playerId = PlayerBase + 10 * unsigned(difficulty);
    MapInstanced host(SkyreachMap, 320);
    InstanceMap city(SkyreachMap, 320, instanceId, difficulty, &host);
    auto* save = sInstanceSaveMgr->AddInstanceSave(SkyreachMap, instanceId, difficulty, 0, {}, 0, true, true);
    Require(save, "Missing actual private Skyreach instance save");
    city.CreateInstanceData(save);
    auto const* placement = sObjectMgr->GetCreatureData(ViryxSpawn);
    Require(placement, "Missing the original High Sage Viryx placement");
    LootPlayer traveler(KeepSession(talador, "Pure Solium Band recipient"), talador, playerId + 1, khadgar.GetPosition());
    LootPlayer partner(KeepSession(talador, "Pure Solium Band group member"), talador, playerId + 2, khadgar.GetPosition());
    LootPlayer visitor(KeepSession(talador, "Skyreach visitor without Spires"), talador, playerId + 3, khadgar.GetPosition());
    Group party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(instanceId, 0);
    sGroupMgr->AddGroup(&party);
    struct Detach
    {
        std::array<LootPlayer*, 3> Players;
        Difficulty Mode;
        Group& Party;
        ~Detach()
        {
            for (auto* player : Players)
            {
                player->UnbindInstance(SkyreachMap, Mode);
                player->SetGroup(nullptr, 0);
                if (player->GetMapRef().isValid())
                    player->GetMapRef().unlink();
                player->GetSession()->SetPlayer(nullptr);
            }
            sGroupMgr->RemoveGroup(&Party);
        }
    } detach{{&traveler, &partner, &visitor}, difficulty, party};
    for (auto* player : detach.Players)
    {
        PrepareVisitor(*player, race);
        player->SetLevel(difficulty == DIFFICULTY_NORMAL ? 98 : 100);
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        Accept(*player, khadgar, Spires);
        Require(!player->IsActiveQuest(Spires), "Spires should require the original Khadgar introduction");
        if (player != &visitor)
        {
            player->SetRewardedQuest(Call);
            Accept(*player, khadgar, Spires);
            Require(player->GetQuestStatus(Spires) == QUEST_STATUS_INCOMPLETE, "Khadgar did not start the genuine Skyreach collection quest");
        }
        Visit(*player, city, Location(*placement));
        if (difficulty == DIFFICULTY_HEROIC)
        {
            player->SetGroup(&party, 0);
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        }
    }
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 100.f);
    auto* boss = traveler.FindNearestCreature(Viryx, 7.f);
    Require(boss && boss->GetDBTableGUIDLow() == ViryxSpawn && boss->IsAlive(), "The real Skyreach boss is missing");
    boss->SetLootRecipient(&traveler);
    boss->LowerPlayerDamageReq(boss->GetHealth());
    Require(boss->GetLootRecipient() == &traveler, "The native loot owner is missing from the fixture's object registry");
    if (difficulty == DIFFICULTY_HEROIC)
    {
        LootPet pet(traveler, city);
        pet.*Access(CoinPetOwner{}) = true;
        Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &traveler, "The native pet owner is missing");
        pet.Kill(boss, false);
    }
    else
        traveler.Kill(boss, false);
    Tick(traveler, 150);
    Require(!boss->IsAlive() && traveler.GetQuestStatus(Spires) == QUEST_STATUS_INCOMPLETE && !traveler.HasItemCount(Band),
        "Native Viryx death must leave the quest dependent on real corpse looting");
    bool const available = TakeBand(traveler, *boss, fixed);
    if (!fixed)
    {
        std::cout << "EXPECTED COUNTERFACTUAL original 1.315% Viryx loot roll, band present=" << available << '\n';
        return;
    }
    Require(available, "The eligible corpse recipient did not get the guaranteed band");
    Require(!TakeBand(visitor, *boss), "The band was available to a visitor without Spires");
    if (difficulty == DIFFICULTY_HEROIC)
        Require(TakeBand(partner, *boss), "The eligible grouped recipient did not get their own quest band after a pet kill");
    Visit(traveler, talador, khadgar.GetPosition());
    Reward(traveler, khadgar, Spires);
    Require(traveler.GetQuestRewardStatus(Spires) && !traveler.HasItemCount(Band), "Khadgar did not consume the real band at turn-in");
    Accept(traveler, khadgar, Task);
    Require(traveler.IsActiveQuest(Task) && sQuestDataStore->GetQuestTemplate(Task)->PackageID == 607, "The original next ring reward offer did not open");
    std::cout << "PASS 36157 native Viryx corpse looting and Khadgar reward, difficulty=" << unsigned(difficulty) << '\n';
}

void CheckAll()
{
    auto* update = std::getenv("LEGION_SKYREACH_SOLIUM_UPDATE");
    LoadSkyreachBand(update);
    auto const* placement = sObjectMgr->GetCreatureData(KhadgarSpawn);
    Require(placement, "Missing local restored Khadgar");
    Map talador(Draenor, 320, 0, DIFFICULTY_NONE);
    talador.LoadGrid(placement->posX, placement->posY);
    auto* khadgar = talador.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Draenor, Khadgar, KhadgarSpawn));
    Require(khadgar, "The local restored Khadgar did not publish");
    CheckSkyreachBand(talador, *khadgar, DIFFICULTY_NORMAL, RACE_HUMAN, update);
    if (update)
        CheckSkyreachBand(talador, *khadgar, DIFFICULTY_HEROIC, RACE_ORC, true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAll, false); }
