#define main OtherAssaultsMain
#include "NativeLegionAssaultObjectives.cpp"
#undef main

#include "ConversationData.h"
#include "GroupMgr.h"
#include "ScriptsData.h"

void AddSC_stormheim();

struct StormheimPartyGuidTag
{
    using Type = ObjectGuid Group::*;
    friend Type Access(StormheimPartyGuidTag);
};
template struct FixtureAccess<StormheimPartyGuidTag, &Group::m_guid>;

namespace
{
constexpr uint32 SoulsQuest = 45390, MurlocQuest = 45439, StormheimAssault = 45839;
constexpr uint32 SoulsArea = 8168, MorheimArea = 7862, BilgefinArea = 7863;
constexpr uint32 KormagSpawn = 25301000, ZemorathSpawn = 25301100;
constexpr uint32 Beam = 232645, FocusSpell = 234177, BurnSpell = 233080;
constexpr uint32 SummonMurgulis = 233047, MurgulisEntry = 116991;

class AssaultParty
{
public:
    AssaultParty(uint32 key, std::initializer_list<Player*> players) : members(players)
    {
        group.*Access(StormheimPartyGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(key, 0);
        for (auto* player : members)
        {
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
            player->SetGroup(&group, 0);
        }
        sGroupMgr->AddGroup(&group);
    }

    ~AssaultParty()
    {
        for (auto* player : members)
            player->SetGroup(nullptr);
        sGroupMgr->RemoveGroup(&group);
    }

private:
    Group group;
    std::vector<Player*> members;
};

void LoadStormheimTasks()
{
    auto fixture = CharacterDatabase.Query("SELECT DATABASE()");
    Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE assault_rotation_seed LIKE world_quest");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest LIKE assault_rotation_seed");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid BETWEEN 25301000 AND 25301199");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_movement_override AS SELECT * FROM legion_world.creature_movement_override WHERE SpawnId=25301000");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=7541 AND SourceEntry BETWEEN 1703 AND 1705");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=7541 AND entry BETWEEN 1703 AND 1705");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(116800,116809,116810,116811,116812,116813,116972,117003,117007,117008,117020)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(232677,232678,232680,232682,232683,234177,233080)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest_update AS SELECT * FROM legion_world.world_quest_update WHERE QuestID IN(45390,45439,45839)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT l.* FROM legion_world.creature_loot_template l WHERE l.Entry IN(SELECT DISTINCT t.lootid FROM legion_world.creature_template t JOIN legion_world.creature c ON c.id=t.entry WHERE c.guid BETWEEN 25301000 AND 25301199)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    DisableMgr::LoadDisables();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_stormheim();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureMovementOverrides();
    (LootTemplates_Reference.*Access(AssaultLootTag{}))();
    (LootTemplates_Creature.*Access(AssaultLootTag{}))();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sQuestDataStore->LoadWorldQuestTemplates();
    sConversationDataStore->LoadConversationData();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, ZemorathSpawn + 100);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Legion,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Legion,{}}});
}

bool BarFilled(Player& player, uint32 questId)
{
    auto* quest = sQuestDataStore->GetQuestTemplate(questId);
    for (auto const& objective : quest->GetObjectives())
        if (objective.Type == QUEST_OBJECTIVE_TASK_IN_ZONE)
            return player.HasQuestObjectiveComplete(quest, objective);
    return false;
}

void TickTask(Player& player)
{
    Tick(player);
    sScriptMgr->OnUpdate(&player, 150);
}

void EnterTask(AssaultPlayer& player, Creature& anchor, uint32 area, uint32 questId, bool unlock)
{
    MoveTo(player, anchor);
    player.UpdateZone(Stormheim, area);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.RefreshWorldQuestAreaTasks();
    TickTask(player);
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_NONE, "An ineligible character received an assault quest");
    if (unlock)
    {
        player.UnlockAssaults();
        player.RefreshWorldQuestAreaTasks();
        TickTask(player);
        Require(player.GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE &&
            player.GetQuestStatus(StormheimAssault) == QUEST_STATUS_INCOMPLETE, "The active quest or its wrapper did not start");
    }
}

void Click(Player& player, Creature& actor, uint32 spell, bool inRange = true)
{
    if (inRange)
        MoveTo(player, actor);
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = actor.GetGUID();
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(spell));
    player.GetSession()->HandleSpellClick(packet);
    for (uint32 tick = 0; tick < 30; ++tick)
        TickTask(player);
}

void Lethal(AssaultPlayer& player, Creature& boss, uint32 killer)
{
    if (killer == 1)
    {
        DungeonPet pet(player, *player.GetMap());
        pet.*Access(AssaultPetControlTag{}) = true;
        Kill(player, pet, boss);
    }
    else if (killer == 2)
    {
        DungeonGuardian guardian(player, *player.GetMap());
        guardian.*Access(AssaultPetControlTag{}) = true;
        Kill(player, guardian, boss);
    }
    else
        Kill(player, player, boss);
}

void CheckReward(AssaultPlayer& player, Creature& lastActor, uint32 questId, int32 initialWrapper)
{
    TickTask(player);
    player.RefreshWorldQuestAreaTasks();
    Require(player.WorldQuestCompleted(questId) &&
        !player.CanRewardWorldQuest(sQuestDataStore->GetQuestTemplate(questId)) && !player.InSamePhase(&lastActor),
        "The native world quest did not reward once and remove the task phase");
    Require(player.GetQuestObjectiveData(StormheimAssault, 121407) == initialWrapper + 1,
        "The native reward spell did not count exactly once toward Assault on Stormheim");
}

void CheckSouls(uint8 race, uint32 killer, bool bossFirst)
{
    uint32 const key = SoulsQuest * 100 + race * 10 + killer;
    Map map(Legion, key, 0, DIFFICULTY_NONE);
    Creature& boss = LoadEnemy(map, KormagSpawn);
    Creature& focusA = LoadEnemy(map, KormagSpawn + 1);
    Creature& focusB = LoadEnemy(map, KormagSpawn + 2);
    AssaultPlayer player(map, race, key);
    EnterTask(player, focusA, SoulsArea, SoulsQuest, false);
    Click(player, focusA, FocusSpell);
    Require(!player.InSamePhase(&boss) && focusA.HasFlag64(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK),
        "Ineligible interaction changed a Soul Focus");
    EnterTask(player, focusA, SoulsArea, SoulsQuest, true);
    int32 const initialWrapper = player.GetQuestObjectiveData(StormheimAssault, 121407);

    boss.Update(1000);
    if (!boss.HasAura(Beam, focusA.GetGUID()) || !boss.HasAura(Beam, focusB.GetGUID()))
        std::cout << "STATE Kormag flying=" << boss.IsFlying() << " flags=" << boss.GetUInt32Value(UNIT_FIELD_FLAGS)
            << " ai=" << boss.IsAIEnabled << " beamA=" << boss.HasAura(Beam, focusA.GetGUID())
            << " beamB=" << boss.HasAura(Beam, focusB.GetGUID()) << '\n';
    Require(boss.IsFlying() && boss.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) &&
        boss.HasAura(Beam, focusA.GetGUID()) && boss.HasAura(Beam, focusB.GetGUID()), "Kormag did not start with the two live Soul Beams");
    player.DealDamage(&boss, uint32(boss.GetHealth(&player)));
    Require(boss.IsAlive(), "A lethal hit bypassed the ward");
    MoveTo(player, focusB);
    Click(player, focusA, FocusSpell, false);
    Require(!player.GetQuestObjectiveData(SoulsQuest, 116800), "A distant click registered a focus");
    Click(player, focusA, FocusSpell);
    Require(boss.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) && boss.HasAura(Beam, focusB.GetGUID()) &&
        !boss.HasAura(Beam, focusA.GetGUID()), "One broken focus released Kormag or removed both beams");
    Click(player, focusA, FocusSpell);
    Require(player.GetQuestObjectiveData(SoulsQuest, 116800) == 1, "The same focus advanced the quest twice");
    Click(player, focusB, FocusSpell);
    Require(boss.IsFlying() && boss.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE),
        "Kormag became attackable before landing");
    for (uint32 i = 0; i < 80 && boss.IsFlying(); ++i)
    {
        boss.Update(100);
        map.MoveAllCreaturesInMoveList();
    }
    Require(!boss.IsFlying() && !boss.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) &&
        boss.GetExactDist(boss.GetHomePosition()) < 1.f && player.GetQuestObjectiveData(SoulsQuest, 116800) == 2,
        "The landing did not complete from both real focus casts");

    if (bossFirst)
    {
        Lethal(player, boss, killer);
        Require(!player.WorldQuestCompleted(SoulsQuest) && player.GetQuestObjectiveData(SoulsQuest, 117673) == 1,
            "Kormag did not credit independently of the progress bar");
    }
    std::array<uint32,5> const spells{232677,232678,232680,232682,232683};
    for (uint32 index = 0; index < 10; ++index)
    {
        Creature& harvester = LoadEnemy(map, KormagSpawn + 3 + index);
        Click(player, harvester, spells[index % spells.size()]);
        if (!index)
        {
            Require(player.GetQuestObjectiveData(SoulsQuest, 116809) == 1, "The native Destroying cast did not credit a harvester");
            Click(player, harvester, spells[index]);
            Require(player.GetQuestObjectiveData(SoulsQuest, 116809) == 1, "A consumed harvester was credited twice");
        }
    }
    for (uint32 offset : {13, 14, 15, 17, 18})
    {
        if (player.WorldQuestCompleted(SoulsQuest) || BarFilled(player, SoulsQuest))
            break;
        Lethal(player, LoadEnemy(map, KormagSpawn + offset), 0);
    }
    if (!bossFirst)
    {
        Require(BarFilled(player, SoulsQuest) && !player.WorldQuestCompleted(SoulsQuest),
            "The harvest objective failed or replaced the actual boss kill");
        Lethal(player, boss, killer);
    }
    CheckReward(player, boss, SoulsQuest, initialWrapper);
    std::cout << "PASS Souls of the Vrykul race " << unsigned(race) << " killer " << killer << " bossFirst " << bossFirst << '\n';
}

void CheckMurlocs(uint8 race, uint32 killer)
{
    uint32 const key = MurlocQuest * 100 + race * 10 + killer;
    Map map(Legion, key, 0, DIFFICULTY_NONE);
    Creature& boss = LoadEnemy(map, ZemorathSpawn);
    Creature& fish = LoadEnemy(map, ZemorathSpawn + 1);
    Creature& pot = LoadEnemy(map, ZemorathSpawn + 2);
    AssaultPlayer player(map, race, key);
    EnterTask(player, fish, MorheimArea, MurlocQuest, true);
    int32 const initialWrapper = player.GetQuestObjectiveData(StormheimAssault, 121407);
    GuidList const& murgulis = *player.GetSummonList(MurgulisEntry);
    Require(player.HasAura(SummonMurgulis) && murgulis.size() == 1, "The native Murgulis casting did not publish one companion");
    Require(!player.InSamePhase(&boss), "Zemorath was exposed before the progress bar");
    Click(player, fish, BurnSpell);
    if (player.GetQuestObjectiveData(MurlocQuest, 117003) != 1 || !fish.HasAura(233120))
        std::cout << "STATE Tainted Cod credit=" << player.GetQuestObjectiveData(MurlocQuest, 117003)
            << " aura=" << fish.HasAura(233120) << " click=" << fish.HasFlag64(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) << '\n';
    Require(player.GetQuestObjectiveData(MurlocQuest, 117003) == 1 && fish.HasAura(233120), "The selected Tainted Cod did not burn and count");
    Click(player, fish, BurnSpell);
    Require(player.GetQuestObjectiveData(MurlocQuest, 117003) == 1, "The same Tainted Cod counted twice");
    Click(player, pot, BurnSpell);
    auto const* quest = sQuestDataStore->GetQuestTemplate(MurlocQuest);
    Require(player.GetQuestObjectiveData(quest, 1) == 1 && !BarFilled(player, MurlocQuest),
        "The real central cauldron did not add its separate weighted credit");
    for (uint32 offset = 5; offset <= 14; ++offset)
    {
        Creature& actor = LoadEnemy(map, ZemorathSpawn + offset);
        player.UpdateZone(Stormheim, actor.GetAreaId());
        Click(player, actor, BurnSpell);
    }
    player.UpdateZone(Stormheim, MorheimArea);
    Require(!player.InSamePhase(&boss), "Zemorath appeared while the weighted objective was still below 100");
    for (uint32 offset = 15; offset <= 20 && !BarFilled(player, MurlocQuest); ++offset)
        Lethal(player, LoadEnemy(map, ZemorathSpawn + offset), 0);
    TickTask(player);
    Require(BarFilled(player, MurlocQuest) && player.InSamePhase(&boss) &&
        player.GetQuestStatus(MurlocQuest) == QUEST_STATUS_INCOMPLETE, "Zemorath did not appear at the transition to the boss objective");

    if (race == RACE_ORC && killer == 2)
    {
        AssaultPlayer ready(map, race, key + 1);
        AssaultPlayer unready(map, race, key + 2);
        EnterTask(ready, boss, MorheimArea, MurlocQuest, true);
        EnterTask(unready, boss, MorheimArea, MurlocQuest, true);
        // Model the returning party member's saved bar, then exercise the real group kill and reward.
        for (auto const& objective : quest->GetObjectives())
            if (objective.ObjectID == 116981)
                ready.SetQuestObjectiveData(quest, &objective, objective.Amount);
        TickTask(ready);
        Require(ready.InSamePhase(&boss) && !unready.InSamePhase(&boss), "Zemorath's phase leaked to an unready party member");
        int32 const readyWrapper = ready.GetQuestObjectiveData(StormheimAssault, 121407);

        AssaultParty party(key, {&player, &ready, &unready});
        Lethal(player, boss, killer);
        (ready.*Access(AssaultKillQueueTag{})).Update(150);
        (unready.*Access(AssaultKillQueueTag{})).Update(150);
        CheckReward(ready, boss, MurlocQuest, readyWrapper);
        Require(!unready.GetQuestObjectiveData(MurlocQuest, 117032) && !unready.WorldQuestCompleted(MurlocQuest),
            "The native group death credited Zemorath before the recipient filled the bar");
        std::cout << "PASS Zemorath group death rewarded only members who had filled the bar\n";
    }
    else
        Lethal(player, boss, killer);
    CheckReward(player, boss, MurlocQuest, initialWrapper);
    Require(!player.HasAura(SummonMurgulis), "Murgulis's owner aura survived the quest reward");
    std::cout << "PASS An Invasion of... Murlocs? race " << unsigned(race) << " killer " << killer << '\n';
}

void CheckRotationCleanup()
{
    uint32 const key = SoulsQuest * 100 + 90;
    Map map(Legion, key, 0, DIFFICULTY_NONE);
    auto& boss = LoadEnemy(map, KormagSpawn);
    auto& focus = LoadEnemy(map, KormagSpawn + 1);
    auto& otherFocus = LoadEnemy(map, KormagSpawn + 2);
    AssaultPlayer player(map, RACE_HUMAN, key);
    EnterTask(player, focus, SoulsArea, SoulsQuest, true);
    Click(player, focus, FocusSpell);
    Require(player.GetQuestObjectiveData(SoulsQuest, 116800) == 1, "The old rotation's real focus click was not recorded");

    auto* quest = sQuestDataStore->GetQuestTemplate(SoulsQuest);
    auto* rotation = const_cast<WorldQuest*>(sQuestDataStore->GetWorldQuest(quest));
    ++rotation->StartTime; // A fresh start receipt with the same actors resident in the map.
    player.RefreshWorldQuestAreaTasks();
    TickTask(player);
    boss.Update(1000);
    Require(!player.GetQuestObjectiveData(SoulsQuest, 116800) && boss.IsFlying() &&
        boss.HasAura(Beam, otherFocus.GetGUID()), "Previous rotation progress or ward state leaked into the next attempt");

    sQuestDataStore->ClearWorldQuest();
    sQuestDataStore->QueueWorldQuestTaskRefreshes();
    (player.*Access(AssaultKillQueueTag{})).Update(150);
    TickTask(player);
    boss.Update(1000);
    Click(player, otherFocus, FocusSpell);
    Require(!player.InSamePhase(&otherFocus) && !player.CanRewardWorldQuest(quest) &&
        !boss.HasAura(Beam, otherFocus.GetGUID()), "Expired Stormheim rotation left a reward, visible click, or active beam");
    std::cout << "PASS Stormheim rotation replacement and expiry reset progress, ward, visibility and reward admission\n";
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        LoadStormheimTasks();
        sWorld->setIntConfig(CONFIG_LEGION_ENABLED_PATCH, 2);
        auto* wrapper = sQuestDataStore->GetQuestTemplate(StormheimAssault);
        for (uint32 attempt = 0; attempt < 100 && !sQuestDataStore->GetWorldQuest(wrapper); ++attempt)
            sQuestDataStore->GenerateWorldQuestUpdate();
        Require(sQuestDataStore->GetWorldQuest(wrapper) && sWorldStateMgr.GetWorldStateValue(13005) == 1 &&
            sWorldStateMgr.GetWorldStateValue(12834) == 1 && sWorldStateMgr.GetWorldStateValue(12836) == 1,
            "The native Stormheim rotation did not activate both world quests");
        for (uint8 race : {RACE_HUMAN, RACE_ORC})
            for (uint32 killer = 0; killer < 3; ++killer)
            {
                CheckSouls(race, killer, (killer + race) % 2);
                CheckMurlocs(race, killer);
            }
        CheckRotationCleanup();
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
