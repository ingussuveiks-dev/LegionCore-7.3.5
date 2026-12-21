#ifndef KEZAN_BANK_HEIST_H
#define KEZAN_BANK_HEIST_H

#include "Define.h"

class GameObject;
class Player;

namespace KezanBankHeist
{
constexpr uint32 MapId = 648, BankArea = 4770, Quest = 14122, Riches = 46858;
constexpr uint32 Vault = 195449, Controller = 35486, Properties = 1621;
constexpr uint32 Interact = 67555, Summon = 67488, Board = 67476;

bool CanStartAt(GameObject const* vault, Player const* player);
bool HasVaultContact(GameObject const& vault, Player const& player);
}

#endif
