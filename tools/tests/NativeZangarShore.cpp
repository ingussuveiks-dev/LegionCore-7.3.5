#define GARRISON_SMOKE_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonSmoke.cpp"
#include "ConditionMgr.h"
#include "GameObject.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "LootPackets.h"
#include "NPCPackets.h"
#include "PhaseMgr.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 Doctor = 35146, Weeds = 36273, Research = 36275, Fungus = 36284, Dirgemire = 36285;
constexpr uint32 RescueCredit = 84934, PodlingCredit = 84832, Spores = 115276, Brain = 115277;
constexpr uint64 WalshSpawn = 318370, CaptiveSpawn = 262391, RicardSpawn = 11317709;

void LoadZangar()
{
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(35146,36273,36275,36284,36285)");
    LoadBarrensQuests(query.c_str(), 5);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(318370,262391,11317709,316108) OR (map=1116 AND id IN(84653,84654,84655,84656,84657,84706,84726))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(35146,36273,36275,36284,36285)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(35146,36273,36275,36284,36285)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID BETWEEN 16902 AND 16904");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID BETWEEN 16902 AND 16904");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID BETWEEN 24589 AND 24591");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6755 AND SourceEntry=1) OR (SourceTypeOrReferenceId=15 AND SourceGroup=16904) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(35146,36273,36275,36284,36285))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6755 AND entry=1");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(84633,84653,84654,84655,84656,84657,84649)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1116 AND areaId=7385 AND id IN(234101,234169,234176,234178)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(234101,234169,234176,234178) AND Item IN(115272,115275,115274,115276)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(84653,84654,84655,84656,84657) OR (Entry IN(84706,84726) AND Item=115276) OR (Entry=84649 AND Item=115277)");
    // The alternate giant route uses one real spore drop with a deterministic fixture roll.
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Entry=84706 AND Item=115276");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 12000000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 1100000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 4, "Original research objects did not load");
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 36, "Original podling, fungus and brain loot did not load");

    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

Creature& OriginalActor(LootPlayer& player, Map& field, uint32 entry, uint64 spawn)
{
    Move(player, SpawnPoint(spawn));
    auto* actor = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, entry, spawn));
    Require(actor, "An original Zangar Shore actor did not publish");
    return *actor;
}

void TakeLoot(LootPlayer& player, ObjectGuid source, Loot& nativeLoot, uint32 itemId)
{
    auto* session = player.GetSession();
    bool opened = false;
    for (Loot* loot : {&nativeLoot, player.GetPersonalLoot(source)})
    {
        if (!loot || !loot->isOpen)
            continue;
        opened = true;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, loot == &nativeLoot ? OWNER_PERMISSION : ALL_PERMISSION);
        for (auto const& item : response.Items)
        {
            if (item.Loot.ItemID != itemId)
                continue;
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({loot->GetGUID(), item.LootListID});
            session->HandleAutostoreLootItemOpcode(take);
            uint32 const after = player.GetItemCount(itemId, false);
            session->HandleAutostoreLootItemOpcode(take);
            Require(player.GetItemCount(itemId, false) == after, "A replay awarded additional research loot");
        }
    }
    if (opened)
    {
        WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
        release.Unit = source;
        session->HandleLootRelease(release);
    }
}

GameObject& OpenResearchChest(LootPlayer& player, Map& field, uint32 entry, uint64 spawn, uint32 item)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement, "An original Zangar Shore object is missing");
    Move(player, Position{placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto* object = field.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1116, entry, spawn));
    Require(object, "An original Zangar Shore object did not publish");
    object->Update(3000);
    player.CastSpell(object, 3365, true);
    Tick(player, 1600);
    TakeLoot(player, object->GetGUID(), object->loot, item);
    return *object;
}

void KillInCavern(LootPlayer& player, Map& field, uint32 entry, uint64 spawn, bool withPet, uint32 item = 0)
{
    auto& enemy = OriginalActor(player, field, entry, spawn);
    if (!enemy.IsAlive())
    {
        enemy.Respawn(true, 0);
        enemy.Respawn(false, 0);
    }
    Move(player, enemy.GetPosition());
    auto strike = [&](Unit& attacker)
    {
        auto const damage = uint32(std::ceil(enemy.GetHealth(&attacker) * enemy.GetHealthMultiplierForTarget(&attacker))) + 1;
        attacker.DealDamage(&enemy, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    };
    if (withPet)
    {
        LootPet pet(player, field);
        pet.m_ControlledByPlayer = true;
        pet.SetPhaseId(player.GetPhases(), false);
        strike(pet);
    }
    else
        strike(player);
    Require(!enemy.IsAlive() && enemy.GetLootRecipient() == &player, "Native cavern combat did not establish the loot recipient");
    if (item)
    {
        WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
        open.Unit = enemy.GetGUID();
        player.GetSession()->HandleLootUnit(open);
        TakeLoot(player, enemy.GetGUID(), enemy.loot, item);
    }
    Tick(player, 200);
}

void SelectRescue(LootPlayer& player, Creature& captive)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = captive.GetGUID();
    player.PlayerTalkClass->ClearMenus();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == 16904 && menu.GetItem(0), "The original captive rescue option is unavailable");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = captive.GetGUID();
    select.GossipID = 16904;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    Tick(player, 500);
}

void CheckResearch(LootPlayer& player, Map& field, Creature& ricard, bool fungusFirst)
{
    Require(player.GetQuestStatus(Fungus) == QUEST_STATUS_NONE, "Fungus opened before the rescue");
    Require(!sQuestDataStore->GetQuestTemplate(Doctor)->LogTitle.empty() && !sQuestDataStore->GetQuestTemplate(Weeds)->LogTitle.empty(),
        "The Zangar introduction titles are absent");
    Require(OpenResearchChest(player, field, 234178, 120338, 115272).getLootState() == GO_READY &&
        OpenResearchChest(player, field, 234176, 120354, 115275).getLootState() == GO_READY &&
        OpenResearchChest(player, field, 234169, 120271, 115274).getLootState() == GO_READY &&
        OpenResearchChest(player, field, 234101, 120261, Spores).getLootState() == GO_READY,
        "A research chest was activated before accepting its quest");
    auto& walsh = OriginalActor(player, field, 84632, WalshSpawn);
    Accept(player, walsh, Doctor);
    Accept(player, walsh, Weeds);
    Require(player.GetQuestStatus(Doctor) == QUEST_STATUS_INCOMPLETE && player.GetQuestStatus(Weeds) == QUEST_STATUS_INCOMPLETE,
        "Walsh did not give both original introduction quests");

    auto& captive = OriginalActor(player, field, 84633, CaptiveSpawn);
    player.UpdateZone(6755, 7386);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    Require(player.canSeeOrDetect(&captive), "The original captive phase did not admit the rescue quest");
    SelectRescue(player, captive);
    Require(player.GetQuestStatus(Doctor) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Doctor, RescueCredit) == 1,
        "The original captive gossip did not provide the native rescue credit");
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
    Require(!player.GetPhases().count(4197), "The completed rescue retained the captive's phase");

    auto kills = WorldDatabase.Query("SELECT id,guid FROM creature WHERE map=1116 AND id IN(84653,84654,84655,84656,84657) ORDER BY guid LIMIT 20");
    Require(kills && kills->GetRowCount() == 20, "The original Spiteleaf Podlings were not loaded");
    uint32 count = 0;
    do
    {
        auto row = kills->Fetch();
        KillInCavern(player, field, row[0].GetUInt32(), row[1].GetUInt64(), count++ % 2);
    } while (kills->NextRow());
    Require(player.GetQuestStatus(Weeds) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Weeds, PodlingCredit) == 20,
        "The original player and pet kills did not complete Whacking Weeds");
    Move(player, SpawnPoint(WalshSpawn));
    Reward(player, walsh, Weeds);
    Require(player.GetQuestRewardStatus(Weeds), "Walsh did not accept Whacking Weeds");

    Move(player, SpawnPoint(RicardSpawn));
    Reward(player, ricard, Doctor);
    Require(player.GetQuestRewardStatus(Doctor), "Ricard did not accept The Good Doctor after the rescue");
    Accept(player, ricard, Research);
    Accept(player, ricard, Fungus);
    Require(player.GetQuestStatus(Research) == QUEST_STATUS_INCOMPLETE && player.GetQuestStatus(Fungus) == QUEST_STATUS_INCOMPLETE,
        "Both research quests did not open after the rescue");

    auto collectResearch = [&]
    {
        OpenResearchChest(player, field, 234178, 120338, 115272);
        OpenResearchChest(player, field, 234176, 120354, 115275);
        OpenResearchChest(player, field, 234169, 120271, 115274);
        Require(player.GetQuestStatus(Research) == QUEST_STATUS_COMPLETE && player.HasItemCount(115272, 1, false) &&
            player.HasItemCount(115275, 1, false) && player.HasItemCount(115274, 1, false),
            "The three original research objects did not provide their items");
        Move(player, SpawnPoint(RicardSpawn));
        Reward(player, ricard, Research);
        Require(player.GetQuestRewardStatus(Research), "Ricard did not accept the recovered research equipment");
    };
    auto collectFungus = [&]
    {
        if (fungusFirst)
            KillInCavern(player, field, 84706, 315897, true, Spores);
        for (uint64 spawn : {120261,120262,120263,120273,120286,120328,120332,120336,120337,120341,120344,120346})
        {
            if (player.GetQuestStatus(Fungus) == QUEST_STATUS_COMPLETE)
                break;
            OpenResearchChest(player, field, 234101, spawn, Spores);
        }
        Require(player.GetQuestStatus(Fungus) == QUEST_STATUS_COMPLETE && player.GetItemCount(Spores, false) == 12,
            "The native loot did not provide twelve spores");
        Require(OpenResearchChest(player, field, 234101, 120347, Spores).getLootState() == GO_READY,
            "Another Spore Sac opened after the spore collection was complete");
        Move(player, SpawnPoint(RicardSpawn));
        Reward(player, ricard, Fungus);
        Require(player.GetQuestRewardStatus(Fungus), "Ricard did not accept the spores");
    };

    if (fungusFirst)
        collectFungus();
    else
        collectResearch();
    Accept(player, ricard, Dirgemire);
    Require(player.GetQuestStatus(Dirgemire) == QUEST_STATUS_NONE, "Dirgemire opened before rewarding both research quests");
    if (fungusFirst)
        collectResearch();
    else
        collectFungus();
    Accept(player, ricard, Dirgemire);
    Require(player.GetQuestStatus(Dirgemire) == QUEST_STATUS_INCOMPLETE, "Both rewards did not open Dirgemire");

    for (uint32 attempt = 0; attempt < 4 && !player.HasItemCount(Brain, 1, false); ++attempt)
        KillInCavern(player, field, 84649, 316108, true, Brain);
    Require(player.GetQuestStatus(Dirgemire) == QUEST_STATUS_COMPLETE && player.HasItemCount(Brain, 1, false),
        "Dirgemire's original cave spawn did not provide the brain to the pet owner");
    Move(player, SpawnPoint(RicardSpawn));
    Reward(player, ricard, Dirgemire);
    Require(player.GetQuestRewardStatus(Dirgemire) && !player.HasItemCount(Brain, 1, false), "Ricard did not consume the native Fungal Brain");
    std::cout << "PASS Zangar Shore rescue, twenty podlings, both research quests and Dirgemire for "
              << (fungusFirst ? "Horde with fungus first" : "Alliance with research first") << '\n';
}

void RunRoute(uint8 race)
{
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    LootPlayer player(KeepSession(field, "Zangar researcher"), field, 362751 + race, SpawnPoint(RicardSpawn));
    PrepareVisitor(player, race);
    player.SetLevel(99);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    auto& ricard = OriginalActor(player, field, 84861, RicardSpawn);
    if (std::getenv("ZANGAR_CHEST_BASELINE"))
    {
        auto& journal = OpenResearchChest(player, field, 234178, 120338, 115272);
        auto& sac = OpenResearchChest(player, field, 234101, 120261, Spores);
        Require(journal.getLootState() == GO_ACTIVATED && sac.getLootState() == GO_ACTIVATED &&
            !player.HasItemCount(115272, 1, false) && !player.HasItemCount(Spores, 1, false),
            "The original chests did not reproduce premature empty activation");
        std::cout << "EXPECTED COUNTERFACTUAL original Zangar research chests activated without their quests\n";
        player.GetSession()->SetPlayer(nullptr);
        return;
    }
    Accept(player, ricard, Fungus);
    if (std::getenv("QIANA_RECRUITMENT_BASELINE"))
    {
        Require(sQuestDataStore->GetQuestTemplate(Doctor)->LogTitle.empty() && sQuestDataStore->GetQuestTemplate(Weeds)->LogTitle.empty(),
            "The original titles were not missing");
        Require(player.GetQuestStatus(Fungus) == QUEST_STATUS_INCOMPLETE, "The original fungus quest did not open before the rescue");
        player.SetRewardedQuest(Research);
        Accept(player, ricard, Dirgemire);
        Require(player.GetQuestStatus(Dirgemire) == QUEST_STATUS_INCOMPLETE, "The original Dirgemire quest did not open before both rewards");
        std::cout << "EXPECTED COUNTERFACTUAL missing Zangar introductions and premature fungus and Dirgemire admission\n";
    }
    else
        CheckResearch(player, field, ricard, race == RACE_ORC);
    player.GetSession()->SetPlayer(nullptr);
}

void CheckZangar()
{
    LoadZangar();
    RunRoute(RACE_HUMAN);
    if (!std::getenv("QIANA_RECRUITMENT_BASELINE") && !std::getenv("ZANGAR_CHEST_BASELINE"))
        RunRoute(RACE_ORC);
}
}
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckZangar, false); }
