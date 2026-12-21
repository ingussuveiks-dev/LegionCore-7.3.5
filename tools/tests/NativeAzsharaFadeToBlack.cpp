#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "TemporarySummon.h"

void AddSC_azshara_fade();

namespace
{
constexpr uint32 Fade = 24467, Katrana = 36638, Malicion = 36649, Kalecgos = 36689;
constexpr uint32 KatranaSpawn = 99556, MalicionSpawn = 99550;

enum class Fight { Stranger, PartyPet, Abandoned, Direct };

class FadePet : public LootPet
{
public:
    FadePet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        SetPhaseId(owner.GetPhases(), false);
        m_ControlledByPlayer = true;
    }
};

class FadeParty : public Group
{
public:
    FadeParty(LootPlayer& first, LootPlayer& second) : _players{&first, &second}
    {
        this->*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(Fade, 0);
        for (auto* player : _players)
        {
            MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<MemberSlotList&>(GetMemberSlots()).push_back(slot);
            player->SetGroup(this, 0);
        }
        sGroupMgr->AddGroup(this);
    }

    ~FadeParty()
    {
        for (auto* player : _players)
            player->SetGroup(nullptr);
        sGroupMgr->RemoveGroup(this);
    }

private:
    std::array<LootPlayer*, 2> _players;
};

void LoadFadeToBlack(char const* migration)
{
    std::string const quests = "(14392,24467,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(250502,99556,99550,146769857)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=34712");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195676");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,36638,36649)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(35867,36638,36649,36689)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=0 AND entryorguid IN(35867,36638,36649,36689,-99556,-99550)) OR (source_type=9 AND entryorguid=3664900)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(14392,24467)) OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(36638,36649,36689,3664900)) "
        "OR (SourceTypeOrReferenceId=13 AND SourceEntry=69841)");
    if (migration)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
        for (auto const* name : {"creature_template", "smart_scripts"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The Fade migration requires shadow tables");
        }
        std::ifstream input(migration);
        Require(bool(input), "The staged Fade to Black migration must load");
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            input.clear();
            input.seekg(0);
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 9);
    LoadMulgoreActors();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    auto const katranaBinding = sObjectMgr->GetScriptId("npc_azshara_fade_katrana");
    auto const malicionBinding = sObjectMgr->GetScriptId("npc_azshara_fade_malicion");
    if (migration || katranaBinding || malicionBinding)
    {
        Require(katranaBinding && malicionBinding, "Both Fade actor bindings must load");
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_azshara_fade();
        sScriptMgr->SwapScriptContext(true);
    }
}

void DefeatFadeActor(Creature& enemy, Unit& finisher)
{
    Require(enemy.IsAlive() && finisher.IsValidAttackTarget(&enemy), "The placed Fade to Black target must be attackable");
    auto const damage = uint32(std::ceil(double(enemy.GetHealth(&finisher)) * std::max(1.0f, enemy.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&enemy, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!enemy.IsAlive(), "The placed target must die through native damage");
}

void CheckFight(Fight fight, bool baseline)
{
    Map map(1, 399, 0, DIFFICULTY_NONE);
    auto& kalec = *Spawn(map, 35867, 250502);
    auto& katrana = *Spawn(map, Katrana, KatranaSpawn);
    auto& malicion = *Spawn(map, Malicion, MalicionSpawn);
    Require(dynamic_cast<SmartAI*>(katrana.AI()) && dynamic_cast<SmartAI*>(malicion.AI()), "The actual Sable Ridge SmartAI actors must load");
    LootPlayer player(KeepSession(map, "Fade to Black participant"), map, 361447, kalec.GetPosition());
    LootPlayer witness(KeepSession(map, "Fade to Black witness"), map, 361448, kalec.GetPosition());
    for (auto* actor : {&player, &witness})
    {
        actor->SetClass(CLASS_HUNTER);
        PrepareVisitor(*actor, RACE_GOBLIN);
        actor->SetLevel(19);
        actor->SetMaxHealth(100000);
        actor->SetFullHealth();
        actor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        actor->GetSession()->SetServerControlledPlayer();
        VisitMulgore(*actor, kalec);
        Accept(*actor, kalec, Fade);
        Require(actor->GetQuestStatus(Fade) == QUEST_STATUS_INCOMPLETE, "Kalec's original combat quest must be active");
    }
    Move(witness, katrana.GetNearPosition(7.0f, 0.0f));
    VisitMulgore(player, katrana);
    std::optional<FadeParty> party;
    if (fight == Fight::PartyPet)
        party.emplace(player, witness);
    katrana.AI()->AttackStart(&player);
    katrana.Update(100);
    if (fight == Fight::PartyPet)
    {
        FadePet pet(player, map);
        DefeatFadeActor(katrana, pet);
    }
    else
        DefeatFadeActor(katrana, player);

    Tick(player, 200);
    Tick(witness, 200);
    if (fight == Fight::Abandoned)
    {
        Abandon(player, Fade);
        VisitMulgore(player, kalec);
        Accept(player, kalec, Fade);
        VisitMulgore(player, katrana);
        Require(player.GetQuestStatus(Fade) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(Fade, Katrana),
            "The second attempt must not inherit Katrana's death");
    }
    if (fight == Fight::Direct)
    {
        VisitMulgore(player, malicion);
        DefeatFadeActor(malicion, player);
    }

    bool helperSeen = false;
    for (uint32 elapsed = 0; elapsed < 18000; elapsed += 100)
    {
        malicion.Update(100);
        std::list<Creature*> helpers;
        GetCreatureListWithEntryInGrid(helpers, &malicion, Kalecgos, 70.f);
        for (auto* helper : helpers)
        {
            if (!helperSeen)
                std::cout << "POINT helper distance=" << helper->GetDistance(&malicion) << " LOS=" << helper->IsWithinLOSInMap(&malicion)
                    << " same faction=" << (helper->getFaction() == malicion.getFaction()) << std::endl;
            helperSeen = true;
            helper->Update(100);
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
        Tick(player, 100);
        Tick(witness, 100);
        if (!malicion.IsAlive() && (fight == Fight::Abandoned || player.GetQuestObjectiveData(Fade, Malicion)))
            break;
    }
    std::cout << "POINT helper=" << helperSeen << " Malicion alive=" << malicion.IsAlive()
        << " participant=" << player.GetQuestObjectiveData(Fade, Katrana) << '/' << player.GetQuestObjectiveData(Fade, Malicion)
        << " witness=" << witness.GetQuestObjectiveData(Fade, Katrana) << '/' << witness.GetQuestObjectiveData(Fade, Malicion) << std::endl;
    Require(!malicion.IsAlive() && (helperSeen || fight == Fight::Direct), "The actual fight must end in Malicion's death");
    bool const completed = fight != Fight::Abandoned;
    Require(player.GetQuestObjectiveData(Fade, Malicion) == uint32(completed), "The actual finisher must credit only the attempt that earned it");
    Require(witness.GetQuestObjectiveData(Fade, Malicion) == uint32(baseline || fight == Fight::PartyPet),
        "Exactly one Malicion credit must reach a legitimate group member or reproduce the original unrelated witness bug");
    if (completed)
    {
        Require(player.GetQuestStatus(Fade) == QUEST_STATUS_COMPLETE, "The original two objectives must finish the quest");
        VisitMulgore(player, kalec);
        Reward(player, kalec, Fade);
        Require(player.GetQuestRewardStatus(Fade), "Kalec's original quest reward must accept the completed fight");
    }
}

void CheckFadeToBlack()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_FADE_MIGRATION");
    bool const baseline = std::getenv("LEGION_AZSHARA_FADE_BASELINE");
    LoadFadeToBlack(migration);
    Require(sSpellMgr->GetSpellInfo(69841), "Kalecgos' original finishing spell must exist");
    CheckFight(Fight::Stranger, baseline);
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL Unrelated player received Malicion credit" << std::endl;
        return;
    }
    CheckFight(Fight::PartyPet, false);
    CheckFight(Fight::Abandoned, false);
    CheckFight(Fight::Direct, false);
    std::cout << "PASS Kalecgos finisher, stranger exclusion, pet and group credit, abandoned-attempt isolation, direct death and Kalec reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFadeToBlack, false); }
