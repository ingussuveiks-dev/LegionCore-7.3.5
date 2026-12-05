#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "EventObjectData.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 Durotar = 1, FirstbornRises = 42484, Grave = 186;
constexpr uint32 Button = 213932, RaiseNazgrim = 213614, Credit = 107719;
constexpr ObjectGuid::LowType GraveSpawn = 400344;

void Accept(Player& player)
{
    player.SetQuestStatus(FirstbornRises, QUEST_STATUS_INCOMPLETE);
    player.SetQuestSlot(0, FirstbornRises);
}

void CheckGrave(uint8 race, bool baseline)
{
    Map map(Durotar, 300, 0, DIFFICULTY_NONE);
    WorldSession session(0, "Nazgrim grave", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    NativePlayer player(&session, map, 101, Position{1179.03f, -4464.97f, 21.3549f, 3.78188f});
    player.SetLevel(100);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 0, race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEATH_KNIGHT);
    player.setFactionForRace(race);
    player.SetPhaseId({7121}, false);

    auto* grave = map.GetEventObject(ObjectGuid::Create<HighGuid::EventObject>(Durotar, Grave, GraveSpawn));
    Require(grave && grave->GetDBTableGUIDLow() == GraveSpawn && player.InSamePhase(grave), "The placed Durotar grave did not load");
    grave->Update(10);
    if (baseline)
    {
        Require(grave->ActivatedForPlayer(&player), "Expected original visit to consume the grave before quest acceptance");
        std::cout << "EXPECTED COUNTERFACTUAL unqualified visit consumed the original grave, action=" << player.HasAura(Button)
            << ", race " << unsigned(race) << '\n';
        session.SetPlayer(nullptr);
        return;
    }
    Require(!player.HasAura(Button) && !grave->ActivatedForPlayer(&player), "An unqualified visit consumed the grave");

    Accept(player);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
    grave->Update(10);
    Require(!player.HasAura(Button) && !grave->ActivatedForPlayer(&player), "A non-Death Knight received the action");
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEATH_KNIGHT);
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_MOUNT);
    grave->Update(10);
    Require(!player.HasAura(Button) && !grave->ActivatedForPlayer(&player), "A mounted visit consumed the grave");
    player.RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_MOUNT);
    grave->Update(10);
    Require(player.HasAura(Button) && grave->ActivatedForPlayer(&player), "Dismount did not restore the real action");
    auto* const button = player.GetAuraEffect(Button, EFFECT_0);
    auto* const overrideData = button ? sOverrideSpellDataStore.LookupEntry(button->GetMiscValue()) : nullptr;
    Require(overrideData && std::find(std::begin(overrideData->Spells), std::end(overrideData->Spells), RaiseNazgrim) !=
        std::end(overrideData->Spells), "The native button did not expose Raise Nazgrim");

    auto const gravePosition = grave->GetPosition();
    map.PlayerRelocation(&player, gravePosition.GetPositionX() + 8.0f, gravePosition.GetPositionY(),
        gravePosition.GetPositionZ(), gravePosition.GetOrientation());
    grave->Update(10);
    Require(!player.HasAura(Button) && !grave->ActivatedForPlayer(&player), "Leaving the grave retained its action");
    map.PlayerRelocation(&player, gravePosition.GetPositionX(), gravePosition.GetPositionY(),
        gravePosition.GetPositionZ(), gravePosition.GetOrientation());
    grave->Update(10);
    Require(player.HasAura(Button), "Returning to the grave did not restore the action");
    player.RemoveActiveQuest(FirstbornRises);
    player.SetQuestSlot(0, 0);
    grave->Update(10);
    Require(!player.HasAura(Button) && !grave->ActivatedForPlayer(&player), "Quest abandonment retained the action");
    Accept(player);
    grave->Update(10);
    Require(player.HasAura(Button) && !player.GetQuestObjectiveData(FirstbornRises, Credit),
        "Reacceptance did not restore the action or advanced the objective before the cast");

    Require(player.CastSpell(&player, RaiseNazgrim, false) == SPELL_CAST_OK, "The native Raise Nazgrim spell failed");
    for (uint32 step = 0; step < 280 && player.GetQuestStatus(FirstbornRises) != QUEST_STATUS_COMPLETE; ++step)
        player.Unit::Update(50);
    std::cout << "Raise route: cast-time=" << sSpellMgr->GetSpellInfo(213633)->CalcCastTime()
        << " result aura=" << player.HasAura(213679) << " summons=" << player.GetSummonList(107597)->size()
        << " objective=" << player.GetQuestObjectiveData(FirstbornRises, Credit) << '\n';
    Require(player.GetQuestStatus(FirstbornRises) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(FirstbornRises, Credit) == 1, "The genuine Raise Nazgrim spell did not complete the objective");
    grave->Update(10);
    Require(!player.HasAura(Button) && !grave->ActivatedForPlayer(&player), "Finishing the objective retained the action");
    player.RemoveActiveQuest(FirstbornRises);
    session.SetPlayer(nullptr);
    std::cout << "PASS grave admission, dismount, leave/reenter, abandonment recovery and native raise, race " << unsigned(race) << '\n';
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        DisableMgr::LoadDisables();
        sObjectMgr->LoadItemTemplates();
        sQuestDataStore->LoadQuests();
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE eventobject AS SELECT * FROM legion_world.eventobject WHERE guid=400344");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE eventobject_template AS SELECT * FROM legion_world.eventobject_template WHERE entry=186");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE "
            "(entryorguid=186 AND source_type=13) OR (entryorguid=107597 AND source_type=0)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
            "WHERE SourceTypeOrReferenceId=22 AND SourceEntry=186");
        WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_SmartScripts();
        sScriptMgr->SwapScriptContext(true);
        sEventObjectDataStore->LoadEventObjectTemplates();
        sEventObjectDataStore->LoadEventObjects();
        sSmartScriptMgr->LoadSmartAIFromDB();
        sConditionMgr->LoadConditions();
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
        ObjectAccessor::SetGuidSize(HighGuid::EventObject, GraveSpawn + 1);
        auto* const button = sSpellMgr->GetSpellInfo(Button);
        Require(button && sSpellMgr->GetSpellInfo(RaiseNazgrim), "The 7.3.5 grave spells are missing");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Durotar, {}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Durotar, {}}});
        auto const baseline = std::getenv("NAZGRIM_GRAVE_BASELINE") != nullptr;
        CheckGrave(RACE_HUMAN, baseline);
        CheckGrave(RACE_ORC, baseline);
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
