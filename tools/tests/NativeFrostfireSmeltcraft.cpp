#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "GameObjectModel.h"
#include "Garrison.h"
#include "GarrisonMgr.h"
#include "LootPackets.h"
#include "QuestPackets.h"
#include "ScenePackets.h"
#include "ScriptsData.h"

void AddSC_frostfire_smeltcraft();

struct SmeltcraftScenes
{
    using Type = std::unordered_map<uint32, uint32> Player::*;
    friend Type Access(SmeltcraftScenes);
};
template struct FixtureAccess<SmeltcraftScenes, &Player::m_sceneInstanceID>;

namespace
{
constexpr uint32 Frostfire = 1116;
constexpr uint32 Zone = 6720;
constexpr uint32 Smeltcraft = 33838;
constexpr uint32 BloodOath = 34729;
constexpr uint32 Pick = 108736;
constexpr uint32 Ore = 108492;
constexpr uint32 Deposit = 226872;
constexpr uint32 MineFomicOre = 155079;
constexpr uint32 DestroyObject = 153274;
constexpr uint32 Scene = 444;
constexpr uint32 SceneAura = 154640;
constexpr uint32 FollowerId = 179;
constexpr uint64 ForgeSpawn = 25310210;
constexpr uint64 CampSpawn = 25310211;
Position const Forge{6663.819336f, 3528.833252f, 119.978325f, 4.188790f};
Position const Camp{6654.347168f, 3551.262207f, 122.789429f, 2.482120f};

void LoadSmeltcraft(std::string const& migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(33838,34729)");
    ShadowWorldTable("quest_template_addon", "ID IN(33838,34729)");
    ShadowWorldTable("quest_objectives", "QuestID IN(33838,34729)");
    ShadowWorldTable("creature", "map=1116 AND id IN(74977,76452)");
    ShadowWorldTable("creature_template", "entry IN(74977,76452)");
    ShadowWorldTable("creature_queststarter", "quest IN(33838,34729)");
    ShadowWorldTable("creature_questender", "quest IN(33838,34729)");
    ShadowWorldTable("creature_template_addon", "entry IN(74977,76452)");
    ShadowWorldTable("gameobject", "map=1116 AND id=226872");
    ShadowWorldTable("gameobject_template", "entry=226872");
    ShadowWorldTable("gameobject_loot_template", "Entry=51463");
    ShadowWorldTable("conditions", "SourceTypeOrReferenceId=4 AND SourceGroup=51463");
    ShadowWorldTable("spell_script_names", "spell_id IN(155079,153274)");
    ShadowWorldTable("spell_scene", "MiscValue=444");
    ShadowWorldTable("spell_scene_event", "MiscValue=444");
    // The local fixture contains only these quest and object templates. The
    // follower under test uses the real DB2 abilities and character sequence.
    ShadowWorldTable("mission_quest_link", "QuestID IN(33838,34729)");
    ShadowWorldTable("garrison_plot_finalize_info", "FALSE");
    ShadowWorldTable("garrison_building_gameobject", "id=226872");
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "NativeFrostfireSmeltcraft.inc"
        , 2);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, CampSpawn + 1);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 130000);
    if (!migration.empty() || WorldDatabase.Query("SELECT 1 FROM creature LIMIT 1"))
        sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    auto const lootRows = (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    Require(lootRows == uint32(!migration.empty()), "The original Fomic Ore loot state changed");
    if (!migration.empty())
        sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellScene();
    if (!migration.empty())
    {
        sGarrisonMgr.Initialize();
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_frostfire_smeltcraft();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
    LoadGameObjectModelList(sWorld->GetDataPath());
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Frostfire,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Frostfire,{}}});
}

void Move(LootPlayer& player, Position const& position)
{
    Map* map = player.GetMap();
    map->LoadGrid(position.GetPositionX(), position.GetPositionY());
    map->PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
    player.UpdateZone(Zone, map->GetAreaId(position.GetPositionX(), position.GetPositionY(), position.GetPositionZ()));
}

GameObject* FindNode(LootPlayer& player, uint64 guid)
{
    auto const* placement = sObjectMgr->GetGOData(guid);
    Require(placement && placement->id == Deposit && placement->mapid == Frostfire, "An original Fomic Ore deposit is missing");
    Move(player, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto* node = player.GetMap()->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Frostfire, Deposit, guid));
    if (node)
        node->Update(5000);
    return node;
}

bool ApproachNode(LootPlayer& player, GameObject const& node)
{
    for (float distance : {1.5f, 2.5f, 3.5f})
        for (unsigned direction = 0; direction < 12; ++direction)
        {
            float const angle = float(direction) * float(M_PI) / 6.f;
            float const x = node.GetPositionX() + std::cos(angle) * distance;
            float const y = node.GetPositionY() + std::sin(angle) * distance;
            float const z = player.GetHeight(x, y, node.GetPositionZ() + 2.5f);
            if (std::abs(z - node.GetPositionZ()) > 2.5f)
                continue;
            Move(player, {x, y, z, angle + float(M_PI)});
            if (node.IsWithinDistInMap(&player, node.GetInteractionDistance()) && player.IsWithinLOSInMap(&node))
                return true;
        }
    return false;
}

void Accept(Player& player, Creature const& giver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = giver.GetGUID();
    accept.QuestID = quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
}

void Reward(LootPlayer& player, Creature const& giver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = giver.GetGUID();
    reward.QuestID = quest;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Advance(player, 200);
}

void Mine(LootPlayer& player, GameObject& source, uint32 spell)
{
    uint32 const before = player.GetItemCount(Ore);
    auto const initialState = source.getLootState();
    auto const cast = player.CastSpell(&source, spell, false);
    if (cast != SPELL_CAST_OK)
        throw std::runtime_error("Mining cast failed at deposit " + std::to_string(source.GetDBTableGUIDLow()) +
            " with result " + std::to_string(cast) + " after collecting " + std::to_string(before) + " ore");
    for (unsigned tick = 0; tick < 60 && player.GetLootGUID() != source.GetGUID(); ++tick)
        Advance(player, 100);
    auto* loot = source.IsPersonal() ? player.GetPersonalLoot(source.GetGUID()) : &source.loot;
    if (player.GetLootGUID() != source.GetGUID() || !loot || loot->GetLootOwner() != &player)
        throw std::runtime_error("The real mining hit did not open eligible deposit loot for " +
            std::to_string(source.GetDBTableGUIDLow()) + " with spell " + std::to_string(spell) +
            ", loot state " + std::to_string(initialState) + " -> " + std::to_string(source.getLootState()) +
            ", opened=" + std::to_string(player.GetLootGUID() == source.GetGUID()) +
            ", loot ID=" + std::to_string(source.GetGOInfo()->GetLootId()));
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, OWNER_PERMISSION);
    if (response.Items.size() != 1 || response.Items.front().Loot.ItemID != Ore || response.Items.front().Quantity != 1)
        throw std::runtime_error("Expected one Fomic Ore at deposit " + std::to_string(source.GetDBTableGUIDLow()) +
            " with spell " + std::to_string(spell) + ", got " + std::to_string(response.Items.size()) +
            " items; personal=" + std::to_string(source.IsPersonal()) + ", quest items=" + std::to_string(loot->quest_items.size()));
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(Ore) == before + 1, "The ordinary loot packet failed to store the Fomic Ore");
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(release);
}

void CheckSmeltcraft()
{
    auto const migration = sConfigMgr->GetStringDefault("FrostfireSmeltcraft.Migration", "");
    LoadSmeltcraft(migration);
    Map map(Frostfire, 300, 0, DIFFICULTY_NONE);
    map.LoadGrid(Forge.GetPositionX(), Forge.GetPositionY());
    map.LoadGrid(Camp.GetPositionX(), Camp.GetPositionY());
    LootPlayer player(KeepSession(map, "Fomic ore miner"), map, 33838, Forge);
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(90);
    auto* initiate = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Frostfire, 74977, ForgeSpawn));
    auto* weaponsmith = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Frostfire, 76452, CampSpawn));
    if (migration.empty())
    {
        Require(!initiate && !weaponsmith && !LootTemplates_Gameobject.GetLootFor(51463) && FindNode(player, 124907),
            "The absent actors and empty loot on real deposits did not reproduce");
        std::cout << "BASELINE existing Fomic Ore deposits had no loot and neither Na'Shra actor was placed\n";
        return;
    }
    Require(initiate && weaponsmith && player.canSeeOrDetect(initiate) && !player.canSeeOrDetect(weaponsmith),
        "The native forge must show only Initiate Na'Shra before Smeltcraft");
    LootPlayer visitor(KeepSession(map, "Fomic ore visitor"), map, 34729, Forge);
    PrepareVisitor(visitor, RACE_HUMAN);
    visitor.SetLevel(90);
    Require(!visitor.canSeeOrDetect(initiate) && !visitor.canSeeOrDetect(weaponsmith),
        "The Horde quest actors became visible to an Alliance visitor");
    Accept(visitor, *initiate, Smeltcraft);
    Require(visitor.GetQuestStatus(Smeltcraft) == QUEST_STATUS_NONE, "An Alliance visitor accepted the Horde quest");
    Require(std::abs(initiate->GetHeight(Forge.GetPositionX(), Forge.GetPositionY(), Forge.GetPositionZ() + 1.f) - Forge.GetPositionZ()) < 2.f &&
        std::abs(weaponsmith->GetHeight(Camp.GetPositionX(), Camp.GetPositionY(), Camp.GetPositionZ() + 1.f) - Camp.GetPositionZ()) < 2.f,
        "The original scene positions did not resolve to the intended map floor");
    auto* node = FindNode(player, 124907);
    Require(node && !player.canSeeOrDetect(node) && player.CastSpell(node, MineFomicOre, false) != SPELL_CAST_OK,
        "The original mining deed was usable before picking up Smeltcraft");

    Move(player, Forge);
    Accept(player, *initiate, Smeltcraft);
    Require(player.GetQuestStatus(Smeltcraft) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Pick, 1, false),
        "The real quest giver did not provide the original carried mining pick");
    node = FindNode(player, 124907);
    Require(player.canSeeOrDetect(node) && ApproachNode(player, *node), "The deposit did not become accessible with the quest and pick");
    node->Use(&player);
    Require(!player.GetLootGUID() && !player.GetItemCount(Ore), "Direct object use skipped the mining spell");
    Require(player.CastSpell(node, DestroyObject, false) == SPELL_CAST_OK, "The retained self-targeted spell did not cast");
    Advance(player, 2500);
    Require(!player.GetLootGUID() && !player.GetItemCount(Ore), "The self-targeted Destroy Object spell provided Fomic Ore");
    Mine(player, *node, MineFomicOre);
    auto* interrupted = FindNode(player, 124927);
    Require(interrupted && ApproachNode(player, *interrupted), "The retry deposit could not be reached");
    auto const attempt = player.GetQuestCancellationReceipt(Smeltcraft);
    Require(attempt && player.CastSpell(interrupted, MineFomicOre, false) == SPELL_CAST_OK && !player.GetLootGUID(),
        "The delayed mining cast did not start before abandoning the quest");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(Smeltcraft);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(player.GetQuestStatus(Smeltcraft) == QUEST_STATUS_NONE && !player.GetItemCount(Ore) && !player.GetItemCount(Pick) &&
        attempt->load(std::memory_order_acquire),
        "Native abandonment did not clear the quest ore and pick");
    Advance(player, 6000);
    Require(!player.GetLootGUID() && !player.GetItemCount(Ore), "A cast from the abandoned attempt opened the deposit");
    Move(player, Forge);
    Accept(player, *initiate, Smeltcraft);
    auto rows = WorldDatabase.Query("SELECT guid FROM gameobject WHERE map=1116 AND id=226872 AND guid<>124907 ORDER BY guid");
    uint32 count = 0;
    Require(bool(rows), "The Fomic Ore route had no live deposits");
    do
    {
        node = FindNode(player, rows->Fetch()[0].GetUInt64());
        Require(node && player.canSeeOrDetect(node), "A placed Fomic Ore deposit was invisible with its pick and quest");
        if (!ApproachNode(player, *node))
        {
            std::cout << "DATA no nearby floor with line of sight at Fomic Ore deposit " << node->GetDBTableGUIDLow() << '\n';
            continue;
        }
        Mine(player, *node, MineFomicOre);
        ++count;
    } while (count < 20 && rows->NextRow());
    Require(count == 20 && player.GetQuestStatus(Smeltcraft) == QUEST_STATUS_COMPLETE && player.GetItemCount(Ore) == 20,
        "Twenty original Fomic Ore deposits did not complete Smeltcraft");

    Move(player, Forge);
    Reward(player, *initiate, Smeltcraft);
    auto const& sceneInstances = player.*Access(SmeltcraftScenes{});
    auto scene = std::find_if(sceneInstances.begin(), sceneInstances.end(), [](auto const& entry) { return entry.second == Scene; });
    Require(player.GetQuestRewardStatus(Smeltcraft) && !player.GetItemCount(Ore) && !player.GetItemCount(Pick) &&
        player.HasAura(SceneAura) && scene != sceneInstances.end() && !player.canSeeOrDetect(weaponsmith),
        "Smeltcraft did not consume both quest items or present the original forging scene first");
    WorldPackets::Scene::SceneInstance terminal{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
    terminal.SceneInstanceID = scene->first;
    player.GetSession()->HandleScenePlaybackComplete(terminal);
    player.GetSession()->HandleScenePlaybackComplete(terminal);
    Advance(player, 250);

    Move(player, Camp);
    Require(player.canSeeOrDetect(weaponsmith) && !player.canSeeOrDetect(initiate),
        "The real scene handoff did not reveal the weaponsmith at the camp");
    Accept(player, *weaponsmith, BloodOath);
    Require(player.GetQuestStatus(BloodOath) == QUEST_STATUS_COMPLETE, "The actual follow-up quest was not offered after the scene");
    Reward(player, *weaponsmith, BloodOath);
    Reward(player, *weaponsmith, BloodOath);
    auto const& followers = player.GetGarrison()->GetFollowers(GARRISON_TYPE_GARRISON);
    Require(player.GetQuestRewardStatus(BloodOath) && std::count_if(followers.begin(), followers.end(), [](auto const& entry)
    {
        return entry.second.PacketInfo.GarrFollowerID == FollowerId;
    }) == 1, "The ordinary Blood Oath reward did not recruit Weaponsmith Na'Shra once");
    std::cout << "PASS Horde actors and Alliance exclusion, native mining and cancellation, twenty deposits, scene handoff and one follower 179\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSmeltcraft, false); }
