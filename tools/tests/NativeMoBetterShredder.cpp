#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GroupMgr.h"
#include "ItemEnchantmentMgr.h"

void AddSC_mo_better_shredder();

namespace
{
constexpr uint32 Quest = 27622;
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

void CheckDefense(Map& map, Creature& juice)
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
        if (player != &visitor)
            Accept(*player, juice, Quest);
    }
    Require(horde.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && member.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE &&
        alliance.GetQuestStatus(Quest) == QUEST_STATUS_NONE, "Juice did not enforce the Horde offer");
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
    Accept(player, juice, Quest);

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
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(27622,28583) ORDER BY ID");
    LoadBarrensQuests(sql.c_str(), 2);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=0 "
        "AND (guid=153027 OR id=46100)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(27622,28583)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=27622");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=46100");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=85897");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=18 AND SourceGroup=46100) OR "
        "(SourceTypeOrReferenceId=13 AND SourceEntry=85897) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry=27622)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_mo_better_shredder();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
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
    lootQuery += " WHERE Entry=45189";
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    lootQuery = original;
    Require(LootTemplates_Creature.GetLootFor(Skirmisher), "The original skirmisher loot table did not load");

    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto& juice = LoadPlaced(map, 153027, 46090);
    CheckDefense(map, juice);
    CheckRetry(map, juice);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckShredder, false); }
