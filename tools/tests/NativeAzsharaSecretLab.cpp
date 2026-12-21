#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"
#include <span>

void AddSC_SmartScripts();

namespace
{
constexpr uint32 Fish = 14262, Science = 14308, Delivery = 14310, Tool = 49132;
constexpr uint32 GreelyMenu = 10797, Replacement = 1, Spray = 68283;
constexpr uint32 Fire = 36025, Intern = 36061;
constexpr uint32 LabFires[] = {98285, 98289, 98293, 98303, 98308, 98313, 98316, 98317, 98336};
constexpr uint32 LabInterns[] = {98274, 98283, 98292, 98295, 98301, 98305, 98309, 98339};
constexpr uint32 Stormfury = 35831, Seacaller = 35832;
constexpr uint32 StormfurySpawns[] = {98707, 98708, 98713, 98714, 98715, 98747};
constexpr uint32 SeacallerSpawns[] = {98703, 98705, 98706, 98709, 98712, 98767};

class AzsharaHuntingPet : public LootPet
{
public:
    AzsharaHuntingPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        SetPhaseId(owner.GetPhases(), false);
        m_ControlledByPlayer = true;
    }
};

void ApplyLabMigration(char const* migration)
{
    for (auto const* name : {"gossip_menu_option", "smart_scripts", "conditions", "creature_text"})
    {
        auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The lab migration needs isolated tables");
    }

    WorldDatabase.DirectExecute("ALTER TABLE gossip_menu_option ADD PRIMARY KEY (MenuID,OptionID)");
    WorldDatabase.DirectExecute("ALTER TABLE smart_scripts ADD PRIMARY KEY (entryorguid,source_type,id,link)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_text ADD PRIMARY KEY (CreatureID,GroupID,ID)");
    WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
        "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
    std::ifstream input(migration);
    Require(bool(input), "The staged Secret Lab migration must be readable");
    for (uint8 pass = 0; pass < 2; ++pass)
    {
        input.clear();
        input.seekg(0);
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
}

void LoadSecretLab(char const* migration)
{
    std::string const quests = "(14262,14308,14310,14388,14424,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    for (auto const* table : {"creature_queststarter", "creature_questender", "gameobject_queststarter", "gameobject_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + table + " SELECT * FROM legion_world." + table + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND id IN(35831,35832,35657,36025,36061,36077)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon SELECT * FROM legion_world.creature_template_addon WHERE entry IN(35831,35832,35657,36025,36061,36077)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(36025,36061,36077)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND guid=34712");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195676");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,35831,35832)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(1,9867,10797)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(9867,10797)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID IN(SELECT TextID FROM gossip_menu)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(35831,35832,36025,36061,36077)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(35831,35832,36025,36061,36077)) "
        "OR (SourceTypeOrReferenceId IN(14,15) AND SourceGroup IN(9867,10797)) "
        "OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(14262,14308,14310,14424))");
    if (migration)
        ApplyLabMigration(migration);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 12);
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    LoadMulgoreActors();
    sObjectMgr->LoadCreatureTemplateAddons();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
}

void OpenGreely(LootPlayer& player, Creature& greely)
{
    VisitMulgore(player, greely);
    player.PlayerTalkClass->ClearMenus();
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = greely.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

bool OffersReplacement(LootPlayer& player, Creature& greely)
{
    OpenGreely(player, greely);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == GreelyMenu && menu.GetItem(Replacement);
}

void SelectReplacement(LootPlayer& player, Creature& greely)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = greely.GetGUID();
    select.GossipID = GreelyMenu;
    select.GossipIndex = Replacement;
    player.GetSession()->HandleGossipSelectOption(select);
}

void Extinguish(LootPlayer& player, Creature& target, float angle = 0.0f)
{
    Position position = target.GetNearPosition(3.0f, angle);
    position.SetOrientation(position.GetAngle(&target));
    Move(player, position);
    auto const* tool = player.GetItemByEntry(Tool);
    Require(tool && tool->IsInWorld(), "Extinguish requires the real quest tool in carried inventory");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = tool->GetGUID();
    use.bagIndex = tool->GetBagSlot();
    use.slot = tool->GetSlot();
    use.Cast.SpellID = Spray;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = player.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 3000);
    // The global cast cooldown uses the wall clock in this standalone fixture.
    std::this_thread::sleep_for(std::chrono::milliseconds(1550));
}

void HuntSpitelash(LootPlayer& player, LootPlayer& passerby, Creature& torg, Map& map)
{
    VisitMulgore(passerby, torg);
    Accept(passerby, torg, Fish);
    Require(passerby.IsActiveQuest(Fish), "The nearby second hunter must hold the same quest");
    Reward(player, torg, Fish);
    Require(!player.GetQuestRewardStatus(Fish), "Torg must reject premature turn-in");
    for (auto const& route : {std::pair{Stormfury, &StormfurySpawns}, std::pair{Seacaller, &SeacallerSpawns}})
    {
        uint32 expected = 0;
        for (auto spawn : *route.second)
        {
            auto& target = *Spawn(map, route.first, spawn);
            VisitMulgore(player, target);
            VisitMulgore(passerby, target);
            auto kill = [&](Unit& source)
            {
                Require(source.IsValidAttackTarget(&target), "The original coastal naga must be attackable");
                uint32 const damage = uint32(std::ceil(double(target.GetHealth(&source)) *
                    std::max(1.0f, target.GetHealthMultiplierForTarget(&source)))) + 1;
                source.DealDamage(&target, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
            };
            if (route.first == Seacaller)
            {
                AzsharaHuntingPet pet(player, map);
                kill(pet);
            }
            else
                kill(player);
            Tick(player, 500);
            Tick(passerby, 500);
            ++expected;
            auto const count = player.GetQuestObjectiveData(Fish, route.first);
            auto const outsiderCount = passerby.GetQuestObjectiveData(Fish, route.first);
            std::cout << "POINT hunt entry=" << route.first << " spawn=" << spawn << " health=" << target.GetHealth()
                << " actorAlive=" << target.IsAlive() << " owner=" << count << " passerby=" << outsiderCount << std::endl;
            Require(!target.IsAlive() && count == expected && !outsiderCount, "Each authentic death counts once for the proper quest holder");
        }
        if (route.first == Stormfury)
            Require(player.GetQuestStatus(Fish) == QUEST_STATUS_INCOMPLETE, "Stormfury credit cannot fill the Seacaller objective");
    }
    Require(player.GetQuestStatus(Fish) == QUEST_STATUS_COMPLETE, "Six real kills of each type must complete To Gut a Fish");
    VisitMulgore(player, torg);
    Reward(player, torg, Fish);
    Require(player.GetQuestRewardStatus(Fish), "Torg must reward the completed hunt");
    std::cout << "PASS To Gut a Fish, two genuine kill objectives, player and pet credit, bystander exclusion, and Torg reward" << std::endl;
}

void CheckSecretLab()
{
    char const* migration = std::getenv("LEGION_AZSHARA_SECRETLAB_MIGRATION");
    LoadSecretLab(migration);
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto& greely = *Spawn(map, 36077, 98680);
    auto& torg = *Spawn(map, 35657, 98691);
    LootPlayer player(KeepSession(map, "Azshara quest owner"), map, 361439, greely.GetPosition());
    LootPlayer passerby(KeepSession(map, "Azshara passerby"), map, 361440, greely.GetPosition());
    for (auto* actor : {&player, &passerby})
    {
        actor->SetClass(CLASS_HUNTER);
        PrepareVisitor(*actor, RACE_GOBLIN);
        actor->SetLevel(18);
        actor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        actor->GetSession()->SetServerControlledPlayer();
    }

    VisitMulgore(player, torg);
    Accept(player, torg, Fish);
    Require(player.GetQuestStatus(Fish) == QUEST_STATUS_INCOMPLETE, "Torg must offer To Gut a Fish");
    if (std::getenv("LEGION_AZSHARA_SPITELASH_HUNT"))
    {
        HuntSpitelash(player, passerby, torg, map);
        return;
    }
    VisitMulgore(player, greely);
    Accept(player, greely, Science);
    Require(!player.IsActiveQuest(Science) && !player.HasItemCount(Tool), "Science requires the Greely introduction");
    player.SetRewardedQuest(14424);
    Accept(player, greely, Science);
    Require(player.IsActiveQuest(Science) && player.GetItemCount(Tool) == 1, "Greely must provide one actual tool at quest acceptance");
    Require(!OffersReplacement(player, greely) && !OffersReplacement(passerby, greely), "A replacement is hidden while carrying the tool or without the quest");
    SelectReplacement(passerby, greely);
    Require(!passerby.HasItemCount(Tool), "The same selection must be denied to a passerby");

    player.DestroyItemCount(Tool, 1, true);
    bool const available = OffersReplacement(player, greely);
    std::cout << "POINT Greely offers a replacement after losing the provided tool=" << available << std::endl;
    if (!migration)
    {
        Require(!available && !player.HasItemCount(Tool), "The original data must reproduce the loss with no replacement");
        std::cout << "EXPECTED COUNTERFACTUAL the lost Fireliminator cannot be replaced at Greely" << std::endl;
        Abandon(player, Science);
        Accept(player, greely, Science);
    }
    else
    {
        Require(available, "Greely must show the replacement for an active Science quest");
        SelectReplacement(player, greely);
        SelectReplacement(player, greely);
        Require(player.GetItemCount(Tool) == 1 && !OffersReplacement(player, greely), "A real selection must replace the missing tool only once");
    }

    auto& fire = *Spawn(map, Fire, 98285);
    auto& intern = *Spawn(map, Intern, 98274);
    Extinguish(player, fire);
    Extinguish(player, intern);
    std::cout << "POINT fire=" << player.GetQuestObjectiveData(Science, Fire)
        << " intern=" << player.GetQuestObjectiveData(Science, Intern) << std::endl;
    Require(player.GetQuestObjectiveData(Science, Fire) == 1 && player.GetQuestObjectiveData(Science, Intern) == 1,
        "The original item must credit both types of real targets");
    if (!migration)
        return;

    for (auto const& route : {std::tuple{Fire, std::span<uint32 const>(LabFires), 8}, std::tuple{Intern, std::span<uint32 const>(LabInterns), 6}})
    {
        auto const& [entry, spawns, required] = route;
        // The first actor of each type was already credited above.
        for (auto spawn : spawns.subspan(1))
        {
            if (player.GetQuestObjectiveData(Science, entry) == required)
                break;
            auto const* placement = sObjectMgr->GetCreatureData(spawn);
            Require(placement && placement->id == entry && placement->areaId == 4829, "The original Secret Lab placement must load");
            map.LoadGrid(placement->posX, placement->posY);
            if (auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, entry, spawn)); actor && actor->IsAlive())
            {
                auto const before = player.GetQuestObjectiveData(Science, entry);
                // The original geometry can block the spray on one side of a fire.
                for (float angle : {0.0f, 1.57f, 3.14f, 4.71f})
                {
                    Extinguish(player, *actor, angle);
                    if (player.GetQuestObjectiveData(Science, entry) > before)
                        break;
                }
                std::cout << "POINT spray entry=" << entry << " spawn=" << spawn << " count="
                    << player.GetQuestObjectiveData(Science, entry) << " bystander=" << passerby.GetQuestObjectiveData(Science, entry)
                    << " player area=" << player.GetAreaId() << " phase=" << player.InSamePhase(actor) << std::endl;
            }
        }
        Require(player.GetQuestObjectiveData(Science, entry) == required && !passerby.GetQuestObjectiveData(Science, entry),
            "The item must meet the real objective without crediting a bystander");
    }

    auto const* boxSpawn = sObjectMgr->GetGOData(34712);
    Require(boxSpawn && boxSpawn->id == 195676, "The real Squawkbox spawn must load");
    map.LoadGrid(boxSpawn->posX, boxSpawn->posY);
    auto* box = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, 195676, 34712));
    Require(box && player.GetQuestStatus(Science) == QUEST_STATUS_COMPLETE, "The complete rescue must unlock the original Squawkbox handoff");
    VisitMulgore(player, *box);
    Reward(player, *box, Science);
    Require(player.GetQuestRewardStatus(Science), "The original Squawkbox must award the completed rescue");
    Accept(player, *box, Delivery);
    Require(player.GetQuestStatus(Delivery) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Tool) == 1,
        "The original handoff must provide the tool for reactor delivery");
    player.DestroyItemCount(Tool, 1, true);
    Require(OffersReplacement(player, greely), "The same quest item must be replaceable during the delivery");
    SelectReplacement(player, greely);
    Require(player.GetItemCount(Tool) == 1 && !player.GetQuestObjectiveData(Delivery, 36096), "Replacement must give a tool without advancing the delivery");
    Abandon(player, Delivery);
    Require(!player.HasItemCount(Tool) && !OffersReplacement(player, greely), "The tool and replacement must disappear after abandoning the delivery");
    SelectReplacement(player, greely);
    Require(!player.HasItemCount(Tool), "A stale replacement selection cannot grant a tool without an active quest");
    std::cout << "PASS Greely replacement, eight fires, six interns, Squawkbox reward and delivery offer, replacement and abandon" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSecretLab, false); }
