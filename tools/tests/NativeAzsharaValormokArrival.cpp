#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "SmartAI.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 Arrival = 24497, Feast = 24433, Commando = 24434, Head = 14462, Bombing = 24430;
constexpr uint32 Defender = 36816, Sentinel = 36914, Lorekeeper = 36849;
constexpr std::array<uint32, 13> Defenders{97965,97966,97970,97982,97984,98013,98015,98016,98017,98023,98026,98027,98028};
constexpr std::array<uint32, 7> Sentinels{97962,97963,97964,97975,98020,98034,98047};

class FeastPet : public LootPet
{
public:
    FeastPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        SetPhaseId(owner.GetPhases(), false);
        m_ControlledByPlayer = true;
    }
};

class FeastParty : public Group
{
public:
    FeastParty(LootPlayer& owner, LootPlayer& partner) : _owner(owner), _partner(partner)
    {
        this->*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(Feast, 0);
        for (auto* player : {&_owner, &_partner})
        {
            MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<MemberSlotList&>(GetMemberSlots()).push_back(slot);
            player->SetGroup(this, 0);
        }
        sGroupMgr->AddGroup(this);
    }

    ~FeastParty()
    {
        _owner.SetGroup(nullptr);
        _partner.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(this);
    }

private:
    LootPlayer& _owner;
    LootPlayer& _partner;
};

void LoadValormok(char const* migration)
{
    std::string const quests = "(14462,14477,24430,24433,24434,24497,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name + " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND "
        "(guid IN(98549,98551,98560,100987,97967,97965,97966,97970,97982,97984,98013,98015,98016,98017,98023,98026,98027,98028,"
        "97962,97963,97964,97975,98020,98034,98047))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=34712");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195676");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,36816,36914,36849)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(36816,36914)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(14462,24430,24433,24434,24497)) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(36816,36914))");
    if (migration)
    {
        auto table = WorldDatabase.Query("SHOW CREATE TABLE conditions");
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Quest conditions must be isolated");
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
            "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        std::ifstream input(migration);
        Require(bool(input), "The staged Valormok migration must load");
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
    LoadMulgoreQuestTemplates(quests, 13);
    LoadMulgoreActors();
    sSmartScriptMgr->LoadSmartAIFromDB();
}

void DefeatTalrendis(Creature& enemy, LootPlayer& owner, Unit& finisher)
{
    VisitMulgore(owner, enemy);
    if (&finisher != &owner)
    {
        finisher.SetPhaseMask(owner.GetPhaseMask(), false);
        finisher.NearTeleportTo(owner.GetPosition());
    }
    Require(enemy.IsAlive() && finisher.IsValidAttackTarget(&enemy), "The real Talrendis target must be attackable");
    auto const damage = uint32(std::ceil(double(enemy.GetHealth(&finisher)) * std::max(1.0f, enemy.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&enemy, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!enemy.IsAlive(), "The Talrendis actor must die from the real hit");
    Tick(owner, 500);
}

void CheckValormok()
{
    auto const* migration = std::getenv("LEGION_AZSHARA_VALORMOK_MIGRATION");
    bool const baseline = std::getenv("LEGION_AZSHARA_VALORMOK_BASELINE");
    LoadValormok(migration);
    Map map(1, 398, 0, DIFFICULTY_NONE);
    auto& chawg = *Spawn(map, 36730, 98549);
    auto& andorel = *Spawn(map, 36919, 98551);
    auto& hackel = *Spawn(map, 36903, 98560);
    auto& gurlorn = *Spawn(map, 37142, 100987);
    LootPlayer owner(KeepSession(map, "Valormok hunter"), map, 361447, chawg.GetPosition());
    LootPlayer partner(KeepSession(map, "Valormok existing quest"), map, 361448, chawg.GetPosition());
    for (auto* actor : {&owner, &partner})
    {
        actor->SetClass(CLASS_HUNTER);
        PrepareVisitor(*actor, actor == &owner ? RACE_GOBLIN : RACE_ORC);
        actor->SetLevel(22);
        actor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        actor->GetSession()->SetServerControlledPlayer();
    }

    auto checkOffers = [&](LootPlayer& player, bool allowed)
    {
        for (auto const& [giver, quest] : {std::pair{&chawg, Feast}, std::pair{&chawg, Head}, std::pair{&andorel, Commando}})
        {
            VisitMulgore(player, *giver);
            Accept(player, *giver, quest);
            Require(player.IsActiveQuest(quest) == allowed, "Unexpected admission at the original Valormok quest giver");
        }
    };
    if (baseline)
    {
        checkOffers(partner, false);
        std::cout << "EXPECTED COUNTERFACTUAL Requiring Airborne Again blocks direct Valormok arrivals\n";
        return;
    }
    checkOffers(partner, true);
    Require(!partner.IsActiveQuest(Arrival) && !partner.GetQuestRewardStatus(Arrival),
        "Direct arrival must not silently give or reward the optional flight quest");
    Abandon(partner, Commando);

    VisitMulgore(owner, gurlorn);
    Accept(owner, gurlorn, Arrival);
    Require(owner.GetQuestStatus(Arrival) == QUEST_STATUS_COMPLETE && !owner.GetQuestRewardStatus(Arrival),
        "The existing delivery quest must be ready for the Chawg hand-in");
    VisitMulgore(owner, chawg);
    Reward(owner, chawg, Arrival);
    Require(owner.GetQuestRewardStatus(Arrival), "Chawg must reward the original Airborne Again delivery");
    checkOffers(owner, true);
    Abandon(owner, Commando);

    VisitMulgore(owner, hackel);
    owner.SetRewardedQuest(14477); // The earlier demolition chain has its own probe.
    Accept(owner, hackel, Bombing);
    Require(!owner.IsActiveQuest(Bombing), "Push the Button alone must not open the bombing mission");
    auto& first = *Spawn(map, Defender, Defenders.front());
    auto& wrong = *Spawn(map, Lorekeeper, 97967);
    DefeatTalrendis(wrong, owner, owner);
    Require(!owner.GetQuestObjectiveData(Feast, Defender) && !owner.GetQuestObjectiveData(Feast, Sentinel),
        "A Lorekeeper must not count towards either Feast objective");
    DefeatTalrendis(first, owner, owner);
    Require(owner.GetQuestObjectiveData(Feast, Defender) == 1, "A real Defender kill must count");
    Abandon(owner, Feast);
    VisitMulgore(owner, chawg);
    Accept(owner, chawg, Feast);
    Require(!owner.GetQuestObjectiveData(Feast, Defender), "A newly accepted Feast must start with zero kills");

    {
        FeastParty party(owner, partner);
        FeastPet pet(owner, map);
        uint32 defenders = 0, sentinels = 0;
        auto defeat = [&](Creature& enemy, Unit& finisher, uint32 objective, uint32 expected)
        {
            VisitMulgore(partner, enemy);
            DefeatTalrendis(enemy, owner, finisher);
            Tick(partner, 500);
            auto const ownerCount = owner.GetQuestObjectiveData(Feast, objective);
            auto const partnerCount = partner.GetQuestObjectiveData(Feast, objective);
            Require(ownerCount == expected && partnerCount == expected,
                ("Unexpected party credit for " + std::to_string(objective) + ": expected " + std::to_string(expected) +
                    ", owner " + std::to_string(ownerCount) + ", partner " + std::to_string(partnerCount)).c_str());
        };
        for (uint32 spawn : std::span(Defenders).subspan(1))
        {
            auto& target = *Spawn(map, Defender, spawn);
            Require(dynamic_cast<SmartAI*>(target.AI()), "The native Defender SmartAI must be active");
            defeat(target, defenders % 2 ? static_cast<Unit&>(owner) : pet, Defender, defenders + 1);
            ++defenders;
        }
        Require(owner.GetQuestStatus(Feast) == QUEST_STATUS_INCOMPLETE, "Defenders alone cannot complete Feast");
        for (uint32 spawn : Sentinels)
        {
            auto& target = *Spawn(map, Sentinel, spawn);
            Require(dynamic_cast<SmartAI*>(target.AI()), "The native Sentinel SmartAI must be active");
            ++sentinels;
            defeat(target, sentinels % 2 ? static_cast<Unit&>(pet) : owner, Sentinel, std::min(sentinels, 6u));
        }
        Require(owner.GetQuestStatus(Feast) == QUEST_STATUS_COMPLETE && partner.GetQuestStatus(Feast) == QUEST_STATUS_COMPLETE,
            "Twelve Defenders and six Sentinels must complete both accepted logs");
    }
    VisitMulgore(owner, hackel);
    Accept(owner, hackel, Bombing);
    Require(!owner.IsActiveQuest(Bombing), "Feast completion without the actual Chawg reward must not open the bombing mission");
    for (auto* actor : {&owner, &partner})
    {
        VisitMulgore(*actor, chawg);
        Reward(*actor, chawg, Feast);
        Require(actor->GetQuestRewardStatus(Feast), "Chawg must reward either valid completed Feast log");
    }
    Require(!partner.GetQuestRewardStatus(Arrival), "The direct arrival must earn Chawg's Feast reward without the flight reward");
    VisitMulgore(owner, hackel);
    Accept(owner, hackel, Bombing);
    Require(owner.IsActiveQuest(Bombing), "Hackel must accept the player after the authentic Feast reward and the demolition reward");
    std::cout << "PASS Valormok offers for direct and flight arrivals, placed targets, player and pet kills, nearby party, retry, Chawg rewards and Hackel handoff\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckValormok, false); }
