#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "BadYak.h"
#include "CreatureTextMgr.h"
#include <array>
#include <fstream>

void AddSC_bad_yak();

namespace
{
using namespace BadYak;

constexpr uint32 Interact = 119919;
constexpr std::array<uint32, 4> Channels{119912, 119916, 119917, Approach};
constexpr std::array<uint32, 4> CreditEntries{61606, 61607, 61608, 61609};
constexpr std::array<uint32, 4> Periods{5000, 5000, 18000, 4000};
std::string UpdateFile;

void LoadBadYakData()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(30929,30930)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(379710,220478)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(30929,30930)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(30929,30930)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureId IN(61161,61585,61617) AND GroupID>=10");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(119912,119916,119917,119918)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=61163");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=61163 OR SourceEntry IN(30929,30930,119912,119916,119917,119918,119940)");
    std::ifstream update(UpdateFile);
    Require(bool(update), "The staged Bad Yak migration is missing");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        auto const end = line.find_last_not_of(" \t\r");
        if (end != std::string::npos && line[end] == ';')
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }

    Require(statement.empty(), "Incomplete Bad Yak migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(30929,30930)");
    LoadBarrensQuests(sql.c_str(), 2);
    auto addons = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(30929,30930)");
    Require(addons && addons->GetRowCount() == 2, "The original Bad Yak quest addon rows are missing");
    do
    {
        auto fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(fields);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    } while (addons->NextRow());

    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_bad_yak();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, TempleSpawn + 1);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* Yak(Player& player)
{
    for (auto const& guid : *player.GetSummonList(Ruthers))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn())
            return creature;
    return nullptr;
}

bool AdvanceYak(LootPlayer& player, uint32 duration)
{
    auto* map = player.GetMap();
    bool boarded = false;
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        boarded |= player.GetVehicleCreatureBase() && player.GetVehicleCreatureBase()->GetEntry() == Ruthers;
        sScriptMgr->OnUpdate(&player, 100);
        if (auto* yak = Yak(player))
            yak->Update(100);
        boarded |= player.GetVehicleCreatureBase() && player.GetVehicleCreatureBase()->GetEntry() == Ruthers;
        map->MoveAllCreaturesInMoveList();
        map->RemoveAllObjectsInRemoveList();
    }
    return boarded;
}

void Click(LootPlayer& player, Creature& yak)
{
    if (player.HasUnitState(UNIT_STATE_JUMPING))
    {
        WorldPackets::Movement::MoveKnockBackAck ack{WorldPacket(CMSG_MOVE_KNOCK_BACK_ACK)};
        ack.Ack.movementInfo = player.m_movementInfo;
        ack.Ack.movementInfo.Guid = player.GetGUID();
        ack.Ack.movementInfo.Pos.Relocate(player.GetPosition());
        ack.Ack.movementInfo.RemoveMovementFlag(MOVEMENTFLAG_MASK_MOVING);
        player.GetSession()->HandleMoveKnockBackAck(ack);
        player.GetSession()->HandleMovementOpcode(CMSG_MOVE_FALL_LAND, ack.Ack.movementInfo);
    }

    Move(player, yak.GetNearPosition(1.0f,0.0f));
    player.SetOrientation(player.GetAngle(&yak));
    player.m_movementInfo.Pos.SetOrientation(player.GetOrientation());
    player.SetKnockBackTime(0);
    player.RemoveSpellCooldown(Interact);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Interact));
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = yak.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    AdvanceYak(player, 200);
}

void CheckFaction(LootPlayer& player, LootPlayer& visitor, Creature& temple, Creature& lakeside, Creature& yak, bool interruptions)
{
    if (interruptions)
    {
        Click(visitor, yak);
        Require(!visitor.GetChannelSpellId() && !visitor.GetQuestObjectiveData(QuestId, CreditEntries[0]),
            "Another quest owner accessed the private yak");
        Click(player, yak);
        Require(player.GetChannelSpellId() == Channels[0], "Pet Gently did not start from the native click");
        WorldPackets::Spells::CancelChannelling cancel{WorldPacket(CMSG_CANCEL_CHANNELLING)};
        cancel.ChannelSpell = Channels[0];
        player.GetSession()->HandleCancelChanneling(cancel);
        AdvanceYak(player, 5500);
        Require(!player.GetQuestObjectiveData(QuestId, CreditEntries[0]), "A canceled demonstration granted credit");
    }

    for (std::size_t stage = 0; stage < Channels.size(); ++stage)
    {
        Click(player, yak);
        std::cout << "SITE channel " << unsigned(player.getRace()) << ' ' << stage << ' ' << player.GetChannelSpellId() << std::endl;
        Require(player.GetChannelSpellId() == Channels[stage] && yak.HasAura(Channels[stage], player.GetGUID()),
            "Ruthers did not channel the next original action");
        Require(!player.GetQuestObjectiveData(QuestId, CreditEntries[stage]), "The demonstration advanced immediately on click");
        bool const boarded = AdvanceYak(player, Periods[stage] + (stage == 3 ? 2500 : 500));
        std::cout << "SITE stage " << stage << ' ' << boarded << ' ' << player.GetQuestObjectiveData(QuestId, CreditEntries[stage]) << std::endl;
        Require(player.GetQuestObjectiveData(QuestId, CreditEntries[stage]) == 1, "The native channel reaction failed to award its objective");
        Require(boarded == (stage + 1 == Channels.size()), "The native Ruthers seat was lost or entered on the wrong demonstration");
    }

    std::cout << "SITE dismount " << uint32(player.GetQuestStatus(QuestId)) << ' ' << bool(player.GetVehicle())
        << ' ' << (player.GetUnitBeingMoved() == &player) << ' ' << player.HasAura(Board) << std::endl;
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && !player.GetVehicle() &&
        player.GetUnitBeingMoved() == &player && !player.HasAura(Board), "Ruthers left the rider or mover in a broken state");
    Require(!lakeside.hasInvolvedQuest(QuestId) && !temple.hasQuest(PickAYak),
        "Quest markers use the wrong Bluesaddle placement");
    Move(player, temple.GetPosition());
    Reward(player, temple, QuestId);
    Require(player.GetQuestRewardStatus(QuestId) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(PickAYak), false),
        "The temple reward did not make Pick a Yak available");
    std::cout << "PASS Bad Yak faction " << unsigned(player.getRace()) << " native channels, native seat, turn-in and follow-up admission\n";
}

void CheckBadYak()
{
    LoadBadYakData();
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto* temple = Spawn(map, Bluesaddle, TempleSpawn);
    auto* lakeside = Spawn(map, Bluesaddle, LakesideSpawn);
    Require(temple && lakeside, "The two Bluesaddle locations are missing");
    LootPlayer alliance(KeepSession(map, "Bad Yak Alliance"), map, 3092901, temple->GetPosition());
    LootPlayer horde(KeepSession(map, "Bad Yak Horde"), map, 3092902, temple->GetPosition());
    PrepareVisitor(alliance, RACE_HUMAN);
    PrepareVisitor(horde, RACE_ORC);
    for (auto* player : {&alliance, &horde})
    {
        player->SetLevel(90);
        Require(!player->CanTakeQuest(sQuestDataStore->GetQuestTemplate(PickAYak), false),
            "Pick a Yak was available before Bad Yak");
        Move(*player, lakeside->GetPosition());
        Accept(*player, *lakeside, QuestId);
        Require(player->GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "The lakeside location accepted Bad Yak");
        Move(*player, temple->GetPosition());
        Accept(*player, *temple, QuestId);
        AdvanceYak(*player, 500);
        Require(player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && Yak(*player),
            "The original Bad Yak acceptance did not publish Ruthers");
    }

    auto const first = Yak(alliance)->GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = alliance.FindQuestSlot(QuestId);
    alliance.GetSession()->HandleQuestLogRemoveQuest(abandon);
    AdvanceYak(alliance, 700);
    Require(!Yak(alliance) && Yak(horde), "Abandonment affected the wrong yak or left one behind");
    Move(alliance, temple->GetPosition());
    Accept(alliance, *temple, QuestId);
    AdvanceYak(alliance, 500);
    Require(Yak(alliance) && Yak(alliance)->GetGUID() != first && Yak(alliance) != Yak(horde),
        "Reaccepting reused an expired or foreign actor");

    CheckFaction(alliance, horde, *temple, *lakeside, *Yak(alliance), true);
    CheckFaction(horde, alliance, *temple, *lakeside, *Yak(horde), false);
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, CheckBadYak, false);
}
