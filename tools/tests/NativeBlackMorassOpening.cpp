#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#undef BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "MapInstanced.h"
#include "InstanceScript.h"
#include "CreatureTextMgr.h"
#include "../../src/server/scripts/Kalimdor/CavernsOfTime/DarkPortal/dark_portal.h"

void AddSC_instance_dark_portal();
void AddSC_dark_portal();
void AddSC_boss_chrono_lord_deja();
void AddSC_boss_temporus();
void AddSC_boss_aeonus();

namespace
{
constexpr uint32 BlackMorass = 10296;
constexpr uint32 Beacon = 24289;
constexpr uint32 ApprenticeKey = 24489;
constexpr uint32 TimeRift = 17838;
constexpr uint32 AeonusCorruption = 37853;

void LoadMorass()
{
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(9836,10285,10296,10297,29673)");
    LoadBarrensQuests(query.c_str(), 5);
    auto provided = WorldDatabase.Query("SELECT ProvidedItemCount,SpecialFlags FROM quest_template_addon WHERE ID=10297");
    Require(provided && provided->Fetch()[0].GetUInt32() == 1 && (provided->Fetch()[1].GetUInt32() & 2),
        "The opening quest must keep its provided item and native exploration/event flag");
    auto* opening = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(QUEST_OPENING_PORTAL));
    opening->SourceItemIdCount = provided->Fetch()[0].GetUInt32();
    opening->SetSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT);
    auto keyData = WorldDatabase.Query("SELECT ProvidedItemCount,SpecialFlags FROM quest_template_addon WHERE ID=9836");
    Require(keyData && keyData->Fetch()[0].GetUInt32() == 1 && (keyData->Fetch()[1].GetUInt32() & 2),
        "The Master's Touch must keep its provided key and event flag");
    auto* mastersTouch = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(QUEST_MASTER_TOUCH));
    mastersTouch->SourceItemIdCount = keyData->Fetch()[0].GetUInt32();
    mastersTouch->SetSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(5438,5251)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=269");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(9836,10296,10297)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(9836,10296,10297)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(17839,17879,17880,17881,21104)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry IN(31326,31387,31556,37853)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadInstanceTemplate();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_dark_portal();
    AddSC_dark_portal();
    AddSC_boss_chrono_lord_deja();
    AddSC_boss_temporus();
    AddSC_boss_aeonus();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sConditionMgr->LoadConditions();
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{269,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{269,{}}});
}

Creature& OriginalActor(LootPlayer& player, uint32 entry, uint64 guid)
{
    auto placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->id == entry && placement->mapid == 269, "Original Black Morass placement is missing");
    player.GetMap()->LoadGrid(placement->posX, placement->posY);
    Move(player, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto* actor = player.FindNearestCreature(entry, 10.0f);
    Require(actor && actor->GetDBTableGUIDLow() == guid && actor->IsAlive(), "The original Black Morass actor did not publish");
    return *actor;
}

Creature& RiftOwnedBy(Creature& medivh, ObjectGuid previous)
{
    std::list<Creature*> rifts;
    medivh.GetCreatureListWithEntryInGrid(rifts, TimeRift, 300.0f);
    auto rift = std::find_if(rifts.begin(), rifts.end(), [&](Creature const* actor)
    {
        auto summon = actor->ToTempSummon();
        return actor->GetGUID() != previous && actor->IsAlive() && summon && summon->GetSummonerGUID() == medivh.GetGUID();
    });
    Require(rift != rifts.end(), "Medivh did not publish an actual new Time Rift");
    return **rift;
}

Creature& BossOwnedBy(Creature& rift, uint32 wave)
{
    std::list<Creature*> bosses;
    for (uint32 entry : {C_RKEEP, C_RLORD, C_DEJA, C_TEMPO, C_AEONUS})
        rift.GetCreatureListWithEntryInGridAppend(bosses, entry, 40.0f);
    auto boss = std::find_if(bosses.begin(), bosses.end(), [&](Creature const* actor)
    {
        auto summon = actor->ToTempSummon();
        return actor->IsAlive() && summon && summon->GetSummonerGUID() == rift.GetGUID();
    });
    Require(boss != bosses.end(), "The actual Time Rift did not publish its guardian");
    auto entry = (*boss)->GetEntry();
    bool expected = wave == 6 ? entry == C_DEJA : wave == 12 ? entry == C_TEMPO : wave == 18 ? entry == C_AEONUS
        : (entry == C_RKEEP || entry == C_RLORD);
    Require(expected, "Wrong boss at the native portal number");
    return **boss;
}

void CheckOpening()
{
    LoadMorass();
    MapInstanced parent(269, 300);
    InstanceMap map(269, 300, 1029700, DIFFICULTY_NORMAL, &parent);
    map.CreateInstanceData(nullptr);
    auto* instance = map.GetInstanceScript();
    Require(instance, "The original Dark Portal instance script did not load");
    auto start = sObjectMgr->GetCreatureData(5251);
    Require(start, "Sa'at's original coordinates are unavailable");
    Position entrance(start->posX, start->posY, start->posZ, start->orientation);
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    bool const failDefense = std::getenv("LEGION_BLACK_MORASS_FAILED_DEFENSE") != nullptr;
    bool const baseline = std::getenv("LEGION_VASHJIR_HALLAZEAL_BASELINE") != nullptr;
    LootPlayer player(KeepSession(map, "Black Morass defender"), map, 6601991, entrance);
    LootPlayer observer(KeepSession(map, "Black Morass observer"), map, 6601992, entrance);
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    PrepareVisitor(observer, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(70);
    observer.SetLevel(70);
    player.GetMapRef().link(&map, &player);
    observer.GetMapRef().link(&map, &observer);
    Require(map.GetPlayers().getSize() == 2, "Both private visitors need native instance map references");

    auto& saat = OriginalActor(player, 20201, 5251);
    Accept(player, saat, QUEST_OPENING_PORTAL);
    Require(!player.IsActiveQuest(QUEST_OPENING_PORTAL), "Opening quest accepted without The Black Morass reward");
    player.SetRewardedQuest(BlackMorass);
    auto const* quest = sQuestDataStore->GetQuestTemplate(QUEST_OPENING_PORTAL);
    std::cout << "POINT Sa'at offer=" << saat.hasQuest(QUEST_OPENING_PORTAL)
        << " interaction=" << player.CanInteractWithQuestGiver(&saat)
        << " available=" << player.CanTakeQuest(quest, false)
        << " requested beacon=" << quest->SourceItemId << '/' << quest->SourceItemIdCount << '\n';
    Accept(player, saat, QUEST_OPENING_PORTAL);
    std::cout << "POINT opening status=" << uint32(player.GetQuestStatus(QUEST_OPENING_PORTAL))
        << " beacon=" << player.GetItemCount(Beacon) << '\n';
    Require(player.GetQuestStatus(QUEST_OPENING_PORTAL) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Beacon),
        "The original Sa'at did not provide the accepted quest and Chrono-Beacon");
    Reward(player, saat, QUEST_OPENING_PORTAL);
    Require(!player.GetQuestRewardStatus(QUEST_OPENING_PORTAL), "The opening quest rewarded before the event");

    if (!failDefense)
    {
        // The key quest is originally started in Old Hillsbrad, outside this instance.
        auto const* mastersTouch = sQuestDataStore->GetQuestTemplate(QUEST_MASTER_TOUCH);
        player.AddQuest(mastersTouch, nullptr);
        observer.AddQuest(mastersTouch, nullptr);
        Require(player.HasItemCount(ApprenticeKey) && observer.HasItemCount(ApprenticeKey),
            "The original Master's Touch entry did not grant its key");
        observer.DestroyItemCount(ApprenticeKey, 1, true);
        Require(observer.GetQuestStatus(QUEST_MASTER_TOUCH) == QUEST_STATUS_INCOMPLETE &&
            player.GetQuestStatus(QUEST_MASTER_TOUCH) == QUEST_STATUS_INCOMPLETE, "The key quest completed before the encounter");
    }

    auto& medivh = OriginalActor(player, 15608, 5438);
    medivh.AI()->MoveInLineOfSight_Safe(&player);
    Require(instance->GetData(TYPE_MEDIVH) == IN_PROGRESS, "The actual Medivh encounter did not start");
    ObjectGuid previous;
    for (uint32 wave = 1; wave <= 18; ++wave)
    {
        for (uint32 elapsed = 0; instance->GetData(DATA_PORTAL_COUNT) < wave && elapsed < 155000; elapsed += 1000)
            instance->Update(1000);
        Require(instance->GetData(DATA_PORTAL_COUNT) == wave, "The next actual portal did not open");
        auto& rift = RiftOwnedBy(medivh, previous);
        previous = rift.GetGUID();
        auto& boss = BossOwnedBy(rift, wave);
        Move(player, boss.GetPosition());
        rift.Unit::Update(100);
        if (wave != 18)
            Require(rift.IsNonMeleeSpellCast(false), "A live guardian did not establish the portal channel");
        if (wave == 18 && failDefense)
        {
            map.CreatureRelocation(&boss, medivh.GetPositionX() + 2.0f, medivh.GetPositionY(),
                medivh.GetPositionZ(), medivh.GetOrientation());
            map.MoveAllCreaturesInMoveList();
            Move(player, boss.GetPosition());
            auto firstCorruption = boss.CastSpell(&medivh, AeonusCorruption, false);
            std::cout << "POINT Aeonus corruption cast=" << uint32(firstCorruption)
                << " range=" << boss.IsWithinDistInMap(&medivh, 15.0f)
                << " LOS=" << boss.IsWithinLOSInMap(&medivh) << '\n';
            for (uint32 elapsed = 0; medivh.IsAlive() && elapsed < 125000; elapsed += 1000)
            {
                if (!medivh.HasAura(AeonusCorruption) && !boss.IsNonMeleeSpellCast(false))
                    medivh.AI()->MoveInLineOfSight_Safe(&boss);
                boss.Unit::Update(1000);
                medivh.Unit::Update(1000);
                medivh.AI()->UpdateAI(1000);
            }
            std::cout << "POINT Black Morass failed defense shield=" << instance->GetData(DATA_SHIELD)
                << " medivhAlive=" << medivh.IsAlive() << " aura=" << medivh.HasAura(AeonusCorruption)
                << " state=" << instance->GetData(TYPE_MEDIVH) << '\n';
            Require(instance->GetData(DATA_SHIELD) == 0,
                "The actual Aeonus corruption failed to deplete Medivh's shield");
            if (baseline)
                Require(medivh.IsAlive() && instance->GetData(TYPE_MEDIVH) == SPECIAL,
                    "The original failure did not leave Medivh alive and replace the failed state");
            else
                Require(!medivh.IsAlive() && instance->GetData(TYPE_MEDIVH) == FAIL,
                    "Medivh must genuinely die and the encounter must stay failed at zero shield");
        }
        if (wave == 18 && horde)
        {
            LootPet pet(player, map);
            pet.Relocate(boss.GetPosition());
            pet.DealDamage(&boss, boss.GetHealth(&pet) + 1);
        }
        else
            player.DealDamage(&boss, boss.GetHealth(&player) + 1);
        Require(!boss.IsAlive(), "Actual portal guardian survived the lethal blow");
        rift.Unit::Update(100);
        rift.AI()->UpdateAI(100);
        if (wave != 18)
            Require(!rift.IsAlive() && player.GetQuestStatus(QUEST_OPENING_PORTAL) == QUEST_STATUS_INCOMPLETE,
                "A prior rift failed to close or granted the opening quest early");
        std::cout << "POINT Black Morass portal " << wave << " guardian " << boss.GetEntry() << " defeated\n";
    }

    if (failDefense)
    {
        if (baseline)
        {
            Require(instance->GetData(TYPE_MEDIVH) == DONE && player.GetQuestStatus(QUEST_OPENING_PORTAL) == QUEST_STATUS_COMPLETE,
                "The original instance did not reproduce its erroneous late victory");
            std::cout << "EXPECTED COUNTERFACTUAL Aeonus's late death completed the lost Black Morass defense\n";
        }
        else
        {
            Require(instance->GetData(TYPE_MEDIVH) == FAIL && instance->GetData(TYPE_RIFT) == NOT_STARTED &&
                player.GetQuestStatus(QUEST_OPENING_PORTAL) == QUEST_STATUS_INCOMPLETE,
                "Aeonus's late death converted a failed defense into quest completion");
            Move(player, saat.GetPosition());
            Reward(player, saat, QUEST_OPENING_PORTAL);
            Require(!player.GetQuestRewardStatus(QUEST_OPENING_PORTAL), "Sa'at rewarded a failed defense");
            medivh.Respawn(true, 0);
            medivh.Respawn(false, 0);
            Require(medivh.IsAlive(), "The original Medivh failed to respawn for the retry");
            Move(player, medivh.GetPosition());
            medivh.AI()->MoveInLineOfSight_Safe(&player);
            Require(instance->GetData(TYPE_MEDIVH) == IN_PROGRESS && instance->GetData(DATA_PORTAL_COUNT) == 0 &&
                instance->GetData(DATA_SHIELD) == 100, "A new native defense inherited the failed attempt's data");
            map.RemoveAllObjectsInRemoveList();
            instance->Update(15000);
            Require(instance->GetData(DATA_PORTAL_COUNT) == 1, "The new defense did not open its first portal");
            auto& first = RiftOwnedBy(medivh, previous);
            Require(first.GetGUID() != previous, "The retry reused the failed final portal");
            BossOwnedBy(first, 1);
            std::cout << "PASS Black Morass failed defense, real shield drain, no late award and clean first retry portal\n";
        }
    }
    else
    {
        Require(medivh.IsAlive() && instance->GetData(TYPE_MEDIVH) == DONE && instance->GetData(TYPE_RIFT) == DONE,
            "Aeonus's actual death did not complete the encounter");
        Require(player.GetQuestStatus(QUEST_OPENING_PORTAL) == QUEST_STATUS_COMPLETE && !observer.IsActiveQuest(QUEST_OPENING_PORTAL),
            "The native event did not grant credit solely to a quest holder");
        Require(player.GetQuestStatus(QUEST_MASTER_TOUCH) == QUEST_STATUS_COMPLETE && player.HasItemCount(ApprenticeKey) &&
            observer.GetQuestStatus(QUEST_MASTER_TOUCH) == QUEST_STATUS_INCOMPLETE && !observer.HasItemCount(ApprenticeKey),
            "The Master's Touch event did not preserve the independent key objective");
        Move(player, saat.GetPosition());
        Reward(player, saat, QUEST_OPENING_PORTAL);
        Require(player.GetQuestRewardStatus(QUEST_OPENING_PORTAL), "Sa'at did not reward the actual event");
        std::cout << "PASS Black Morass, original start, eighteen native portals, Aeonus death, eligibility and reward\n";
    }
    player.GetMapRef().unlink();
    observer.GetMapRef().unlink();
    player.GetSession()->SetPlayer(nullptr);
    observer.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckOpening, false); }
