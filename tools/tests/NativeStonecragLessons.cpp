#define GARRISON_SMOKE_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonSmoke.cpp"
#include "ConditionMgr.h"
#include "GameObject.h"
#include "LootPackets.h"

namespace
{
constexpr uint32 Introduction = 34810, Mineralogy = 34809, Help = 34811, Archaeology = 35632, Teamwork = 35663;
constexpr uint32 Gabby = 80184, Gazmolf = 79201, Trixi = 82658, GoldOMatic = 230882;
constexpr uint32 Soil = 230866, Core = 111874, Antiquity = 111891, Reliquary = 113272, Beacon = 113217;
constexpr uint64 GabbySpawn = 318329, GazmolfSpawn = 318748, TrixiSpawn = 318746;

void LoadStonecrag()
{
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34809,34810,34811,35632,35663)");
    LoadBarrensQuests(query.c_str(), 5);
    auto addon = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=35632");
    Require(bool(addon), "The archaeology beacon addon did not load");
    auto* survey = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(Archaeology));
    survey->LoadQuestTemplateAddon(addon->Fetch());
    survey->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(318329,318748,318746) OR (map=1116 AND id IN(80144,79402,82619))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34809,34810,34811,35632,35663)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34809,34810,34811,35632,35663)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1116 AND id IN(230866,230882,232570)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE quest=34809");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=230866");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(80144,79402,82619)");
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Item IN(111874,113272)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(34809,34810,34811,35632,35663)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 26000000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    if (auto rows = WorldDatabase.Query("SELECT COUNT(*) FROM conditions"); rows && rows->Fetch()[0].GetUInt32())
        sConditionMgr->LoadConditions();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "The original Loose Soil loot did not load");
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() >= 3, "The original ore and reliquary loot did not load");

    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

GameObject& GetStonecragObject(LootPlayer& player, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement, "An original Stonecrag object is missing");
    Move(player, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto* object = player.GetMap()->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1116, entry, spawn));
    Require(object, "An original Stonecrag object did not publish");
    object->Update(3000);
    return *object;
}

void TakeStonecragLoot(LootPlayer& player, ObjectGuid source, Loot& nativeLoot, uint32 itemId)
{
    auto* session = player.GetSession();
    uint32 const before = player.GetItemCount(itemId, false);
    for (Loot* loot : {&nativeLoot, player.GetPersonalLoot(source)})
    {
        if (!loot || !loot->isOpen)
            continue;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, OWNER_PERMISSION);
        for (auto const& item : response.Items)
            if (item.Loot.ItemID == itemId)
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.push_back({loot->GetGUID(), item.LootListID});
                session->HandleAutostoreLootItemOpcode(take);
                session->HandleAutostoreLootItemOpcode(take);
            }
    }
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = source;
    session->HandleLootRelease(release);
    Require(player.GetItemCount(itemId, false) == before + 1, "The original Stonecrag source did not yield one quest item");
}

void LootStonecragEnemy(LootPlayer& player, uint32 entry, uint64 spawn, uint32 item, bool petKill)
{
    Move(player, SpawnPoint(spawn));
    auto* enemy = player.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, entry, spawn));
    Require(enemy, "An original Stonecrag quest creature did not publish");
    auto strike = [&](Unit& attacker)
    {
        uint32 const damage = uint32(std::ceil(enemy->GetHealth(&attacker) * enemy->GetHealthMultiplierForTarget(&attacker))) + 1;
        attacker.DealDamage(enemy, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    };
    if (petKill)
    {
        LootPet pet(player, *player.GetMap());
        pet.m_ControlledByPlayer = true;
        pet.SetPhaseId(player.GetPhases(), false);
        strike(pet);
    }
    else
        strike(player);
    Require(!enemy->IsAlive() && enemy->GetLootRecipient() == &player, "Native combat did not establish the quest loot owner");
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = enemy->GetGUID();
    player.GetSession()->HandleLootUnit(open);
    TakeStonecragLoot(player, enemy->GetGUID(), enemy->loot, item);
}

void CheckStonecrag()
{
    LoadStonecrag();
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    uint8 const race = std::getenv("STONECRAG_HORDE_FIXTURE") ? RACE_ORC : RACE_HUMAN;
    LootPlayer player(KeepSession(field, "Stonecrag lessons"), field, 348100, SpawnPoint(GabbySpawn));
    PrepareVisitor(player, race);
    player.SetLevel(110);
    auto& gabby = FindActor(player, Gabby, GabbySpawn);
    Move(player, SpawnPoint(GazmolfSpawn));
    auto& gazmolf = FindActor(player, Gazmolf, GazmolfSpawn);
    auto& trixi = FindActor(player, Trixi, TrixiSpawn);
    bool const baseline = std::getenv("STONECRAG_ORIGINAL_DATA") != nullptr;
    bool const observeTrixi = std::getenv("STONECRAG_OBSERVE_TRIXI") != nullptr;
    Accept(player, gazmolf, Mineralogy);
    Accept(player, trixi, Help);
    Accept(player, gazmolf, Archaeology);
    Accept(player, gazmolf, Teamwork);
    for (uint32 id : {Mineralogy, Help, Archaeology, Teamwork})
        Require(player.IsActiveQuest(id) == baseline, "An original/repaired Stonecrag offer has the wrong prerequisite state");
    if (baseline && !observeTrixi)
    {
        std::cout << "EXPECTED COUNTERFACTUAL all four Stonecrag lessons could start before Gabby's introduction\n";
        player.GetSession()->SetPlayer(nullptr);
        return;
    }

    Move(player, SpawnPoint(GabbySpawn));
    Accept(player, gabby, Introduction);
    Move(player, SpawnPoint(GazmolfSpawn));
    Reward(player, gazmolf, Introduction);
    Accept(player, gazmolf, Mineralogy);
    Accept(player, trixi, Help);
    Require(player.GetQuestRewardStatus(Introduction) && player.IsActiveQuest(Mineralogy) && player.IsActiveQuest(Help),
        "The original introduction did not open the first two lessons");

    if (observeTrixi)
    {
        for (uint64 spawn = 25147223; spawn <= 25147230; ++spawn)
        {
            auto& looseSoil = GetStonecragObject(player, Soil, spawn);
            player.CastSpell(&looseSoil, 3365, true);
            Tick(player, 200);
            TakeStonecragLoot(player, looseSoil.GetGUID(), looseSoil.loot, Antiquity);
        }
        Move(player, SpawnPoint(TrixiSpawn));
        Reward(player, trixi, Help);
        Require(player.GetQuestRewardStatus(Help) && !player.GetItemCount(Antiquity, false),
            "Trixi did not accept eight original antiquities");
        std::cout << "PASS Trixi consumed the eight real antiquities and recorded the reward; inspect spell diagnostics\n";
        player.GetSession()->SetPlayer(nullptr);
        return;
    }

    uint32 kills = 0;
    for (uint64 spawn : {318656u,318668u,318669u,318670u})
        LootStonecragEnemy(player, 80144, spawn, Core, ++kills % 2 == 0);
    auto rewardOre = [&]()
    {
        auto& machine = GetStonecragObject(player, GoldOMatic, 121161);
        Reward(player, machine, Mineralogy);
        Require(player.GetQuestRewardStatus(Mineralogy) && !player.GetItemCount(Core, false), "Gold-O-Matic did not accept four real cores");
    };
    // Load the same rewarded flag the next login would read. The separate
    // observation above exercises Trixi's original loot and reward spell.
    auto recordTrixiReward = [&]()
    {
        player.SetQuestSlot(player.FindQuestSlot(Help), 0);
        player.RemoveActiveQuest(Help);
        player.SetRewardedQuest(Help);
    };
    if (race == RACE_ORC)
        recordTrixiReward();
    else
        rewardOre();
    Move(player, SpawnPoint(GazmolfSpawn));
    Accept(player, gazmolf, Archaeology);
    Accept(player, gazmolf, Teamwork);
    Require(!player.IsActiveQuest(Archaeology) && !player.IsActiveQuest(Teamwork), "One field reward unlocked the vault lessons early");
    if (race == RACE_ORC)
        rewardOre();
    else
        recordTrixiReward();
    Move(player, SpawnPoint(GazmolfSpawn));
    Accept(player, gazmolf, Archaeology);
    Accept(player, gazmolf, Teamwork);
    Require(player.GetItemCount(Beacon, false) == 1 && player.IsActiveQuest(Archaeology) && player.IsActiveQuest(Teamwork),
        "Gazmolf did not offer both later lessons and the original beacon");

    kills = 0;
    for (uint64 spawn : {318753u,318762u,318764u,318767u,318768u,318775u,318782u,318787u,318789u,318791u})
        LootStonecragEnemy(player, 79402, spawn, Reliquary, ++kills % 2 == 0);
    Move(player, SpawnPoint(GazmolfSpawn));
    Reward(player, gazmolf, Teamwork);
    Require(player.GetQuestRewardStatus(Teamwork) && !player.GetItemCount(Reliquary, false), "Gazmolf did not reward ten real reliquaries");
    std::cout << "PASS Stonecrag admission, original mineralogy and teamwork rewards, and the beacon offer for "
        << (race == RACE_ORC ? "Horde" : "Alliance") << '\n';
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckStonecrag, false); }
