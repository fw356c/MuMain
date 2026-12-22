#include "stdafx.h"

#include "UI/Events/InvasionStatusWindow.h"

#include "Audio/DSPlaySound.h"
#include "Core/Utilities/StringUtils.h"
#include "Data/GameData/MonsterData/MonsterDatabase.h"
#include "I18N/All.h"
#include "Network/Server/WSclient.h"
#include "UI/Core/WindowManager.h"
#include "UI/Core/WindowSystem.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/RmlBridge/RmlPointer.h"
#include "UI/RmlBridge/RmlSyncField.h"
#include "World/MapInfra/MapManager.h"

#include <RmlUi/Core/ElementDocument.h>

#include <algorithm>

using namespace mu::ui::window;

namespace
{
// The layout of C2 FC 00: the header (C2, size, size, code, sub code), the number of entries, then per
// entry the invasion's name (32 bytes, UTF-8, zero padded), the map, the monster, the living ones and
// the spawned ones (little endian).
constexpr size_t CountOffset = 5;
constexpr size_t FirstEntryOffset = 6;
constexpr size_t EntrySize = 40;
constexpr size_t NameLength = 32;

// How often the client asks: now and then for the button, often while the list is open.
constexpr std::chrono::seconds ClosedInterval{10};
constexpr std::chrono::seconds OpenInterval{2};

int ReadUInt16(std::span<const BYTE> packet, size_t offset)
{
    return packet[offset] | (packet[offset + 1] << 8);
}

Rml::String Narrow(const std::wstring& text)
{
    return StringUtils::WideToNarrow(text.c_str());
}
} // namespace

CInvasionStatusWindow::CInvasionStatusWindow()
    : m_View("invasion_status",
             [this](Rml::DataModelConstructor& c, InvasionStatusRmlModel& model) { BindModel(c, model); },
             {{"Data/Interface/RmlUi/invasion_status.rml"}}, {.stacking = UI::RmlBridge::ThemedStacking::Front})
{
}

CInvasionStatusWindow::~CInvasionStatusWindow()
{
    Release();
}

bool CInvasionStatusWindow::Create(CManager* manager)
{
    if (manager == nullptr)
    {
        return false;
    }

    m_Manager = manager;
    m_Manager->AddUIObj(INTERFACE_INVASION_STATUS, this);
    m_View.Ensure();
    Show(false);
    return true;
}

void CInvasionStatusWindow::Release()
{
    m_View.Release();
    if (m_Manager != nullptr)
    {
        m_Manager->RemoveUIObj(this);
        m_Manager = nullptr;
    }
}

void CInvasionStatusWindow::BindModel(Rml::DataModelConstructor& c, InvasionStatusRmlModel& model)
{
    c.Bind("title", &model.title);
    c.Bind("empty_text", &model.emptyText);

    auto row = c.RegisterStruct<InvasionStatusRowEntry>();
    row.RegisterMember("name", &InvasionStatusRowEntry::name);
    row.RegisterMember("count", &InvasionStatusRowEntry::count);
    row.RegisterMember("header", &InvasionStatusRowEntry::header);
    row.RegisterMember("expanded", &InvasionStatusRowEntry::expanded);
    row.RegisterMember("dead", &InvasionStatusRowEntry::dead);
    row.RegisterMember("group", &InvasionStatusRowEntry::group);
    c.RegisterArray<std::vector<InvasionStatusRowEntry>>();
    c.Bind("rows", &model.rows);

    c.BindEventCallback("invasion_status_close", [](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
                        { g_pNewUISystem->Hide(INTERFACE_INVASION_STATUS); });
    c.BindEventCallback("invasion_status_toggle",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& arguments)
                        {
                            // Only an invasion's row opens or closes; its monsters' rows don't.
                            if (arguments.size() == 2 && arguments[1].Get<bool>(false))
                            {
                                ToggleGroup(arguments[0].Get<int>(-1));
                            }
                        });
}

void CInvasionStatusWindow::SetStatus(std::vector<Monsters> monsters)
{
    m_Monsters = std::move(monsters);
}

bool CInvasionStatusWindow::IsInvasionRunning() const
{
    return std::any_of(m_Monsters.begin(), m_Monsters.end(), [](const Monsters& m) { return m.alive > 0; });
}

void CInvasionStatusWindow::Poll()
{
    const auto now = std::chrono::steady_clock::now();
    if (SocketClient == nullptr || now - m_LastRequest < (IsVisible() || m_ListedElsewhere ? OpenInterval : ClosedInterval))
    {
        return;
    }

    m_LastRequest = now;
    SocketClient->ToGameServer()->SendInvasionStatusRequest();
}

bool CInvasionStatusWindow::UpdateMouseEvent()
{
    return !UI::RmlBridge::IsPointerOver(m_View.Document());
}

bool CInvasionStatusWindow::UpdateKeyEvent()
{
    if (IsVisible() && IsPress(VK_ESCAPE))
    {
        g_pNewUISystem->Hide(INTERFACE_INVASION_STATUS);
        PlayBuffer(SOUND_CLICK01);
        return false;
    }

    return true;
}

bool CInvasionStatusWindow::Update()
{
    Poll();
    m_View.Ensure();
    Rml::ElementDocument* document = m_View.Document();
    if (document == nullptr)
    {
        return true;
    }

    UI::RmlBridge::SyncDocumentVisibilityInFront(document, IsVisible());
    if (IsVisible())
    {
        SyncModel();
    }

    return true;
}

bool CInvasionStatusWindow::Render()
{
    return true;
}

bool CInvasionStatusWindow::IsExpanded(const std::wstring& invasion, size_t invasionCount) const
{
    // One invasion lists its monsters at once; several show their names until the player opens one.
    const auto toggled = m_Expanded.find(invasion);
    return toggled != m_Expanded.end() ? toggled->second : invasionCount == 1;
}

void CInvasionStatusWindow::ToggleGroup(int group)
{
    if (group < 0 || group >= static_cast<int>(m_Groups.size()))
    {
        return;
    }

    PlayBuffer(SOUND_CLICK01);
    const std::wstring& invasion = m_Groups[group];
    m_Expanded[invasion] = !IsExpanded(invasion, m_Groups.size());
}

void CInvasionStatusWindow::SyncModel()
{
    auto& binder = m_View.Binder();
    SyncField(binder, &InvasionStatusRmlModel::title, "title", Narrow(I18N::Game::InvasionStatusTitle));
    SyncField(binder, &InvasionStatusRmlModel::emptyText, "empty_text", Narrow(I18N::Game::InvasionStatusNone));

    std::vector<InvasionStatusRowEntry> rows = CollectRows();
    InvasionStatusRmlModel& model = binder.GetModel();
    if (model.rows != rows)
    {
        model.rows = std::move(rows);
        binder.MarkDirty("rows");
    }
}

std::vector<InvasionStatusRowEntry> CInvasionStatusWindow::CollectRows()
{
    // The server sends the entries by invasion.
    std::vector<std::wstring> groups;
    for (const Monsters& monsters : m_Monsters)
    {
        if (groups.empty() || groups.back() != monsters.invasion)
        {
            groups.push_back(monsters.invasion);
        }
    }

    // An invasion that ended forgets whether the player had opened it.
    std::erase_if(m_Expanded, [&groups](const auto& entry)
                  { return std::find(groups.begin(), groups.end(), entry.first) == groups.end(); });
    m_Groups = std::move(groups);

    // Each invasion's row shows its living monsters of all its maps; its monsters follow while it is open.
    std::vector<InvasionStatusRowEntry> rows;
    for (size_t group = 0; group < m_Groups.size(); ++group)
    {
        const std::wstring& invasion = m_Groups[group];
        const bool expanded = IsExpanded(invasion, m_Groups.size());
        int alive = 0;
        int total = 0;
        for (const Monsters& monsters : m_Monsters)
        {
            if (monsters.invasion == invasion)
            {
                alive += monsters.alive;
                total += monsters.total;
            }
        }

        rows.push_back({Narrow((expanded ? L"- " : L"+ ") + invasion), std::to_string(alive) + "/" + std::to_string(total),
                        true, expanded, alive == 0, static_cast<int>(group)});
        if (!expanded)
        {
            continue;
        }

        for (const Monsters& monsters : m_Monsters)
        {
            if (monsters.invasion != invasion)
            {
                continue;
            }

            const std::wstring name =
                std::wstring(Data::Monsters::GetMonsterName(monsters.monster)) + L" - " + gMapManager.GetMapName(monsters.map);
            rows.push_back({Narrow(name), std::to_string(monsters.alive) + "/" + std::to_string(monsters.total), false,
                            false, monsters.alive == 0, static_cast<int>(group)});
        }
    }

    return rows;
}

namespace UI::InvasionStatus
{
void Toggle()
{
    PlayBuffer(SOUND_CLICK01);
    if (g_pNewUISystem->IsVisible(mu::ui::window::INTERFACE_INVASION_STATUS))
    {
        g_pNewUISystem->Hide(mu::ui::window::INTERFACE_INVASION_STATUS);
        return;
    }

    g_pNewUISystem->Show(mu::ui::window::INTERFACE_INVASION_STATUS);
    if (SocketClient != nullptr)
    {
        SocketClient->ToGameServer()->SendInvasionStatusRequest();
    }
}

std::vector<InvasionStatusRowEntry> Rows()
{
    return g_pInvasionStatusWindow != nullptr ? g_pInvasionStatusWindow->CollectRows()
                                              : std::vector<InvasionStatusRowEntry>();
}

void ToggleGroup(int group)
{
    if (g_pInvasionStatusWindow != nullptr)
    {
        g_pInvasionStatusWindow->ToggleGroup(group);
    }
}

void SetListedElsewhere(bool listed)
{
    if (g_pInvasionStatusWindow == nullptr)
    {
        return;
    }

    g_pInvasionStatusWindow->SetListedElsewhere(listed);
    if (listed && SocketClient != nullptr)
    {
        SocketClient->ToGameServer()->SendInvasionStatusRequest();
    }
}

bool IsInvasionRunning()
{
    return g_pInvasionStatusWindow != nullptr && g_pInvasionStatusWindow->IsInvasionRunning();
}

void ReceiveStatus(std::span<const BYTE> packet)
{
    if (g_pInvasionStatusWindow == nullptr || packet.size() <= CountOffset)
    {
        return;
    }

    std::vector<CInvasionStatusWindow::Monsters> monsters;
    const size_t count = packet[CountOffset];
    for (size_t i = 0; i < count; ++i)
    {
        const size_t offset = FirstEntryOffset + (i * EntrySize);
        if (offset + EntrySize > packet.size())
        {
            break;
        }

        const auto* name = reinterpret_cast<const char*>(packet.data() + offset);
        const std::string utf8(name, strnlen(name, NameLength));
        CInvasionStatusWindow::Monsters entry;
        entry.invasion = StringUtils::NarrowToWide(utf8);
        entry.map = ReadUInt16(packet, offset + NameLength);
        entry.monster = ReadUInt16(packet, offset + NameLength + 2);
        entry.alive = ReadUInt16(packet, offset + NameLength + 4);
        entry.total = ReadUInt16(packet, offset + NameLength + 6);
        monsters.push_back(std::move(entry));
    }

    g_pInvasionStatusWindow->SetStatus(std::move(monsters));
}
} // namespace UI::InvasionStatus
