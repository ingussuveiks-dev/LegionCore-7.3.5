#ifndef LEGIONCORE_VASHJIR_FUEL_STATION_SCRIPT_H
#define LEGIONCORE_VASHJIR_FUEL_STATION_SCRIPT_H

#include "CreatureTextMgr.h"
#include "GameObjectAI.h"
#include "ScriptedGossip.h"
#include "VashjirFuelStation.h"
#include <algorithm>

namespace VashjirFuelStation
{
constexpr uint32 Station = 203461;
constexpr uint32 MixSpell = 78598;
constexpr uint32 Start = 1;
constexpr uint32 FirstDose = 10;
constexpr uint32 Mix = 20;
constexpr uint32 Restart = 21;
constexpr uint32 Review = 30;
constexpr uint32 IntroMenu = 11586;
constexpr uint32 ResultMenu = 11594;
constexpr std::array<uint32, 6> DoseMenus{11593, 11588, 11589, 11590, 11591, 11592};
constexpr std::array<uint32, 5> ReviewOptions{42009, 42010, 42011, 42014, 42016};
constexpr std::array<uint32, 5> AllianceFeedback{42018, 42019, 42020, 42023, 42025};
constexpr std::array<uint32, 5> HordeFeedback{42032, 42033, 42034, 42036, 42038};

inline uint32 QuestFor(Player const& player)
{
    return player.GetTeam() == HORDE ? HordeQuest : AllianceQuest;
}

inline QuestStatusData* ActiveState(Player& player)
{
    auto* status = player.getQuestStatus(QuestFor(player));
    return status && status->Status == QUEST_STATUS_INCOMPLETE ? status : nullptr;
}

inline void SaveState(Player& player, QuestStatusData& status, uint32 state)
{
    status.SavedScriptData = state;
    player.SetQuestStatus(QuestFor(player), QUEST_STATUS_INCOMPLETE);
}

inline void RepairLegacyStatus(Player& player)
{
    auto* status = player.getQuestStatus(QuestFor(player));
    if (status && status->Status == QUEST_STATUS_COMPLETE && !(status->SavedScriptData & Evaluated))
        player.IncompleteQuest(QuestFor(player));
}

inline bool AtStation(Player const& player, GameObject const& station)
{
    uint64 const expected = player.GetTeam() == HORDE ? 240193 : 240192;
    return player.IsAlive() && !player.HasPendingTeleport() && station.GetEntry() == Station &&
        station.GetMapId() == 0 && station.GetDBTableGUIDLow() == expected && station.IsInWorld() && station.isSpawned() &&
        !station.HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) &&
        player.InSamePhase(&station) && player.IsWithinDistInMap(&station, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&station);
}

inline bool AtEngineer(Player const& player, Creature const& engineer)
{
    bool const horde = player.GetTeam() == HORDE;
    return player.IsAlive() && !player.HasPendingTeleport() && engineer.IsAlive() && engineer.GetMapId() == 0 &&
        engineer.GetEntry() == (horde ? 41669 : 41666) && engineer.GetDBTableGUIDLow() == (horde ? 159239 : 159236) &&
        player.InSamePhase(&engineer) && player.IsWithinDistInMap(&engineer, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&engineer);
}

inline void AddOption(Player& player, uint32 index, uint32 text, uint32 action)
{
    if (auto const* broadcast = sBroadcastTextStore.LookupEntry(text))
        player.PlayerTalkClass->GetGossipMenu().AddMenuItem(index, GossipOptionNpc::None,
            sDB2Manager.GetBroadcastTextValue(broadcast, player.GetSession()->GetSessionDbcLocale(), player.getGender()),
            GOSSIP_SENDER_MAIN, action, "", 0);
}

inline uint32 EvaluationIndex(Player& player)
{
    auto const* status = ActiveState(player);
    uint32 const product = status ? PendingProduct(status->SavedScriptData) : 0;
    if (!product || !player.HasItemCount(product))
        return Products.size();
    return uint32(std::find(Products.begin(), Products.end(), product) - Products.begin());
}

inline void Evaluate(Player& player, Creature& engineer, uint32 action)
{
    auto* status = ActiveState(player);
    auto const index = EvaluationIndex(player);
    if (!status || index == Products.size() || action != Review + index || !AtEngineer(player, engineer))
        return;

    player.DestroyItemCount(Products[index], 1, true);
    player.PlayerTalkClass->SendCloseGossip();
    player.PlayerTalkClass->ClearMenus();
    CreatureTextEntry message{};
    message.BroadcastTextID = (player.GetTeam() == HORDE ? HordeFeedback : AllianceFeedback)[index];
    sCreatureTextMgr->SendText(&engineer, &message, player.GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
    if (Products[index] == Promising)
    {
        status->SavedScriptData = Evaluated;
        player.CompleteQuest(QuestFor(player));
    }
    else
        SaveState(player, *status, 0);
}

class go_vashjir_fuel_station : public GameObjectScript
{
public:
    go_vashjir_fuel_station() : GameObjectScript("go_vashjir_fuel_station") { }

    bool OnGossipHello(Player* player, GameObject* station) override
    {
        if (!AtStation(*player, *station))
            return true;
        RepairLegacyStatus(*player);
        auto* status = ActiveState(*player);
        if (!status)
        {
            Show(*player, *station, 11587, 16181);
            return true;
        }
        if (uint32 product = PendingProduct(status->SavedScriptData))
        {
            if (player->HasItemCount(product))
            {
                ShowResult(*player, *station);
                return true;
            }
            SaveState(*player, *status, 0);
        }
        if (auto const count = DoseTotal(status->SavedScriptData))
            ShowDoseMenu(*player, *station, count);
        else
        {
            SetMenu(*player, IntroMenu);
            AddOption(*player, 0, 42002, Start);
            player->PlayerTalkClass->SendGossipMenu(16188, station->GetGUID());
        }
        return true;
    }

    struct StationAI : GameObjectAI
    {
        explicit StationAI(GameObject* station) : GameObjectAI(station) { }

        bool GossipSelect(Player* player, uint32 menu, uint32 index) override
        {
            auto const& gossip = player->PlayerTalkClass->GetGossipMenu();
            if (menu == gossip.GetMenuId() && gossip.GetMenuItemSender(index) == GOSSIP_SENDER_MAIN)
                Select(*player, *go, menu, gossip.GetMenuItemAction(index));
            return true;
        }
    };

    GameObjectAI* GetAI(GameObject* station) const override { return new StationAI(station); }

private:
    static void Select(Player& player, GameObject& station, uint32 menu, uint32 action)
    {
        auto* status = ActiveState(player);
        if (!status || !AtStation(player, station) || PendingProduct(status->SavedScriptData))
            return;
        auto const state = status->SavedScriptData;
        auto const count = DoseTotal(state);
        if (menu == IntroMenu && action == Start && !count)
        {
            ShowDoseMenu(player, station, 0);
            return;
        }
        if (count > 5 || menu != DoseMenus[count])
            return;
        if (action == Restart && count)
        {
            for (std::size_t index = 0; index < Doses.size(); ++index)
                if (auto const amount = DoseCount(state, index))
                    player.DestroyItemCount(Doses[index], amount, true);
            SaveState(player, *status, 0);
            ShowDoseMenu(player, station, 0);
        }
        else if (action >= FirstDose && action < FirstDose + Doses.size() && count < 5)
        {
            auto const index = action - FirstDose;
            if (player.AddItem(Doses[index], 1))
            {
                SaveState(player, *status, state + (1u << (index * DoseBits)));
                ShowDoseMenu(player, station, count + 1);
            }
        }
        else if (action == Mix && count == 5)
        {
            for (std::size_t index = 0; index < Doses.size(); ++index)
                if (player.GetItemCount(Doses[index]) < DoseCount(state, index))
                    return;

            auto const index = ResultIndex(state);
            if (player.CastSpell(&player, MixSpell, true) != SPELL_CAST_OK || !player.AddItem(Products[index], 1))
                return;
            for (std::size_t dose = 0; dose < Doses.size(); ++dose)
                if (auto const amount = DoseCount(state, dose))
                    player.DestroyItemCount(Doses[dose], amount, true);
            SaveState(player, *status, (index + 1) << ProductShift);
            ShowResult(player, station);
        }
    }

    static void SetMenu(Player& player, uint32 menu)
    {
        player.PlayerTalkClass->ClearMenus();
        player.PlayerTalkClass->GetGossipMenu().SetMenuId(menu);
    }

    static void Show(Player& player, GameObject& station, uint32 menu, uint32 text)
    {
        SetMenu(player, menu);
        player.PlayerTalkClass->SendGossipMenu(text, station.GetGUID());
    }

    static void ShowDoseMenu(Player& player, GameObject& station, uint32 count)
    {
        if (count > 5)
            return;
        SetMenu(player, DoseMenus[count]);
        if (count < 5)
        {
            for (uint32 index = 0; index < Doses.size(); ++index)
                AddOption(player, index, 41998 + index, FirstDose + index);
        }
        else
            AddOption(player, 1, 42003, Mix);
        if (count)
            AddOption(player, count == 5 ? 2 : 3, 42004, Restart);
        player.PlayerTalkClass->SendGossipMenu(16182 + count, station.GetGUID());
    }

    static void ShowResult(Player& player, GameObject& station)
    {
        Show(player, station, ResultMenu, player.GetTeam() == HORDE ? 16190 : 16189);
    }
};
}

#endif
