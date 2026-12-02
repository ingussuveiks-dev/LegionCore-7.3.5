#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

#include "CreatureTextMgr.h"
#include "SmartScriptMgr.h"
#include "SmartAI.h"
#include "TemporarySummon.h"

#ifdef NATIVE_ZULUHED_BASELINE
#include "ZuluhedOriginal.cpp"
#elif defined(NATIVE_NETHERWING_FEEDING_BASELINE)
#include "OriginalNetherwingFeeding.cpp"
#endif

void AddSC_SmartScripts();
void AddSC_terokkar_forest();
void AddSC_quest_spell_scripts();
void AddSC_shadowmoon_valley();

struct NetherwingMoveQueueTag { using Type = void (Map::*)(); friend Type Access(NetherwingMoveQueueTag); };
template struct FixtureAccess<NetherwingMoveQueueTag, &Map::MoveAllCreaturesInMoveList>;

namespace
{
constexpr uint32 CullerQuest = 11868, LaneQuest = 11892, Karen = 25803, Horn = 35293;
constexpr std::array<uint32, 5> DetaParents{11866, CullerQuest, 11872, 11879, 11884};
constexpr uint32 HellfireMap = 530, BurnHorde = 10792, BurnAlliance = 10895, Torch = 31347, BurningTorch = 31346, Beacon = 31739;

void ShadowSixtyTable(char const* table, std::string const& where)
{
    WorldDatabase.DirectExecute(Trinity::StringFormat(
        "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE %s", table, table, where.c_str()).c_str());
}

void LoadOutlandInteractions(bool blood)
{
    std::string const questIds = blood ? "(11515,11526,30052)" : "(10873,30052)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowSixtyTable(table, "ID IN" + questIds);
    ShadowSixtyTable("quest_objectives", "QuestID IN" + questIds);
    ShadowSixtyTable("quest_visual_effect", "ID=251645");
    ShadowSixtyTable("creature", blood ? "map=530 AND guid IN(42679,42680,42681,42682,42718)" :
        "map=530 AND (guid=32242 OR guid BETWEEN 32184 AND 32195)");
    ShadowSixtyTable("creature_queststarter", blood ? "quest=11515" : "quest=10873");
    ShadowSixtyTable("creature_questender", blood ? "quest=11515" : "quest=10873");
    if (blood)
    {
        ShadowSixtyTable("conditions", "SourceTypeOrReferenceId IN(13,17) AND SourceEntry IN(44935,44936)");
        ShadowSixtyTable("smart_scripts", "source_type=0 AND entryorguid=24918");
        ShadowSixtyTable("spell_script_names", "spell_id=44936");
        WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0 WHERE ID=11526");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    if (blood)
        sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    if (blood)
    {
        AddSC_SmartScripts();
        AddSC_quest_spell_scripts();
    }
    else
        AddSC_terokkar_forest();
    sScriptMgr->SwapScriptContext(true);
    if (blood)
    {
        sSmartScriptMgr->LoadSmartAIFromDB();
        sScriptDataStore->ValidateSpellScripts();
        if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
            sConditionMgr->LoadConditions();
    }
}

void CheckTakenInTheNight()
{
    constexpr uint32 Quest = 10873, Web = 22355, Warrior = 22459;
    Map map(HellfireMap, 300, 0, DIFFICULTY_NONE);
    auto& scout = PlacedCreature(map, 22364, 32242);
    LootPlayer player(Session(), map, 10873001, scout.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(67);
    Accept(player, scout, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "Scout Navrin must offer the original rescue");
    std::srand(10873);
    int32 rescued = 0;
    bool petRescue = false, directRescue = false;
    for (uint32 round = 0; round < 10 && rescued < 6; ++round)
    {
        for (uint32 spawn = 32184; spawn <= 32195 && rescued < 6; ++spawn)
        {
            Creature& web = PlacedCreature(map, Web, spawn);
            if (!web.IsAlive())
            {
                web.Respawn(true, 0);
                web.SetRespawnTime(0);
                web.Update(5000);
            }
            Require(web.IsAlive(), "Every real web must be alive before the kill");
            std::list<Creature*> children;
            web.GetCreatureListWithEntryInGrid(children, Warrior, 10.0f);
            std::set<ObjectGuid> prior;
            for (Creature* child : children)
                prior.insert(child->GetGUID());
            MovePlayer(player, web);
            bool const petKill = !petRescue;
            if (petKill)
            {
                ResearchPet pet(player, map);
                pet.setFaction(player.getFaction());
                pet.DealDamage(&web, std::max(web.GetHealth(), web.GetHealth(&pet)));
            }
            else
                player.DealDamage(&web, std::max(web.GetHealth(), web.GetHealth(&player)));
            Tick(player, 150);
            children.clear();
            web.GetCreatureListWithEntryInGrid(children, Warrior, 10.0f);
            auto const count = std::count_if(children.begin(), children.end(), [&](Creature* child)
            {
                return !prior.count(child->GetGUID()) && child->ToTempSummon() &&
                    child->ToTempSummon()->GetSummonerGUID() == web.GetGUID() && child->IsAlive();
            });
            int32 const next = player.GetQuestObjectiveData(Quest, Warrior);
            Require(!web.IsAlive() && next >= rescued && next <= rescued + 1 && (next == rescued || count),
                "A web can award at most one objective after actually freeing its warrior");
            if (next != rescued)
            {
                petRescue |= petKill;
                directRescue |= !petKill;
                rescued = next;
            }
        }
        if (rescued < 6 && player.GetQuestStatus(Quest) != QUEST_STATUS_INCOMPLETE)
            break;
    }
    Require(rescued == 6 && petRescue && directRescue && player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE,
        "Six genuine freed warriors, including both finishing-blow variants, must complete the original quest");
    Reward(player, scout, Quest);
    std::cout << "PASS 10873 six real Netherweb rescues with player and pet kills and Navrin turn-in\n";
}

void CheckBloodForBlood()
{
    constexpr uint32 Quest = 11515, Prior = 11526, Siphon = 34257, Blood = 34259, Initiate = 24918, Emaciated = 24955;
    Map map(HellfireMap, 300, 0, DIFFICULTY_NONE);
    auto& magistrix = PlacedCreature(map, 24937, 42718);
    LootPlayer player(Session(), map, 11515001, magistrix.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    Accept(player, magistrix, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_NONE, "Magistrix Seyla must require the previous quest");
    player.SetRewardedQuest(Prior);
    Accept(player, magistrix, Quest);
    Item* siphon = player.GetItemByEntry(Siphon);
    Require(siphon && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "Seyla must supply the original Fel Siphon");
    auto const* useEffect = siphon->GetTemplate()->Effects.front();
    auto const* spell = sSpellMgr->GetSpellInfo(useEffect->SpellID);
    auto castSiphon = [&](Creature& target)
    {
        MovePlayer(player, target);
        WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
        use.itemGUID = siphon->GetGUID();
        use.bagIndex = siphon->GetBagSlot();
        use.slot = siphon->GetSlot();
        use.Cast.SpellID = spell->Id;
        use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, spell->Id, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
        use.Cast.Target.Flags = TARGET_FLAG_UNIT;
        use.Cast.Target.Unit = target.GetGUID();
        player.GetSession()->HandleUseItemOpcode(use);
        Tick(player, spell->CalcCastTime(&player) + 600);
    };
    auto& first = PlacedCreature(map, Initiate, 42679);
    castSiphon(first);
    Require(first.GetEntry() == Initiate && player.GetQuestObjectiveData(Quest, Emaciated) == 0,
        "Siphon use must require the native Demonic Blood reagent");
    player.AddItem(Blood, 4);
    int32 count = 0;
    for (uint32 spawn : {42679,42680,42681,42682})
    {
        Creature& target = PlacedCreature(map, Initiate, spawn);
        for (uint32 wait = 0; player.HasSpellCooldown(spell->Id) && wait < 20000; wait += 50)
        {
            Sleep(50);
            GameTime::UpdateGameTimers();
            Tick(player, 50);
        }
        castSiphon(target);
        Require(target.GetEntry() == Emaciated && target.IsAlive() && player.GetQuestObjectiveData(Quest, Emaciated) == count &&
            player.GetItemCount(Blood) == 3u - count, "Each siphon must transform one living target, consuming one actual reagent");
        if (!count)
        {
            ResearchPet pet(player, map);
            pet.setFaction(player.getFaction());
            pet.DealDamage(&target, std::max(target.GetHealth(), target.GetHealth(&pet)));
        }
        else
            player.DealDamage(&target, std::max(target.GetHealth(), target.GetHealth(&player)));
        Tick(player, 150);
        Require(!target.IsAlive() && player.GetQuestObjectiveData(Quest, Emaciated) == ++count,
            "Only the actual transformed target's death may award its objective");
    }
    MovePlayer(player, magistrix);
    player.CombatStopWithPets(true);
    Require(magistrix.hasInvolvedQuest(Quest) && player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE,
        "The four deaths must make the original daily reward available from Seyla");
    ChooseReward(player, magistrix, Quest);
    Require(player.IsQuestDailyRewarded(Quest) && player.GetQuestStatus(Quest) == QUEST_STATUS_REWARDED && !player.HasItemCount(Siphon),
        "Seyla must record the daily reward and take back the original siphon");
    Accept(player, magistrix, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_REWARDED && !player.HasItemCount(Siphon),
        "Seyla must not issue another Fel Siphon after the same daily reward");
    std::cout << "PASS 11515 Fel Siphon reagent and transformation, four deaths, pet credit and turn-in\n";
}

void LoadNetherwingFieldRoutes()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowSixtyTable(table, "ID IN(10804,10811,11019,11020,30052)");
    ShadowSixtyTable("quest_objectives", "QuestID IN(10804,10811,11019,11020,30052)");
    ShadowSixtyTable("quest_visual_effect", "ID=251645");
    ShadowSixtyTable("creature", "map=530 AND (guid IN(22658,31242) OR guid BETWEEN 29145 AND 29161 OR guid BETWEEN 31591 AND 31602)");
    ShadowSixtyTable("creature_queststarter", "quest IN(10804,11020)");
    ShadowSixtyTable("creature_questender", "quest IN(10804,11020)");
    ShadowSixtyTable("conditions", "SourceTypeOrReferenceId=13 AND SourceEntry IN(38439,40468)");
    ShadowSixtyTable("creature_text", "CreatureID IN(21648,22252)");
    ShadowSixtyTable("spell_linked_spell", "spell_trigger IN(40214,40468)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0 WHERE ID IN(10811,11019)");
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID IN(10811,11019)");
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
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellLinked();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_shadowmoon_valley();
    sScriptMgr->SwapScriptContext(true);
    sConditionMgr->LoadConditions();
    if (WorldDatabase.Query("SELECT 1 FROM creature_text LIMIT 1"))
        sCreatureTextMgr->LoadCreatureTexts();
}

void PrintNetherwingFieldSpells()
{
    for (uint32 id : {31372,31373,32502,32503})
    {
        auto* item = sObjectMgr->GetItemTemplate(id);
        Require(item != nullptr, "Missing a native Netherwing field item");
        for (auto effect : item->Effects)
            std::cout << "CASE field item=" << id << " spell=" << effect->SpellID << " charges=" << effect->Charges
                << " cooldown=" << effect->CoolDownMSec << " category=" << effect->CategoryCoolDownMSec << '\n';
    }
    for (uint32 id : {38439,38453,38502,40214,40216,40468,42016})
    {
        auto* spell = sSpellMgr->GetSpellInfo(id);
        Require(spell != nullptr, "Missing a native Netherwing field spell");
        std::cout << "CASE field spell=" << id << " cast=" << spell->CalcCastTime()
            << " range=" << spell->GetMaxRange(spell->IsPositive()) << " duration=" << spell->GetDuration()
            << " cooldown=" << spell->Cooldowns.RecoveryTime << " category=" << spell->Cooldowns.CategoryRecoveryTime << '\n';
        for (auto effect : spell->Effects)
            if (effect && effect->IsEffect())
                std::cout << "CASE field effect=" << uint32(effect->EffectIndex) << " type=" << effect->Effect << " aura=" << effect->ApplyAuraName
                    << " targets=" << effect->TargetA.GetTarget() << "," << effect->TargetB.GetTarget()
                    << " misc=" << effect->MiscValue << "," << effect->MiscValueB << " trigger=" << effect->TriggerSpell << '\n';
    }
}

void WaitForFieldSpell(LootPlayer& player, SpellInfo const* spell)
{
    for (uint32 wait = 0; (player.HasSpellCooldown(spell->Id) || player.GetGlobalCooldownMgr().HasGlobalCooldown(spell)) && wait < 70000; wait += 100)
    {
        Sleep(100);
        GameTime::UpdateGameTimers();
        Tick(player, 100);
    }
    Require(!player.HasSpellCooldown(spell->Id) && !player.GetGlobalCooldownMgr().HasGlobalCooldown(spell),
        "The original item cooldown must finish before the next use");
}

void UseNetherwingFieldItem(LootPlayer& player, uint32 itemId, GameObject* target = nullptr)
{
    Item* item = player.GetItemByEntry(itemId);
    Require(item && !item->GetTemplate()->Effects.empty(), "The real Netherwing item must be in the player's bag");
    auto* spell = sSpellMgr->GetSpellInfo(item->GetTemplate()->Effects.front()->SpellID);
    WaitForFieldSpell(player, spell);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = spell->Id;
    static uint32 castCounter = 1;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, spell->Id, castCounter++, SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = target ? TARGET_FLAG_GAMEOBJECT : TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target ? target->GetGUID() : player.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, spell->CalcCastTime(&player) + 600);
}

void CheckSlowDeath()
{
    constexpr uint32 Quest = 11020, Mutton = 32503, Glands = 32502, CampCredit = 23209, Food = 185893;
    Map map(HellfireMap, 300, 0, DIFFICULTY_NONE);
    Creature& giver = PlacedCreature(map, 23141, 22658);
    std::array<Creature*, 12> peons;
    for (uint32 i = 0; i < peons.size(); ++i)
        peons[i] = &PlacedCreature(map, 22252, 31591 + i);
    LootPlayer player(Session(), map, 11020001, giver.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(1015), 3000);
    player.AddAura(40214, &player);
    Accept(player, giver, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_NONE, "Yarzill must require the preceding work order");
    player.SetRewardedQuest(11019);
    Accept(player, giver, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Mutton),
        "Yarzill's original offer must provide his mutton");
    MovePlayer(player, *peons.front());
    UseNetherwingFieldItem(player, Mutton);
    Require(!player.FindNearestGameObject(Food, 15.0f) && player.GetQuestObjectiveData(Quest, CampCredit) == 0,
        "Mutton cannot poison a camp without a Fel Gland");
    player.AddItem(Glands, uint32(peons.size()));
    uint32 poisoned = 0;
    for (Creature* target : peons)
    {
        Require(target->IsAlive(), "A new use must have a living peon");
        MovePlayer(player, *target);
        std::list<GameObject*> before;
        player.GetGameObjectListWithEntryInGrid(before, Food, 20.0f);
        UseNetherwingFieldItem(player, Mutton);
        std::list<GameObject*> after;
        player.GetGameObjectListWithEntryInGrid(after, Food, 20.0f);
        Require(after.size() == before.size() + 1 && player.GetItemCount(Glands) == peons.size() - poisoned - 1 &&
            player.GetQuestObjectiveData(Quest, CampCredit) == poisoned,
            Trinity::StringFormat("Poison cast %u: before=%u after=%u glands=%u credit=%u combat=%u",
                poisoned + 1, unsigned(before.size()), unsigned(after.size()), player.GetItemCount(Glands),
                unsigned(player.GetQuestObjectiveData(Quest, CampCredit)), unsigned(player.isInCombat())).c_str());

        for (uint32 elapsed = 0; elapsed < 30000 && player.GetQuestObjectiveData(Quest, CampCredit) == poisoned; elapsed += 100)
        {
            for (Creature* actor : peons)
                actor->Update(100);
            (map.*Access(NetherwingMoveQueueTag{}))();
            Tick(player, 100);
        }
        ++poisoned;
        Require(!target->IsAlive() && player.GetQuestObjectiveData(Quest, CampCredit) == poisoned,
            "Each native peon poisoning must grant one new credit after death");
    }
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE, "Twelve actual poisonings must complete the original daily");
    ChooseReward(player, giver, Quest);
    Require(player.IsQuestDailyRewarded(Quest) && !player.HasItemCount(Mutton), "Yarzill must record the daily and take back the mutton");
    std::cout << "PASS 11020 disguised admission, original mutton and reagent gating, twelve poisonings and Yarzill turn-in\n";
}

void CheckCrossedNetherwingFood(bool original)
{
    constexpr uint32 Quest = 10804, Carcass = 31372, FeedCredit = 22131, Food = 185155;
    Map map(HellfireMap, 300, 0, DIFFICULTY_NONE);
    Creature& giver = PlacedCreature(map, 22113, 31242);
    Creature& drake = PlacedCreature(map, 21648, 29146);
    LootPlayer first(Session(), map, 61, giver.GetPosition());
    LootPlayer second(Session(), map, 62, giver.GetPosition());
    InitializePlayer(first, RACE_HUMAN);
    InitializePlayer(second, RACE_HUMAN);
    for (LootPlayer* player : {&first, &second})
    {
        player->SetLevel(67);
        Accept(*player, giver, Quest);
        Require(player->GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "Each test player must actually accept Kindness");
        player->AddItem(Carcass, 1);
    }
    Position const above = drake.GetPosition();
    auto place = [&](LootPlayer& player, float x, float y)
    {
        float const ground = map.GetHeight(x, y, above.GetPositionZ() + 2.0f, true, 120.0f);
        Require(ground > INVALID_HEIGHT, "The original food area must have ground support");
        map.PlayerRelocation(&player, x, y, ground, above.GetOrientation());
        player.UpdateZone(3520, 3758);
        UseNetherwingFieldItem(player, Carcass);
        auto* food = player.FindNearestGameObject(Food, 3.0f);
        Require(food && !player.HasItemCount(Carcass), "Each player must actually cast and place their own native carcass");
        return food;
    };
    auto* firstFood = place(first, above.GetPositionX(), above.GetPositionY());
    auto* secondFood = place(second, above.GetPositionX() + 6.0f, above.GetPositionY());
    Require(firstFood->GetGUID() != secondFood->GetGUID(), "The two real casts must create distinct carcasses");
    ObjectGuid const firstGuid = firstFood->GetGUID(), secondGuid = secondFood->GetGUID();
    if (!original)
        Require(firstFood->GetOwnerGUID() == first.GetGUID() && secondFood->GetOwnerGUID() == second.GetGUID(),
            "The native spell must publish both carcasses with their exact owner");
    MovePlayer(first, *secondFood);
    auto pump = [&]
    {
        drake.Update(100);
        (map.*Access(NetherwingMoveQueueTag{}))();
        Tick(first, 100);
        Tick(second, 100);
    };
    for (uint32 elapsed = 0; elapsed < 30000 && !first.GetQuestObjectiveData(Quest, FeedCredit); elapsed += 100)
        pump();
    Require(first.GetQuestObjectiveData(Quest, FeedCredit) == 1 && !second.GetQuestObjectiveData(Quest, FeedCredit),
        "The originally selected drake must feed once for the first player only");
    auto* retained = first.FindNearestGameObject(Food, 15.0f);
    Require(retained && retained->GetGUID() == (original ? firstGuid : secondGuid),
        "The selected drake must consume only the carcass belonging to its actual claimant");
    if (original)
        std::cout << "EXPECTED_BROKEN 10804 originally credited the first player but consumed the second player's carcass\n";
    else
    {
        Abandon(second, Quest);
        Require(!first.FindNearestGameObject(Food, 15.0f), "Abandoning Kindness must clear only the second player's remaining actual carcass");
        std::cout << "PASS 10804 moving to another player's nearby food preserves both actual ownership and credit\n";
    }
}

void CheckKindness()
{
    constexpr uint32 Quest = 10804, Carcass = 31372, Giblets = 31373, FeedCredit = 22131, Food = 185155;
    Map map(HellfireMap, 300, 0, DIFFICULTY_NONE);
    Creature& giver = PlacedCreature(map, 22113, 31242);
    LootPlayer player(Session(), map, 10804001, giver.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(67);
    Accept(player, giver, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "Mordenai must offer the original feeding quest");
    player.AddItem(Giblets, 5);
    UseNetherwingFieldItem(player, Giblets);
    Require(player.GetItemCount(Carcass) == 1 && !player.HasItemCount(Giblets),
        "The original giblets recipe must produce one consumable carcass");

    std::set<ObjectGuid> fed;
    for (uint32 spawn : {29146,29145,29151,29153,29154,29155,29157,29158})
    {
        Creature& drake = PlacedCreature(map, 21648, spawn);
        Position const above = drake.GetPosition();
        float const ground = map.GetHeight(above.GetPositionX(), above.GetPositionY(), above.GetPositionZ() + 2.0f, true, 120.0f);
        Require(ground > INVALID_HEIGHT && above.GetPositionZ() > ground, "The native drake must be flying over usable ground");
        map.PlayerRelocation(&player, above.GetPositionX(), above.GetPositionY(), ground, above.GetOrientation());
        player.UpdateZone(3520, 3758);
        if (!player.HasItemCount(Carcass))
            player.AddItem(Carcass, 1);
        UseNetherwingFieldItem(player, Carcass);
        GameObject* bait = player.FindNearestGameObject(Food, 15.0f);
        Require(bait && !player.HasItemCount(Carcass) && player.GetQuestObjectiveData(Quest, FeedCredit) == fed.size(),
            Trinity::StringFormat("Feeding cast at spawn %u: ground=%f food=%u held=%u credit=%u",
                spawn, ground, unsigned(bool(bait)), player.GetItemCount(Carcass),
                unsigned(player.GetQuestObjectiveData(Quest, FeedCredit))).c_str());
        std::list<Creature*> drakes;
        player.GetCreatureListWithEntryInGrid(drakes, 21648, 110.0f);
        for (uint32 elapsed = 0; elapsed < 30000 && player.GetQuestObjectiveData(Quest, FeedCredit) == fed.size(); elapsed += 100)
        {
            for (Creature* actor : drakes)
                actor->Update(100);
            (map.*Access(NetherwingMoveQueueTag{}))();
            Tick(player, 100);
        }
        auto const fedDrake = std::find_if(drakes.begin(), drakes.end(), [&](Creature* actor)
        {
            return actor->HasAura(38502) && !fed.count(actor->GetGUID());
        });
        Require(fedDrake != drakes.end() && player.GetQuestObjectiveData(Quest, FeedCredit) == fed.size() + 1 &&
            !player.FindNearestGameObject(Food, 15.0f), "One new drake must reach the placed carcass, eat, and grant one credit");
        fed.insert((*fedDrake)->GetGUID());
    }
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE, "Eight genuine feedings must complete the original quest");
    Reward(player, giver, Quest);
    std::cout << "PASS 10804 native giblets recipe, eight placed carcasses, drake movement and Mordenai turn-in\n";
}

void CheckTitaniumPowder()
{
    constexpr uint32 Quest = 14103, Ore = 36910, Powder = 46849, Prospect = 31252;
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowSixtyTable(table, "ID IN(10804,14103,30052)");
    ShadowSixtyTable("quest_objectives", "QuestID IN(10804,14103,30052)");
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID=10804");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET NextQuestID=0 WHERE ID=10804");
    ShadowSixtyTable("quest_visual_effect", "ID=251645");
    ShadowSixtyTable("creature", "map=571 AND guid=44161");
    ShadowSixtyTable("creature_queststarter", "quest=14103");
    ShadowSixtyTable("creature_questender", "quest=14103");
    ShadowSixtyTable("prospecting_loot_template", "Entry=36910");
    Require(bool(WorldDatabase.Query("SELECT 1 FROM prospecting_loot_template WHERE Item=46849 AND Chance>0")),
        "The original Titanium Ore prospecting result must include powder");
    WorldDatabase.DirectExecute("UPDATE prospecting_loot_template SET Chance=100 WHERE Item=46849");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    Require((LootTemplates_Prospecting.*Access(LoadLootTableTag{}))() > 0 && LootTemplates_Prospecting.HaveLootFor(Ore),
        "The original prospecting loot table must load");

    Map map(571, 300, 0, DIFFICULTY_NONE);
    Creature& giver = PlacedCreature(map, 28701, 44161);
    LootPlayer player(Session(), map, 14103001, giver.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(65);
    Accept(player, giver, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_NONE, "Timothy Jones must require Jewelcrafting");
    player.SetSkill(SKILL_JEWELCRAFTING, 1, 1, 75);
    Accept(player, giver, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "The original offer accepts a jewelcrafter");
    player.AddItem(Ore, 5);
    Item* ore = player.GetItemByEntry(Ore);
    auto* spell = sSpellMgr->GetSpellInfo(Prospect);
    Require(ore && spell, "Titanium Ore and the original Prospecting spell must exist");
    auto prospect = [&](Item* item)
    {
        WaitForFieldSpell(player, spell);
        SpellCastTargets targets;
        targets.SetItemTarget(item);
        SpellCastResult const cast = player.CastSpell(targets, spell, nullptr, TRIGGERED_NONE);
        Tick(player, spell->CalcCastTime(&player) + 600);
        return cast;
    };
    Require(prospect(ore) == SPELL_FAILED_LOW_CASTLEVEL && player.GetItemCount(Ore) == 5 && !player.GetLootGUID(),
        "The quest offer cannot bypass the actual ore's prospecting skill requirement");
    player.SetSkill(SKILL_JEWELCRAFTING, 6, 450, 450);
    for (uint32 batch = 0; batch < 10 && player.GetItemCount(Powder) < 10; ++batch)
    {
        if (batch)
        {
            player.AddItem(Ore, 5);
            ore = player.GetItemByEntry(Ore);
        }
        Require(ore != nullptr, "The original player ore stack must exist");
        SpellCastResult const cast = prospect(ore);
        Require(cast == SPELL_CAST_OK && player.GetLootGUID() == ore->GetGUID() && player.GetItemCount(Ore) == 5,
            Trinity::StringFormat("Titanium batch %u: cast=%u loot=%u ore=%u skill=%u", batch, unsigned(cast),
                unsigned(player.GetLootGUID() == ore->GetGUID()), player.GetItemCount(Ore), player.GetSkillValue(SKILL_JEWELCRAFTING)).c_str());
        Loot& loot = player.personalLoot.at(ore->GetGUID());
        WorldPackets::Loot::LootResponse response;
        loot.BuildLootResponse(response, &player, OWNER_PERMISSION);
        auto slot = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& entry) { return entry.Loot.ItemID == Powder; });
        Require(slot != response.Items.end(), "Prospecting must generate the original Titanium Powder slot");
        uint32 const before = player.GetItemCount(Powder);
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(loot.GetGUID(), slot->LootListID);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        Require(player.GetItemCount(Powder) > before, "The native prospecting loot slot must store powder");
        WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
        release.Unit = ore->GetGUID();
        player.GetSession()->HandleLootRelease(release);
        Require(!player.HasItemCount(Ore), "Closing the actual prospecting loot consumes five ore");
    }
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE && player.GetItemCount(Powder) >= 10,
        "The genuine prospecting powder must complete the original quest");
    uint32 const beforeReward = player.GetItemCount(Powder);
    Reward(player, giver, Quest);
    Require(player.GetItemCount(Powder) == beforeReward - 10, "Timothy Jones must take exactly ten powder");
    std::cout << "PASS 14103 skill-gated admission, original prospecting loot, five ore per batch and Timothy Jones turn-in\n";
}

void CheckZuluhed(bool original)
{
    constexpr uint32 Quest = 10866, Karynaku = 22112, Boss = 11980, Key = 31664, Chain = 185156;
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowSixtyTable(table, "ID IN(10858,10866,10870,30052)");
    ShadowSixtyTable("quest_objectives", "QuestID IN(10858,10866,10870,30052)");
    ShadowSixtyTable("quest_visual_effect", "ID=251645");
    ShadowSixtyTable("creature", "map=530 AND guid=31241");
    ShadowSixtyTable("gameobject", "map=530 AND guid=11267");
    ShadowSixtyTable("creature_queststarter", "quest IN(10866,10870)");
    ShadowSixtyTable("creature_questender", "quest IN(10866,10870)");
    ShadowSixtyTable("creature_loot_template", "Entry=11980 AND Item=31664");
    ShadowSixtyTable("spell_script_names", "spell_id=38790");
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID IN(10858,10870)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0 WHERE ID=10858");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET NextQuestID=0 WHERE ID=10870");
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Item=31664");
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
    sObjectMgr->LoadGameobjects();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_shadowmoon_valley();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 1, "The original boss's key loot must load");

    Map map(HellfireMap, 300, 0, DIFFICULTY_NONE);
    Creature& giver = PlacedCreature(map, Karynaku, 31241);
    GameObject& chain = PlacedObject(map, 11267);
    Require(chain.GetEntry() == Chain && chain.GetGOInfo()->GetLockId() == 1724, "The original placed locked chains must load");
    LootPlayer player(Session(), map, 10866001, giver.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    Accept(player, giver, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_NONE, "Zuluhed must require the preceding work for Neltharaku");
    player.SetRewardedQuest(10858);
    Accept(player, giver, Quest);
    Creature* boss = giver.FindNearestCreature(Boss, 100.0f);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && boss && boss->IsAlive(), "The real offer must summon Zuluhed");
    if (!original)
    {
        MovePlayer(player, chain);
        player.AddItem(Key, 1);
        LootState const before = chain.getLootState();
        UseNetherwingFieldItem(player, Key, &chain);
        Require(player.HasItemCount(Key) && chain.getLootState() == before && !player.GetQuestObjectiveData(Quest, Karynaku),
            Trinity::StringFormat("An early key cannot open the chains: held=%u lock state=%u credit=%u",
                player.GetItemCount(Key), unsigned(chain.getLootState()), unsigned(player.GetQuestObjectiveData(Quest, Karynaku))).c_str());
        player.DestroyItemCount(Key, 1, true);
    }
    MovePlayer(player, *boss);
    {
        ResearchPet pet(player, map);
        pet.setFaction(player.getFaction());
        pet.DealDamage(boss, std::max(boss->GetHealth(), boss->GetHealth(&pet)));
    }
    Tick(player, 150);
    Require(!boss->IsAlive() && player.GetQuestObjectiveData(Quest, Boss) == 1 &&
        !player.GetQuestObjectiveData(Quest, Karynaku), "The original boss's real pet kill must award its objective before unlocking");
    player.SendLoot(boss->GetGUID(), LOOT_CORPSE);
    Loot& loot = boss->IsPersonal() ? player.personalLoot[boss->GetGUID()] : boss->loot;
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    auto key = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& slot) { return slot.Loot.ItemID == Key; });
    Require(key != response.Items.end(), "Zuluhed must actually drop his key");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot.GetGUID(), key->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->DoLootRelease(boss->GetGUID());
    Require(player.HasItemCount(Key), "The original key must be stored in the player's bag");
    if (!original)
    {
        LootState const before = chain.getLootState();
        UseNetherwingFieldItem(player, Key, &chain);
        Require(player.HasItemCount(Key) && chain.getLootState() == before && !player.GetQuestObjectiveData(Quest, Karynaku),
            Trinity::StringFormat("Distant key use: distance=%f key held=%u lock state=%u credit=%u",
                player.GetDistance(&chain), player.GetItemCount(Key), unsigned(chain.getLootState()),
                unsigned(player.GetQuestObjectiveData(Quest, Karynaku))).c_str());
    }
    MovePlayer(player, chain);
    player.CombatStopWithPets(true);
    UseNetherwingFieldItem(player, Key, &chain);
    int32 const credit = player.GetQuestObjectiveData(Quest, Karynaku);
    if (original)
    {
        std::cout << "CASE original chains credit=" << credit << " key held=" << player.HasItemCount(Key)
            << " lock state=" << uint32(chain.getLootState()) << '\n';
        Require(!credit && !player.HasItemCount(Key) && chain.getLootState() == GO_ACTIVATED,
            "The original lock must activate and consume its real key despite missing the creature objective");
        std::cout << "EXPECTED_BROKEN 10866 the legitimate key use cannot credit Karynaku\n";
        return;
    }
    Require(credit == 1 && player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE && !player.HasItemCount(Key) &&
        chain.getLootState() == GO_ACTIVATED,
        Trinity::StringFormat("Opening chains: credit=%u quest=%u item=%u lock=%u distance=%f limit=%f LOS=%u",
            unsigned(credit), unsigned(player.GetQuestStatus(Quest)), player.GetItemCount(Key), unsigned(chain.getLootState()),
            player.GetDistance(&chain), chain.GetInteractionDistance(), unsigned(player.IsWithinLOSInMap(&chain))).c_str());
    Reward(player, giver, Quest);
    std::cout << "PASS 10866 native acceptance, pet kill, original key loot, chains and Karynaku turn-in\n";
}

void LoadCullerQuestData()
{
    // Include one existing visual-bearing quest so the native loader has a real visual row.
    std::string const questIds = "(11864,11865,11866,11867,11868,11869,11870,11871,11872,11876,11878,11879,11884,11892,30052)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowSixtyTable(table, "ID IN" + questIds);
    ShadowSixtyTable("quest_objectives", "QuestID IN" + questIds);
    ShadowSixtyTable("quest_visual_effect", "ID IN (SELECT ID FROM legion_world.quest_objectives WHERE QuestID IN" + questIds + ")");
    ShadowSixtyTable("creature_queststarter", "quest IN(11868,11892)");
    ShadowSixtyTable("creature_questender", "quest IN(11868,11892)");
    ShadowSixtyTable("creature", "map=571 AND guid IN(59102,74701,74703)");
    ShadowSixtyTable("smart_scripts", "source_type=0 AND entryorguid=25803");
    ShadowSixtyTable("creature_loot_template", "Entry=25803");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Original Karen loot must load");
}

void CheckCuller(Races race, bool petKill, bool original)
{
    Map map(BoreanMap, 300, 0, DIFFICULTY_NONE);
    auto& zaza = PlacedCreature(map, 25811, 74703);
    auto& lathorius = PlacedCreature(map, 25809, 74701);
    auto& karen = PlacedCreature(map, Karen, 59102);
    Require(sSmartScriptMgr->GetScript(Karen, SMART_SCRIPT_TYPE_CREATURE).size() == 3, "The three original combat rows must load");
    bool const hasCombatScript = dynamic_cast<SmartAI*>(karen.AI()) != nullptr;
    if (original)
    {
        Require(!hasCombatScript, "The original template must leave Karen's existing SmartAI rows unused");
        std::cout << "EXPECTED_BROKEN 11868 Karen's three authored events did not initialize on spawn 59102\n";
    }
    else
        Require(hasCombatScript, "The restored Karen combat script must initialize");
    Group group;
    LootPlayer player(Session(), map, 11868000 + race, zaza.GetPosition());
    LootPlayer member(Session(), map, 11868100 + race, zaza.GetPosition());
    LootPlayer outsider(Session(), map, 11868200 + race, zaza.GetPosition());
    for (LootPlayer* p : {&player, &member, &outsider})
        InitializePlayer(*p, race);

    auto followUp = sQuestDataStore->GetQuestTemplate(LaneQuest);
    Require(followUp && lathorius.hasQuest(LaneQuest) && lathorius.hasInvolvedQuest(LaneQuest) &&
        followUp->prevQuests.size() == DetaParents.size(), "Harold Lane needs the loaded five-way quest chain at Lathorius");
    for (uint32 parent : DetaParents)
    {
        auto quest = sQuestDataStore->GetQuestTemplate(parent);
        Require(quest && quest->ExclusiveGroup == -11884 &&
            std::find(followUp->prevQuests.begin(), followUp->prevQuests.end(), int32(parent)) != followUp->prevQuests.end(),
            "The original negative group and forward quest edge must reach Harold Lane");
    }

    Accept(player, zaza, CullerQuest);
    Require(player.GetQuestStatus(CullerQuest) == QUEST_STATUS_NONE, "Unfit for Death must be rewarded first");
    for (LootPlayer* p : {&player, &member})
    {
        p->SetRewardedQuest(Unfit);
        Accept(*p, zaza, CullerQuest);
        Require(p->GetQuestStatus(CullerQuest) == QUEST_STATUS_INCOMPLETE &&
            !p->GetQuestObjectiveData(CullerQuest, Karen), "Culler acceptance must begin before the real kill");
    }
    for (uint32 parent : DetaParents)
        if (parent != CullerQuest)
            member.SetRewardedQuest(parent);
    Accept(member, lathorius, LaneQuest);
    Require(member.GetQuestStatus(LaneQuest) == QUEST_STATUS_NONE && !member.HasItemCount(Horn),
        "Other four rewards cannot bypass the Culler reward");

    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(1000, 11868);
    for (LootPlayer* p : {&player, &member, &outsider})
    {
        Group::MemberSlot slot;
        slot.Guid = p->GetGUID();
        slot.Class = p->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        p->SetGroup(&group, 0);
        MovePlayer(*p, karen);
    }
    if (petKill)
    {
        ResearchPet pet(player, map);
        pet.setFaction(player.getFaction());
        pet.DealDamage(&karen, std::max(karen.GetHealth(), karen.GetHealth(&pet)));
        Tick(player, 150);
        Tick(member, 150);
    }
    else
    {
        player.DealDamage(&karen, std::max(karen.GetHealth(), karen.GetHealth(&player)));
        Tick(player, 150);
        Tick(member, 150);
    }
    Require(!karen.IsAlive() && player.GetQuestObjectiveData(CullerQuest, Karen) == 1 &&
        member.GetQuestObjectiveData(CullerQuest, Karen) == 1 && outsider.GetQuestStatus(CullerQuest) == QUEST_STATUS_NONE,
        "One real player or pet kill must award only the eligible player and group member");
    Require(!member.CanTakeQuest(followUp, false), "A completed Culler objective cannot replace its actual reward");
    for (LootPlayer* p : {&player, &member, &outsider})
        p->SetGroup(nullptr);

    Reward(player, zaza, CullerQuest);
    Accept(player, lathorius, LaneQuest);
    Require(player.GetQuestStatus(LaneQuest) == QUEST_STATUS_NONE && !player.HasItemCount(Horn),
        "Culler alone cannot open Harold Lane");
    Reward(member, zaza, CullerQuest);
    Accept(member, lathorius, LaneQuest);
    Require(member.GetQuestStatus(LaneQuest) == QUEST_STATUS_INCOMPLETE && member.GetItemCount(Horn) == 1,
        "All five rewards must open the original Lathorius offer and provide the horn");
    std::cout << "PASS 11868 race=" << race << " pet=" << petKill
        << " native Zaza admission, group credit and reward; five-way 11892 admission and horn\n";
}

void PrintZethCatalog()
{
    sObjectMgr->LoadItemTemplates();
    for (uint32 entry : {31346u,31347u,31739u})
    {
        auto item = sObjectMgr->GetItemTemplate(entry);
        Require(item != nullptr, "Missing a native Zeth'Gor item");
        for (auto effect : item->Effects)
            std::cout << "CASE item=" << entry << " spell=" << effect->SpellID << " charges=" << effect->Charges
                << " cooldown=" << effect->CoolDownMSec << " categoryCooldown=" << effect->CategoryCoolDownMSec << '\n';
    }
    for (uint32 entry : {38345u,35724u,36372u,36373u,36374u,34386u,39106u,39107u,39108u,36302u})
    {
        auto spell = sSpellMgr->GetSpellInfo(entry);
        if (!spell)
            continue;
        std::cout << "CASE spell=" << entry << " focus=" << spell->CastingReq.RequiresSpellFocus
            << " cast=" << spell->CalcCastTime() << " range=" << spell->GetMaxRange(spell->IsPositive()) << '\n';
        for (auto effect : spell->Effects)
            if (effect && effect->IsEffect())
                std::cout << "CASE effect=" << uint32(effect->EffectIndex) << " type=" << effect->Effect
                    << " targets=" << effect->TargetA.GetTarget() << "," << effect->TargetB.GetTarget()
                    << " item=" << effect->ItemType << " misc=" << effect->MiscValue
                    << " trigger=" << effect->TriggerSpell << '\n';
    }
}

void LoadZethQuestData()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowSixtyTable(table, "ID IN(10792,10809,10895,30052)");
    ShadowSixtyTable("quest_objectives", "QuestID IN(10792,10809,10895,30052)");
    ShadowSixtyTable("quest_visual_effect", "ID=251645");
    ShadowSixtyTable("creature_queststarter", "quest IN(10792,10895)");
    ShadowSixtyTable("creature_questender", "quest IN(10792,10895)");
    ShadowSixtyTable("creature", "map=530 AND (guid IN(23008,31238,27851,32302,27910,32299,32300,32301,27116,27120,27124,27128) "
        "OR (id=16907 AND areaId=3582))");
    ShadowSixtyTable("gameobject", "map=530 AND guid IN(42801,42804,42805,42806,42807)");
    ShadowSixtyTable("smart_scripts", "(source_type=0 AND entryorguid IN(20813,20814,20815,20816,21170,21173,21182,22401,22402,22403,22404,22405,22406)) "
        "OR (source_type=9 AND entryorguid BETWEEN 2117300 AND 2117303)");
    ShadowSixtyTable("waypoints", "entry IN(21182,22401,22402,22403,2117000,2117001,2117002,2117003,"
        "2240400,2240401,2240402,2240403,2240500,2240501,2240502,2240503,2240600,2240601,2240602)");
    ShadowSixtyTable("creature_loot_template", "Entry=16907 AND Item=31347");
    ShadowSixtyTable("conditions", "(SourceTypeOrReferenceId=1 AND SourceGroup=16907 AND SourceEntry=31347) "
        "OR (SourceTypeOrReferenceId=13 AND SourceEntry IN(35724,36374)) OR (SourceTypeOrReferenceId=17 AND SourceEntry IN(38345,35724,36374))");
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
    sObjectMgr->LoadGameobjects();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 1, "The original quest-only torch loot must load");
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
}

void UseZethItem(LootPlayer& player, uint32 entry, uint32 spellId)
{
    Item* item = player.GetItemByEntry(entry);
    auto spell = sSpellMgr->GetSpellInfo(spellId);
    Require(item && item->IsInWorld() && spell, "Original quest item and cast must be available");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = spellId;
    auto const& effects = item->GetTemplate()->Effects;
    auto effect = std::find_if(effects.begin(), effects.end(), [spellId](auto data) { return uint32(data->SpellID) == spellId; });
    Require(effect != effects.end(), "The native item must carry this use effect");
    int32 cooldown = (*effect)->CoolDownMSec;
    int32 categoryCooldown = (*effect)->CategoryCoolDownMSec;
    if (cooldown < 0 && categoryCooldown < 0)
    {
        cooldown = spell->Cooldowns.RecoveryTime;
        categoryCooldown = spell->Cooldowns.CategoryRecoveryTime;
    }
    int32 const wait = std::max({int32(spell->Cooldowns.StartRecoveryTime), cooldown, categoryCooldown, 0});
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, spell->CalcCastTime(&player) + 600);
    Sleep(wait + 250);
    GameTime::UpdateGameTimers();
}

bool LootTorch(LootPlayer& player, Creature& peon)
{
    MovePlayer(player, peon);
    player.DealDamage(&peon, std::max(peon.GetHealth(), peon.GetHealth(&player)));
    Tick(player, 150);
    Require(!peon.IsAlive(), "The real peon must die before its torch can be looted");
    player.SendLoot(peon.GetGUID(), LOOT_CORPSE);
    Loot& loot = peon.IsPersonal() ? player.personalLoot[peon.GetGUID()] : peon.loot;
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    auto torch = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& slot) { return slot.Loot.ItemID == Torch; });
    bool const available = torch != response.Items.end();
    if (available)
    {
        uint32 const before = player.GetItemCount(Torch);
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(loot.GetGUID(), torch->LootListID);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        Require(player.GetItemCount(Torch) == before + 1, "The native corpse slot must store one torch");
    }
    player.GetSession()->DoLootRelease(peon.GetGUID());
    return available;
}

void CheckHordeZeth(bool original)
{
    Map map(HellfireMap, 300, 0, DIFFICULTY_NONE);
    auto& captain = PlacedCreature(map, 22107, 31238);
    LootPlayer player(Session(), map, 10792001, captain.GetPosition());
    InitializePlayer(player, RACE_ORC);
    player.SetLevel(63);
    Accept(player, captain, BurnHorde);
    Require(player.GetQuestStatus(BurnHorde) == QUEST_STATUS_NONE, "Kruush's bounty must be rewarded first");
    Require(!LootTorch(player, PlacedCreature(map, 16907, 12489)), "The peon must not drop a quest torch before acceptance");
    player.SetRewardedQuest(10809);
    Accept(player, captain, BurnHorde);
    Require(player.GetQuestStatus(BurnHorde) == QUEST_STATUS_INCOMPLETE, "Darkhowl must accept the original Horde quest");
    if (original)
    {
        Require(!player.HasQuestForItem(Torch) && !LootTorch(player, PlacedCreature(map, 16907, 12490)),
            "The original quest must show the missing native torch eligibility");
        std::cout << "EXPECTED_BROKEN 10792 the accepted quest could not expose a quest-only torch from a real peon\n";
        return;
    }

    Require(player.HasQuestForItem(Torch), "An accepted attempt must be eligible to loot torches");
    uint32 nextPeon = 12490;
    for (; nextPeon <= 12510 && player.GetItemCount(Torch) < 4; ++nextPeon)
        LootTorch(player, PlacedCreature(map, 16907, nextPeon));
    Require(player.GetItemCount(Torch) == 4, "Four original torches must be obtainable through native corpse loot");
    auto& forge = PlacedObject(map, 42801);
    Require(forge.GetEntry() == 300116, "The installed forge focus must be loaded");
    MovePlayer(player, captain);
    UseZethItem(player, Torch, 38345);
    Require(player.GetItemCount(Torch) == 4 && !player.HasItemCount(BurningTorch), "Using a torch away from the forge must preserve it");
    MovePlayer(player, forge);
    UseZethItem(player, Torch, 38345);
    Require(player.GetItemCount(Torch) == 3 && player.GetItemCount(BurningTorch) == 1, "The original forge must convert one torch");
    Abandon(player, BurnHorde);
    Require(!player.HasItemCount(Torch) && !player.HasItemCount(BurningTorch), "Abandonment must remove both forms of the quest torch");
    Accept(player, captain, BurnHorde);
    Require(player.GetQuestStatus(BurnHorde) == QUEST_STATUS_INCOMPLETE, "Darkhowl must allow another attempt");
    for (; nextPeon <= 12510 && player.GetItemCount(Torch) < 4; ++nextPeon)
        LootTorch(player, PlacedCreature(map, 16907, nextPeon));
    Require(player.GetItemCount(Torch) == 4, "A new attempt must be able to loot four live peon torches");
    MovePlayer(player, forge);
    for (uint32 count = 1; count <= 4; ++count)
    {
        UseZethItem(player, Torch, 38345);
        Require(player.GetItemCount(Torch) == 4 - count && player.GetItemCount(BurningTorch) == count,
            "Native forge casting must consume one torch and create one burning torch");
    }
    MovePlayer(player, captain);
    UseZethItem(player, BurningTorch, 35724);
    Require(player.GetItemCount(BurningTorch) == 4, "Missing a building must preserve the burning torch");

    for (auto [entry, guid] : std::array<std::pair<uint32, uint32>,4>{{{20813,27116},{20815,27124},{20816,27128},{20814,27120}}})
    {
        auto& marker = PlacedCreature(map, entry, guid);
        Require(dynamic_cast<SmartAI*>(marker.AI()) != nullptr, "The exact building credit actor must run SmartAI");
        MovePlayer(player, marker);
        uint32 const before = player.GetItemCount(BurningTorch);
        UseZethItem(player, BurningTorch, 35724);
        std::cout << "CASE building=" << entry << " credit=" << player.GetQuestObjectiveData(BurnHorde, entry)
            << " distance=" << player.GetDistance(&marker) << " torches=" << player.GetItemCount(BurningTorch) << std::endl;
        Require(player.GetQuestObjectiveData(BurnHorde, entry) == 1 && player.GetItemCount(BurningTorch) + 1 == before,
            "A native throw must consume one actual torch and give the matching building credit");
    }
    Require(player.GetQuestStatus(BurnHorde) == QUEST_STATUS_COMPLETE, "All four buildings must complete the original quest");
    Reward(player, captain, BurnHorde);
    std::cout << "PASS 10792 native peon loot, forge conversion, four building casts and turn-in\n";
}

void CheckAllianceZeth()
{
    Map map(HellfireMap, 300, 0, DIFFICULTY_NONE);
    auto& commander = PlacedCreature(map, 19409, 23008);
    PlacedCreature(map, 21173, 27851);
    PlacedCreature(map, 21173, 32302);
    LootPlayer player(Session(), map, 10895001, commander.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(63);
    Accept(player, commander, BurnAlliance);
    Require(player.GetQuestStatus(BurnAlliance) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Beacon) == 1,
        "Dabir'ee must supply one original smoke beacon");
    UseZethItem(player, Beacon, 36374);
    Require(!player.GetQuestObjectiveData(BurnAlliance, 22401), "A beacon away from a tower must not credit the quest");
    for (auto [entry, markerGuid, focusGuid] : std::array<std::tuple<uint32,uint32,uint32>,4>{
        {{21182,27910,42806},{22401,32299,42807},{22402,32300,42804},{22403,32301,42805}}})
    {
        auto& marker = PlacedCreature(map, entry, markerGuid);
        auto& focus = PlacedObject(map, focusGuid);
        Require(focus.GetEntry() == 300120 && dynamic_cast<SmartAI*>(marker.AI()) != nullptr,
            "Each real tower must have its installed focus and credit actor");
        MovePlayer(player, focus);
        UseZethItem(player, Beacon, 36374);
        auto spell = sSpellMgr->GetSpellInfo(36374);
        float const range = spell->GetMaxRange(spell->IsPositive());
        std::cout << "CASE tower=" << entry << " credit=" << player.GetQuestObjectiveData(BurnAlliance, entry)
            << " distance=" << player.GetDistance(&marker) << " nativeRange=" << range
            << " LOS=" << player.IsWithinLOSInMap(&marker) << " focusDistance=" << player.GetDistance(&focus)
            << " focusSpawned=" << focus.isSpawned() << " markerAlive=" << marker.IsAlive()
            << " samePhase=" << player.InSamePhase(&marker)
            << " smoke=" << bool(focus.FindNearestGameObject(184661, 12.0f))
            << " fire=" << bool(marker.FindNearestGameObject(183816, 15.0f)) << std::endl;
        Require(player.GetQuestObjectiveData(BurnAlliance, entry) == 1 && player.GetItemCount(Beacon) == 1,
            "Each focus and marker must credit one tower through the actual reusable beacon spell");
        Require(focus.FindNearestGameObject(184661, 12.0f) && marker.FindNearestGameObject(183816, 15.0f),
            "The native smoke beacon and marker fire must be published");
    }
    Require(player.GetQuestStatus(BurnAlliance) == QUEST_STATUS_COMPLETE, "All four towers must complete the original quest");
    Reward(player, commander, BurnAlliance);
    Require(!player.HasItemCount(Beacon), "Dabir'ee must take back the supplied beacon");
    std::cout << "PASS 10895 native beacon focus, four tower credits, smoke/fire objects and turn-in\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool closeLogin = false;
    bool closeCharacters = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        if (sConfigMgr->GetBoolDefault("NativeLevelSixtyRoutes.ZethGorCatalog", false))
            PrintZethCatalog();
        else
        {
            Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
            auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
            auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
            Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
                chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private level-sixty fixture databases");
            LoginDatabase.SetConnectionInfo(login, 1, 1);
            Require(!LoginDatabase.Open(), "Private login pool failed to open");
            closeLogin = true;
            Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
            CharacterDatabase.SetConnectionInfo(chars, 1, 1);
            Require(!CharacterDatabase.Open(), "Private character pool failed to open");
            closeCharacters = true;
            Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
            bool const zeth = sConfigMgr->GetBoolDefault("NativeLevelSixtyRoutes.ZethGorBurn", false);
            bool const taken = sConfigMgr->GetBoolDefault("NativeLevelSixtyRoutes.Taken", false);
            bool const blood = sConfigMgr->GetBoolDefault("NativeLevelSixtyRoutes.Blood", false);
            bool const feeding = sConfigMgr->GetBoolDefault("NativeLevelSixtyRoutes.Feeding", false);
            bool const mutton = sConfigMgr->GetBoolDefault("NativeLevelSixtyRoutes.Mutton", false);
            bool const powder = sConfigMgr->GetBoolDefault("NativeLevelSixtyRoutes.Powder", false);
            bool const zuluhed = sConfigMgr->GetBoolDefault("NativeLevelSixtyRoutes.Zuluhed", false);
            uint32 const mapId = powder ? 571 : zeth || taken || blood || feeding || mutton || zuluhed ? HellfireMap : BoreanMap;
            dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{mapId,{}}});
            MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{mapId,{}}});
            HashMapHolder<Player>::SetSize(32);
            HashMapHolder<GameObject>::SetSize(32);
            GameTime::UpdateGameTimers();
            if (powder)
                CheckTitaniumPowder();
            else if (zuluhed)
            {
                LoadGameObjectModelList(argv[2]);
                CheckZuluhed(sConfigMgr->GetBoolDefault("NativeLevelSixtyRoutes.ZuluhedOriginal", false));
            }
            else if (feeding || mutton)
            {
                LoadGameObjectModelList(argv[2]);
                LoadNetherwingFieldRoutes();
                PrintNetherwingFieldSpells();
                if (feeding)
                {
                    bool const original = sConfigMgr->GetBoolDefault("NativeLevelSixtyRoutes.FeedingBaseline", false);
                    CheckCrossedNetherwingFood(original);
                    if (!original)
                        CheckKindness();
                }
                else
                    CheckSlowDeath();
            }
            else if (taken || blood)
            {
                LoadOutlandInteractions(blood);
                if (blood)
                    CheckBloodForBlood();
                else
                    CheckTakenInTheNight();
            }
            else if (zeth)
            {
                LoadZethQuestData();
                bool const original = sConfigMgr->GetBoolDefault("NativeLevelSixtyRoutes.ZethGorBaseline", false);
                CheckHordeZeth(original);
                if (!original)
                    CheckAllianceZeth();
            }
            else
            {
                LoadCullerQuestData();
                bool const original = sConfigMgr->GetBoolDefault("NativeLevelSixtyRoutes.CullerBaseline", false);
                CheckCuller(RACE_HUMAN, true, original);
                CheckCuller(RACE_ORC, false, original);
            }
        }
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    if (closeCharacters)
        CharacterDatabase.Close();
    if (closeLogin)
        LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}
