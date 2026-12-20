#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY

#include "CreatureAIRegistry.h"
#include "LootMgr.h"
#include "LootPackets.h"
#include "SmartScriptMgr.h"
#include <fstream>

namespace
{
constexpr uint32 Bounty = 26399, UniversalKey = 26400, OldBounty = 26412;
constexpr uint32 AllianceBounty = 26782, AllianceBountyAlternate = 26783;
constexpr uint32 Closed = 58205, Opened = 58490, OpenSpell = 80277;
constexpr uint32 Skeezy = 42814, Wulfred = 44018, Shredder = 4260, Sawblade = 43003, Chest = 204087;
constexpr uint32 ChestUnlock = 178964;
enum class Opening { Sawblade, ShredderFight, PetFinisher };

void LoadMoshOgg(char const* migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(26399,26400,26412,26782,26783)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(26399,26400,26412,26782,26783)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(144749,144755,144997,145645)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=19559");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(26399,26400,26412,26782,26783)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(26399,26400,26412,26782,26783)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=4260 AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=43003");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=18 AND SourceGroup=43003) OR (SourceTypeOrReferenceId=22 AND SourceEntry=4260)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=30083");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=4260");
    if (migration)
    {
        for (auto const* name : {"quest_template", "quest_template_addon", "smart_scripts", "conditions"})
        {
            auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The local Mosh'Ogg migration requires temporary shadow tables");
        }
        std::ifstream input(migration);
        Require(bool(input), "The staged Mosh'Ogg migration is missing");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(26399,26400,26412,26782,26783)");
    LoadBarrensQuests(sql.c_str(), 5);
    auto info = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(26399,26400,26412,26782,26783)");
    Require(info && info->GetRowCount() == 5, "The original Mosh'Ogg quest addons are missing");
    do
    {
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(info->Fetch()[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(info->Fetch());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        if (quest->NextQuestID)
        {
            auto* next = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(quest->NextQuestID));
            if (next)
                next->prevQuests.push_back(quest->Id);
        }
    } while (info->NextRow());

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadNPCSpellClickSpells();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSmartScriptMgr->LoadSmartAIFromDB();
    LootIdSet used;
    LootTemplates_Gameobject.LoadAndCollectLootIds(used);
    used.clear();
    LootTemplates_Creature.LoadAndCollectLootIds(used);
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);
    AIRegistry::Initialize();

    ObjectAccessor::SetGuidSize(HighGuid::Player, 361199);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 145700);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(145699);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(361220000);
    HashMapHolder<Pet>::SetSize(400);
    HashMapHolder<GameObject>::SetSize(19600);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe({{0, {}}});
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});

    auto const* spell = sSpellMgr->GetSpellInfo(OpenSpell);
    Require(spell && spell->Reagents.Reagent[0] == Closed && spell->Reagents.ReagentCount[0] == 1 &&
        spell->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_CREATE_ITEM && spell->GetEffect(EFFECT_0)->ItemType == Opened,
        "Expected the original sealed chest reagent and opened result");
}

Creature& MoshActor(Map& map, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Missing the original Mosh'Ogg actor placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor && actor->IsAlive(), "The Mosh'Ogg actor did not publish");
    return *actor;
}

GameObject& BountyChest(Map& map)
{
    auto const* placement = sObjectMgr->GetGOData(19559);
    Require(placement && placement->id == Chest, "The ruins chest placement is required");
    map.LoadGrid(placement->posX, placement->posY);
    auto* chest = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), Chest, 19559));
    Require(chest && chest->GetGoType() == GAMEOBJECT_TYPE_CHEST, "The actual ruins chest did not load");
    chest->Update(5000);
    return *chest;
}

void PrepareMoshPlayer(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(29);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(29));
    player.GetSession()->SetServerControlledPlayer();
}

void TakeBounty(LootPlayer& player, GameObject& chest)
{
    Move(player, chest.GetNearPosition(1.f, 0.f));
    Require(player.CastSpell(&chest, ChestUnlock, false) == SPELL_CAST_OK, "The ruins chest did not admit its native lock spell");
    Advance(player, 6000);
    Require(player.GetLootGUID() == chest.GetGUID(), "The native lock spell did not open the ruins chest");
    auto takeBounty = [&player](Loot& loot)
    {
        WorldPackets::Loot::LootResponse response;
        loot.BuildLootResponse(response, &player, ALL_PERMISSION);
        for (auto const& item : response.Items)
            if (item.Loot.ItemID == Closed)
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.push_back({loot.GetGUID(), item.LootListID});
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
            }
    };
    takeBounty(chest.loot);
    if (auto* loot = player.GetPersonalLoot(chest.GetGUID()))
        takeBounty(*loot);
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = chest.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    Require(player.GetItemCount(Closed) == 1, "The actual ruins chest must supply one sealed Bounty");
}

void ClickSawblade(LootPlayer& player, Creature const& saw)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = saw.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    Advance(player, 1000);
}

void AbandonBounty(LootPlayer& player, uint32 quest)
{
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!player.IsActiveQuest(quest), "The quest must be abandonable");
}

void StrikeShredder(LootPlayer& player, Creature& shredder, Unit& attacker, bool lethal)
{
    uint32 damage = lethal ? uint32(std::ceil(double(shredder.GetHealth(&attacker)) *
        std::max(1.0f, shredder.GetHealthMultiplierForTarget(&attacker)))) + 1 : 1;
    shredder.AI()->AttackStart(&attacker);
    uint32 const dealt = attacker.DealDamage(&shredder, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(dealt > 0, "The native attack must actually damage the shredder");
    if (lethal && (shredder.IsAlive() || !shredder.isTappedBy(&player)))
        std::cout << "POINT one-hit diagnostics alive=" << shredder.IsAlive() << " health=" << shredder.GetHealth()
                  << " dealt=" << dealt << " attacker=" << attacker.IsControlledByPlayer()
                  << " target=" << shredder.IsControlledByPlayer() << " eligible=" << shredder.IsDamageEnoughForLootingAndReward()
                  << " tap=" << shredder.hasLootRecipient() << " opened=" << player.GetItemCount(Opened) << std::endl;
    if (!lethal)
        Require(shredder.isInCombat(), "The stock shredder must be in actual combat for the timed action");
    for (uint32 tick = 0; tick < (lethal ? 10u : 5000u) && !player.GetItemCount(Opened); ++tick)
    {
        if (shredder.IsAlive())
            shredder.Update(100);
        player.Unit::Update(100);
    }
}

void CheckMoshOgg(bool fixed, Opening opening)
{
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto& skeezy = MoshActor(map, Skeezy, 144997);
    auto& saw = MoshActor(map, Sawblade, 144749);
    auto& shredder = MoshActor(map, Shredder, 144755);
    auto const start = skeezy.GetNearPosition(2.f, 0.f);
    LootPlayer player(KeepSession(map, "Mosh'Ogg Horde Bounty"), map, 361180 + uint32(opening), start);
    PrepareMoshPlayer(player, RACE_ORC);
    Accept(player, skeezy, UniversalKey);
    Require(!player.IsActiveQuest(UniversalKey), "The key quest must retain its preceding Bounty");
    Accept(player, skeezy, Bounty);
    Require(player.IsActiveQuest(Bounty), "Skeezy must offer the existing Horde Bounty");
    TakeBounty(player, BountyChest(map));
    Require(player.GetQuestStatus(Bounty) == QUEST_STATUS_COMPLETE, "Receiving the Bounty must complete its actual objective");

    if (!fixed || opening == Opening::Sawblade)
    {
        Move(player, saw.GetNearPosition(2.f, 0.f));
        ClickSawblade(player, saw);
        if (!fixed)
        {
            Require(!player.GetItemCount(Closed) && player.GetItemCount(Opened) == 1, "The stock sawblade did not reproduce the early conversion");
            std::cout << "EXPECTED COUNTERFACTUAL the stock sawblade converted the chest before the key quest" << std::endl;
            Require(player.AddItem(Closed, 1), "Restore the actual collected input for the independent stock combat check");
            player.DestroyItemCount(Opened, 1, true);
        }
        else
            Require(player.GetItemCount(Closed) == 1 && !player.GetItemCount(Opened), "The sawblade must preserve the sealed chest during the first quest");
    }
    Move(player, start);
    Reward(player, skeezy, Bounty);
    Require(player.GetQuestRewardStatus(Bounty) && !player.GetItemCount(Closed), "Skeezy must consume the collected Bounty before lending it back");
    Accept(player, skeezy, UniversalKey);
    Require(player.IsActiveQuest(UniversalKey) && player.GetItemCount(Closed) == 1, "The Universal Key must provide the original sealed Bounty");

    if (opening == Opening::PetFinisher)
    {
        Move(player, shredder.GetNearPosition(3.f, 0.f));
        LootPet pet(player, map);
        pet.*Access(CoinPetOwner{}) = true;
        pet.setFaction(player.getFaction());
        pet.SetLevel(player.getLevel());
        Require(pet.IsControlledByPlayer() && pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "Expected the actual player's pet");
        StrikeShredder(player, shredder, pet, fixed);
        if (!fixed)
        {
            Require(player.GetItemCount(Closed) == 1 && !player.GetItemCount(Opened), "The stock shredder unexpectedly opened the Bounty");
            std::cout << "EXPECTED COUNTERFACTUAL the native stock shredder combat failed to open the Bounty" << std::endl;
            return;
        }
        Require(!shredder.IsAlive() && shredder.isTappedBy(&player), "The pet's final hit must leave a real player-tapped corpse");
        Require(player.GetItemCount(Opened) == 1, "The native shredder death must dispatch the opening cast");
    }
    else if (opening == Opening::ShredderFight)
    {
        Move(player, shredder.GetNearPosition(3.f, 0.f));
        StrikeShredder(player, shredder, player, false);
        Require(shredder.IsAlive(), "The living shredder must be able to open the chest before death");
        shredder.CombatStop(true);
        player.CombatStop(true);
    }
    else
    {
        AbandonBounty(player, UniversalKey);
        Require(!player.GetItemCount(Closed), "Abandoning the Key must remove the sealed loan");
        Accept(player, skeezy, UniversalKey);
        Require(player.GetItemCount(Closed) == 1, "Reaccepting the Key must lend exactly one sealed Bounty");
        ClickSawblade(player, saw);
        Require(player.GetItemCount(Closed) == 1 && !player.GetItemCount(Opened), "A distant sawblade cannot open the carried Bounty");
        Move(player, saw.GetNearPosition(2.f, 0.f));
        std::vector<uint16> fillers;
        for (uint8 slots = 0; slots < 64; ++slots)
        {
            ItemPosCountVec destinations;
            if (player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, 25, 1) != EQUIP_ERR_OK)
                break;
            Require(player.StoreNewItem(destinations, 25, true), "The native bag filler must take an inventory slot");
            fillers.push_back(destinations.front().pos);
        }
        ItemPosCountVec destination;
        Require(!fillers.empty() && player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destination, Opened, 1) == EQUIP_ERR_INV_FULL,
            "The player must have no slot for the result of the conversion");
        ClickSawblade(player, saw);
        Require(player.GetItemCount(Closed) == 1 && !player.GetItemCount(Opened), "A full bag must preserve the sealed Bounty for retry");
        auto slot = fillers.back();
        player.DestroyItem(uint8(slot >> 8), uint8(slot), true);
        ClickSawblade(player, saw);
        Require(player.GetItemCount(Opened) == 1, "Freeing an inventory slot must permit a retry");
        AbandonBounty(player, UniversalKey);
        Require(!player.GetItemCount(Opened), "Abandoning the Key must remove its converted loan");
        Move(player, start);
        Accept(player, skeezy, UniversalKey);
        Require(player.GetQuestStatus(UniversalKey) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Closed) == 1,
            "The Key must start over with another sealed loan after its converted loan was removed");
        Move(player, saw.GetNearPosition(2.f, 0.f));
        ClickSawblade(player, saw);
        Require(player.HasSpellCooldown(OpenSpell) && player.GetItemCount(Closed) == 1 && !player.GetItemCount(Opened),
            "The sawblade must retain the native cooldown across abandonment");
        player.RemoveSpellCooldown(OpenSpell);
        ClickSawblade(player, saw);
        ClickSawblade(player, saw);
    }
    Require(player.GetQuestStatus(UniversalKey) == QUEST_STATUS_COMPLETE && !player.GetItemCount(Closed) &&
        player.GetItemCount(Opened) == 1, "The real source must consume one sealed Bounty and create one opened Bounty");
    Move(player, start);
    Reward(player, skeezy, UniversalKey);
    Require(player.GetQuestRewardStatus(UniversalKey) && !player.GetItemCount(Opened), "Skeezy must accept and consume the opened Bounty");
    std::cout << "PASS original Horde Bounty and Universal Key via " <<
        (opening == Opening::PetFinisher ? "the pet's shredder finisher" :
            opening == Opening::ShredderFight ? "ordinary combat with a living shredder" : "the mill sawblade") << std::endl;
}

void CheckAllianceBounty(uint32 quest, bool fixed)
{
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto& wulfred = MoshActor(map, Wulfred, 145645);
    LootPlayer player(KeepSession(map, "Mosh'Ogg Alliance Bounty"), map, 361183 + (quest == AllianceBountyAlternate), wulfred.GetNearPosition(2.f, 0.f));
    PrepareMoshPlayer(player, RACE_HUMAN);
    Accept(player, wulfred, quest);
    Require(player.IsActiveQuest(quest), "Wulfred must offer the existing Alliance Bounty variant");
    bool const overlapping = fixed && quest == AllianceBounty;
    if (overlapping)
    {
        Accept(player, wulfred, AllianceBountyAlternate);
        Require(player.IsActiveQuest(AllianceBountyAlternate), "Both original Alliance variants can be active together");
    }
    TakeBounty(player, BountyChest(map));
    AbandonBounty(player, quest);
    if (overlapping)
    {
        Require(player.GetItemCount(Closed) == 1 && player.IsActiveQuest(AllianceBountyAlternate),
            "The remaining accepted variant must retain its shared sealed Bounty");
        AbandonBounty(player, AllianceBountyAlternate);
    }
    if (fixed)
    {
        Require(!player.GetItemCount(Closed), "An abandoned Bounty must remove the sealed chest");
        std::cout << "PASS Alliance Bounty abandonment " << quest << (overlapping ? " with an overlapping accepted variant" : "") << std::endl;
    }
    else
    {
        Require(player.GetItemCount(Closed) == 1, "The stock Alliance variant did not reproduce the retained quest item");
        std::cout << "EXPECTED COUNTERFACTUAL the stock quest retained the sealed Bounty after abandonment " << quest << std::endl;
    }
}

void CheckMoshOggBounty()
{
    char const* migration = std::getenv("LEGION_MOSH_OGG_UPDATE");
    LoadMoshOgg(migration);
    CheckMoshOgg(bool(migration), Opening::PetFinisher);
    if (migration)
    {
        CheckMoshOgg(true, Opening::ShredderFight);
        CheckMoshOgg(true, Opening::Sawblade);
    }
    CheckAllianceBounty(AllianceBounty, bool(migration));
    CheckAllianceBounty(AllianceBountyAlternate, bool(migration));
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckMoshOggBounty, false); }
