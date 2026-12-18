#include "Creature.h"
#include "CreatureTextMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"

namespace
{
constexpr uint32 QuestId = 32381;
constexpr uint32 Tram = 369;
constexpr uint32 Townsley = 68526;
constexpr uint32 DeliveryOptions = 32381;
constexpr uint32 FirstOption = QuestId * 10;

struct Drink
{
    uint32 Item, Create, Take, Patron, Credit, Clue, AcceptLine;
};

constexpr std::array<Drink, 3> Drinks{{
    {92975, 135066, 135065, 68537, 68527, 70223, 70240},
    {92976, 135067, 135064, 68540, 68528, 70224, 70250},
    {92977, 135068, 135063, 68539, 68529, 70222, 70238}
}};

constexpr std::array<std::array<uint32, 3>, 3> WrongOrders{{
    {{0, 70248, 70234}},
    {{70243, 0, 70235}},
    {{70245, 70246, 0}}
}};

bool IsBrawlpubActor(Creature const& actor)
{
    if (actor.GetMapId() != Tram)
        return false;
    switch (actor.GetDBTableGUIDLow())
    {
        case 262455:
        case 146735524:
        case 146776379:
        case 146776382:
            return actor.GetEntry() == Townsley;
        case 262419:
        case 146776390:
            return actor.GetEntry() == Drinks[0].Patron;
        case 262435:
        case 146776397:
            return actor.GetEntry() == Drinks[1].Patron;
        case 262469:
        case 146776363:
            return actor.GetEntry() == Drinks[2].Patron;
        default:
            return false;
    }
}

bool CanServe(Player& player, Creature const& actor)
{
    return IsBrawlpubActor(actor) && actor.IsAlive() && player.IsAlive() && player.GetTeam() == ALLIANCE && player.CanContact() &&
        !player.IsSpectator() && !player.HasPendingTeleport() && !player.GetVehicle() && !player.isInFlight() &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.FindQuestSlot(QuestId) < MAX_QUEST_LOG_SIZE &&
        player.InSamePhase(&actor) && player.IsWithinDistInMap(&actor, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&actor);
}

size_t PendingDrink(Player const& player)
{
    auto next = std::find_if(Drinks.begin(), Drinks.end(), [&](Drink const& drink)
    {
        return player.GetQuestObjectiveData(QuestId, drink.Credit) == 0;
    });
    return size_t(next - Drinks.begin());
}

void Speak(Creature& actor, Player const& player, uint32 text)
{
    CreatureTextEntry line{};
    line.BroadcastTextID = text;
    sCreatureTextMgr->SendText(&actor, &line, player.GetGUID(), CHAT_MSG_MONSTER_SAY, LANG_UNIVERSAL, TEXT_RANGE_PERSONAL);
}

struct CatchSpyAI final : ScriptedAI
{
    explicit CatchSpyAI(Creature* actor) : ScriptedAI(actor) { }

    void sGossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        auto const& menu = player->PlayerTalkClass->GetGossipMenu();
        auto* selection = menu.GetItem(option);
        if (!selection || menuId != menu.GetMenuId() || menuId != me->GetCreatureTemplate()->GossipMenuId ||
            selection->Sender != me->GetDBTableGUIDLow() || !CanServe(*player, *me))
            return;
        size_t const step = PendingDrink(*player);
        if (step == Drinks.size())
            return;
        bool const barkeep = me->GetEntry() == Townsley;
        if (selection->Action != FirstOption + step + (barkeep ? 0 : Drinks.size()))
            return;
        player->PlayerTalkClass->ClearMenus();
        player->PlayerTalkClass->SendCloseGossip();
        auto const& drink = Drinks[step];
        if (barkeep)
        {
            if (!player->HasItemCount(drink.Item, 1))
            {
                ItemPosCountVec destinations;
                auto result = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, drink.Item, 1);
                if (result != EQUIP_ERR_OK)
                {
                    player->SendEquipError(result, nullptr, nullptr, drink.Item);
                    return;
                }
                if (player->CastSpell(player, drink.Create, true) != SPELL_CAST_OK || !player->HasItemCount(drink.Item, 1))
                    return;
            }
            Speak(*me, *player, drink.Clue);
            return;
        }

        if (!player->HasItemCount(drink.Item, 1))
            return;
        if (me->GetEntry() != drink.Patron)
        {
            auto patron = std::find_if(Drinks.begin(), Drinks.end(), [&](Drink const& order) { return order.Patron == me->GetEntry(); });
            if (patron != Drinks.end())
                Speak(*me, *player, WrongOrders[step][patron - Drinks.begin()]);
            return;
        }

        if (me->CastSpell(player, drink.Take, true) != SPELL_CAST_OK || player->HasItemCount(drink.Item, 1))
            return;
        player->KilledMonsterCredit(drink.Credit);
        Speak(*me, *player, drink.AcceptLine);
    }
};

class npc_to_catch_a_spy final : public CreatureScript
{
public:
    npc_to_catch_a_spy() : CreatureScript("npc_to_catch_a_spy") { }

    CreatureAI* GetAI(Creature* actor) const override
    {
        if (IsBrawlpubActor(*actor))
            return new CatchSpyAI(actor);
        return new ScriptedAI(actor);
    }

    bool OnGossipHello(Player* player, Creature* actor) override
    {
        if (!CanServe(*player, *actor))
            return false;
        size_t const step = PendingDrink(*player);
        if (step == Drinks.size())
            return false;
        bool const barkeep = actor->GetEntry() == Townsley;
        if (!barkeep && !player->HasItemCount(Drinks[step].Item, 1))
            return false;

        player->PrepareGossipMenu(actor, actor->GetCreatureTemplate()->GossipMenuId, true);
        uint32 const option = uint32(step) + (barkeep ? 0u : uint32(Drinks.size()));
        player->PlayerTalkClass->GetGossipMenu().AddMenuItem(DeliveryOptions, option, uint32(actor->GetDBTableGUIDLow()), FirstOption + option);
        player->SendPreparedGossip(actor);
        return true;
    }
};
}

void AddSC_to_catch_a_spy() { new npc_to_catch_a_spy(); }
