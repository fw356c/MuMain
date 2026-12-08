#pragma once

#include <span>

// The menus of the jewel bank, a custom extension of the server (the fork of OpenMU of this client): the account keeps
// any number of jewels there. The server sends the balances (C2 FA 00) after the chat command /bau and after each
// deposit or withdrawal; the client answers with the requests C1 FA 01 (deposit) and C1 FA 02 (withdraw).
namespace UI::JewelBank
{
// Shows the balances of the packet C2 FA 00: the menu of the jewel which was chosen last, or the list of all jewels.
void ReceiveBalances(std::span<const BYTE> packet);
} // namespace UI::JewelBank
