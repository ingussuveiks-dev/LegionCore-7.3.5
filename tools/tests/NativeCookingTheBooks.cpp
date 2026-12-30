#define FINAL_ASSAULT_NATIVE_SUPPORT_ONLY
#include "NativeFinalAssault.cpp"
#undef FINAL_ASSAULT_NATIVE_SUPPORT_ONLY

#include "CookingTheBooks.h"
#include "AreaTriggerData.h"
#include "MiscPackets.h"
#include "ScriptsData.h"

namespace CookingTheBooks { void AddSC_talador_cooking_the_books(); }

namespace
{
using namespace CookingTheBooks;
constexpr uint32 CookingQuest = CookingTheBooks::Quest;
constexpr uint32 ArrivalTrigger = 10126, TowerTrigger = 10193;
Position const Entry{3179.04f, 775.48f, 78.34f};
Position const InnerTower{3169.85f, 754.78f, 81.32f};

void LoadCookingTheBooks()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(25394107,25394108)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(37841,39003)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(37841,39003)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(37841,39000,39003)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(37841,39000,39003)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry=39003");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_scripts SELECT * FROM legion_world.areatrigger_scripts WHERE entry IN(10126,10193)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=186481");
    for (auto const* name : {"creature", "creature_template", "creature_queststarter", "creature_questender", "quest_template",
        "quest_objectives", "conditions", "areatrigger_scripts", "spell_script_names"})
    {
        auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
            "The Cooking the Books probe requires isolated shadow tables");
    }
    ApplyMigration(std::getenv("LEGION_FINAL_ASSAULT_UPDATE"));
    ApplyMigration(std::getenv("LEGION_COOKING_THE_BOOKS_UPDATE"));
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(37841,39000,39003)");
    LoadBarrensQuests(sql.c_str(), 3);
    auto prerequisite = WorldDatabase.Query("SELECT PrevQuestID FROM quest_template_addon WHERE ID=39003");
    Require(prerequisite && prerequisite->Fetch()[0].GetUInt32() == 39000, "The original tome collection prerequisite is required");
    const_cast<::Quest*>(sQuestDataStore->GetQuestTemplate(CookingQuest))->prevQuests.push_back(39000);
    auto const* blind = sSpellMgr->GetSpellInfo(Felblind);
    Require(blind && blind->GetEffect(EFFECT_0)->ApplyAuraName == SPELL_AURA_MOD_STUN &&
        blind->GetEffect(EFFECT_1)->Effect == SPELL_EFFECT_KILL_CREDIT && blind->GetEffect(EFFECT_1)->MiscValue == Cordana,
        "The native confront credit and Felblind stun must remain on the same spell");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadInstanceTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);

#ifndef COOKING_THE_BOOKS_STOCK
    if (WorldDatabase.Query("SELECT 1 FROM spell_script_names LIMIT 1"))
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_talador_cooking_the_books();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->LoadSpellScriptNames();
        sScriptDataStore->ValidateSpellScripts();
    }
#endif

    ObjectAccessor::SetGuidSize(HighGuid::Player, 360666);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25394200);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(25394150);
    HashMapHolder<Pet>::SetSize(400);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> const maps{{DraenorMap, {}}, {AllianceShipyardMap, {}}, {HordeShipyardMap, {}}};
    std::unordered_map<uint32, uint32> const parents{{AllianceShipyardMap, DraenorMap}, {HordeShipyardMap, DraenorMap}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps, parents);
    vmap.setEnableHeightCalc(true);
    vmap.setEnableLineOfSightCalc(true);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps, parents);
}

void EnterTrigger(LootPlayer& player, uint32 trigger)
{
    WorldPackets::Misc::AreaTrigger packet{WorldPacket(CMSG_AREA_TRIGGER)};
    packet.AreaTriggerID = trigger;
    packet.Entered = true;
    player.GetSession()->HandleAreaTrigger(packet);
}

Creature* PersonalActor(LootPlayer& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* actor = player.GetMap()->GetCreature(guid); actor && actor->IsAlive() && actor->CanTargetQuestObject(&player))
            return actor;
    return nullptr;
}

void HaveConversation(LootPlayer& player, Creature& cordana)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = cordana.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = cordana.GetGUID();
    select.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void CheckCookingRoute(Shipyard const& shipyard, uint32 character, uint8 race)
{
    bool const fixed = std::getenv("LEGION_COOKING_THE_BOOKS_UPDATE") != nullptr;
    Map tower(DraenorMap, 348, 0, DIFFICULTY_NONE);
    Map dock(shipyard.DockMap, 348, 0, DIFFICULTY_NONE);
    Position const origin = race == RACE_ORC ? Position{5286.50f,5005.39f,5.0227f} : Position{2204.82f,419.55f,5.9669f};
    dock.LoadGrid(origin.GetPositionX(), origin.GetPositionY());
    auto* khadgar = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(shipyard.DockMap, DockKhadgar,
        race == RACE_ORC ? FrostwallKhadgarSpawn : LunarfallKhadgarSpawn));
    Require(khadgar && khadgar->hasInvolvedQuest(CookingQuest), "The original faction dock receiver must load");
    LootPlayer traveler(KeepSession(dock, "Cooking the Books owner"), dock, character, origin);
    PrepareVisitor(traveler, race);
    traveler.SetLevel(100);
    traveler.SetRewardedQuest(FinalAssault);
    traveler.PrepareQuestMenu(khadgar->GetGUID());
    Require(!traveler.PlayerTalkClass->GetQuestMenu().HasItem(CookingQuest), "Khadgar's menu must wait for the Tome collection reward");
    Accept(traveler, *khadgar, CookingQuest);
    Require(!traveler.IsActiveQuest(CookingQuest), "The tower story opened before the Tome collection reward");
    traveler.SetRewardedQuest(39000);
    if (fixed)
    {
        traveler.PrepareQuestMenu(khadgar->GetGUID());
        Require(traveler.PlayerTalkClass->GetQuestMenu().HasItem(CookingQuest), "Khadgar must offer the tower quest at the matching dock");
    }
    Accept(traveler, *khadgar, CookingQuest);
    Require(traveler.IsActiveQuest(CookingQuest) == fixed, "Cook the Books starter availability did not match the probe variant");
    if (!fixed)
        traveler.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(CookingQuest), nullptr);
    EnterTrigger(traveler, ArrivalTrigger);
    Require(!traveler.GetQuestObjectiveData(CookingQuest, TravelCredit), "A remote trigger credited actual tower arrival");

    Visit(traveler, tower, Entry);
    PrepareVisitor(traveler, race);
    traveler.SetLevel(100);
    auto const* trigger = sAreaTriggerStore.LookupEntry(ArrivalTrigger);
    Require(trigger && traveler.IsInAreaTriggerRadius(trigger) && traveler.GetAreaId() == TowerArea, "The authentic Zangarra trigger geometry did not load");
    EnterTrigger(traveler, ArrivalTrigger);
    Visit(traveler, tower, InnerTower);
    EnterTrigger(traveler, TowerTrigger);
    auto* cordana = PersonalActor(traveler, Cordana);
    if (!fixed)
    {
        Require(!cordana && !traveler.GetQuestObjectiveData(CookingQuest, TravelCredit), "The missing stock story did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL missing Cordana, tower arrival and ordinary quest offer for " << uint32(race) << '\n';
    }
    else
    {
        Require(cordana && cordana->AI() && cordana->CanTargetQuestObject(&traveler) &&
            traveler.GetQuestObjectiveData(CookingQuest, TravelCredit) == 1, "Actual tower arrival did not publish the owner's original Cordana");
        Require(!traveler.GetQuestObjectiveData(CookingQuest, DeliveryCredit), "Arriving automatically handed over the books");
        EnterTrigger(traveler, TowerTrigger);
        Require(PersonalActor(traveler, Cordana) == cordana && traveler.GetQuestObjectiveData(CookingQuest, TravelCredit) == 1,
            "Repeating the tower trigger must retain the original actor and one arrival credit");

        auto const firstActor = cordana->GetGUID();
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = traveler.FindQuestSlot(CookingQuest);
        traveler.GetSession()->HandleQuestLogRemoveQuest(abandon);
        auto* abandonedActor = tower.GetCreature(firstActor);
        Require(!traveler.IsActiveQuest(CookingQuest) && (!abandonedActor || !abandonedActor->CanTargetQuestObject(&traveler)),
            "The old Cordana was still usable after abandonment");
        Visit(traveler, dock, origin);
        Accept(traveler, *khadgar, CookingQuest);
        Visit(traveler, tower, InnerTower);
        EnterTrigger(traveler, TowerTrigger);
        cordana = PersonalActor(traveler, Cordana);
        Require(cordana && cordana->GetGUID() != firstActor && cordana->CanTargetQuestObject(&traveler),
            "A new accepted attempt did not publish a fresh tower actor");

        traveler.CastSpell(&traveler, Felblind, true);
        Require(!traveler.GetQuestObjectiveData(CookingQuest, Cordana), "A direct Felblind cast bypassed Cordana's real retreat");
        HaveConversation(traveler, *cordana);
        Require(traveler.GetQuestObjectiveData(CookingQuest, DeliveryCredit) == 1, "The real gossip selection did not give the books");

        LootPlayer witness(KeepSession(tower, "Cooking the Books grouped witness"), tower, character + 2, InnerTower);
        PrepareVisitor(witness, race);
        witness.SetLevel(100);
        auto const* quest = sQuestDataStore->GetQuestTemplate(CookingQuest);
        witness.AddQuestAndCheckCompletion(quest, nullptr);
        witness.SetQuestObjectiveData(quest, &quest->GetObjectives()[0], 1);
        witness.SetQuestObjectiveData(quest, &quest->GetObjectives()[1], 1);
        Group party;
        party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(character, 0);
        sGroupMgr->AddGroup(&party);
        struct Detach
        {
            Group& Party;
            LootPlayer& Traveler;
            LootPlayer& Witness;
            ~Detach()
            {
                Traveler.SetGroup(nullptr, 0);
                Witness.SetGroup(nullptr, 0);
                Witness.GetSession()->SetPlayer(nullptr);
                sGroupMgr->RemoveGroup(&Party);
            }
        } detach{party, traveler, witness};
        for (auto* member : {&traveler, &witness})
        {
            member->SetGroup(&party, 0);
            Group::MemberSlot slot;
            slot.Guid = member->GetGUID();
            slot.Class = member->getClass();
            const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        }
        Require(!cordana->CanTargetQuestObject(&witness), "A nearby party member could target a private Cordana");

        auto const health = cordana->GetHealth();
        traveler.DealDamage(cordana, health);
        Require(cordana->GetHealth() == health && !traveler.GetQuestObjectiveData(CookingQuest, Cordana), "A one-hit attack skipped the Tome wards");

        GuidVector books;
        for (auto const& guid : *traveler.GetSummonList(Tome))
            books.push_back(guid);
        Require(books.size() == 5, "Cordana did not raise all five real book actors");
        for (auto const& guid : books)
        {
            auto* book = tower.GetCreature(guid);
            Require(book && book->IsAlive() && book->CanTargetQuestObject(&traveler), "A real personal tome was missing");
            witness.DealDamage(book, book->GetHealth());
            Require(book->IsAlive(), "A different quest attempt must not kill one of the owner's Tomes");
            traveler.DealDamage(book, book->GetHealth());
            Require(!book->IsAlive(), "The real Tome actor did not die through ordinary combat");
            if (guid != books.back())
            {
                traveler.DealDamage(cordana, health);
                Require(cordana->GetHealth() == health && !cordana->AI()->GetData(Retreat),
                    "Cordana must stay warded while even one Tome survives");
            }
        }
        if (race == RACE_ORC)
        {
            LootPet pet(traveler, tower);
            pet.*Access(CoinPetOwner{}) = true;
            Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &traveler, "Missing native controlled attacker ownership");
            pet.DealDamage(cordana, health);
        }
        else
            traveler.DealDamage(cordana, health);
        Require(cordana->IsAlive() && cordana->AI()->GetData(Retreat), "Cordana must begin retreat alive after actual eligible damage");
        Require(!traveler.GetQuestObjectiveData(CookingQuest, Cordana) && CanReceiveConfrontation(traveler, cordana) &&
            !CanReceiveConfrontation(witness, cordana), "The retreat must leave credit pending and authorize only the owner for the native hit");
        for (uint32 step = 0; step < 60 && !traveler.GetQuestObjectiveData(CookingQuest, Cordana); ++step)
        {
            cordana->Update(100);
            traveler.Unit::Update(100);
        }
        Require(traveler.GetQuestObjectiveData(CookingQuest, Cordana) == 1 && traveler.GetQuestStatus(CookingQuest) == QUEST_STATUS_COMPLETE,
            "The genuine Felblind hit did not acknowledge the confrontation exactly once");
        Require(!witness.HasAura(Felblind) && !witness.GetQuestObjectiveData(CookingQuest, Cordana),
            "Native personal Felblind affected a group member's separate accepted attempt");
        Require(!CanReceiveConfrontation(traveler, cordana), "The original Felblind receipt must close the confrontation credit path");
        cordana->Update(100);
        Require(cordana->HasAura(186459), "The acknowledged retreat did not start Cordana's native portal visual");
        Visit(traveler, dock, origin);
        traveler.PrepareQuestMenu(khadgar->GetGUID());
        Require(traveler.PlayerTalkClass->GetQuestMenu().HasItem(CookingQuest), "Khadgar's menu must show the finished tower quest");
        TurnInCouncil(traveler, *khadgar, CookingQuest);
        auto const money = traveler.GetMoney();
        TurnInCouncil(traveler, *khadgar, CookingQuest);
        Require(traveler.GetQuestRewardStatus(CookingQuest) && traveler.GetMoney() == money,
            "The original Khadgar dock receiver must reward the finished quest exactly once");
        std::cout << "PASS Cooking the Books original dock, native tower arrivals, gossip, five Tomes, Felblind and return for " << uint32(race) << '\n';
    }

    if (traveler.GetMapRef().isValid())
        traveler.GetMapRef().unlink();
    traveler.GetSession()->SetPlayer(nullptr);
}

void CheckCooking()
{
    LoadCookingTheBooks();
    CheckCookingRoute(AllianceShipyard, 360650, RACE_HUMAN);
    CheckCookingRoute(HordeShipyard, 360651, RACE_ORC);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCooking, false); }
