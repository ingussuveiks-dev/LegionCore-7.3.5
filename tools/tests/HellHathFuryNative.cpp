#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include "TemporarySummon.h"

void AddSC_zuldrak();

namespace
{
constexpr uint32 ZulDrakMap = 571, FuryQuest = 12674, HexxingStick = 39158, HexxingSpell = 52251;

void LoadFury()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(12668,12674,12675,12684,12685,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(12668,12674,12675,12684,12685,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND "
        "guid IN(257115,257139,257158,257196,62395,50654,50655,50656,50657,50658,50659,50661)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_addon AS SELECT * FROM legion_world.creature_addon WHERE "
        "guid IN(257115,257139,257158,257196,62395,50654,50655,50656,50657,50658,50659,50661)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(12674,12675,12684,12685)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(12674,12675,12684)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=28779 AND Item=39167");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(28752,28754,28756,2875200,2875400,2875600)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceEntry IN(52250,52251,12674,28752,28754,28756)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(28030,28752,28754,28756)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0 WHERE ID=12668");
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID=12668");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureAddons();
    sObjectMgr->LoadCreatureTemplateAddons();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_zuldrak();
    sScriptMgr->SwapScriptContext(true);
    if (auto rows = WorldDatabase.Query("SELECT COUNT(*) FROM smart_scripts"); rows && rows->Fetch()[0].GetUInt32())
        sSmartScriptMgr->LoadSmartAIFromDB();
    if (auto rows = WorldDatabase.Query("SELECT COUNT(*) FROM conditions"); rows && rows->Fetch()[0].GetUInt32())
        sConditionMgr->LoadConditions();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 1, "The original Blood of Mam'toth loot row must load");
}

void UseHex(LootPlayer& player, Creature& priest)
{
    MovePlayer(player, priest);
    player.SetOrientation(player.GetAngle(&priest));
    auto info = sSpellMgr->GetSpellInfo(HexxingSpell);
    Require(info->CheckLocation(player.GetMapId(), player.GetZoneId(), player.GetAreaId(), &player) == SPELL_CAST_OK,
        "The original encounter coordinate must satisfy the hexxing stick's native area rule");
    WaitForItem(player, HexxingSpell);
    Item* stick = player.GetItemByEntry(HexxingStick);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = stick->GetGUID();
    use.bagIndex = stick->GetBagSlot();
    use.slot = stick->GetSlot();
    use.Cast.SpellID = HexxingSpell;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = priest.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, info->CalcCastTime(&player) + 600);
}

void CheckFury(bool original)
{
    Map map(ZulDrakMap, 300, 0, DIFFICULTY_NONE);
    auto& spirit = PlacedCreature(map, 28030, 257115);
    auto& mufunu = PlacedCreature(map, 28752, 257158);
    Group group;
    LootPlayer player(Session(), map, 12674001, spirit.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(75);
    player.SetPhaseMask(2, true);
    Accept(player, spirit, FuryQuest);
    Require(player.GetQuestStatus(FuryQuest) == QUEST_STATUS_NONE, "The original underworld prerequisite must remain");
    player.SetRewardedQuest(12668);
    Accept(player, spirit, FuryQuest);
    Require(player.GetQuestStatus(FuryQuest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(HexxingStick), "The original spirit must grant the hexxing stick");
    if (original)
    {
        UseHex(player, mufunu);
        bool channelApplied = false, spellHit = false;
        auto* smart = dynamic_cast<SmartAI*>(mufunu.AI());
        Require(smart, "The original priest must have the database SmartAI");
        for (uint32 step = 0; step < 150; ++step)
        {
            Tick(player, 100);
            mufunu.Update(100);
            channelApplied |= mufunu.HasAura(HexxingSpell);
            spellHit |= smart->GetScript()->HasRunEvent(0, SMART_EVENT_SPELLHIT);
        }
        Require(channelApplied && !spellHit && mufunu.IsAlive() && player.GetQuestObjectiveData(FuryQuest, 28753) == 0,
            "The original item aura must be applied but never start the native priest fight");
        std::cout << "EXPECTED_BROKEN 12674 actual item aura applied with no matching priest transition\n";
        return;
    }

    auto& tua = PlacedCreature(map, 28754, 257139);
    auto& hawinni = PlacedCreature(map, 28756, 257196);
    UseHex(player, mufunu);
    Require(mufunu.HasAura(HexxingSpell), "The original item must arm the first encounter");
    player.DealDamage(&mufunu, std::max(mufunu.GetHealth(), mufunu.GetHealth(&player)));
    mufunu.Update(100);
    Require(mufunu.HasAura(52249), "A lethal player blow must begin the first finale");
    Abandon(player, FuryQuest);
    for (uint32 step = 0; step < 20; ++step)
        mufunu.Update(100);
    Require(mufunu.IsAlive() && mufunu.GetHealth() == mufunu.GetMaxHealth() && !mufunu.HasAura(52249) &&
        !player.HasItemCount(HexxingStick), "Abandonment during the finale must restore the priest without credit");
    Accept(player, spirit, FuryQuest);
    Require(player.GetQuestStatus(FuryQuest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(HexxingStick),
        "The original spirit must accept a fresh attempt");
    LootPlayer member(Session(), map, 12674002, spirit.GetPosition());
    InitializePlayer(member, RACE_HUMAN);
    member.SetLevel(75);
    member.SetPhaseMask(2, true);
    member.SetRewardedQuest(12668);
    Accept(member, spirit, FuryQuest);
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(1000, FuryQuest);
    for (LootPlayer* participant : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = participant->GetGUID();
        slot.Class = participant->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        participant->SetGroup(&group, 0);
    }
    struct Encounter { Creature& actor; uint32 objective, hex; };
    for (auto const& encounter : {Encounter{mufunu, 28753, 52249}, Encounter{tua, 28755, 52278}, Encounter{hawinni, 28757, 52287}})
    {
        Creature& priest = encounter.actor;
        MovePlayer(member, priest);
        UseHex(player, priest);
        Require(priest.HasAura(HexxingSpell), "The real hexxing stick must reach each of the three priests");
        Require(!player.GetQuestObjectiveData(FuryQuest, encounter.objective) && priest.IsAlive(),
            "Each hexxed priest must remain alive without credit while the player starts the battle");
        if (&priest == &mufunu)
        {
            ResearchPet pet(player, map);
            pet.setFaction(player.getFaction());
            pet.DealDamage(&priest, std::max(priest.GetHealth(), priest.GetHealth(&pet)));
        }
        else
            player.DealDamage(&priest, std::max(priest.GetHealth(), priest.GetHealth(&player)));

        Tick(player, 100);
        priest.Update(100);
        Require(priest.IsAlive() && priest.HasAura(encounter.hex) && !player.GetQuestObjectiveData(FuryQuest, encounter.objective),
            Trinity::StringFormat("The lethal strike at priest %u must start its real hex finale without early credit", priest.GetEntry()).c_str());
        for (uint32 step = 0; step < 150 && priest.IsAlive(); ++step)
        {
            Tick(player, 100);
            priest.Update(100);
        }
        Tick(player, 150);
        Require(!priest.IsAlive() && player.GetQuestObjectiveData(FuryQuest, encounter.objective) == 1,
            Trinity::StringFormat("Priest %u must die and credit: alive=%u health=%llu max=%llu hex=%u credit=%u",
                priest.GetEntry(), unsigned(priest.IsAlive()), static_cast<unsigned long long>(priest.GetHealth()),
                static_cast<unsigned long long>(priest.GetMaxHealth()), unsigned(priest.HasAura(encounter.hex)),
                unsigned(player.GetQuestObjectiveData(FuryQuest, encounter.objective))).c_str());
        Require(member.GetQuestObjectiveData(FuryQuest, encounter.objective) == 1, "The nearby eligible party member must receive the corresponding credit");
        player.CombatStop(true);
    }
    player.SetGroup(nullptr);
    member.SetGroup(nullptr);
    Require(player.GetQuestStatus(FuryQuest) == QUEST_STATUS_COMPLETE, "All three real kills must finish Hell Hath a Fury");
    Reward(player, spirit, FuryQuest);
    Reward(member, spirit, FuryQuest);
    Require(!player.HasItemCount(HexxingStick), "The original spirit must collect the quest stick after reward");
    std::cout << "PASS 12674 original stick, three lethal strikes and authored hex finales, actual deaths and original turn-in\n";

    Accept(player, spirit, 12675);
    Require(player.GetQuestStatus(12675) == QUEST_STATUS_COMPLETE && player.HasItemCount(39166),
        "One Last Thing must give the original fragments and be ready for delivery");
    player.SetPhaseMask(1, true);
    auto& harkoa = PlacedCreature(map, 28401, 62395);
    Reward(player, harkoa, 12675);
    Require(!player.HasItemCount(39166), "Har'koa must take the actual fragments");
    Accept(player, harkoa, 12684);
    Require(player.GetQuestStatus(12684) == QUEST_STATUS_INCOMPLETE, "Blood of a Dead God must follow the actual delivery");

    for (Rates rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE,
        RATE_DROP_ITEM_EPIC, RATE_DROP_ITEM_LEGENDARY, RATE_DROP_ITEM_ARTIFACT})
        sWorld->setRate(rate, 1000.0f);
    for (uint32 spawn : {50654, 50655, 50656, 50657, 50658, 50659, 50661})
    {
        auto& priest = PlacedCreature(map, 28779, spawn);
        MovePlayer(player, priest);
        player.DealDamage(&priest, std::max(priest.GetHealth(), priest.GetHealth(&player)));
        Tick(player, 150);
        player.SendLoot(priest.GetGUID(), LOOT_CORPSE);
        Loot& loot = priest.IsPersonal() ? player.personalLoot[priest.GetGUID()] : priest.loot;
        WorldPackets::Loot::LootResponse response;
        loot.BuildLootResponse(response, &player, ALL_PERMISSION);
        auto blood = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& item) { return item.Loot.ItemID == 39167; });
        Require(blood != response.Items.end(), "Actual decrepit followers must expose the quest-conditioned blood");
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(loot.GetGUID(), blood->LootListID);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        player.GetSession()->DoLootRelease(priest.GetGUID());
    }
    Require(player.GetQuestStatus(12684) == QUEST_STATUS_COMPLETE && player.GetItemCount(39167) == 7, "Seven original corpse loots must complete the blood quest");
    Reward(player, harkoa, 12684);
    Require(!player.HasItemCount(39167), "Har'koa must take the seven blood items");
    Accept(player, harkoa, 12685);
    Require(player.GetQuestStatus(12685) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(39187),
        "The actual prior rewards must unlock Har'koa's ritual kit");
    std::cout << "PASS 12675 and 12684 native delivery and seven original corpse loots open 12685\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool loginOpen = false, charOpen = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Fury fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{ZulDrakMap,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{ZulDrakMap,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(1024);
        GameTime::UpdateGameTimers();
        LoadFury();
        CheckFury(sConfigMgr->GetBoolDefault("NativeHellHathFury.Original", false));
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    if (charOpen)
        CharacterDatabase.Close();
    if (loginOpen)
        LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
