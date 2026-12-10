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

private:
    void BindModel(Rml::DataModelConstructor& c, InvasionStatusRmlModel& model);
    void Poll();
    void SyncModel();
    void ToggleGroup(int group);
    bool IsExpanded(const std::wstring& invasion, size_t invasionCount) const;

    UI::RmlBridge::ThemedView<InvasionStatusRmlModel> m_View;
    CManager* m_Manager = nullptr;
    std::vector<Monsters> m_Monsters;
    // The invasions the player opened or closed; the others are open while they are the only one.
    std::map<std::wstring, bool> m_Expanded;
    std::vector<std::wstring> m_Groups; // the invasions of the rows, by their group index
    std::chrono::steady_clock::time_point m_LastRequest{};
};
} // namespace mu::ui::window

// The feature operations of the invasion status, for the network and the MU Helper bar.
namespace UI::InvasionStatus
{
void Toggle();
bool IsInvasionRunning();
void ReceiveStatus(std::span<const BYTE> packet);
} // namespace UI::InvasionStatus
