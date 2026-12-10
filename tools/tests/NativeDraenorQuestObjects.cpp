#define main LegionBonusObjectiveMain
#include "NativeLegionBonusObjectiveResources.cpp"
#undef main

#include "QuestPackets.h"
#include "ConditionMgr.h"
#include "LootPackets.h"
#include "SpellPackets.h"

namespace
{
constexpr uint32 Draenor = 1116, DefilingCrystal = 228051, OgreResearch = 231806;

struct Route
{
    uint8 Race, Level;
    uint32 Quest, Previous, Other, Objective, Area, Lock, Count;
    ObjectGuid::LowType Receiver, OfferObject = 0;
};

constexpr Route AllianceCrystals{RACE_HUMAN, 94, 33969, 34452, 33972, DefilingCrystal, 6918, 99, 5, 378822};
constexpr Route HordeCrystals{RACE_ORC, 94, 33972, 34451, 33969, DefilingCrystal, 6918, 99, 5, 330781};
constexpr Route AlliancePaperTrail{RACE_HUMAN, 98, 34597, 0, 35156, OgreResearch, 7067, 43, 8, 376910, 120624};
constexpr Route HordePaperTrail{RACE_ORC, 98, 35156, 0, 34597, OgreResearch, 7067, 43, 8, 316996, 120624};
constexpr Route AllianceResonators{RACE_HUMAN, 94, 33917, 34981, 0, 229139, 7021, 99, 4, 330835};
constexpr Route HordeResonators{RACE_ORC, 94, 33917, 34711, 0, 229139, 7021, 99, 4, 330835};
constexpr uint32 LightingTheDarkness = 35022, CeremonialPyre = 231210, HonorTorch = 112396, LightPyre = 163349;

struct QuestObjectPlayer : DungeonPlayer
{
    using DungeonPlayer::DungeonPlayer;
    uint32 RewardItem = 0;

    ~QuestObjectPlayer()
    {
        // The native test bypasses logout, which normally removes inventory objects from the world.
        for (uint32 entry : {HonorTorch, 107923u, 107851u, 107856u, 107859u, RewardItem})
            if (entry)
                if (uint32 count = GetItemCount(entry))
                    DestroyItemCount(entry, count, true);
    }
};

void LoadPlacements(bool resonators, bool pyres, bool aruuna)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(378822,330781,376910,316996,330835,376877,329640,377216)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1116 "
        "AND ((areaId=6918 AND id=228051) OR (areaId=7067 AND id=231806) OR (areaId=7021 AND id=229139) OR (areaId=7072 AND id=231210) "
        "OR guid IN(120624,123621,123622,123623,123624,123626,123632,123647))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(228051,231806,231901,229139,231210,225745,225746,225748,225773,225774,225776,225778)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(33734,33917,33969,33972,35022)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(33734,33761,33917,33969,33972,34597,35156,35022)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE quest IN(33761,34597,35156)");
    if (aruuna)
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(225745,225746,225748)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectQuestRelations();
    if (aruuna)
        Require((LootTemplates_Gameobject.*Access(BonusLootTableTag{}))() == 3, "The three original Aruuna loot templates did not load");
    if (resonators || pyres)
        sConditionMgr->LoadConditions();
}

void PrepareQuestData(bool resonators, bool pyres)
{
    if (!resonators && !pyres)
        return;

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(33917,35022)");
    if (pyres)
        if (char const* migration = std::getenv("LEGION_CEREMONIAL_PYRES_SQL"))
        {
            WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon AS SELECT * FROM legion_world.quest_template_addon");
            std::ifstream sql(migration);
            Require(bool(sql), "The scoped pyre migration is missing");
            for (std::string statement; std::getline(sql, statement, ';');)
                if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
}

GameObject& FindPlacedObject(Map& map, ObjectGuid::LowType guid)
{
    auto const* placement = sObjectMgr->GetGOData(guid);
    Require(placement, "A quest object placement failed to load");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Draenor, placement->id, guid));
    Require(object, "The original quest object was not published");
    object->Update(5000);
    return *object;
}

void CheckRoute(Route const& route, bool baseline)
{
    Map map(Draenor, route.Quest, 0, DIFFICULTY_NONE);
    uint32 const character = 2469000 + route.Quest + (route.Quest == 33917 ? route.Race * 100 : 0);
    DungeonPlayer player(map, route.Race, character);
    Prepare(player);
    player.SetLevel(route.Previous ? route.Level : route.Level - 1);
    auto& receiver = FindEnemy(map, route.Receiver);
    WorldObject& giver = route.OfferObject ? static_cast<WorldObject&>(FindPlacedObject(map, route.OfferObject)) : receiver;
    Approach(player, map, giver);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = giver.GetGUID();
    accept.QuestID = route.Quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(!player.IsActiveQuest(route.Quest), "The quest offered before the minimum level or previous quest");
    player.SetLevel(route.Level);
    if (route.Previous)
        player.SetRewardedQuest(route.Previous);
    if (route.Other)
    {
        accept.QuestID = route.Other;
        player.GetSession()->HandleQuestGiverAcceptQuest(accept);
        Require(!player.IsActiveQuest(route.Other), "The opposite faction's quest was offered");
    }
    accept.QuestID = route.Quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original source did not offer the quest");

    auto const spawns = WorldDatabase.PQuery("SELECT guid FROM gameobject WHERE id=%u ORDER BY guid", route.Objective);
    Require(bool(spawns), "The objective placements are missing");
    uint32 count = 0;
    do
    {
        auto& object = FindPlacedObject(map, spawns->Fetch()[0].GetUInt64());
        Require(object.GetAreaId() == route.Area && object.GetGoType() == GAMEOBJECT_TYPE_GOOBER &&
            object.GetGOInfo()->GetLockId() == route.Lock, "The objective lost its original lock or area");
        Require(object.ActivateToQuest(&player), "The original objective is not usable by the quest participant");
        if (!baseline && !count)
        {
            DungeonPlayer visitor(map, route.Race, character + 3000);
            Prepare(visitor);
            Approach(visitor, map, object);
            Require(!object.ActivateToQuest(&visitor), "The objective offered interaction without its quest");
            Use(visitor, object);
            Require(object.getLootState() == GO_READY, "An inactive player consumed the objective");
        }
        Approach(player, map, object, 30.f);
        Use(player, object);
        if (baseline)
        {
            Require(player.GetQuestObjectiveData(route.Quest, route.Objective) == 1, "The original out-of-range credit did not reproduce");
            std::cout << "EXPECTED COUNTERFACTUAL quest " << route.Quest << " credited an out-of-range request\n";
            return;
        }
        Require(object.getLootState() == GO_READY && player.GetQuestObjectiveData(route.Quest, route.Objective) == count,
            "A distant interaction was accepted");
        Approach(player, map, object);
        Use(player, object);
        Use(player, object);
        Require(player.GetQuestObjectiveData(route.Quest, route.Objective) == ++count, "An objective failed to credit exactly once");
    } while (count < route.Count && spawns->NextRow());
    Require(count == route.Count && player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "The quest did not complete after all objectives");

    Approach(player, map, receiver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = route.Quest;
    reward.QuestGiverGUID = receiver.GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.IsActiveQuest(route.Quest), "The original faction receiver did not grant the reward");
    uint64 const money = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(money == player.GetMoney(), "The repeated turn-in paid again");
    std::cout << "PASS quest " << route.Quest << " accepted, used " << count << " original objects and received the reward\n";
}

void CastTorch(DungeonPlayer& player, GameObject const& pyre)
{
    Item* torch = player.GetItemByEntry(HonorTorch);
    Require(torch, "Gar'rok did not issue the carried Honour Torch");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.bagIndex = torch->GetBagSlot();
    use.slot = torch->GetSlot();
    use.itemGUID = torch->GetGUID();
    use.Cast.SpellID = LightPyre;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(Draenor, LightPyre, pyre.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
    use.Cast.Target.Unit = pyre.GetGUID();
    GameTime::UpdateGameTimers();
    player.GetSession()->HandleUseItemOpcode(use);
    for (uint32 t = 0; t < 5000; t += 50)
        player.Unit::Update(50);
}

void CheckPyres(uint8 race, bool baseline)
{
    Map map(Draenor, LightingTheDarkness + race, 0, DIFFICULTY_NONE);
    QuestObjectPlayer player(map, race, 2503000 + race);
    Prepare(player);
    player.SetLevel(98);
    auto& garrok = FindEnemy(map, 376877);
    auto accept = [&]
    {
        Approach(player, map, garrok);
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestGiverGUID = garrok.GetGUID();
        packet.QuestID = LightingTheDarkness;
        player.GetSession()->HandleQuestGiverAcceptQuest(packet);
    };
    accept();
    Require(!player.IsActiveQuest(LightingTheDarkness), "Gar'rok offered the quest before Spiritual Matters");
    if (!baseline)
    {
        player.SetRewardedQuest(race == RACE_HUMAN ? 35231 : 35393);
        accept();
        Require(!player.IsActiveQuest(LightingTheDarkness), "The other faction's Spiritual Matters unlocked the quest");
    }
    player.SetRewardedQuest(race == RACE_HUMAN ? 35393 : 35231);
    accept();
    if (baseline && race == RACE_HUMAN)
    {
        Require(!player.IsActiveQuest(LightingTheDarkness), "The original Alliance admission failure did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL quest 35022 was unavailable after Alliance Spiritual Matters\n";
        return;
    }
    Require(player.GetQuestStatus(LightingTheDarkness) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(HonorTorch, 1),
        "Gar'rok did not accept the faction quest and issue its original torch");

    auto spawns = WorldDatabase.PQuery("SELECT guid FROM gameobject WHERE id=%u ORDER BY guid", CeremonialPyre);
    Require(bool(spawns), "The original pyres are missing");
    uint32 count = 0;
    do
    {
        auto& pyre = FindPlacedObject(map, spawns->Fetch()[0].GetUInt64());
        Require(pyre.GetAreaId() == 7072 && pyre.GetGoType() == GAMEOBJECT_TYPE_GOOBER && pyre.GetGOInfo()->GetLockId() == 2195,
            "The familiar pyre's original location or lock changed");
        if (!count)
        {
            Approach(player, map, pyre, 35.f);
            Use(player, pyre);
            if (baseline)
            {
                Require(player.GetQuestObjectiveData(LightingTheDarkness, CeremonialPyre) == 1, "The original torchless use did not reproduce");
                std::cout << "EXPECTED COUNTERFACTUAL quest 35022 credited a distant direct request without casting Lighting Pyre\n";
                return;
            }
            Require(pyre.getLootState() == GO_READY && player.GetQuestObjectiveData(LightingTheDarkness, CeremonialPyre) == 0,
                "A distant use request activated the pyre");
        }
        Approach(player, map, pyre);
        Require(pyre.ActivateToQuest(&player), "The quest owner with Gar'rok's torch cannot interact with the pyre");
        CastTorch(player, pyre);
        Require(player.GetQuestObjectiveData(LightingTheDarkness, CeremonialPyre) == ++count, "Lighting Pyre failed to credit the original object");
        if (count < 6)
            Require(!pyre.ActivateToQuest(&player), "An already lit pyre still advertises the quest objective");
    } while (count < 6 && spawns->NextRow());
    Require(count == 6 && player.GetQuestStatus(LightingTheDarkness) == QUEST_STATUS_COMPLETE, "The six lit pyres did not complete the quest");

    Approach(player, map, garrok);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = LightingTheDarkness;
    reward.QuestGiverGUID = garrok.GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(LightingTheDarkness) && !player.IsActiveQuest(LightingTheDarkness) && !player.HasItemCount(HonorTorch, 1),
        "Gar'rok did not grant the reward and take back the issued torch");
    uint64 const money = player.GetMoney();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetMoney() == money, "The repeat pyre reward paid again");
    std::cout << "PASS quest 35022 race " << uint32(race) << " accepted, used the issued torch on six original pyres and received the reward\n";
}

void CheckAruuna(uint8 race, bool pieces)
{
    uint32 const quest = pieces ? 33734 : 33761;
    Map map(Draenor, quest + race, 0, DIFFICULTY_NONE);
    QuestObjectPlayer player(map, race, 2503100 + race + (pieces ? 0 : 10));
    Prepare(player);
    player.SetLevel(94);
    WorldObject& giver = pieces ? static_cast<WorldObject&>(FindEnemy(map, 329640)) : FindPlacedObject(map, 123623);
    Approach(player, map, giver);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = giver.GetGUID();
    accept.QuestID = quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The original Aruuna offer did not get accepted");
    if (!pieces)
        Require(player.HasItemCount(107923, 1), "Accepting the notes did not issue Barum's book");

    std::array<ObjectGuid::LowType, 3> const spawns = pieces ? std::array<ObjectGuid::LowType, 3>{123624, 123632, 123647} :
        std::array<ObjectGuid::LowType, 3>{123622, 123621, 123626};
    for (auto spawn : spawns)
    {
        GameObject& source = FindPlacedObject(map, spawn);
        Approach(player, map, source);
        Require(source.ActivateToQuest(&player), "An original Aruuna source does not advertise the objective");
        if (!pieces)
        {
            Use(player, source);
            Require(player.GetQuestObjectiveData(quest, source.GetEntry()) == 1, "A crystal was not recorded");
            continue;
        }

        Require(player.CastSpell(&source, 3365, false) == SPELL_CAST_OK, "The ordinary Opening cast failed for an Aruuna chest");
        for (uint32 elapsed = 0; elapsed < 6000; elapsed += 50)
            player.Unit::Update(50);
        Require(player.GetLootGUID() == source.GetGUID(), "The ordinary Opening cast did not open the original chest");
        Loot* loot = source.IsPersonal() ? player.GetPersonalLoot(source.GetGUID()) : &source.loot;
        Require(loot, "The original chest did not publish its loot container");
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, ALL_PERMISSION);
        std::string const missingItem = "The original chest " + std::to_string(source.GetEntry()) + " did not offer its one quest item";
        Require(response.Items.size() == 1, missingItem.c_str());
        uint32 const entry = response.Items.front().Loot.ItemID;
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        Require(player.HasItemCount(entry, 1), "The original chest's loot did not enter the carried inventory");
        WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
        release.Unit = source.GetGUID();
        player.GetSession()->HandleLootRelease(release);
    }
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The original Aruuna objectives did not complete the quest");

    auto& receiver = FindEnemy(map, 377216);
    Approach(player, map, receiver);
    Quest const* definition = sQuestDataStore->GetQuestTemplate(quest);
    Require(definition && receiver.hasInvolvedQuest(quest) && player.CanInteractWithQuestGiver(&receiver), "Crystal-Shaper Barum is not a usable receiver");
    Require(player.CanRewardQuest(definition, false), "The completed Aruuna objectives are not eligible for reward");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = quest;
    reward.QuestGiverGUID = receiver.GetGUID();
    if (definition->PackageID)
    {
        if (auto options = sDB2Manager.GetQuestPackageItems(definition->PackageID))
            for (auto option : *options)
                if (player.CanSelectQuestPackageItem(option))
                {
                    player.RewardItem = option->ItemID;
                    break;
                }
        if (!player.RewardItem)
            if (auto options = sDB2Manager.GetQuestPackageItemsFallback(definition->PackageID); options && !options->empty())
                player.RewardItem = options->front()->ItemID;
        Require(player.RewardItem, "The Aruuna quest package did not offer an eligible reward");
        reward.ItemChoiceID = player.RewardItem;
    }
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(quest) && !player.IsActiveQuest(quest), "Crystal-Shaper Barum did not grant the reward");
    if (player.RewardItem)
        Require(player.HasItemCount(player.RewardItem, 1), "Crystal-Shaper Barum did not grant the selected package item");
    for (uint32 item : {107923u, 107851u, 107856u, 107859u})
        Require(!player.HasItemCount(item, 1), "Crystal-Shaper Barum did not take the required item at turn-in");
    std::cout << "PASS quest " << quest << " race " << uint32(race) << " accepted, completed three original objectives and received the reward\n";
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        auto const schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
        CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sObjectMgr->LoadPlayerInfo();
        bool const resonators = std::getenv("LEGION_BURNING_RESONATORS");
        bool const pyres = std::getenv("LEGION_CEREMONIAL_PYRES");
        bool const aruuna = std::getenv("LEGION_ARUUNA_QUEST_OBJECTS");
        if (aruuna)
        {
            sSpellMgr->LoadSpellProcEvents();
            sSpellMgr->LoadSpellProcs();
        }
        PrepareQuestData(resonators, pyres);
        sQuestDataStore->LoadQuests();
        LoadPlacements(resonators, pyres, aruuna);
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Draenor, {}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Draenor, {}}});
        if (aruuna)
        {
            CheckAruuna(RACE_HUMAN, true);
            CheckAruuna(RACE_ORC, true);
            CheckAruuna(RACE_HUMAN, false);
            CheckAruuna(RACE_ORC, false);
        }
        else if (pyres)
        {
            bool const baseline = std::getenv("LEGION_CEREMONIAL_PYRES_BASELINE");
            CheckPyres(RACE_HUMAN, baseline);
            CheckPyres(RACE_ORC, baseline);
        }
        else if (resonators)
        {
            bool const baseline = std::getenv("LEGION_BURNING_RESONATORS_BASELINE");
            Require(sSpellMgr->GetSpellInfo(158262), "The original resonator spell is missing");
            CheckRoute(AllianceResonators, baseline);
            CheckRoute(HordeResonators, baseline);
        }
        else
        {
            bool const paperTrail = std::getenv("LEGION_PAPER_TRAIL");
            bool const baseline = std::getenv(paperTrail ? "LEGION_PAPER_TRAIL_BASELINE" : "LEGION_DEFILING_CRYSTALS_BASELINE");
            CheckRoute(paperTrail ? AlliancePaperTrail : AllianceCrystals, baseline);
            CheckRoute(paperTrail ? HordePaperTrail : HordeCrystals, baseline);
        }
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
