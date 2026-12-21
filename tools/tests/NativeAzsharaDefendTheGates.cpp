#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "Group.h"
#include "GroupMgr.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 UpATree = 14135, Defense = 14146, Arborcide = 14155;
constexpr uint32 Grabbit = 35086, Raider = 35177, Gatekeeper = 35190, Shredder = 35129;
constexpr uint32 Detect = 65051, Hidden = 65050;
constexpr uint32 GatekeeperFixtureGuid = 373001;
constexpr uint32 Raiders[] = {343693,343694,343695,343696,343697,343698,343699,343700,343701,343702,
    343703,343704,343705,343706,343707,343708,343709,343710,343711,373002,373003};

class RearGatePet : public LootPet
{
public:
    RearGatePet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        m_ControlledByPlayer = true;
    }
};

void LoadRearGate()
{
    std::string const quests = "(14135,14146,14155,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND "
        "(guid IN(96918,98134,146768008,146768048,146768049) OR guid BETWEEN 343693 AND 343711)");
    auto const creatureTable = WorldDatabase.Query("SHOW CREATE TABLE creature");
    Require(creatureTable && creatureTable->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
        "The fixture must remap only the isolated creature GUIDs");
    // Keep the original placements within the deliberately small probe GUID table.
    WorldDatabase.DirectExecute("UPDATE creature SET guid=373001 WHERE guid=146768008 AND id=35190");
    WorldDatabase.DirectExecute("UPDATE creature SET guid=373002 WHERE guid=146768048 AND id=35177");
    WorldDatabase.DirectExecute("UPDATE creature SET guid=373003 WHERE guid=146768049 AND id=35177");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon SELECT * FROM legion_world.creature_template_addon WHERE entry IN(35177,35190)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND guid=35160");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195686");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,35177,35190)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(35086,35177,35190)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(35086,35111,35129,35177,35190)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell=65051 AND area=4745");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId=13 AND SourceEntry=66301) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(14146,14155)) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(35086,35111,35129,35177,35190))");
    if (auto const* path = std::getenv("LEGION_AZSHARA_DEFENSE_MIGRATION"))
    {
        for (auto const* name : {"smart_scripts", "spell_area", "creature_template_addon"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The migration must run on private fixture tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE spell_area ADD PRIMARY KEY (spell,area,quest_start,aura_spell,racemask,classmask,gender,active_event)");
        std::ifstream input(path);
        Require(bool(input), "The staged Rear Gate migration must be readable");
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

    LoadMulgoreQuestTemplates(quests, 10);
    LoadMulgoreActors();
    sObjectMgr->LoadCreatureTemplateAddons();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellAreas();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
}

void PrepareDefender(LootPlayer& player)
{
    PrepareVisitor(player, RACE_GOBLIN);
    player.SetLevel(12);
    player.GetSession()->SetServerControlledPlayer();
    player.SetRewardedQuest(UpATree);
}

void Defeat(Creature& raider, Unit& finisher, LootPlayer& player)
{
    VisitMulgore(player, raider);
    if (&finisher != &player)
        finisher.NearTeleportTo(player.GetPosition());
    Require(finisher.IsValidAttackTarget(&raider), "The placed raider must be a native attack target for the eligible player or controlled actor");
    uint32 const damage = uint32(std::ceil(double(raider.GetHealth(&finisher)) * std::max(1.0f, raider.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&raider, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!raider.IsAlive(), "The objective must record a real raider death");
    Tick(player, 200);
}

void CheckRearGate()
{
    LoadRearGate();
    Map map(1, 389, 0, DIFFICULTY_NONE);
    auto& grabbit = *Spawn(map, Grabbit, 96918);
    auto& guard = *Spawn(map, Gatekeeper, GatekeeperFixtureGuid);
    std::vector<Creature*> targets;
    for (uint32 spawn : Raiders)
        targets.push_back(Spawn(map, Raider, spawn));

    LootPlayer first(KeepSession(map, "First Rear Gate defender"), map, 361417, grabbit.GetPosition());
    LootPlayer second(KeepSession(map, "Second Rear Gate defender"), map, 361418, grabbit.GetPosition());
    PrepareDefender(first);
    PrepareDefender(second);

    auto& sentinel = *targets.back();
    VisitMulgore(second, sentinel);
    Require(sentinel.HasAura(Hidden) && !second.canSeeOrDetect(&sentinel), "Raiders must have their source invisibility before a player accepts");
    VisitMulgore(first, grabbit);
    Accept(first, grabbit, Defense);
    Require(first.GetQuestStatus(Defense) == QUEST_STATUS_INCOMPLETE, "Grabbit must offer the native defense after Up a Tree");
    VisitMulgore(first, sentinel);
    Require(first.canSeeOrDetect(&sentinel), "The accepted player must see the real raider at the Rear Gate");
    bool const exposedWithoutQuest = second.canSeeOrDetect(&sentinel);

    VisitMulgore(second, grabbit);
    Accept(second, grabbit, Defense);
    Require(second.GetQuestStatus(Defense) == QUEST_STATUS_INCOMPLETE, "Two players must be able to accept the same defense");
    VisitMulgore(second, sentinel);
    Require(second.canSeeOrDetect(&sentinel), "The second active defender must see the real raider");

    RearGatePet pet(first, map);
    auto* guardian = map.SummonCreature(299, first.GetPosition(), sSummonPropertiesStore.LookupEntry(67), 60000, &first);
    Require(guardian && guardian->IsControlledByPlayer() && guardian->GetCharmerOrOwnerPlayerOrPlayerItself() == &first,
        "The native spell guardian must resolve the actual player owner");
    for (uint32 i = 0; i < 19; ++i)
    {
        Unit& attacker = i == 0 ? static_cast<Unit&>(pet) : i == 1 ? static_cast<Unit&>(*guardian) : static_cast<Unit&>(first);
        Defeat(*targets[i], attacker, first);
        uint32 const credit = first.GetQuestObjectiveData(Defense, Raider);
        if (credit != i + 1)
            std::cerr << "Raider " << targets[i]->GetDBTableGUIDLow() << " kill " << i + 1 << " credited " << credit << '\n';
        Require(credit == i + 1, "A player, pet or guardian kill must give exactly one credit to the owner");
    }
    Require(second.GetQuestObjectiveData(Defense, Raider) == 0, "An ungrouped defender must earn no unrelated credit");
    {
        auto unbind = [&first, &second](Group* group)
        {
            first.SetGroup(nullptr);
            second.SetGroup(nullptr);
            sGroupMgr->RemoveGroup(group);
            delete group;
        };
        std::unique_ptr<Group, decltype(unbind)> group(new Group(), unbind);
        (*group).*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(Defense, 0);
        for (auto* member : {&first, &second})
        {
            Group::MemberSlot slot;
            slot.Guid = member->GetGUID();
            slot.Class = member->getClass();
            const_cast<Group::MemberSlotList&>(group->GetMemberSlots()).push_back(slot);
            member->SetGroup(group.get(), 0);
        }
        sGroupMgr->AddGroup(group.get());
        VisitMulgore(second, *targets[19]);
        Defeat(*targets[19], first, first);
        Tick(second, 200);
        Require(first.GetQuestStatus(Defense) == QUEST_STATUS_COMPLETE && second.GetQuestObjectiveData(Defense, Raider) == 1,
            "An eligible nearby party member must receive one credit for the same real death");
    }
    VisitMulgore(first, grabbit);
    Reward(first, grabbit, Defense);
    Require(first.GetQuestRewardStatus(Defense), "Grabbit must accept twenty actual raider defeats");
    VisitMulgore(second, sentinel);
    bool const hiddenAfterOtherReward = !second.canSeeOrDetect(&sentinel);

    if (!std::getenv("LEGION_AZSHARA_DEFENSE_MIGRATION"))
    {
        Require(exposedWithoutQuest && hiddenAfterOtherReward && sentinel.HasAura(Hidden),
            "The old global aura changes must expose and hide the battlefield for another player");
        std::cout << "EXPECTED COUNTERFACTUAL another player globally reveals and hides the Rear Gate" << std::endl;
        return;
    }

    Require(!exposedWithoutQuest && !hiddenAfterOtherReward, "One defender must never change another player's Rear Gate visibility");
    Require(second.HasAura(Detect) && sentinel.HasAura(Hidden) && guard.HasAura(Hidden), "The quest detector must reveal the original invisible encounter actors");
    Require(guard.canSeeOrDetect(&sentinel) && sentinel.canSeeOrDetect(&guard),
        "The invisible opponents must retain their native ability to see one another");
    auto& away = *Spawn(map, 35111, 98134);
    VisitMulgore(second, away);
    Require(!second.HasAura(Detect), "Leaving the Rear Gate must remove its native detector");
    VisitMulgore(second, sentinel);
    Require(second.HasAura(Detect) && second.canSeeOrDetect(&sentinel), "Returning to the Rear Gate must restore eligible visibility");
    Abandon(second, Defense);
    Tick(second, 1000);
    Require(!second.HasAura(Detect) && !second.canSeeOrDetect(&sentinel), "Abandoning the defense must hide the battlefield for the former defender");
    VisitMulgore(second, grabbit);
    Accept(second, grabbit, Defense);
    VisitMulgore(second, sentinel);
    Require(second.HasAura(Detect) && second.canSeeOrDetect(&sentinel), "Retry must recover that player's battlefield visibility");
    Defeat(sentinel, second, second);
    Require(second.GetQuestObjectiveData(Defense, Raider) == 1, "The second defender must still earn credit after the first player turned in");

    VisitMulgore(first, grabbit);
    Accept(first, grabbit, Arborcide);
    Require(first.GetQuestStatus(Arborcide) == QUEST_STATUS_INCOMPLETE && !first.HasAura(Detect),
        "The normal Arborcide offer must follow the defense without the defense detector");
    std::cout << "PASS Defend the Gates independent visibility, player/pet/guardian/group credit, area and quest retry, and Arborcide offer" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRearGate, false); }
