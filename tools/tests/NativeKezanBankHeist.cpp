#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "GameObjectPackets.h"
#include "KezanBankHeist.h"
#include "Vehicle.h"

void AddSC_kezan_bank();

namespace
{
namespace Bank = KezanBankHeist;

void LoadBank(char const* migration)
{
    std::string const quests = "(14113,14115,14116,14120,14121,14122,14123,14124,14125,14126,14153)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template", "quest_template_addon", "creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name +
            " WHERE " + (std::string_view(name).starts_with("quest_") ? "ID" : "quest") + " IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=189840");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID=35486");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid BETWEEN 63242 AND 63247");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(195449,195525)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4737");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell=59087 AND area=4737");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(14113,14122,14125,14153)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names "
        "WHERE spell_id IN(67555,67508,67522,67524,67525,67526)");
    if (migration)
    {
        for (auto const* name : {"gameobject", "gameobject_template"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The vault migration requires isolated object tables");
        }
        std::ifstream input(migration);
        Require(bool(input), "The staged bank migration must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadMulgoreQuestTemplates(quests, 11);
    for (uint32 id : {14113u, 14153u, 14123u, 14124u})
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(id);
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
    }
    LoadMulgoreActors();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellAreas();
    sScriptDataStore->LoadSpellScriptNames();
    if (migration)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_kezan_bank();
        sScriptMgr->SwapScriptContext(true);
    }
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Bank::MapId, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Bank::MapId, {}}});
}

void PrepareApplicant(LootPlayer& player, Creature& sassy)
{
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(5);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    for (uint32 prerequisite : {14115u, 14116u, 14120u, 14121u, 14123u, 14124u})
        player.SetRewardedQuest(prerequisite);
    VisitMulgore(player, sassy);
    Require(player.InSamePhase(&sassy) && player.HasAura(59087), "The applicant needs the actual Kezan progression phase");
}

GameObject& LoadVault(Map& map, uint64 spawn)
{
    auto const* data = sObjectMgr->GetGOData(spawn);
    Require(data, "The original vault spawn is missing");
    map.LoadGrid(data->posX, data->posY);
    auto* vault = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, data->id, spawn));
    Require(vault && vault->isSpawned(), "The real vault must be present");
    return *vault;
}

void UseVault(LootPlayer& player, GameObject& vault)
{
    VisitMulgore(player, vault);
    if (vault.GetGoType() == GAMEOBJECT_TYPE_SPELLCASTER)
    {
        bool visible = false;
        unsigned floorPositions = 0;
        unsigned visiblePositions = 0;
        for (float distance : {1.5f, 2.5f, 3.5f, 4.5f})
        {
            for (float angle : {0.f, 0.6f, -0.6f, 1.2f, -1.2f, float(M_PI), 2.5f, -2.5f})
            {
                float const direction = vault.GetOrientation() + angle;
                Position position{vault.GetPositionX() + distance * std::cos(direction),
                    vault.GetPositionY() + distance * std::sin(direction), vault.GetPositionZ(), direction};
                float const floor = vault.GetMap()->GetHeight(vault.GetPhases(), position.GetPositionX(),
                    position.GetPositionY(), position.GetPositionZ() + 1.0f, true, 3.0f);
                if (std::abs(position.GetPositionZ() - floor) <= 1.0f)
                {
                    ++floorPositions;
                    position.m_positionZ = floor;
                }
                Move(player, position);
                bool const los = Bank::HasVaultContact(vault, player);
                visiblePositions += los;
                if (los && vault.IsWithinDistInMap(&player, vault.GetInteractionDistance()))
                {
                    visible = true;
                    break;
                }
            }
            if (visible)
                break;
        }
        if (!visible)
            std::cout << "POINT bank floor positions=" << floorPositions << " visible=" << visiblePositions << '\n';
        Require(visible, "The original vault needs an interactable spot on the bank floor");
    }
    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = vault.GetGUID();
    player.GetSession()->HandleGameObjectUse(packet);
    Advance(player, 200);
}

Creature* Controller(Player& player)
{
    return Owned(player, Bank::Controller);
}

void TickBank(LootPlayer& player, uint32 duration)
{
    auto* map = player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        Advance(player, 100);
        if (auto* controller = Controller(player))
            controller->Update(100);
        map->RemoveAllObjectsInRemoveList();
    }
}

constexpr std::array<std::pair<uint32, uint32>, 5> PromptToTool{{
    {67495,67522}, {67496,67508}, {67497,67524}, {67498,67525}, {67499,67526}
}};

uint32 WaitForTool(LootPlayer& player, uint32 wait)
{
    for (uint32 elapsed = 0; elapsed < wait; elapsed += 100)
    {
        if (auto* controller = Controller(player))
            for (auto const& [aura, tool] : PromptToTool)
                if (controller->HasAura(aura))
                    return tool;
        TickBank(player, 100);
    }
    return 0;
}

void UseTool(LootPlayer& player, uint32 tool)
{
    Require(tool && player.CastSpell(&player, tool, true) == SPELL_CAST_OK,
        "The native vehicle tool must pass spell selection");
    // The G-Ray has a projectile speed in 26972, so its effect arrives
    // later even when the owner and the vehicle share a position.
    TickBank(player, tool == 67526 ? 1400 : 100);
}

void FreeFilledSlot(LootPlayer& player)
{
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
        if (auto* item = player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot); item && item->GetEntry() == 25)
        {
            player.DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
            return;
        }
    throw std::runtime_error("The fixture needs an ordinary placeholder to free inventory space");
}

uint32 ClaimBankReward(LootPlayer& player, Creature& sassy)
{
    auto const* quest = sQuestDataStore->GetQuestTemplate(Bank::Quest);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = sassy.GetGUID();
    reward.QuestID = Bank::Quest;
    reward.ItemChoiceID = quest->RewardChoiceItemId[0];
    if (!reward.ItemChoiceID)
        if (auto package = sDB2Manager.GetQuestPackageItems(quest->PackageID))
            for (auto item : *package)
                if (player.CanSelectQuestPackageItem(item))
                {
                    reward.ItemChoiceID = item->ItemID;
                    break;
                }
    if (!reward.ItemChoiceID)
        if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
            reward.ItemChoiceID = fallback->front()->ItemID;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    return reward.ItemChoiceID;
}

void CheckBank()
{
    auto const* migration = std::getenv("LEGION_KEZAN_BANK_MIGRATION");
    LoadBank(migration);
    Map map(Bank::MapId, 422, 0, DIFFICULTY_NONE);
    auto& sassy = *Spawn(map, 34668, 189840);
    auto& vault = LoadVault(map, 63242);
    LootPlayer player(KeepSession(map, "Kezan vault applicant"), map, 361410, sassy.GetPosition());
    PrepareApplicant(player, sassy);
    Accept(player, sassy, Bank::Quest);
    Require(player.IsActiveQuest(Bank::Quest), "Sassy must offer the bank quest");
    UseVault(player, vault);
    TickBank(player, 1000);
    if (!migration)
    {
        Require(vault.GetGoType() == GAMEOBJECT_TYPE_GENERIC && !player.GetVehicle() && !Controller(player),
            "The original decoration leaves the main-floor vault unusable");
        std::cout << "EXPECTED COUNTERFACTUAL the dormant original vault has no interaction\n";
        return;
    }

    auto* controller = Controller(player);
    if (!controller || player.GetVehicleBase() != controller)
        std::cout << "POINT vault entry=" << vault.GetEntry() << " script=" << vault.GetScriptId() <<
            " admission=" << Bank::CanStartAt(&vault, &player) << " area=" << vault.GetAreaId() <<
            " phase=" << player.InSamePhase(&vault) << " contact=" << Bank::HasVaultContact(vault, player) <<
            " controller=" << bool(controller) << " seat=" << bool(player.GetVehicle()) << '\n';
    Require(controller && controller->GetVehicleKit() && controller->GetVehicleKit()->GetPassenger(0) == &player &&
        player.GetVehicleBase() == controller && controller->HasQuestObjectScope() &&
        controller->HasAura(Bank::Board, player.GetGUID()),
        "The vault must board its actual owner through the native control aura");
    Require(!player.GetQuestObjectiveData(Bank::Quest, Bank::Controller), "Boarding alone must not finish the spoken setup");

    LootPlayer witness(KeepSession(map, "Kezan vault witness"), map, 361411, sassy.GetPosition());
    PrepareApplicant(witness, sassy);
    UseVault(witness, vault);
    Require(!Controller(witness) && !controller->IsInPersonnalVisibilityList(witness.GetGUID()) &&
        controller->IsInPersonnalVisibilityList(player.GetGUID()), "The real vault and controls must stay with their applicant");

    uint32 tool = WaitForTool(player, 25000);
    Require(tool && player.GetQuestObjectiveData(Bank::Quest, Bank::Controller) == 1 && player.HasAura(67502, controller->GetGUID()),
        "The normal spoken setup must lead to the first timed tool request and correct vault objective");
    UseTool(player, tool);
    Require(controller->GetPower(POWER_MANA) == 10, "A right answer must add ten native power");
    tool = WaitForTool(player, 6000);
    UseTool(player, tool == 67522 ? 67508 : 67522);
    Require(controller->GetPower(POWER_MANA) == 0, "A wrong answer must remove ten native power");

    FillCoinBags(player);
    ItemPosCountVec destinations;
    InventoryResult const storage = player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, Bank::Riches, 1);
    Require(storage == EQUIP_ERR_INV_FULL, "The fixture must exhaust the slots that can hold Personal Riches");
    for (unsigned round = 0; round < 10; ++round)
    {
        UseTool(player, WaitForTool(player, 6000));
        if (!Controller(player) || Controller(player)->GetPower(POWER_MANA) != (round + 1) * 10)
            std::cout << "POINT bank round=" << round + 1 << " actor=" << bool(Controller(player)) <<
                " power=" << (Controller(player) ? Controller(player)->GetPower(POWER_MANA) : 0) << '\n';
    }
    if (!Controller(player) || !player.GetVehicle() || player.HasItemCount(Bank::Riches) ||
        player.GetQuestStatus(Bank::Quest) != QUEST_STATUS_INCOMPLETE)
        std::cout << "POINT full power=" << (Controller(player) ? Controller(player)->GetPower(POWER_MANA) : 0) <<
            " seated=" << bool(player.GetVehicle()) << " item=" << player.GetItemCount(Bank::Riches) <<
            " status=" << player.GetQuestStatus(Bank::Quest) << '\n';
    Require(Controller(player) && player.GetVehicleBase() == Controller(player) &&
        Controller(player)->GetPower(POWER_MANA) == 100 && !player.HasItemCount(Bank::Riches) &&
        player.GetQuestStatus(Bank::Quest) == QUEST_STATUS_INCOMPLETE,
        "Full bags must leave the earned reward pending without credit or an unreceived item");
    FreeFilledSlot(player);
    TickBank(player, 1500);
    if (Controller(player) || player.GetVehicle() || !player.GetItemCount(Bank::Riches) ||
        player.GetQuestStatus(Bank::Quest) != QUEST_STATUS_COMPLETE)
        std::cout << "POINT award count=" << player.GetItemCount(Bank::Riches) << " status=" << player.GetQuestStatus(Bank::Quest) <<
            " controller=" << bool(Controller(player)) << " seat=" << bool(player.GetVehicle()) <<
            " power=" << (Controller(player) ? Controller(player)->GetPower(POWER_MANA) : 0) << '\n';
    Require(!Controller(player) && !player.GetVehicle() && !player.HasAura(67502) &&
        player.GetItemCount(Bank::Riches) == 1 && player.GetQuestStatus(Bank::Quest) == QUEST_STATUS_COMPLETE,
        "The native creation spell must store exactly one Personal Riches and close the completed attempt");
    // The ordinary turn-in can grant both a fixed reward and a package choice.
    FreeFilledSlot(player);
    FreeFilledSlot(player);
    VisitMulgore(player, sassy);
    uint32 const choice = ClaimBankReward(player, sassy);
    if (!player.GetQuestRewardStatus(Bank::Quest) || player.GetItemCount(Bank::Riches) || !player.HasItemCount(56148))
        std::cout << "POINT turn-in quest=" << player.GetQuestStatus(Bank::Quest) << " riches=" << player.GetItemCount(Bank::Riches) <<
            " reward=" << player.GetItemCount(56148) << " choice=" << choice << " phase=" << player.InSamePhase(&sassy) <<
            " interact=" << player.CanInteractWithQuestGiver(&sassy) << '\n';
    Require(player.GetQuestRewardStatus(Bank::Quest) && !player.GetItemCount(Bank::Riches) && player.HasItemCount(56148) &&
        (!choice || player.HasItemCount(choice)),
        "Sassy must accept the completed bank quest and remove the delivered riches");
    Accept(player, sassy, 14125);
    Require(player.IsActiveQuest(14125), "The genuine bank reward must admit the next insurance quest");

    VisitMulgore(witness, sassy);
    Accept(witness, sassy, Bank::Quest);
    auto& otherVault = LoadVault(map, 63245);
    UseVault(witness, otherVault);
    Require(WaitForTool(witness, 25000), "The other restored vault must start an independent attempt");
    TickBank(witness, 6000);
    Require(!Controller(witness) && !witness.GetVehicle() && !witness.HasAura(67502) &&
        !witness.HasItemCount(Bank::Riches), "An unanswered request must close the vault without riches");
    UseVault(witness, otherVault);
    Require(WaitForTool(witness, 25000) && witness.HasAura(67502), "The player must be able to reach another round after timeout");
    Abandon(witness, Bank::Quest);
    TickBank(witness, 1000);
    Require(!Controller(witness) && !witness.GetVehicle() && !witness.HasAura(67502),
        "Abandonment during a live round must clean up the private vault control and timer");
    std::cout << "PASS both vaults, native seat and timed rounds, full bags and real riches, Sassy reward, timeout, retry, and abandonment\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBank, false); }
