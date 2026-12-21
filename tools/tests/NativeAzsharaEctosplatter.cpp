#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "Group.h"
#include "GroupMgr.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 Survey = 14202;
constexpr uint32 Gunk = 14209;
constexpr uint32 Sample = 48780;
constexpr uint32 Ectosplatter = 35558;

class MennarPet : public LootPet
{
public:
    MennarPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
        m_ControlledByPlayer = true;
    }
};

void LoadEctosplatter()
{
    std::string const quests = "(14202,14209,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=1 AND guid IN(250497,260725)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(35526,35558)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(3196,35558)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(35526,35558)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=35526");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1 AND guid=35160");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=195686");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=16) "
        "OR (SourceTypeOrReferenceId=17 AND SourceEntry IN(67689,67687)) OR (SourceTypeOrReferenceId=18 AND SourceGroup=35526) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry=14209) OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(35526,35558))");
    if (auto const* path = std::getenv("LEGION_AZSHARA_ECTOSPLATTER_MIGRATION"))
    {
        for (auto const* table : {"smart_scripts", "quest_template"})
        {
            auto shadow = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + table).c_str());
            Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The migration must run on private fixture tables");
        }
        std::ifstream input(path);
        Require(bool(input), "The repair migration must be readable");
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
    sObjectMgr->LoadNPCSpellClickSpells();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
}

std::list<Creature*> FindSludges(Creature& dozer)
{
    std::list<Creature*> mobs;
    dozer.GetCreatureListWithEntryInGrid(mobs, Ectosplatter, 30.0f);
    mobs.remove_if([](Creature const* mob) { return !mob->IsAlive(); });
    return mobs;
}

void InspectDozer(LootPlayer& player, Creature& dozer)
{
    VisitMulgore(player, dozer);
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = dozer.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
    for (uint32 step = 0; step < 12; ++step)
    {
        Tick(player, 250);
        dozer.Update(250);
    }
}

Creature& SummonSludge(LootPlayer& player, Creature& dozer)
{
    InspectDozer(player, dozer);
    auto active = FindSludges(dozer);
    Require(active.size() == 1 && active.front()->ToTempSummon(), "The Dozer inspection must produce one original Ectosplatter summon");
    return *active.front();
}

void DefeatSludge(LootPlayer& owner, Creature& sludge, Unit& finisher)
{
    VisitMulgore(owner, sludge);
    if (&finisher != &owner)
    {
        finisher.NearTeleportTo(owner.GetPosition());
        owner.GetMap()->MoveAllCreaturesInMoveList();
    }
    Require(finisher.IsValidAttackTarget(&sludge), "The native Ectosplatter must be attackable");
    uint32 const damage = uint32(std::ceil(double(sludge.GetHealth(&finisher)) * std::max(1.0f, sludge.GetHealthMultiplierForTarget(&finisher)))) + 1;
    finisher.DealDamage(&sludge, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Tick(owner, 250);
    Require(!sludge.IsAlive() && sludge.GetLootRecipient() == &owner, "The genuine Ectosplatter corpse must resolve its actual killer or owner");
}

void LootSample(LootPlayer& owner, Creature& sludge)
{
    Require(!owner.GetItemCount(Sample), "The sample must come from the Ectosplatter corpse");
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = sludge.GetGUID();
    owner.GetSession()->HandleLootUnit(open);
    WorldPackets::Loot::LootResponse response;
    sludge.loot.BuildLootResponse(response, &owner, ALL_PERMISSION);
    auto entry = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& row) { return row.Loot.ItemID == Sample; });
    Require(entry != response.Items.end(), "The real specimen must be available to the eligible looter");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({sludge.loot.GetGUID(), entry->LootListID});
    owner.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(owner.GetItemCount(Sample) == 1, "Exactly one specimen must enter the bag");
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = sludge.GetGUID();
    owner.GetSession()->HandleLootRelease(close);
}

void ClearCorpse(Creature& sludge)
{
    Map* map = sludge.GetMap();
    sludge.ToTempSummon()->UnSummon();
    map->RemoveAllObjectsInRemoveList();
}

void WaitForDozer(LootPlayer& player)
{
    auto const* info = sSpellMgr->GetSpellInfo(67689);
    Require(info, "The authored Dozer inspection spell must be available");
    auto ready = [&] { return !player.HasSpellCooldown(info->Id) && !player.GetGlobalCooldownMgr().HasGlobalCooldown(info); };
    for (uint32 step = 0; step < 600 && !ready(); ++step)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        GameTime::UpdateGameTimers();
    }
    Require(ready(), "The native Dozer click did not become available after its recovery time");
}

void CheckEctosplatter()
{
    LoadEctosplatter();
    Map map(1, 395, 0, DIFFICULTY_NONE);
    auto& custer = *Spawn(map, 35088, 250497);
    auto& dozer = *Spawn(map, 35526, 260725);
    LootPlayer player(KeepSession(map, "Mennar dozer inspector"), map, 361423, custer.GetPosition());
    LootPlayer visitor(KeepSession(map, "Mennar bystander"), map, 361424, custer.GetPosition());
    for (auto* actor : {&player, &visitor})
    {
        PrepareVisitor(*actor, RACE_GOBLIN);
        actor->SetLevel(18);
        actor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        actor->GetSession()->SetServerControlledPlayer();
    }
    InspectDozer(visitor, dozer);
    Require(FindSludges(dozer).empty(), "The original Dozer must reject an unrelated player before any summon");
    player.SetRewardedQuest(Survey);
    VisitMulgore(player, custer);
    Accept(player, custer, Gunk);
    Require(player.GetQuestStatus(Gunk) == QUEST_STATUS_INCOMPLETE, "Custer must offer the native follow-up after the survey");
    auto& first = SummonSludge(player, dozer);
    InspectDozer(player, dozer);
    Require(FindSludges(dozer).size() == 1, "Repeated clicks must not create concurrent Ectosplatters");

    DefeatSludge(visitor, first, visitor);
    if (std::getenv("LEGION_AZSHARA_ECTOSPLATTER_BASELINE"))
    {
        Require(visitor.GetItemCount(Sample) == 1, "The old death action must hand an item to a bystander without the quest");
        std::cout << "EXPECTED COUNTERFACTUAL the Ectosplatter death action awards a sample with no active quest" << std::endl;
        return;
    }
    Require(!visitor.GetItemCount(Sample) && !player.GetItemCount(Sample), "An unrelated kill must not grant an unlooted sample");
    ClearCorpse(first);
    WaitForDozer(player);
    auto& second = SummonSludge(player, dozer);
    DefeatSludge(player, second, player);
    LootSample(player, second);
    Require(player.GetQuestStatus(Gunk) == QUEST_STATUS_COMPLETE, "The real corpse loot must complete the original quest");
    Abandon(player, Gunk);
    Require(!player.GetItemCount(Sample), "The sample must not survive abandonment");
    ClearCorpse(second);

    MennarPet pet(player, map);
    auto* guardian = map.SummonCreature(299, player.GetPosition(), sSummonPropertiesStore.LookupEntry(67), 60000, &player);
    Require(guardian && guardian->IsControlledByPlayer() && guardian->GetCharmerOrOwnerPlayerOrPlayerItself() == &player,
        "The native temporary guardian must belong to the eligible player");
    VisitMulgore(player, custer);
    Accept(player, custer, Gunk);
    Require(player.GetQuestStatus(Gunk) == QUEST_STATUS_INCOMPLETE, "Custer must reopen the follow-up without the abandoned specimen");
    WaitForDozer(player);
    auto& petTarget = SummonSludge(player, dozer);
    DefeatSludge(player, petTarget, pet);
    LootSample(player, petTarget);
    ClearCorpse(petTarget);
    Abandon(player, Gunk);

    auto unbind = [&player, &visitor](Group* group)
    {
        player.SetGroup(nullptr);
        visitor.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(group);
        delete group;
    };
    std::unique_ptr<Group, decltype(unbind)> party(new Group(), unbind);
    (*party).*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(Gunk, 0);
    party->SetLootMethod(FREE_FOR_ALL);
    visitor.SetRewardedQuest(Survey);
    for (auto* member : {&player, &visitor})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(party->GetMemberSlots()).push_back(slot);
        member->SetGroup(party.get(), 0);
        VisitMulgore(*member, custer);
        Accept(*member, custer, Gunk);
    }
    sGroupMgr->AddGroup(party.get());
    WaitForDozer(player);
    auto& partyTarget = SummonSludge(player, dozer);
    VisitMulgore(visitor, partyTarget);
    DefeatSludge(player, partyTarget, *guardian);
    LootSample(visitor, partyTarget);
    Require(!player.GetItemCount(Sample), "The guardian's owner must not get an unlooted sample either");
    ClearCorpse(partyTarget);
    guardian->UnSummon();
    map.RemoveAllObjectsInRemoveList();
    VisitMulgore(visitor, custer);
    Reward(visitor, custer, Gunk);
    Require(visitor.GetQuestRewardStatus(Gunk) && !visitor.GetItemCount(Sample), "Custer must accept the obtained sample and consume it on reward");
    std::cout << "PASS Ectosplatter native inspection, bystander rejection, player/pet/guardian and party corpse loot, abandonment, and reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckEctosplatter, false); }
