#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "AreaTriggerData.h"
#include "GroupMgr.h"
#include "ItemEnchantmentMgr.h"
#include "MiscPackets.h"
#include <cstdlib>

void AddSC_mo_better_shredder();
void AddSC_areatrigger_scripts();

namespace
{
constexpr uint32 Quest = 27622;
constexpr uint32 Flank = 27607;
constexpr uint32 Scout = 27610;
constexpr uint32 Blood = 27611;
constexpr uint32 Marine = 45174;
constexpr uint32 ScoutTrigger = 6304;
constexpr uint32 Wreck = 46100;
constexpr uint32 Expert = 46112;
constexpr uint32 Skirmisher = 45189;
constexpr uint32 Repaired = 46098;
constexpr uint32 Located = 46108;
constexpr uint32 Defended = 46109;
constexpr uint32 Signal = 85897;
constexpr uint32 Repairs = 85910;

Creature& LoadPlaced(Map& map, uint32 guid, uint32 entry)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry && spawn->mapid == 0, "The original Twilight Shores spawn is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, entry, guid));
    Require(actor && actor->IsAlive(), "The original Twilight Shores actor did not load");
    return *actor;
}

std::vector<Creature*> FindOwned(Unit& owner, uint32 entry)
{
    std::list<Creature*> nearby;
    owner.GetCreatureListWithEntryInGrid(nearby, entry, 65.0f);
    std::vector<Creature*> found;
    for (auto* creature : nearby)
        if (auto* summon = creature->ToTempSummon(); summon && summon->GetSummonerGUID() == owner.GetGUID() &&
            summon->IsAlive() && !summon->IsDespawn())
            found.push_back(summon);
    return found;
}

void Click(LootPlayer& player, Creature const& wreck)
{
    player.SetMovedUnit(&player);
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = wreck.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
}

void Advance(LootPlayer& player, Creature& wreck, uint32 time)
{
    for (uint32 elapsed = 0; elapsed < time; elapsed += 100)
    {
        player.Unit::Update(100);
        for (auto* expert : FindOwned(player, Expert))
            expert->Update(100);
        wreck.Update(100);
        wreck.GetMap()->MoveAllCreaturesInMoveList();
    }
}

class ShredderPet : public LootPet
{
public:
    ShredderPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void ScoutShore(Player& player, uint32 id, bool entered)
{
    WorldPackets::Misc::AreaTrigger packet{WorldPacket(CMSG_AREA_TRIGGER)};
    packet.AreaTriggerID = id;
    packet.Entered = entered;
    player.GetSession()->HandleAreaTrigger(packet);
}

void TakeShoreAssignments(LootPlayer& player, Creature& zaela, Creature& roktar)
{
    Move(player, zaela.GetPosition());
    Accept(player, zaela, Flank);
    Require(player.GetQuestStatus(Flank) == QUEST_STATUS_COMPLETE, "Zaela did not offer the original Southern Flank handoff");
    Move(player, roktar.GetPosition());
    Accept(player, roktar, Scout);
    Accept(player, roktar, Blood);
    Require(player.GetQuestStatus(Scout) == QUEST_STATUS_NONE && player.GetQuestStatus(Blood) == QUEST_STATUS_NONE,
        "Completing the handoff without turning it in unlocked Rok'tar's assignments");
    Reward(player, roktar, Flank);
    Require(player.GetQuestRewardStatus(Flank), "Rok'tar did not reward The Southern Flank");
    Accept(player, roktar, Scout);
    Accept(player, roktar, Blood);
    Require(player.GetQuestStatus(Scout) == QUEST_STATUS_INCOMPLETE && player.GetQuestStatus(Blood) == QUEST_STATUS_INCOMPLETE,
        "Both shore assignments must be available together after the handoff");
}

void DenyShredder(LootPlayer& player, Creature& juice)
{
    Move(player, juice.GetPosition());
    Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Quest), false), "Juice's offer ignored an unfinished prerequisite");
    Accept(player, juice, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_NONE, "Juice admitted the quest before both rewards");
}

void FinishScouting(LootPlayer& player, Creature& roktar, bool retry = false)
{
    auto const* trigger = sAreaTriggerStore.LookupEntry(ScoutTrigger);
    Require(trigger && trigger->ContinentID == 0, "The original Beach Head trigger is missing");
    ScoutShore(player, ScoutTrigger, true);
    Require(player.GetQuestStatus(Scout) == QUEST_STATUS_INCOMPLETE, "A remote arrival reported the Beach Head as scouted");
    Move(player, Position(trigger->Pos.X, trigger->Pos.Y, trigger->Pos.Z));
    ScoutShore(player, ScoutTrigger, false);
    Require(player.GetQuestStatus(Scout) == QUEST_STATUS_INCOMPLETE, "A leave packet supplied scouting credit");
    bool const wasPvp = player.IsPvP();
    ScoutShore(player, ScoutTrigger, true);
    ScoutShore(player, ScoutTrigger, true);
    Require(player.GetQuestStatus(Scout) == QUEST_STATUS_COMPLETE && player.IsPvP() == wasPvp,
        "Entering the Beach Head must finish scouting without changing PvP state");
    Move(player, roktar.GetPosition());
    if (retry)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(Scout);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Require(player.GetQuestStatus(Scout) == QUEST_STATUS_NONE, "Completed scouting could not be abandoned");
        Accept(player, roktar, Scout);
        Require(player.GetQuestStatus(Scout) == QUEST_STATUS_INCOMPLETE, "A new scouting attempt inherited the discarded arrival");
        Move(player, Position(trigger->Pos.X, trigger->Pos.Y, trigger->Pos.Z));
        ScoutShore(player, ScoutTrigger, true);
        Require(player.GetQuestStatus(Scout) == QUEST_STATUS_COMPLETE, "Returning to the Beach Head did not credit the new attempt");
        Move(player, roktar.GetPosition());
    }
}

void CheckDefense(Map& map, Creature& juice, Creature& zaela, Creature& roktar)
{
    LootPlayer horde(KeepSession(map, "Twilight Shores salvage owner"), map, 4, juice.GetPosition());
    LootPlayer member(KeepSession(map, "Twilight Shores salvage party"), map, 5, juice.GetPosition());
    LootPlayer visitor(KeepSession(map, "Twilight Shores visitor"), map, 6, juice.GetPosition());
    LootPlayer alliance(KeepSession(map, "Twilight Shores Alliance"), map, 7, juice.GetPosition());
    LootPlayer bystander(KeepSession(map, "Twilight Shores separate adventurer"), map, 8, juice.GetPosition());
    for (auto* player : {&horde, &member, &visitor, &alliance, &bystander})
    {
        PrepareVisitor(*player, player == &alliance ? RACE_HUMAN : RACE_ORC);
        player->SetLevel(110);
        DenyShredder(*player, juice);
    }
    for (auto* player : {&horde, &member, &bystander})
        TakeShoreAssignments(*player, zaela, roktar);
    horde.SetName("BilgewaterTech");
    member.SetName("BilgewaterGuard");
    for (auto* player : {&horde, &member})
        sWorld->AddCharacterInfo(player->GetGUID(), player->GetSession()->GetAccountId(), player->GetName(),
            GENDER_MALE, player->getRace(), player->getClass(), player->getLevel());
    auto group = std::make_unique<Group>();
    Require(group->Create(&horde), "The test Horde party did not form");
    sGroupMgr->AddGroup(group.get());
    std::unique_ptr<Group, decltype([](Group* party) { party->Disband(true); })> party(group.release());
    Require(party->AddMember(&member), "The test party member could not join");

    FinishScouting(horde, roktar, true);
    DenyShredder(horde, juice);
    Move(horde, roktar.GetPosition());
    Reward(horde, roktar, Scout);
    Require(horde.GetQuestRewardStatus(Scout) && member.GetQuestStatus(Scout) == QUEST_STATUS_INCOMPLETE,
        "Scouting must be personal and reward at Rok'tar");
    DenyShredder(horde, juice);
    {
        Move(horde, LoadPlaced(map, 153460, Marine).GetPosition());
        ShredderPet marinePet(horde, map);
        for (uint32 guid = 153460; guid < 153472; ++guid)
        {
            auto& marine = LoadPlaced(map, guid, Marine);
            Move(horde, marine.GetPosition());
            Move(member, marine.GetPosition());
            Unit& killer = guid % 2 ? static_cast<Unit&>(marinePet) : static_cast<Unit&>(horde);
            killer.DealDamage(&marine, std::max(marine.GetHealth(), marine.GetHealth(&killer)));
            Require(!marine.IsAlive(), "The real Highbank Marine did not die");
            horde.Unit::Update(100);
            member.Unit::Update(100);
            auto const count = guid - 153459;
            std::cout << "SITE marine credit " << count << ": " << horde.GetQuestObjectiveData(Blood, Marine)
                << '/' << member.GetQuestObjectiveData(Blood, Marine) << '\n';
            Require(horde.GetQuestObjectiveData(Blood, Marine) == count && member.GetQuestObjectiveData(Blood, Marine) == count,
                "A player or pet kill did not award native marine credit to the eligible group");
        }
    }
    DenyShredder(horde, juice);
    for (auto* player : {&horde, &member})
    {
        Move(*player, roktar.GetPosition());
        Reward(*player, roktar, Blood);
        Require(player->GetQuestRewardStatus(Blood), "Rok'tar did not reward twelve actual marine kills");
    }
    DenyShredder(member, juice);
    FinishScouting(member, roktar);
    Reward(member, roktar, Scout);
    for (auto* player : {&horde, &member})
    {
        Move(*player, juice.GetPosition());
        Accept(*player, juice, Quest);
        Require(player->GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE, "Juice did not open the defense after both rewards");
    }
    Require(!bystander.GetQuestObjectiveData(Blood, Marine), "An unrelated visitor received marine credit");
    // Keep an unrelated adventurer with a pre-existing defense log at the same wreck.
    bystander.AddQuest(sQuestDataStore->GetQuestTemplate(Quest), &juice);
    std::cout << "PASS Southern Flank, both shore assignments and Juice's offer in both reward orders\n";

    auto& wreck = LoadPlaced(map, 153917, Wreck);
    Click(horde, wreck);
    Advance(horde, wreck, 2000);
    Require(!horde.GetQuestObjectiveData(Quest, Located) && FindOwned(horde, Expert).empty(), "A distant click located the shredder");
    for (auto* player : {&horde, &member, &visitor, &alliance, &bystander})
        Move(*player, wreck.GetPosition());
    Click(visitor, wreck);
    Click(alliance, wreck);
    Advance(visitor, wreck, 1500);
    Advance(alliance, wreck, 1500);
    Require(FindOwned(visitor, Expert).empty() && FindOwned(alliance, Expert).empty(), "An ineligible click summoned a salvage expert");
    horde.CastSpell(&horde, Signal, false);
    Advance(horde, wreck, 1500);
    Require(FindOwned(horde, Expert).empty() && !horde.GetQuestObjectiveData(Quest, Located), "A cast without an original wreck was accepted");

    Click(horde, wreck);
    Require(FindOwned(horde, Expert).empty() && !horde.GetQuestObjectiveData(Quest, Located), "The one-second signal resolved before its cast");
    Advance(horde, wreck, 1500);
    auto experts = FindOwned(horde, Expert);
    Require(experts.size() == 1 && experts.front()->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == Signal &&
        horde.GetQuestObjectiveData(Quest, Located) == 1 && member.GetQuestObjectiveData(Quest, Located) == 1 &&
        !horde.GetQuestObjectiveData(Quest, Defended), "A native signal did not publish its expert before advancing the first objective");
    std::cout << "SITE original signal published expert and group objective\n";
    auto* expert = experts.front();
    Require(expert->GetPositionZ() > wreck.GetPositionZ() + 8.0f, "The expert was not published above the wreck for the descent");
    Click(member, wreck);
    Click(bystander, wreck);
    Advance(member, wreck, 1500);
    Advance(bystander, wreck, 1500);
    Require(FindOwned(member, Expert).empty() && FindOwned(bystander, Expert).empty(),
        "A second click started another defense at the occupied wreck");

    ShredderPet pet(horde, map);
    uint32 killed = 0;
    bool repaired = false;
    for (uint32 elapsed = 0; elapsed < 65000 && horde.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE; elapsed += 100)
    {
        Advance(horde, wreck, 100);
        repaired = repaired || wreck.HasAura(Repairs, expert->GetGUID());
        for (auto* attacker : FindOwned(wreck, Skirmisher))
        {
            Require(attacker->getVictim() == expert, "A real Highbank skirmisher did not engage the repair expert");
            Unit& killer = killed % 2 ? static_cast<Unit&>(pet) : static_cast<Unit&>(horde);
            killer.DealDamage(attacker, std::max(attacker->GetHealth(), attacker->GetHealth(&killer)));
            Require(!attacker->IsAlive(), "A real finishing blow failed to defeat a Highbank skirmisher");
            ++killed;
        }
    }
    std::cout << "SITE repair aura " << repaired << ", ambush deaths " << killed << ", defense "
        << horde.GetQuestObjectiveData(Quest, Defended) << '\n';
    Require(repaired && killed == 3 && FindOwned(wreck, Repaired).size() == 1 && FindOwned(horde, Expert).empty(),
        "Defending the actual worker did not publish the repaired Deathblade and clean up its worker");
    Require(bystander.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && !bystander.GetQuestObjectiveData(Quest, Located) &&
        !bystander.GetQuestObjectiveData(Quest, Defended), "An eligible passerby was advanced by someone else's defense");
    for (auto* player : {&horde, &member})
    {
        Require(player->GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE && player->GetQuestObjectiveData(Quest, Defended) == 1,
            "An eligible group member did not finish the defense");
        auto* next = sQuestDataStore->GetQuestTemplate(28583);
        Require(next && !player->CanTakeQuest(next, false), "Krazzworks unlocked before the defense was turned in");
        Move(*player, juice.GetPosition());
        auto money = player->GetMoney();
        Require(!player->GetItemCount(63900) && !player->GetItemCount(63901) && !player->GetItemCount(63902),
            "The test previously owned a shredder reward item");
        Reward(*player, juice, Quest);
        Require(player->GetQuestRewardStatus(Quest) && player->GetMoney() >= money + 90000 &&
            player->GetItemCount(63900) + player->GetItemCount(63901) + player->GetItemCount(63902) == 1,
            "Juice did not record the real reward for a completed defense");
        Accept(*player, juice, 28583);
        Require(player->GetQuestStatus(28583) != QUEST_STATUS_NONE, "Juice did not offer Krazzworks after the defense's reward");
    }
    std::cout << "PASS Mo Better Shredder through the native reward for both eligible party members\n";
}

void CheckRetry(Map& map, Creature& juice)
{
    LootPlayer player(KeepSession(map, "Twilight Shores salvage retry"), map, 12, juice.GetPosition());
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(110);
    // Represent a defense already accepted before the prerequisite repair.
    player.AddQuest(sQuestDataStore->GetQuestTemplate(Quest), &juice);

    auto& first = LoadPlaced(map, 153918, Wreck);
    Move(player, first.GetPosition());
    Click(player, first);
    player.InterruptNonMeleeSpells(false);
    Advance(player, first, 1500);
    Require(FindOwned(player, Expert).empty() && !player.GetQuestObjectiveData(Quest, Located),
        "An interrupted signal published an actor or awarded credit");
    Click(player, first);
    Advance(player, first, 13000);
    auto experts = FindOwned(player, Expert);
    Require(experts.size() == 1, "A fresh signal could not retry the interrupted cast");
    auto attackers = FindOwned(first, Skirmisher);
    Require(!attackers.empty() && attackers.front()->getVictim() == experts.front(), "No actual skirmisher could threaten the engineer");
    attackers.front()->DealDamage(experts.front(), 100000000);
    Require(!experts.front()->IsAlive(), "The failure case did not kill the engineer");
    Advance(player, first, 1400);
    Require(!player.GetQuestObjectiveData(Quest, Defended) && FindOwned(first, Repaired).empty() && FindOwned(first, Skirmisher).empty(),
        "Losing the worker counted for defense");

    auto& second = LoadPlaced(map, 153919, Wreck);
    Move(player, second.GetPosition());
    Click(player, second);
    Advance(player, second, 1500);
    Require(FindOwned(player, Expert).size() == 1 && player.GetQuestObjectiveData(Quest, Located) == 1,
        "The existing location credit prevented a new repair after failure");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(Quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Advance(player, second, 1500);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_NONE && FindOwned(player, Expert).empty() &&
        FindOwned(second, Repaired).empty(), "Abandoning left an active worker or repaired shredder");
    std::cout << "PASS interrupted signal, dead worker, retry and abandonment\n";
}

void CheckShredder()
{
    std::string sql =
#include "NativeBaeldunRescue.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(27607,27610,27611,27622,28583) ORDER BY ID");
    LoadBarrensQuests(sql.c_str(), 5);
    auto scoutAddon = WorldDatabase.Query("SELECT SpecialFlags FROM quest_template_addon WHERE ID=27610");
    Require(bool(scoutAddon), "The original scouting addon row is missing");
    if (scoutAddon->Fetch()[0].GetUInt32() & QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT)
        const_cast<::Quest*>(sQuestDataStore->GetQuestTemplate(Scout))->SetSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=0 "
        "AND (guid IN(152856,152861,153027) OR guid BETWEEN 153460 AND 153471 OR id=46100)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(27607,27610,27611,27622,28583)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(27607,27610,27611,27622)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_scripts AS SELECT * FROM legion_world.areatrigger_scripts WHERE entry=6304");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=46100");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=85897");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=18 AND SourceGroup=46100) OR "
        "(SourceTypeOrReferenceId=13 AND SourceEntry=85897) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(27607,27610,27611,27622))");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_mo_better_shredder();
    AddSC_areatrigger_scripts();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 154000);
    sObjectMgr->LoadTrinityStrings();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sAchievementMgr->LoadCriteriaList();
    auto& lootQuery = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = lootQuery;
    lootQuery += " WHERE Entry IN(45174,45189)";
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    lootQuery = original;
    Require(LootTemplates_Creature.GetLootFor(Skirmisher), "The original skirmisher loot table did not load");

    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto& juice = LoadPlaced(map, 153027, 46090);
    auto& zaela = LoadPlaced(map, 152856, 44169);
    auto& roktar = LoadPlaced(map, 152861, 46089);
    if (std::getenv("SHREDDER_PREREQUISITES_BASELINE"))
    {
        LootPlayer player(KeepSession(map, "Twilight Shores baseline"), map, 13, roktar.GetPosition());
        PrepareVisitor(player, RACE_ORC);
        player.SetLevel(110);
        Accept(player, roktar, Scout);
        Accept(player, roktar, Blood);
        Move(player, juice.GetPosition());
        Accept(player, juice, Quest);
        auto const* trigger = sAreaTriggerStore.LookupEntry(ScoutTrigger);
        Require(trigger && player.GetQuestStatus(Scout) == QUEST_STATUS_INCOMPLETE &&
            player.GetQuestStatus(Blood) == QUEST_STATUS_INCOMPLETE && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE,
            "The original data did not reproduce all three premature offers");
        Move(player, Position(trigger->Pos.X, trigger->Pos.Y, trigger->Pos.Z));
        ScoutShore(player, ScoutTrigger, true);
        Require(player.GetQuestStatus(Scout) == QUEST_STATUS_INCOMPLETE, "The original data did not reproduce missing scouting credit");
        std::cout << "PASS expected counterfactual: premature offers and missing scouting credit\n";
        return;
    }
    CheckDefense(map, juice, zaela, roktar);
    CheckRetry(map, juice);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckShredder, false); }
