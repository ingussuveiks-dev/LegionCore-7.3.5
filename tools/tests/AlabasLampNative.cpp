#define GRIFTAH_LAMP_NATIVE_SUPPORT_ONLY
#include "GriftahLampNative.cpp"
#include "AlabasLamp.h"
#include "GossipData.h"
#include "NPCPackets.h"

void AddSC_alabas_lamp();

namespace
{
constexpr uint32 Genie = AlabasLamp::Genie, GenieIntroduction = 47603, GeniePartnership = 47604, CoinsOfAir = 47605;
constexpr uint32 LampOfAlabas = 151131;

void LoadGenie(std::string const& intro, std::string const& extension)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(47591,47592,47603,47604,47605)");
    ShadowWorldTable("quest_template_addon", "ID IN(47591,47592,47603,47604,47605)");
    ShadowWorldTable("quest_objectives", "QuestID IN(47591,47592,47603,47604,47605)");
    ShadowWorldTable("creature_queststarter", "quest IN(47591,47592,47603,47604,47605)");
    ShadowWorldTable("creature_questender", "quest IN(47591,47592,47603,47604,47605)");
    ShadowWorldTable("creature", "guid=273038 OR id=123087");
    ShadowWorldTable("creature_template", "entry IN(103792,123087)");
    ShadowWorldTable("npc_vendor", "entry=103792");
    ShadowWorldTable("npc_text", "ID=55200");
    ShadowWorldTable("gossip_menu", "MenuID=55200");
    ShadowWorldTable("gossip_menu_option", "MenuID=55200");
    ShadowWorldTable("conditions", "(SourceTypeOrReferenceId=19 AND SourceEntry IN(47591,47592,47603,47604,47605)) OR "
        "(SourceTypeOrReferenceId=25 AND SourceGroup=103792)");
    ApplyMigration(intro);
    if (!extension.empty())
    {
        ApplyMigration(extension);
        ApplyMigration(extension);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "AlabasLamp.inc"
        , 5, CoinsOfAir);
    for (auto id : {GenieIntroduction, GeniePartnership})
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id))->SetSpecialFlag(QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_SPEAKTO);
    auto classMasks = WorldDatabase.Query("SELECT ID,AllowableClasses FROM quest_template_addon WHERE ID IN(47591,47592,47603,47604,47605)");
    Require(bool(classMasks), "Rogue quest class restrictions could not be loaded");
    do
    {
        auto fields = classMasks->Fetch();
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()))->AllowableClasses = fields[1].GetInt32();
    } while (classMasks->NextRow());
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 273039);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadVendors();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadCreatureQuestRelations();
    if (!extension.empty())
    {
        sObjectMgr->LoadNPCText();
        sGossipDataStore->LoadGossipMenu();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_alabas_lamp();
        sScriptMgr->SwapScriptContext(true);
    }
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{DalaranMap,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{DalaranMap,{}}});
}

Creature* PersonalGenie(LootPlayer& player)
{
    for (auto const& guid : *player.GetSummonList(Genie))
        if (auto* genie = player.GetMap()->GetCreature(guid); genie && !genie->IsDespawn())
            return genie;
    return nullptr;
}

void MoveAt(LootPlayer& player, Position const& location)
{
    player.UpdatePosition(location, true);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void TickGenie(LootPlayer& player, uint32 duration)
{
    for (auto elapsed = 0u; elapsed < duration; elapsed += 100)
    {
        Advance(player, 100);
        if (auto* genie = PersonalGenie(player))
            genie->Update(100);
        player.GetMap()->MoveAllCreaturesInMoveList();
        player.GetMap()->RemoveAllObjectsInRemoveList();
    }
}

void SpeakTo(LootPlayer& player, Creature const& genie)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = genie.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void CheckAlabas()
{
    auto const intro = sConfigMgr->GetStringDefault("AlabasLamp.Griftah", "");
    auto const extension = sConfigMgr->GetStringDefault("AlabasLamp.Migration", "");
    LoadGenie(intro, extension);
    Map map(DalaranMap, 47603, 0, DIFFICULTY_NONE);
    auto const* spawn = sObjectMgr->GetCreatureData(VendorSpawn);
    Require(spawn && spawn->id == Vendor, "Original Griftah placement missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto* vendor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(DalaranMap, Vendor, VendorSpawn));
    Require(vendor && vendor->hasQuest(PurchaseQuest) && vendor->hasQuest(ShiningQuest), "Griftah setup is absent");
    if (extension.empty())
    {
        auto offer = WorldDatabase.Query("SELECT COUNT(*) FROM creature_queststarter WHERE quest IN(47603,47604,47605)");
        Require(offer && offer->Fetch()[0].GetUInt64() == 0, "Original Al'Abas offer gap was not reproduced");
        std::cout << "BASELINE Griftah introduction works with no Al'Abas quest offers\n";
        return;
    }
    for (uint8 race : {RACE_HUMAN, RACE_BLOODELF})
    {
        LootPlayer rogue(KeepSession(map, "Al'Abas lamp route"), map, 476030 + race, vendor->GetPosition());
        rogue.SetClass(CLASS_ROGUE);
        PrepareVisitor(rogue, race);
        rogue.SetLevel(100);
        rogue.SetMoney(4000 * GOLD);
        TickGenie(rogue, 600);
        Require(!PersonalGenie(rogue), "Al'Abas appeared before the actual polishing");
        Accept(rogue, *vendor, PurchaseQuest);
        Purchase(rogue, *vendor, DubiousLamp, true);
        TurnIn(rogue, *vendor, PurchaseQuest);
        Accept(rogue, *vendor, ShiningQuest);
        Purchase(rogue, *vendor, ShiningKit, true);
        PolishLamp(rogue);
        TickGenie(rogue, 500);
        auto* genie = PersonalGenie(rogue);
        Require(genie && rogue.GetItemCount(PolishedLamp) == 1 && genie->hasQuest(GenieIntroduction) &&
            rogue.GetSummonList(Genie)->size() == 1 && !rogue.CanTakeQuest(sQuestDataStore->GetQuestTemplate(GenieIntroduction), false),
            "The original polishing must publish one private guide and leave Griftah's turn-in pending");
        TurnIn(rogue, *vendor, ShiningQuest);
        if (race == RACE_BLOODELF)
        {
            rogue.DestroyItemCount(PolishedLamp, 1, true);
            TickGenie(rogue, 500);
            Require(!PersonalGenie(rogue), "Losing the original lamp left an active genie");
            Purchase(rogue, *vendor, PolishedLamp, true);
            TickGenie(rogue, 500);
            genie = PersonalGenie(rogue);
            Require(genie, "A genuine replacement lamp failed to restore Al'Abas");
        }
        {
            LootPlayer visitor(KeepSession(map, "Al'Abas foreign observer"), map, 476090 + race, genie->GetPosition());
            visitor.SetClass(CLASS_ROGUE);
            PrepareVisitor(visitor, race);
            visitor.SetLevel(100);
            Require(!visitor.CanInteractWithQuestGiver(genie), "A foreign Rogue could interact with another player's genie");
        }
        sScriptMgr->OnPlayerBeforeLogout(&rogue);
        map.RemoveAllObjectsInRemoveList();
        Require(!PersonalGenie(rogue), "A private genie persisted through logout");
        TickGenie(rogue, 600);
        genie = PersonalGenie(rogue);
        Require(genie, "Re-entry with the genuine lamp did not recover the dialogue");
        MoveAt(rogue, genie->GetPosition());
        Accept(rogue, *genie, GeniePartnership);
        Require(rogue.GetQuestStatus(GeniePartnership) == QUEST_STATUS_NONE, "Two introductory quests were offered together");
        Accept(rogue, *genie, GenieIntroduction);
        Require(rogue.GetQuestStatus(GenieIntroduction) == QUEST_STATUS_INCOMPLETE, "The original introduction was not accepted");
        SpeakTo(rogue, *genie);
        Require(rogue.GetQuestStatus(GenieIntroduction) == QUEST_STATUS_COMPLETE, "The actual Al'Abas dialogue did not award native talk credit");
        TurnIn(rogue, *genie, GenieIntroduction);
        Require(rogue.GetQuestRewardStatus(GenieIntroduction) && !rogue.GetItemCount(PolishedLamp),
            "The original introduction did not exchange the polished lamp");
        TickGenie(rogue, 300);
        genie = PersonalGenie(rogue);
        Require(genie, "The genie was lost during the original item exchange");
        MoveAt(rogue, genie->GetPosition());
        Accept(rogue, *genie, GeniePartnership);
        SpeakTo(rogue, *genie);
        Require(rogue.GetQuestStatus(GeniePartnership) == QUEST_STATUS_COMPLETE, "The second native Al'Abas conversation did not finish");
        TurnIn(rogue, *genie, GeniePartnership);
        Require(rogue.GetQuestRewardStatus(GeniePartnership), "The second quest turn-in failed");
        Accept(rogue, *genie, CoinsOfAir);
        Require(rogue.GetQuestStatus(CoinsOfAir) == QUEST_STATUS_COMPLETE, "The real Coins of Air offer did not become available");
        TurnIn(rogue, *genie, CoinsOfAir);
        Require(rogue.GetQuestRewardStatus(CoinsOfAir) && rogue.GetItemCount(LampOfAlabas) == 1 &&
            !rogue.GetItemCount(PolishedLamp), "The native reward did not grant one original Lamp of Al'Abas");
        TickGenie(rogue, 600);
        Require(!PersonalGenie(rogue), "The introduction's genie remained after the three quest rewards");
        std::cout << "PASS private Al'Abas visit, staged talk and original lamp reward for race " << unsigned(race) << '\n';
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckAlabas, false); }
