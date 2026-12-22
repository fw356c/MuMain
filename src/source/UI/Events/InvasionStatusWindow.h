#pragma once

#include "UI/Core/WindowObject.h"
#include "UI/RmlBridge/RmlThemedView.h"

#include <RmlUi/Core/Types.h>

#include <chrono>
#include <map>
#include <span>
#include <string>
#include <vector>

namespace mu::ui::window
{
class CManager;

// One row of the list: an invasion's name, or one kind of its monsters on one map.
struct InvasionStatusRowEntry
{
    Rml::String name;
    Rml::String count;
    bool header = false;
    bool expanded = false; // a header whose monsters are listed under it
    bool dead = false;     // none of these monsters is alive any more
    int group = 0;         // the invasion's index, which a click on its header opens or closes

    bool operator==(const InvasionStatusRowEntry&) const = default;
};

struct InvasionStatusRmlModel
{
    Rml::String title;
    Rml::String emptyText;
    std::vector<InvasionStatusRowEntry> rows;
};

// The running invasions, a custom extension of the server (packets C1/C2 FC): under the MU Helper bar's
// invasions button, each invasion with its monsters by map and how many of them are alive. The client
// asks the server now and then, so that the button lights while an invasion runs, and often while
// the list is open.
class CInvasionStatusWindow : public CObject
{
public:
    // The monsters of one kind which an invasion spawned on one map, as the server sent them.
    struct Monsters
    {
        std::wstring invasion;
        int map = 0;
        int monster = 0;
        int alive = 0;
        int total = 0;
    };

    CInvasionStatusWindow();
    ~CInvasionStatusWindow() override;

    bool Create(CManager* manager);
    void Release();

    bool UpdateMouseEvent() override;
    bool UpdateKeyEvent() override;
    bool Update() override;
    bool Render() override;
    float GetLayerDepth() override { return 6.15f; }
    float GetKeyEventOrder() override { return 6.15f; }

    void SetStatus(std::vector<Monsters> monsters);
    // Whether an invasion with living monsters runs, for the button.
    bool IsInvasionRunning() const;

    // The rows of the list: each invasion, its monsters under it while it is open.
    std::vector<InvasionStatusRowEntry> CollectRows();
    // Opens or closes an invasion's monsters (a header row's group).
    void ToggleGroup(int group);
    // Whether another view lists the invasions (the touch HUD's popover): the client asks as often
    // as while this window is open.
    void SetListedElsewhere(bool listed) { m_ListedElsewhere = listed; }

private:
    void BindModel(Rml::DataModelConstructor& c, InvasionStatusRmlModel& model);
    void Poll();
    void SyncModel();
    bool IsExpanded(const std::wstring& invasion, size_t invasionCount) const;

    UI::RmlBridge::ThemedView<InvasionStatusRmlModel> m_View;
    CManager* m_Manager = nullptr;
    std::vector<Monsters> m_Monsters;
    // The invasions the player opened or closed; the others are open while they are the only one.
    std::map<std::wstring, bool> m_Expanded;
    std::vector<std::wstring> m_Groups; // the invasions of the rows, by their group index
    std::chrono::steady_clock::time_point m_LastRequest{};
    bool m_ListedElsewhere = false;
};
} // namespace mu::ui::window

// The feature operations of the invasion status, for the network, the MU Helper bar and the touch HUD.
namespace UI::InvasionStatus
{
void Toggle();
bool IsInvasionRunning();
void ReceiveStatus(std::span<const BYTE> packet);
// For a view of its own (the touch HUD's popover): the list's rows, opening or closing an invasion,
// and whether it shows (while it does, the client asks the server often; opening it asks at once).
std::vector<mu::ui::window::InvasionStatusRowEntry> Rows();
void ToggleGroup(int group);
void SetListedElsewhere(bool listed);
} // namespace UI::InvasionStatus
