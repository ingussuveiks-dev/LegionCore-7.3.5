#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectModel.h"
#include <fstream>

namespace
{
constexpr uint32 Vision = 20441;
constexpr uint32 Wisdom = 773;
constexpr uint32 OldVision = 772;
constexpr uint32 Wildmane = 24523;
constexpr uint32 Water = 49651;
constexpr uint32 WaterSpell = 69390;

void LoadRites(bool baseline)
{
    std::string const ids = "(772,773,775,20441,24457,24523)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + ids).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE disables SELECT * FROM legion_world.disables WHERE sourceType=1 AND entry IN(772,20441)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(93459,258051,258052,258054)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2914");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32618 AND id=2914");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(773,20441,24523)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(773,20441,24523)");
    if (!baseline)
    {
        auto migration = std::getenv("LEGION_RITE_OF_WISDOM_MIGRATION");
        Require(migration, "A staged Rite of Wisdom migration is required");
        for (int pass = 0; pass < 2; ++pass)
        {
            std::ifstream contents(migration);
            Require(bool(contents), "Could not read the Rite of Wisdom migration");
            for (std::string statement; std::getline(contents, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + ids);
    LoadBarrensQuests(query.c_str(), 6);
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon");
    Require(addons && addons->GetRowCount() == 6, "The old and active Rites must load");
    do
    {
        auto* fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        uint32 const objectiveFlags = quest->SpecialFlags;
        quest->LoadQuestTemplateAddon(fields);
        quest->SetSpecialFlag(objectiveFlags);
        if (quest->NextQuestID)
        {
            auto* next = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(std::abs(quest->NextQuestID)));
            if (next)
                next->prevQuests.push_back(quest->NextQuestID < 0 ? -int32(quest->Id) : int32(quest->Id));
        }
    } while (addons->NextRow());
    auto const* wisdom = sQuestDataStore->GetQuestTemplate(Wisdom);
    Require(wisdom->PrevQuestID == (baseline ? OldVision : Vision), "The direct Rite of Wisdom predecessor does not match the test variant");

    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 32700);
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 259000);
    sObjectMgr->LoadCreatures();
}

void CompleteVision(LootPlayer& player, Creature& zarlman, Creature& mull, GameObject const& fire)
{
    Move(player, zarlman.GetPosition());
    player.SetRewardedQuest(24457);
    Accept(player, zarlman, Vision);
    auto* water = player.GetItemByEntry(Water);
    Require(player.GetQuestStatus(Vision) == QUEST_STATUS_INCOMPLETE && water, "The accepted Rite of Vision must give its original water");
    Move(player, fire.GetPosition());
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = water->GetGUID();
    use.bagIndex = water->GetBagSlot();
    use.slot = water->GetSlot();
    use.Cast.SpellID = WaterSpell;
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 3000);
    Require(player.GetQuestStatus(Vision) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Vision, 48544) == 1,
        "Using Water of Vision did not record the real Rite of Vision objective");
    Move(player, mull.GetPosition());
    Reward(player, mull, Vision);
    Require(player.GetQuestRewardStatus(Vision), "Mull Thunderhorn did not reward the active Rite of Vision");
    Accept(player, mull, Wildmane);
    Require(player.GetQuestStatus(Wildmane) == QUEST_STATUS_INCOMPLETE, "The existing Wildmane Totem branch was lost");
}

void CheckRites()
{
    bool const baseline = std::getenv("LEGION_RITE_OF_WISDOM_BASELINE") != nullptr;
    LoadRites(baseline);
    Map map(1, 0, 0, DIFFICULTY_NONE);
    auto* zarlman = Spawn(map, 3054, 93459);
    auto* lorekeeper = Spawn(map, 3233, 258051);
    auto* mull = Spawn(map, 37024, 258052);
    auto* spirit = Spawn(map, 2994, 258054);
    auto const* placement = sObjectMgr->GetGOData(32618);
    Require(placement, "The Bloodhoof tribal fire is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* fire = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, 2914, 32618));
    Require(fire, "The native spell focus did not publish near Zarlman");
    LootPlayer player(KeepSession(map, "Mulgore Rite of Wisdom"), map, 6601600, lorekeeper->GetPosition());
    PrepareVisitor(player, RACE_TAUREN);
    player.SetLevel(12);
    Accept(player, *lorekeeper, Wisdom);
    Require(!player.IsActiveQuest(Wisdom), "Wisdom must still require the Rite of Vision");
    CompleteVision(player, *zarlman, *mull, *fire);
    Move(player, lorekeeper->GetPosition());
    Accept(player, *lorekeeper, Wisdom);
    if (baseline)
    {
        Require(!player.IsActiveQuest(Wisdom), "The wrong predecessor did not block the original handoff");
        std::cout << "EXPECTED COUNTERFACTUAL Raintotem refuses the player after the current Rite of Vision\n";
    }
    else
    {
        Require(player.GetQuestStatus(Wisdom) == QUEST_STATUS_COMPLETE && !player.GetQuestRewardStatus(OldVision),
            "Raintotem must offer the handoff after the released Rite of Vision");
        Move(player, spirit->GetPosition());
        Reward(player, *spirit, Wisdom);
        Require(player.GetQuestRewardStatus(Wisdom), "The Ancestral Spirit did not reward the released handoff");
        std::cout << "PASS Water of Vision, the two original branch offers, and the Ancestral Spirit reward\n";
    }
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRites, false); }
