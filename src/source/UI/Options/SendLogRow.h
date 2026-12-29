#pragma once

// The Display tab's "Send log" row on a phone: the log is in a folder phones hide from their file managers, so the row
// hands it to Android's share list. Desktops never show it.
namespace UI::Options::SendLog
{
// Whether this platform offers the row.
bool Offered();

void Send();
} // namespace UI::Options::SendLog
