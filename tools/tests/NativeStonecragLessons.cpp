#define GARRISON_SMOKE_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonSmoke.cpp"
#include "ConditionMgr.h"
#include "CreatureTextMgr.h"
#include "GameObject.h"
#include "Item.h"
#include "LootPackets.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_stonecrag_archaeology();

namespace
{
constexpr uint32 Introduction = 34810, Mineralogy = 34809, Help = 34811, Archaeology = 35632, Teamwork = 35663;
constexpr uint32 Gabby = 80184, Gazmolf = 79201, Trixi = 82658, GoldOMatic = 230882;
constexpr uint32 Soil = 230866, Core = 111874, Antiquity = 111891, Reliquary = 113272, Beacon = 113217;
constexpr uint32 GorgeChest = 233036, VaultChest = 233053, ReliquaryLock = 1691;
constexpr uint64 FirstReliquaryChest = 25990330, LastReliquaryChest = 25990344;
constexpr uint32 VaultFocus = 232570, PlaceBeacon = 166074, BeaconCredit = 82500, RelicCredit = 82502;
constexpr uint32 BeaconActor = 82455, RelicActor = 82434;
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
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1116 AND id IN(230866,230882,232570,233036,233053)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE quest=34809");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(230866,233036,233053)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(80144,79402,82619)");
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Item IN(111874,113272)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(34809,34810,34811,35632,35663)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(82416,82434,82455,82462,82463,82465)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(82416,82462,82463,82465)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(166074,166160)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id=166160");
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
    sSpellMgr->LoadSpellTargetPositions();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    if (!std::getenv("STONECRAG_OBSERVE_BEACON"))
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_stonecrag_archaeology();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->LoadSpellScriptNames();
        sScriptDataStore->ValidateSpellScripts();
    }
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 26000000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    if (auto rows = WorldDatabase.Query("SELECT COUNT(*) FROM conditions"); rows && rows->Fetch()[0].GetUInt32())
        sConditionMgr->LoadConditions();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 3, "Stonecrag soil or reliquary loot did not load");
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

void UseBeacon(LootPlayer& player)
{
    Item* item = player.GetItemByEntry(Beacon);
    Require(item && item->IsInWorld(), "The quest beacon is missing from carried inventory");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = PlaceBeacon;
    player.GetSession()->HandleUseItemOpcode(use);
}

void ExpireBeaconCooldown(LootPlayer& player)
{
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(PlaceBeacon));
    player.RemoveSpellCooldown(PlaceBeacon);
    for (auto const* effect : sObjectMgr->GetItemTemplate(Beacon)->Effects)
        if (effect->SpellCategoryID)
            player.RemoveSpellCategoryCooldown(effect->SpellCategoryID);
}

void CheckBeacon(LootPlayer& player, Creature& gazmolf)
{
    UseBeacon(player);
    Tick(player, 3500);
    Require(!player.GetQuestObjectiveData(Archaeology, BeaconCredit) && player.GetSummonList(BeaconActor)->empty(),
        "The real beacon accepted an item use away from the Vault focus");
    GetStonecragObject(player, VaultFocus, 120992);
    UseBeacon(player);
    Tick(player, 3500);
    auto const* beacons = player.GetSummonList(BeaconActor);
    Require(beacons->size() == 1, "The original beacon did not publish for its item owner");
    Require(player.GetQuestObjectiveData(Archaeology, BeaconCredit) == 1, "The real beacon did not record placement at the Vault focus");
    Creature* beacon = player.GetMap()->GetCreature(beacons->front());
    Require(beacon, "The native beacon was missing from the Vault map");
    if (std::getenv("STONECRAG_OBSERVE_BEACON"))
    {
        Require(player.GetQuestObjectiveData(Archaeology, RelicCredit) == 1 && player.GetSummonList(RelicActor)->empty(),
            "The original data did not reproduce instant credit without a relic");
        std::cout << "EXPECTED COUNTERFACTUAL the real beacon gave relic credit without a relic or excavation team\n";
        Move(player, SpawnPoint(GazmolfSpawn));
        return;
    }

    Require(beacon->HasQuestObjectScope() && !beacon->IsQuestObjectExpired() &&
        beacon->ToTempSummon()->GetSummonerGUID() == player.GetGUID() &&
        !player.GetQuestObjectiveData(Archaeology, RelicCredit), "The private beacon conceded the relic before the excavation");
    Require(player.CastSpell(&player, 166160, true) != SPELL_CAST_OK && player.GetSummonList(RelicActor)->empty(),
        "A relic cast outside the team's recovery cue was accepted");
    ExpireBeaconCooldown(player);
    UseBeacon(player);
    Tick(player, 200);
    Require(beacons->size() == 1, "A repeated item packet duplicated the active scene");
    beacon->Update(100);
    Move(player, SpawnPoint(GazmolfSpawn));
    Reward(player, gazmolf, Archaeology);
    Require(!player.GetQuestRewardStatus(Archaeology), "Gazmolf gave the reward before the relic was recovered");
    beacon->Update(100);
    Require(beacon->IsDespawn(), "A departed owner left the first beacon active");
    player.GetMap()->RemoveAllObjectsInRemoveList();
    GetStonecragObject(player, VaultFocus, 120992);
    ExpireBeaconCooldown(player);
    UseBeacon(player);
    Tick(player, 3500);
    Require(beacons->size() == 1, "The beacon did not restart after re-entering the Vault");
    beacon = player.GetMap()->GetCreature(beacons->front());
    Require(beacon && beacon->HasQuestObjectScope(), "The restarted scene lost its quest scope");
    beacon->Update(100);
    for (uint32 entry : {82463u,82465u,82462u,82416u})
    {
        auto const* crew = beacon->GetSummonList(entry);
        Require(crew->size() == 1, "A native away team member failed to publish");
        Creature* member = player.GetMap()->GetCreature(crew->front());
        Require(member && member->ToTempSummon()->GetSummonerGUID() == beacon->GetGUID() &&
            member->GetQuestObjectScope().lock() == beacon->GetQuestObjectScope().lock(),
            "An away team member did not inherit the actual beacon's private quest scope");
    }
    for (uint32 i = 0; i < 338; ++i)
        beacon->Update(100);
    Require(!player.GetQuestObjectiveData(Archaeology, RelicCredit) && player.GetSummonList(RelicActor)->empty(),
        "The relic was published before the team's recovery cue");
    beacon->Update(100);
    Tick(player, 1000);
    Require(player.GetQuestObjectiveData(Archaeology, RelicCredit) == 1 && player.GetSummonList(RelicActor)->size() == 1,
        "The original relic cast did not publish its actor and award credit at the recovery cue");
    Creature const* relic = player.GetMap()->GetCreature(player.GetSummonList(RelicActor)->front());
    Require(relic && relic->GetQuestObjectScope().lock() == beacon->GetQuestObjectScope().lock() &&
        relic->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == 166160, "The relic lost its native provenance or quest owner");
    ExpireBeaconCooldown(player);
    UseBeacon(player);
    Tick(player, 200);
    Require(beacons->size() == 1 && player.GetSummonList(RelicActor)->size() == 1,
        "A completed excavation accepted another beacon use");
    Move(player, SpawnPoint(GazmolfSpawn));
    Reward(player, gazmolf, Archaeology);
    Require(player.GetQuestRewardStatus(Archaeology) && !player.GetItemCount(Beacon, false),
        "Gazmolf did not reward the actual excavation and remove the quest item");
    std::cout << "PASS real beacon, private away team, delayed relic publication, and Gazmolf's reward packet\n";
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

GameObject& GetReliquaryChest(LootPlayer& player, uint64 spawn)
{
    uint32 const entry = spawn < FirstReliquaryChest + 9 ? GorgeChest : VaultChest;
    auto& chest = GetStonecragObject(player, entry, spawn);
    Require(chest.GetGoType() == GAMEOBJECT_TYPE_CHEST && chest.GetGOInfo()->GetLockId() == ReliquaryLock &&
        chest.GetZoneId() == 6755 && (chest.GetAreaId() == 7094 || chest.GetAreaId() == 7267),
        "A restored reliquary did not publish as a locked Stonecrag Gorge or Vault chest");
    return chest;
}

void LootReliquaryChests(LootPlayer& player)
{
    // Visit every published chest. Collect from ten, including both templates.
    for (uint64 spawn = FirstReliquaryChest; spawn <= LastReliquaryChest; ++spawn)
    {
        auto& chest = GetReliquaryChest(player, spawn);
        if (spawn >= FirstReliquaryChest + 5 && spawn < FirstReliquaryChest + 9)
            continue;
        if (player.GetQuestStatus(Teamwork) == QUEST_STATUS_COMPLETE)
            continue;
        player.CastSpell(&chest, 3365, false);
        Tick(player, 4000);
        TakeStonecragLoot(player, chest.GetGUID(), chest.loot, Reliquary);
        Require(player.GetQuestObjectiveData(Teamwork, Reliquary) == player.GetItemCount(Reliquary, false),
            "The native chest loot did not update the Teamwork objective");
    }
    Require(player.GetQuestStatus(Teamwork) == QUEST_STATUS_COMPLETE, "Ten restored chests did not complete Teamwork");
    std::cout << "PASS 15 placed Teamwork chests and both native lock and loot paths\n";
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
    bool const chestRoute = std::getenv("STONECRAG_TEAMWORK_CHESTS") != nullptr;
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
        bool const originalStrike = std::getenv("STONECRAG_ORIGINAL_STRIKE") != nullptr;
        auto const strike = sSpellMgr->GetSpellInfo(161977);
        Require(strike && strike->GetEffect(EFFECT_7)->TriggerSpell == (originalStrike ? 161990 : 161958),
            "The original reward did not load the expected last Strike Broken Scene effect");
        Move(player, SpawnPoint(TrixiSpawn));
        Reward(player, trixi, Help);
        Require(player.GetQuestRewardStatus(Help) && !player.GetItemCount(Antiquity, false),
            "Trixi did not accept eight original antiquities");
        Tick(player, 150);
        auto checkSummon = [&](uint32 entry, uint32 spell, bool present)
        {
            auto const summons = player.GetSummonList(entry);
            Require(summons->size() == (present ? 1 : 0), ("Unexpected reward-scene actor " + std::to_string(entry)).c_str());
            if (present)
            {
                Creature const* actor = field.GetCreature(summons->front());
                Require(actor && actor->ToTempSummon() && actor->ToTempSummon()->GetSummonerGUID() == player.GetGUID() &&
                    actor->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == spell,
                    "The reward actor lost its native summon provenance");
            }
        };
        checkSummon(80280, 161965, true);
        checkSummon(80272, 161964, true);
        checkSummon(80271, 161962, true);
        checkSummon(80269, 161961, true);
        checkSummon(80268, 161960, true);
        checkSummon(80267, 161959, true);
        checkSummon(80214, 161829, true);
        checkSummon(80266, 161958, !originalStrike);
        std::cout << (originalStrike ? "EXPECTED COUNTERFACTUAL Trixi rewards the eight antiquities and publishes seven actors; the orphan reference omits the sixth protester\n"
            : "PASS Trixi rewards eight actual antiquities and the native spell publishes all eight scene actors\n");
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
    CheckBeacon(player, gazmolf);

    if (chestRoute)
        LootReliquaryChests(player);
    else
    {
        kills = 0;
        for (uint64 spawn : {318753u,318762u,318764u,318767u,318768u,318775u,318782u,318787u,318789u,318791u})
            LootStonecragEnemy(player, 79402, spawn, Reliquary, ++kills % 2 == 0);
    }
    Move(player, SpawnPoint(GazmolfSpawn));
    Reward(player, gazmolf, Teamwork);
    Require(player.GetQuestRewardStatus(Teamwork) && !player.GetItemCount(Reliquary, false), "Gazmolf did not reward ten real reliquaries");
    std::cout << "PASS Stonecrag admission, original mineralogy and teamwork rewards, and the beacon offer for "
        << (race == RACE_ORC ? "Horde" : "Alliance") << '\n';
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckStonecrag, false); }
