#define FINAL_ASSAULT_NATIVE_SUPPORT_ONLY
#include "NativeFinalAssault.cpp"
#undef FINAL_ASSAULT_NATIVE_SUPPORT_ONLY

#include "HellfireChaosTomes.h"

namespace
{
void CheckLibraryCardAtDock(LootPlayer& traveler, Creature& khadgar, bool finalAssaultRewarded)
{
    auto const* quest = sQuestDataStore->GetQuestTemplate(LibraryCard);
    Require(quest && quest->GetObjectives().size() == 1 &&
        quest->GetObjectives().front().ObjectID == HellfireChaosTomes::Tome && quest->GetObjectives().front().Amount == 33,
        "The original Tome of Chaos collection objective is required");
    Accept(traveler, khadgar, LibraryCard);
    if (!finalAssaultRewarded || !std::getenv("LEGION_HFC_LIBRARY_CARD_UPDATE"))
    {
        Require(!traveler.IsActiveQuest(LibraryCard), "The raid collection opened without the rewarded dock handoff");
        if (finalAssaultRewarded)
        {
            Require(!khadgar.hasQuest(LibraryCard), "The stock absent Khadgar starter was not reproduced");
            std::cout << "EXPECTED COUNTERFACTUAL missing Library Card offer on dock " << khadgar.GetMapId() << '\n';
        }
        return;
    }

    Require(khadgar.hasQuest(LibraryCard) && khadgar.hasInvolvedQuest(LibraryCard) && traveler.IsActiveQuest(LibraryCard),
        "The original paid shipyard actor must offer the raid collection");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = traveler.FindQuestSlot(LibraryCard);
    traveler.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!traveler.IsActiveQuest(LibraryCard), "The initial collection attempt could not be abandoned");

    auto const homeRace = traveler.getRace();
    auto const otherRace = homeRace == RACE_ORC ? RACE_HUMAN : RACE_ORC;
    traveler.SetRace(otherRace);
    traveler.setFactionForRace(otherRace);
    Accept(traveler, khadgar, LibraryCard);
    Require(!traveler.IsActiveQuest(LibraryCard), "The wrong faction used this shared Khadgar offer");
    traveler.SetRace(homeRace);
    traveler.setFactionForRace(homeRace);

    auto& camp = *(sMapMgr->*Access(DockReturnMapsTag{})).at(DraenorMap);
    auto& dock = *khadgar.GetMap();
    Position const dockApproach = traveler.GetPosition();
    Visit(traveler, camp, TrailCamp);
    Require(!traveler.CanTakeQuest(quest, false), "Khadgar's shared entry advertised the raid collection away from the dock");
    PortToDock(traveler, dock, dockApproach);

    Accept(traveler, khadgar, LibraryCard);
    Require(traveler.GetQuestStatus(LibraryCard) == QUEST_STATUS_INCOMPLETE,
        "The original dock actor did not start a fresh accepted attempt");
    Require(traveler.AddItem(HellfireChaosTomes::Tome, 32), "The fixture could not seed the collected Tomes");
    TurnInCouncil(traveler, khadgar, LibraryCard);
    Require(traveler.GetQuestStatus(LibraryCard) == QUEST_STATUS_INCOMPLETE && traveler.GetItemCount(HellfireChaosTomes::Tome) == 32,
        "Khadgar accepted an incomplete collection");
    Require(traveler.AddItem(HellfireChaosTomes::Tome, 1) && traveler.GetQuestStatus(LibraryCard) == QUEST_STATUS_COMPLETE,
        "Thirty-three real carried Tomes did not complete the collection objective");
    TurnInCouncil(traveler, khadgar, LibraryCard);
    TurnInCouncil(traveler, khadgar, LibraryCard);
    Require(traveler.GetQuestRewardStatus(LibraryCard) && !traveler.GetItemCount(HellfireChaosTomes::Tome),
        "The original dock actor must take the Tomes and reward the collection once");
    std::cout << "PASS Library Card admission, abandonment, real inventory and reward packets on dock " << dock.GetId() << '\n';
}

void CheckLibraryCard()
{
    LoadFinalAssault(true);
    CheckFaction(AllianceShipyard, false, CheckLibraryCardAtDock);
    CheckFaction(HordeShipyard, true, CheckLibraryCardAtDock);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLibraryCard, false); }
