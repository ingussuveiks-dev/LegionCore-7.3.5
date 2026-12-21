#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "SmartScriptMgr.h"
#include <thread>

namespace
{
constexpr uint32 Kezan = 648, Ensemble = 66908, PartyPhase = 59073;
constexpr uint32 Bubbly = 66909, WantsDance = 75046, Happy = 66916;
constexpr uint32 WardrobeMale = 14109, WardrobeFemale = 14110;
constexpr uint32 PartyMale = 14113, PartyFemale = 14153;
constexpr uint32 Pirates = 14115, Uninvited = 14116, Billion = 14120;
constexpr std::array<uint32, 5> RequestAuras{75042, 75044, 75046, 75048, 75050};

void LoadParty()
{
    std::string const quests = "(14109,14110,14113,14153,14115,14116,14120)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto const* name : {"quest_template", "quest_template_addon", "creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name +
            " WHERE " + (std::string_view(name).starts_with("quest_") ? "ID" : "quest") + " IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=648 "
        "AND (id IN(35053,35054,34668,35175,35186,35200,35222,40071) OR guid=189645)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=32689");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=2908");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE entry IN(3196,35200)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE area IN(4737,4765) "
        "AND quest_start IN(14113,14153,14115,14116)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4737");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts "
        "WHERE source_type=0 AND entryorguid IN(34668,35175,35186,35200,40071)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text "
        "WHERE CreatureID IN(34668,35175,35186,35200,40071)");
    WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE ") +
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR " +
        "(SourceTypeOrReferenceId=22 AND SourceEntry IN(34668,35175,35186,35200,40071))").c_str());

    if (auto const* path = std::getenv("LEGION_KEZAN_PARTY_MIGRATION"))
    {
        for (auto const* table : {"creature_template", "smart_scripts", "conditions", "creature_text"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + table).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The migration requires an isolated copy of each affected table");
        }
        WorldDatabase.DirectExecute("ALTER TABLE smart_scripts ADD PRIMARY KEY (entryorguid,source_type,id,link)");
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,"
            "ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        WorldDatabase.DirectExecute("ALTER TABLE creature_text ADD PRIMARY KEY (CreatureID,GroupID,ID,Text(64))");
        std::ifstream input(path);
        Require(bool(input), "The Kezan party migration file must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 7);
    for (uint32 id : {PartyMale, PartyFemale, Pirates, Uninvited, Billion})
    {
        auto& quest = *const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id));
        if (quest.PrevQuestID && sQuestDataStore->GetQuestTemplate(std::abs(quest.PrevQuestID)))
            quest.prevQuests.push_back(quest.PrevQuestID);
        if (quest.ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest.ExclusiveGroup, id);
    }
    LoadMulgoreActors();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellAreas();
    sSmartScriptMgr->LoadSmartAIFromDB();
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Kezan, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Kezan, {}}});
}

void CastPartySkill(LootPlayer& player, Creature& guest, uint32 spell)
{
    VisitMulgore(player, guest);
    auto const* info = sSpellMgr->GetSpellInfo(spell);
    Require(info && player.HasAura(Ensemble) && player.InSamePhase(&guest),
        "The original player action requires the ensemble and a phase-visible guest");
    GameTime::UpdateGameTimers();
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(8);
    while ((player.GetGlobalCooldownMgr().HasGlobalCooldown(info) || player.HasSpellCooldown(spell)) &&
        std::chrono::steady_clock::now() < deadline)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        GameTime::UpdateGameTimers();
    }
    auto const result = player.CastSpell(&guest, spell, false);
    Require(result == SPELL_CAST_OK, ("The ordinary party skill " + std::to_string(spell) +
        " failed with result " + std::to_string(result)).c_str());
    Advance(player, 1600);
}

void StartParty(LootPlayer& player, Creature& host, uint8 gender, uint32 quest)
{
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetGender(gender);
    player.SetLevel(4);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.SetRewardedQuest(WardrobeMale);
    player.SetRewardedQuest(WardrobeFemale);
    VisitMulgore(player, host);
    Accept(player, host, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The original wardrobe partner must offer Life of the Party");
}

uint32 CurrentRequest(Creature& guest)
{
    uint32 skill = 0;
    for (uint32 i = 0; i < RequestAuras.size(); ++i)
        if (guest.HasAura(RequestAuras[i]))
        {
            Require(!skill, "A guest can display only one request at a time");
            skill = Bubbly + i;
        }
    return skill;
}

void UpdateGuest(Creature& guest, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
        guest.Update(100);
}

class PartyGuardian : public LootPet
{
public:
    PartyGuardian(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
    }
};

void CheckPirateHandoff(LootPlayer& player, Map& map, Creature& sassy, Creature& guest)
{
    if (!player.IsActiveQuest(Pirates))
        Accept(player, sassy, Pirates);
    auto& first = *Spawn(map, 35200, 189836);
    VisitMulgore(player, first);
    Require(player.GetQuestStatus(Pirates) == QUEST_STATUS_INCOMPLETE && player.HasAura(59074) &&
        player.InSamePhase(&first) && !player.InSamePhase(&guest),
        "The pirate quest must reveal phase-four attackers and leave the party guests behind");

    uint64 const pirateSpawns[] = {189836, 189837, 189838, 189839, 189920, 189921, 189922, 189923, 189924, 189925, 189926, 189927};
    uint16 const pirateSlot = player.FindQuestSlot(Pirates);
    PartyGuardian guardian(player, map);
    for (uint32 i = 0; i < std::size(pirateSpawns); ++i)
    {
        auto& pirate = *Spawn(map, 35200, pirateSpawns[i]);
        VisitMulgore(player, pirate);
        Require(player.InSamePhase(&pirate), "The recorded pirate must be attackable in phase four");
        Unit* killer = i + 1 == std::size(pirateSpawns) ? static_cast<Unit*>(&guardian) : static_cast<Unit*>(&player);
        if (killer == &guardian)
        {
            guardian.SetPhaseMask(player.GetPhaseMask(), false);
            guardian.NearTeleportTo(player.GetPosition());
        }
        double const health = double(pirate.GetHealth(killer));
        uint32 const damage = uint32(std::ceil(health * std::max(1.0f, pirate.GetHealthMultiplierForTarget(killer)))) + 1;
        killer->DealDamage(&pirate, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Advance(player, 200);
        Require(!pirate.IsAlive() && player.GetQuestSlotCounter(pirateSlot, 0) == i + 1,
            ("Pirate " + std::to_string(i + 1) + " must die and credit the player. Alive=" + std::to_string(pirate.IsAlive()) +
                " credit=" + std::to_string(player.GetQuestSlotCounter(pirateSlot, 0))).c_str());
    }
    Require(player.GetQuestStatus(Pirates) == QUEST_STATUS_COMPLETE, "Twelve actual pirates must complete their quest");
    VisitMulgore(player, sassy);
    Reward(player, sassy, Pirates);
    Require(player.GetQuestRewardStatus(Pirates), "Sassy must reward the completed pirate objective");
    if (!player.IsActiveQuest(Uninvited))
        Accept(player, sassy, Uninvited);

    auto& prince = *Spawn(map, 35222, 189842);
    VisitMulgore(player, prince);
    Require(player.HasAura(59087) && !player.HasAura(59074) && !player.InSamePhase(&first) && player.InSamePhase(&prince),
        "The uninvited guest must reveal the upstairs Gallywix after the pirate phase");
    Reward(player, prince, Uninvited);
    Require(player.GetQuestRewardStatus(Uninvited), "The upstairs Gallywix must reward The Uninvited Guest");
    if (!player.IsActiveQuest(Billion))
        Accept(player, prince, Billion);
    Require(player.IsActiveQuest(Billion), "The Gallywix follow-up offer must remain available");
}

void CheckParty()
{
    LoadParty();
    Map map(Kezan, 420, 0, DIFFICULTY_NONE);
    auto& host = *Spawn(map, 35053, 189795);
    auto& guest = *Spawn(map, 35175, 189807);
    LootPlayer player(KeepSession(map, "Kezan original party skills"), map, 361410, host.GetPosition());
    StartParty(player, host, GENDER_MALE, PartyMale);
    VisitMulgore(player, guest);
    Require(player.HasAura(Ensemble) && player.HasAura(PartyPhase) && player.InSamePhase(&guest),
        "The original area rules must apply the outfit controls and reveal the phase-two guests");

    uint16 const slot = player.FindQuestSlot(PartyMale);
    if (std::getenv("LEGION_KEZAN_PARTY_BASELINE"))
    {
        guest.CastSpell(&guest, WantsDance, true);
        Require(guest.HasAura(WantsDance), "A native guest request aura must be available to the controlled baseline");
        CastPartySkill(player, guest, Bubbly);
        Require(player.GetQuestSlotCounter(slot, 0) == 1 && guest.HasAura(Happy),
            "The old guest must count serving champagne on a guest showing the dance request");
        std::cout << "EXPECTED COUNTERFACTUAL Bubbly advances Life of the Party despite the guest's dance request" << std::endl;
        return;
    }

    auto& secondHost = *Spawn(map, 35054, 189796);
    LootPlayer second(KeepSession(map, "Kezan shared guests"), map, 361411, secondHost.GetPosition());
    StartParty(second, secondHost, GENDER_FEMALE, PartyFemale);
    uint16 secondSlot = second.FindQuestSlot(PartyFemale);

    UpdateGuest(guest, 1500);
    uint32 const skill = CurrentRequest(guest);
    Require(skill >= Bubbly && skill < Bubbly + RequestAuras.size(), "A shared original guest must pick a native request by itself");
    CastPartySkill(player, guest, skill == Bubbly ? Bubbly + 1 : Bubbly);
    Require(!player.GetQuestSlotCounter(slot, 0) && !guest.HasAura(Happy) && CurrentRequest(guest) == skill,
        "A different party skill must leave the request and credit unchanged");
    CastPartySkill(player, guest, skill);
    Require(player.GetQuestSlotCounter(slot, 0) == 1 && !second.GetQuestSlotCounter(secondSlot, 0) &&
        guest.HasAura(Happy) && !CurrentRequest(guest), "The correct skill must make the guest happy and credit only the entertainer");
    CastPartySkill(player, guest, skill);
    CastPartySkill(second, guest, skill);
    Require(player.GetQuestSlotCounter(slot, 0) == 1 && !second.GetQuestSlotCounter(secondSlot, 0),
        "A shared happy guest must reject duplicate requests from both players");
    guest.AI()->Reset();
    UpdateGuest(guest, 39000);
    Require(guest.HasAura(Happy) && !CurrentRequest(guest), "Reset must preserve the happy guest until its recovery finishes");
    UpdateGuest(guest, 2500);
    Require(!guest.HasAura(Happy) && CurrentRequest(guest), "After recovery the shared guest must pose a new native request");
    CastPartySkill(second, guest, CurrentRequest(guest));
    Require(second.GetQuestSlotCounter(secondSlot, 0) == 1, "The second player can entertain the guest after actual recovery");
    Abandon(second, PartyFemale);
    VisitMulgore(second, guest);
    Require(!second.HasAura(Ensemble) && !second.HasAura(PartyPhase) && !second.InSamePhase(&guest),
        "Abandoning the original party must clear its actions and phase");
    VisitMulgore(second, secondHost);
    Accept(second, secondHost, PartyFemale);
    secondSlot = second.FindQuestSlot(PartyFemale);
    Require(secondSlot < MAX_QUEST_LOG_SIZE && !second.GetQuestSlotCounter(secondSlot, 0),
        "A fresh party attempt must start with an empty counter");

    std::array<std::pair<uint32, uint32>, 9> const otherGuests{{
        {35186, 189808}, {35186, 189809}, {35186, 189810}, {35175, 189829}, {35186, 189830},
        {35186, 189831}, {35175, 189832}, {35175, 189833}, {35175, 189834}
    }};
    for (auto const& [entry, spawn] : otherGuests)
    {
        auto& next = *Spawn(map, entry, spawn);
        UpdateGuest(next, 1500);
        uint32 const request = CurrentRequest(next);
        Require(request, "Both kinds of original partygoer must start a request");
        CastPartySkill(player, next, request);
    }
    Require(player.GetQuestSlotCounter(slot, 0) == 10 && player.GetQuestStatus(PartyMale) == QUEST_STATUS_COMPLETE,
        "Ten individual guests must complete the original party objective");

    auto& sassy = *Spawn(map, 34668, 189797);
    VisitMulgore(player, sassy);
    Reward(player, sassy, PartyMale);
    Require(player.GetQuestRewardStatus(PartyMale) && !player.HasAura(Ensemble),
        "Sassy must reward the party and remove the native party controls");
    std::cout << "PASS Kezan request matching, shared guest recovery and Sassy's party reward" << std::endl;
    CheckPirateHandoff(player, map, sassy, guest);
    std::cout << "PASS twelve pirate deaths, Sassy's reward and the upstairs Gallywix handoff" << std::endl;

    UpdateGuest(guest, 42000);
    CastPartySkill(second, guest, CurrentRequest(guest));
    for (auto const& [entry, spawn] : otherGuests)
    {
        auto& next = *Spawn(map, entry, spawn);
        UpdateGuest(next, 42000);
        CastPartySkill(second, next, CurrentRequest(next));
    }
    Require(second.GetQuestStatus(PartyFemale) == QUEST_STATUS_COMPLETE && second.GetQuestSlotCounter(secondSlot, 0) == 10,
        "The retried party branch must also complete from ten real interactions");
    VisitMulgore(second, sassy);
    Reward(second, sassy, PartyFemale);
    Require(second.GetQuestRewardStatus(PartyFemale) && !second.HasAura(Ensemble) &&
        (second.IsActiveQuest(Pirates) || second.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Pirates), false)),
        "The retried party branch must reward and admit the same pirate quest");
    std::cout << "PASS Chip Endale's party branch can be abandoned, retaken, completed and rewarded" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckParty, false); }
