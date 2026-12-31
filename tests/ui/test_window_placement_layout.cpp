#include <doctest.h>

#include <RmlUi/Core.h>

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>

namespace
{
struct NullRenderer : Rml::RenderInterface
{
    Rml::CompiledGeometryHandle CompileGeometry(Rml::Span<const Rml::Vertex>, Rml::Span<const int>) override
    {
        return 0;
    }
    void RenderGeometry(Rml::CompiledGeometryHandle, Rml::Vector2f, Rml::TextureHandle) override {}
    void ReleaseGeometry(Rml::CompiledGeometryHandle) override {}
    Rml::TextureHandle LoadTexture(Rml::Vector2i&, const Rml::String&) override
    {
        return 0;
    }
    Rml::TextureHandle GenerateTexture(Rml::Span<const Rml::byte>, Rml::Vector2i) override
    {
        return 0;
    }
    void ReleaseTexture(Rml::TextureHandle) override {}
    void EnableScissorRegion(bool) override {}
    void SetScissorRegion(Rml::Rectanglei) override {}
};

std::string ReadFile(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

// workspace.rml with the theme's stylesheet inlined, as the theme loader does.
std::string WorkspaceFor(const std::string& theme)
{
    const std::string root = MU_RMLUI_DIR;
    std::string rml = ReadFile(root + "/workspace.rml");
    const std::string link = "<link type=\"text/rcss\" href=\"workspace.rcss\"/>";
    const auto at = rml.find(link);
    REQUIRE(at != std::string::npos);
    rml.replace(at, link.size(), "<style>" + ReadFile(root + "/themes/" + theme + "/workspace.rcss") + "</style>");
    return rml;
}

Rml::Element* Slot(Rml::ElementDocument* document, const std::string& window)
{
    Rml::ElementList slots;
    document->QuerySelectorAll(slots, ".slot");
    for (Rml::Element* slot : slots)
        if (slot->GetAttribute<Rml::String>("data-window", "") == window)
            return slot;
    return nullptr;
}

void Open(Rml::ElementDocument* document, const std::string& window, float scale)
{
    Rml::Element* slot = Slot(document, window);
    REQUIRE(slot != nullptr);
    slot->SetClass("open", true);
    slot->SetProperty(Rml::PropertyId::Width, Rml::Property(190.f * scale, Rml::Unit::PX));
    slot->SetProperty(Rml::PropertyId::Height, Rml::Property(429.f * scale, Rml::Unit::PX));
}
} // namespace

TEST_CASE("Workspace shell reserves regions and collapses hidden slots [ui][window-placement]")
{
    NullRenderer renderer;
    Rml::SetRenderInterface(&renderer);
    REQUIRE(Rml::Initialise());
    auto* context = Rml::CreateContext("workspace-shell", {1920, 1080});
    REQUIRE(context != nullptr);
    for (const char* theme : {"legacy", "modern"})
    {
        CAPTURE(theme);
        auto* document = context->LoadDocumentFromMemory(WorkspaceFor(theme));
        REQUIRE(document != nullptr);
        auto* header = document->GetElementById("shell_header");
        auto* left = document->GetElementById("shell_left");
        auto* content = document->GetElementById("safe_area");
        header->SetProperty("height", "60px");
        left->SetProperty("width", "180px");
        Open(document, "main_hud", 1.f);
        Slot(document, "main_hud")->SetProperty("width", "1280px");
        Slot(document, "main_hud")->SetProperty("height", "102px");
        document->UpdateDocument();
        CHECK(content->GetAbsoluteOffset().x == doctest::Approx(180.f));
        CHECK(content->GetAbsoluteOffset().y == doctest::Approx(60.f));
        CHECK(content->GetBox().GetSize().x == doctest::Approx(1740.f));
        CHECK(content->GetBox().GetSize().y == doctest::Approx(918.f));
        CHECK(Slot(document, "main_hud")->GetAbsoluteOffset().x == doctest::Approx(320.f));
        CHECK(Slot(document, "main_hud")->GetAbsoluteOffset().y == doctest::Approx(978.f));
        // The NPC panel stage centres on the whole screen, not on the area the shell leaves.
        Rml::ElementList stages;
        document->QuerySelectorAll(stages, ".panel-stage");
        REQUIRE(stages.size() == 1);
        CHECK(stages[0]->GetAbsoluteOffset().y == doctest::Approx(300.f));

        // Overlay keeps its placement but gives its space back to content.
        header->SetAttribute("data-participation", "overlay");
        document->UpdateDocument();
        CHECK(content->GetAbsoluteOffset().y == doctest::Approx(0.f));
        CHECK(content->GetBox().GetSize().y == doctest::Approx(978.f));
        Slot(document, "main_hud")->SetClass("open", false);
        document->UpdateDocument();
        CHECK(content->GetBox().GetSize().y == doctest::Approx(1080.f));

        context->UnloadDocument(document);
        context->Update();
    }
    Rml::RemoveContext("workspace-shell");
    Rml::Shutdown();
    Rml::SetRenderInterface(nullptr);
}

// The header holds the MU Helper bar (left) and the top bar (right). Modern caps its docks at the
// content area, so the service draws them smaller instead of over the top bar; legacy keeps the
// original's docks, which reach above it.
TEST_CASE("The header's corners and the docks the content area caps [ui][window-placement]")
{
    NullRenderer renderer;
    Rml::SetRenderInterface(&renderer);
    REQUIRE(Rml::Initialise());
    auto* context = Rml::CreateContext("workspace-header", {1024, 768});
    REQUIRE(context != nullptr);
    constexpr float Scale = 1.6f;
    context->SetDensityIndependentPixelRatio(Scale);
    // The HUD's scale, as UI::RmlBridge::ApplyScaleInputs() gives every context.
    context->GetRootElement()->SetProperty("--hud-scale", std::to_string(Scale));
    for (const char* theme : {"legacy", "modern"})
    {
        CAPTURE(theme);
        auto* document = context->LoadDocumentFromMemory(WorkspaceFor(theme));
        REQUIRE(document != nullptr);
        const auto openSized = [&](const char* window, float width, float height)
        {
            Rml::Element* slot = Slot(document, window);
            REQUIRE(slot != nullptr);
            slot->SetClass("open", true);
            slot->SetProperty(Rml::PropertyId::Width, Rml::Property(width * Scale, Rml::Unit::PX));
            slot->SetProperty(Rml::PropertyId::Height, Rml::Property(height * Scale, Rml::Unit::PX));
        };
        openSized("mu_helper_bar", 207.f, 25.f);
        openSized("top_bar", 256.f, 24.f);
        openSized("main_hud", 640.f, 51.f);
        Rml::ElementList docks;
        document->QuerySelectorAll(docks, ".dock-right");
        REQUIRE(docks.size() == 1);
        docks[0]->SetProperty(Rml::PropertyId::Height, Rml::Property(432.f * Scale, Rml::Unit::PX));
        document->UpdateDocument();

        CHECK(Slot(document, "mu_helper_bar")->GetAbsoluteOffset().x == doctest::Approx(0.f));
        CHECK(Slot(document, "mu_helper_bar")->GetAbsoluteOffset().y == doctest::Approx(0.f));
        CHECK(Slot(document, "top_bar")->GetAbsoluteOffset().x == doctest::Approx(1024.f - 256.f * Scale));
        CHECK(Slot(document, "top_bar")->GetAbsoluteOffset().y == doctest::Approx(0.f));
        const float content = 768.f - 25.f * Scale - 51.f * Scale;
        CHECK(document->GetElementById("safe_area")->GetBox().GetSize().y == doctest::Approx(content));
        const float dock = docks[0]->GetBox().GetSize().y;
        CHECK(dock == doctest::Approx(std::string(theme) == "modern" ? content : 432.f * Scale));

        // The chat stands on the HUD: the input box on the content area's bottom, the log on the
        // input, overlapping it by one unit as the original drew them.
        openSized("chat_log", 281.f, 100.f);
        openSized("chat_input", 281.f, 47.f);
        document->UpdateDocument();
        const float hudTop = 768.f - 51.f * Scale;
        CHECK(Slot(document, "chat_input")->GetAbsoluteOffset().x == doctest::Approx(0.f));
        CHECK(Slot(document, "chat_input")->GetAbsoluteOffset().y == doctest::Approx(hudTop - 47.f * Scale));
        CHECK(Slot(document, "chat_log")->GetAbsoluteOffset().y ==
              doctest::Approx(hudTop - 47.f * Scale + Scale - 100.f * Scale));

        // Event HUDs keep the original's places in its 640x480 frame standing on the HUD.
        openSized("doppelganger_frame", 227.f, 87.f);
        document->UpdateDocument();
        CHECK(Slot(document, "doppelganger_frame")->GetAbsoluteOffset().x == doctest::Approx(413.f * Scale));
        CHECK(Slot(document, "doppelganger_frame")->GetAbsoluteOffset().y ==
              doctest::Approx(hudTop - 429.f * Scale + 342.f * Scale));

        context->UnloadDocument(document);
        context->Update();
    }
    Rml::RemoveContext("workspace-header");
    Rml::Shutdown();
    Rml::SetRenderInterface(nullptr);
}

// With the touch controls the touch HUD's status frame takes the header's first line (the corner,
// clear of its rounding), and the MU Helper bar moves under it; the content area starts below both.
TEST_CASE("The touch status frame stands above the MU Helper bar [ui][window-placement]")
{
    NullRenderer renderer;
    Rml::SetRenderInterface(&renderer);
    REQUIRE(Rml::Initialise());
    auto* context = Rml::CreateContext("workspace-touch-status", {1448, 668});
    REQUIRE(context != nullptr);
    constexpr float Scale = 1.39f;
    context->SetDensityIndependentPixelRatio(Scale);
    context->GetRootElement()->SetProperty("--hud-scale", std::to_string(Scale));
    for (const char* theme : {"legacy", "classic", "modern"})
    {
        CAPTURE(theme);
        auto* document = context->LoadDocumentFromMemory(WorkspaceFor(theme));
        REQUIRE(document != nullptr);
        const auto openSized = [&](const char* window, float width, float height)
        {
            Rml::Element* slot = Slot(document, window);
            REQUIRE(slot != nullptr);
            slot->SetClass("open", true);
            slot->SetProperty(Rml::PropertyId::Width, Rml::Property(width * Scale, Rml::Unit::PX));
            slot->SetProperty(Rml::PropertyId::Height, Rml::Property(height * Scale, Rml::Unit::PX));
        };
        openSized("mu_helper_bar", 268.f, 25.f);
        document->UpdateDocument();
        CHECK(Slot(document, "mu_helper_bar")->GetAbsoluteOffset().y == doctest::Approx(0.f));

        openSized("touch_status", 228.f, 66.f);
        document->UpdateDocument();
        const Rml::Vector2f status = Slot(document, "touch_status")->GetAbsoluteOffset();
        CHECK(status.x == doctest::Approx(10.f * Scale));
        CHECK(status.y == doctest::Approx(6.f * Scale));
        const float barTop = (6.f + 66.f + 4.f) * Scale;
        CHECK(Slot(document, "mu_helper_bar")->GetAbsoluteOffset().x == doctest::Approx(0.f));
        CHECK(Slot(document, "mu_helper_bar")->GetAbsoluteOffset().y == doctest::Approx(barTop));
        CHECK(document->GetElementById("safe_area")->GetAbsoluteOffset().y >= barTop + 25.f * Scale - 0.5f);

        context->UnloadDocument(document);
        context->Update();
    }
    Rml::RemoveContext("workspace-touch-status");
    Rml::Shutdown();
    Rml::SetRenderInterface(nullptr);
}

// The touch HUD's layout (body.touch-hud): the chat stands at the bottom centre, its input under it while
// typing, and the system messages start under the header at the left.
TEST_CASE(
    "The touch layout puts the chat at the bottom centre and the messages under the header [ui][window-placement]")
{
    NullRenderer renderer;
    Rml::SetRenderInterface(&renderer);
    REQUIRE(Rml::Initialise());
    constexpr float Width = 1448.f;
    constexpr float Height = 668.f;
    auto* context = Rml::CreateContext("workspace-touch-layout", {static_cast<int>(Width), static_cast<int>(Height)});
    REQUIRE(context != nullptr);
    constexpr float Scale = 1.39f;
    context->SetDensityIndependentPixelRatio(Scale);
    context->GetRootElement()->SetProperty("--hud-scale", std::to_string(Scale));
    for (const char* theme : {"legacy", "classic", "modern"})
    {
        CAPTURE(theme);
        auto* document = context->LoadDocumentFromMemory(WorkspaceFor(theme));
        REQUIRE(document != nullptr);
        document->SetClass("touch-hud", true);
        const auto openSized = [&](const char* window, float width, float height)
        {
            Rml::Element* slot = Slot(document, window);
            REQUIRE(slot != nullptr);
            slot->SetClass("open", true);
            slot->SetProperty(Rml::PropertyId::Width, Rml::Property(width * Scale, Rml::Unit::PX));
            slot->SetProperty(Rml::PropertyId::Height, Rml::Property(height * Scale, Rml::Unit::PX));
        };
        openSized("touch_status", 228.f, 78.f);
        openSized("chat_log", 281.f, 60.f);
        openSized("system_log", 281.f, 50.f);
        document->UpdateDocument();
        const float header = document->GetElementById("shell_header")->GetBox().GetSize(Rml::BoxArea::Border).y;
        context->GetRootElement()->SetProperty("--workspace-top", std::to_string(header) + "px");
        context->Update();
        document->UpdateDocument();

        Rml::Element* chat = Slot(document, "chat_log");
        const float chatLeft = chat->GetAbsoluteOffset().x;
        CHECK(chatLeft + 281.f * Scale / 2.f == doctest::Approx(Width / 2.f).epsilon(0.01));
        const float chatBottom = chat->GetAbsoluteOffset().y + 60.f * Scale;
        CHECK(chatBottom == doctest::Approx(Height - 12.f * Scale).epsilon(0.01));

        openSized("chat_input", 281.f, 47.f);
        document->UpdateDocument();
        CHECK(Slot(document, "chat_input")->GetAbsoluteOffset().y > chat->GetAbsoluteOffset().y);
        CHECK(Slot(document, "chat_input")->GetAbsoluteOffset().y + 47.f * Scale <= Height);

        Rml::Element* messages = Slot(document, "system_log");
        CHECK(messages->GetAbsoluteOffset().x == doctest::Approx(12.f * Scale).epsilon(0.01));
        // Never over the status frame, 82dp tall from 6dp down.
        const float statusFoot = 88.f * Scale;
        CHECK(messages->GetAbsoluteOffset().y ==
              doctest::Approx(std::max(header, statusFoot) + 4.f * Scale).epsilon(0.01));

        // The FPS counter: right of the back button (56dp), over the experience's line (18dp), under the joystick's
        // ring, left of the chat.
        openSized("diagnostics", 75.f, 74.f);
        document->UpdateDocument();
        Rml::Element* counter = Slot(document, "diagnostics");
        CHECK(counter->GetAbsoluteOffset().x >= 56.f * Scale);
        CHECK(counter->GetAbsoluteOffset().x + 75.f * Scale < chatLeft);
        CHECK(counter->GetAbsoluteOffset().y + 74.f * Scale == doctest::Approx(Height - 20.f * Scale).epsilon(0.01));

        // Back in the character selection, whose buttons stand along the bottom: the top right corner.
        document->SetClass("touch-menus", true);
        document->UpdateDocument();
        CHECK(counter->GetAbsoluteOffset().x + 75.f * Scale == doctest::Approx(Width - 8.f * Scale).epsilon(0.01));
        CHECK(counter->GetAbsoluteOffset().y + 74.f * Scale < Height / 2.f);

        context->UnloadDocument(document);
        context->Update();
    }
    Rml::RemoveContext("workspace-touch-layout");
    Rml::Shutdown();
    Rml::SetRenderInterface(nullptr);
}

// The touch HUD's layout (body.touch-hud): the event timers leave the bottom of the screen, which the joystick, the
// fight buttons and the potions hold, for the top centre of the content area under the header. The desktop keeps
// the original's place above the HUD's right end.
TEST_CASE("The touch layout puts the event timers at the top centre, clear of the controls [ui][window-placement]")
{
    NullRenderer renderer;
    Rml::SetRenderInterface(&renderer);
    REQUIRE(Rml::Initialise());
    constexpr float Width = 1448.f;
    constexpr float Height = 668.f;
    auto* context = Rml::CreateContext("workspace-touch-timers", {static_cast<int>(Width), static_cast<int>(Height)});
    REQUIRE(context != nullptr);
    constexpr float Scale = 1.39f;
    constexpr float TimerWidth = 124.f;
    constexpr float TimerHeight = 81.f;
    // The highest bottom control: the potion strip, 228dp up and 48dp tall (touch_controls.rcss).
    constexpr float PotionStripTop = 276.f;
    context->SetDensityIndependentPixelRatio(Scale);
    context->GetRootElement()->SetProperty("--hud-scale", std::to_string(Scale));
    for (const char* theme : {"legacy", "classic", "modern"})
    {
        CAPTURE(theme);
        for (const char* timer : {"blood_castle_time", "chaos_castle_time", "empire_guardian_timer"})
        {
            CAPTURE(timer);
            auto* document = context->LoadDocumentFromMemory(WorkspaceFor(theme));
            REQUIRE(document != nullptr);
            const auto openSized = [&](const char* window, float width, float height)
            {
                Rml::Element* slot = Slot(document, window);
                REQUIRE(slot != nullptr);
                slot->SetClass("open", true);
                slot->SetProperty(Rml::PropertyId::Width, Rml::Property(width * Scale, Rml::Unit::PX));
                slot->SetProperty(Rml::PropertyId::Height, Rml::Property(height * Scale, Rml::Unit::PX));
            };
            openSized(timer, TimerWidth, TimerHeight);
            document->UpdateDocument();
            const Rml::Vector2f desktop = Slot(document, timer)->GetAbsoluteOffset();
            CHECK(desktop.y + TimerHeight * Scale > Height / 2.f);

            document->SetClass("touch-hud", true);
            openSized("touch_status", 228.f, 78.f);
            document->UpdateDocument();
            const float header = document->GetElementById("shell_header")->GetBox().GetSize(Rml::BoxArea::Border).y;
            const Rml::Vector2f touch = Slot(document, timer)->GetAbsoluteOffset();
            CHECK(touch.x + TimerWidth * Scale / 2.f == doctest::Approx(Width / 2.f).epsilon(0.01));
            CHECK(touch.y == doctest::Approx(header + 4.f * Scale).epsilon(0.01));
            CHECK(touch.y + TimerHeight * Scale < Height - PotionStripTop * Scale);

            context->UnloadDocument(document);
            context->Update();
        }
    }
    Rml::RemoveContext("workspace-touch-timers");
    Rml::Shutdown();
    Rml::SetRenderInterface(nullptr);
}

// The duel score on a phone (classic, which season2 uses): in the header, between the status frame and the menu row,
// also when a docked window moves the row left; under the header on a squarer screen, which has no room up there.
TEST_CASE("The touch layout puts the duel score between the status frame and the menu row [ui][window-placement]")
{
    NullRenderer renderer;
    Rml::SetRenderInterface(&renderer);
    REQUIRE(Rml::Initialise());
    constexpr float Scale = 1.25f;
    constexpr float BoardWidth = 200.f * Scale;
    constexpr float BoardHeight = 42.f * Scale;
    // touch_controls.rcss: the status frame ends at 238dp, the menu row starts 398dp left of the world's right edge.
    constexpr float StatusRight = 238.f * Scale;
    constexpr float MenuRow = 398.f * Scale;
    struct Screen
    {
        int width;
        int height;
        float dockedWidth;
        bool inHeader;
    };
    int index = 0;
    for (const Screen screen : {Screen{1300, 600, 0.f, true}, Screen{1300, 600, 237.f, true}, Screen{1200, 600, 0.f, true},
                                Screen{1440, 600, 0.f, true}, Screen{960, 600, 0.f, false}, Screen{800, 600, 0.f, false}})
    {
        CAPTURE(screen.width);
        CAPTURE(screen.dockedWidth);
        const std::string name = "workspace-touch-duel-" + std::to_string(index++);
        auto* context = Rml::CreateContext(name, {screen.width, screen.height});
        REQUIRE(context != nullptr);
        context->SetDensityIndependentPixelRatio(Scale);
        const float worldRight = static_cast<float>(screen.width) - screen.dockedWidth;
        context->GetRootElement()->SetProperty("--hud-scale", std::to_string(Scale));
        context->GetRootElement()->SetProperty("--world-left", "0px");
        context->GetRootElement()->SetProperty("--world-right", std::to_string(worldRight) + "px");
        auto* document = context->LoadDocumentFromMemory(WorkspaceFor("classic"));
        REQUIRE(document != nullptr);
        document->SetClass("touch-hud", true);
        const auto openSized = [&](const char* window, float width, float height)
        {
            Rml::Element* slot = Slot(document, window);
            REQUIRE(slot != nullptr);
            slot->SetClass("open", true);
            slot->SetProperty(Rml::PropertyId::Width, Rml::Property(width, Rml::Unit::PX));
            slot->SetProperty(Rml::PropertyId::Height, Rml::Property(height, Rml::Unit::PX));
        };
        openSized("touch_status", 228.f * Scale, 78.f * Scale);
        openSized("duel", BoardWidth, BoardHeight);
        document->Show();
        context->Update();
        const float top = document->GetElementById("safe_area")->GetAbsoluteOffset().y;
        context->GetRootElement()->SetProperty("--workspace-top", std::to_string(top) + "px");
        context->Update();

        const Rml::Vector2f board = Slot(document, "duel")->GetAbsoluteOffset();
        if (screen.inHeader)
        {
            CHECK(board.y == doctest::Approx(8.f * Scale).epsilon(0.02));
            CHECK(board.x >= StatusRight);
            CHECK(board.x + BoardWidth <= worldRight - MenuRow);
        }
        else
        {
            CHECK(board.y >= top);
        }
        Rml::RemoveContext(name);
    }
    Rml::Shutdown();
    Rml::SetRenderInterface(nullptr);
}

// A theme can remove the original dock height and let one fill-capable window occupy a fraction
// of the safe area. The service reads this resolved border box and hands it to the window.
// Classic (and Season 2, which uses its workspace): the log rests in the top-left corner, and while the player
// types (body.chat-typing) it stands on the input box, their left edges in line, its slot 15 units up for the foot
// the framed window draws under it. The touch HUD's chat keeps its
// place whether or not the player types.
TEST_CASE("Classic's chat log stands on the input box while the player types [ui][window-placement]")
{
    NullRenderer renderer;
    Rml::SetRenderInterface(&renderer);
    REQUIRE(Rml::Initialise());
    constexpr float Width = 1920.f;
    constexpr float Height = 1080.f;
    auto* context = Rml::CreateContext("workspace-chat-typing", {static_cast<int>(Width), static_cast<int>(Height)});
    REQUIRE(context != nullptr);
    constexpr float Scale = 1.6f;
    constexpr float HudScale = 2.f;
    context->SetDensityIndependentPixelRatio(Scale);
    context->GetRootElement()->SetProperty("--hud-scale", std::to_string(HudScale));
    auto* document = context->LoadDocumentFromMemory(WorkspaceFor("classic"));
    REQUIRE(document != nullptr);
    const auto openSized = [&](const char* window, float width, float height)
    {
        Rml::Element* slot = Slot(document, window);
        REQUIRE(slot != nullptr);
        slot->SetClass("open", true);
        slot->SetProperty(Rml::PropertyId::Width, Rml::Property(width * HudScale, Rml::Unit::PX));
        slot->SetProperty(Rml::PropertyId::Height, Rml::Property(height * HudScale, Rml::Unit::PX));
    };
    openSized("main_hud", 640.f, 51.f);
    openSized("chat_log", 268.f, 120.f);
    openSized("chat_input", 281.f, 47.f);
    document->UpdateDocument();
    Rml::Element* chat = Slot(document, "chat_log");
    Rml::Element* input = Slot(document, "chat_input");
    const Rml::Vector2f corner = document->GetElementById("safe_area")->GetAbsoluteOffset();
    CHECK(chat->GetAbsoluteOffset().x == doctest::Approx(corner.x));
    CHECK(chat->GetAbsoluteOffset().y == doctest::Approx(corner.y));

    document->SetClass("chat-typing", true);
    document->UpdateDocument();
    CHECK(chat->GetAbsoluteOffset().x == doctest::Approx(input->GetAbsoluteOffset().x));
    CHECK(chat->GetAbsoluteOffset().y + (120.f + 15.f) * HudScale == doctest::Approx(input->GetAbsoluteOffset().y));

    document->SetClass("chat-typing", false);
    document->UpdateDocument();
    CHECK(chat->GetAbsoluteOffset().y == doctest::Approx(corner.y));

    document->SetClass("touch-hud", true);
    document->UpdateDocument();
    const Rml::Vector2f touchChat = chat->GetAbsoluteOffset();
    document->SetClass("chat-typing", true);
    document->UpdateDocument();
    CHECK(chat->GetAbsoluteOffset().x == doctest::Approx(touchChat.x));
    CHECK(chat->GetAbsoluteOffset().y == doctest::Approx(touchChat.y));

    context->UnloadDocument(document);
    context->Update();
    Rml::RemoveContext("workspace-chat-typing");
    Rml::Shutdown();
    Rml::SetRenderInterface(nullptr);
}

TEST_CASE("A theme-sized slot fills the safe area's height [ui][window-placement]")
{
    NullRenderer renderer;
    Rml::SetRenderInterface(&renderer);
    REQUIRE(Rml::Initialise());
    auto* context = Rml::CreateContext("window-fill", {1920, 1080});
    REQUIRE(context != nullptr);

    for (const char* theme : {"legacy", "modern"})
    for (const std::string window : {"character", "pet"})
    {
        CAPTURE(theme);
        CAPTURE(window);
        std::string rml = WorkspaceFor(theme);
        const std::string region = "class=\"region dock-right\" data-ref-height=\"432\"";
        const auto regionAt = rml.find(region);
        REQUIRE(regionAt != std::string::npos);
        rml.replace(regionAt, region.size(), "class=\"region dock-right\"");
        const std::string slot = "class=\"slot\" data-window=\"" + window + "\"";
        const auto slotAt = rml.find(slot);
        REQUIRE(slotAt != std::string::npos);
        rml.replace(slotAt, slot.size(),
                    "class=\"slot fill-window\" data-window=\"" + window + "\" data-fit=\"fill\"");
        const auto headEnd = rml.find("</head>");
        REQUIRE(headEnd != std::string::npos);
        rml.insert(headEnd, "<style>.dock-right { top: 0; } "
                            ".fill-window { width: 35%; height: 100%; }</style>");

        auto* document = context->LoadDocumentFromMemory(rml);
        REQUIRE(document != nullptr);
        Open(document, "main_hud", 1.f);
        Slot(document, "main_hud")->SetProperty(Rml::PropertyId::Height, Rml::Property(102.f, Rml::Unit::PX));
        Rml::Element* fillSlot = Slot(document, window);
        REQUIRE(fillSlot != nullptr);
        fillSlot->SetClass("open", true);
        document->UpdateDocument();

        // A theme's header (modern keeps one) takes its height off the content area's top.
        const float header = document->GetElementById("shell_header")->GetBox().GetSize(Rml::BoxArea::Border).y;
        const Rml::Vector2f size = fillSlot->GetBox().GetSize(Rml::BoxArea::Border);
        const Rml::Vector2f offset = fillSlot->GetAbsoluteOffset(Rml::BoxArea::Border);
        CHECK(size.x == doctest::Approx(672.f));
        CHECK(size.y == doctest::Approx(978.f - header));
        CHECK(offset.x == doctest::Approx(1248.f));
        CHECK(offset.y == doctest::Approx(header));

        // The service gives a fill slot the window's content size as its minimum.
        fillSlot->SetProperty(Rml::PropertyId::MinWidth, Rml::Property(800.f, Rml::Unit::PX));
        document->UpdateDocument();
        CHECK(fillSlot->GetBox().GetSize(Rml::BoxArea::Border).x == doctest::Approx(800.f));
        CHECK(fillSlot->GetAbsoluteOffset(Rml::BoxArea::Border).x == doctest::Approx(1120.f));

        context->UnloadDocument(document);
        context->Update();
    }

    Rml::RemoveContext("window-fill");
    Rml::Shutdown();
    Rml::SetRenderInterface(nullptr);
}

// The game's inputs at 1920x1080: dock scale 2.25, HUD scale 2.0 (51 units tall). Open windows
// must land on the original's columns, 190 units each from the right, on the dock's top edge,
// even though the workspace document is never shown.
TEST_CASE("Both themes' workspaces place docked windows on the original columns [ui][window-placement]")
{
    NullRenderer renderer;
    Rml::SetRenderInterface(&renderer);
    REQUIRE(Rml::Initialise());
    constexpr float Width = 1920.f;
    constexpr float Height = 1080.f;
    constexpr float Scale = 2.25f;
    constexpr float HudTop = Height - 51.f * 2.f;
    auto* context = Rml::CreateContext("window-placement", {1920, 1080});
    REQUIRE(context != nullptr);

    for (const char* theme : {"legacy", "modern"})
    {
        CAPTURE(theme);
        auto* document = context->LoadDocumentFromMemory(WorkspaceFor(theme));
        REQUIRE(document != nullptr);

        Open(document, "main_hud", 1.f);
        Slot(document, "main_hud")->SetProperty(Rml::PropertyId::Height, Rml::Property(Height - HudTop, Rml::Unit::PX));
        Rml::ElementList regions;
        document->QuerySelectorAll(regions, ".region");
        for (Rml::Element* region : regions)
        {
            if (region->HasAttribute("data-ref-height"))
                region->SetProperty(Rml::PropertyId::Height,
                                    Rml::Property(region->GetAttribute<float>("data-ref-height", 0.f) * Scale,
                                                  Rml::Unit::PX));
        }

        // Opened out of document order: placement follows the slots' order, not the opening order.
        Open(document, "storage", Scale);
        Open(document, "inventory", Scale);
        Open(document, "character", Scale);
        document->UpdateDocument();

        // A theme that caps its docks at the content area starts them below its header; the
        // service then draws the windows smaller to fit (not part of this RCSS-only check).
        const float header = document->GetElementById("shell_header")->GetBox().GetSize(Rml::BoxArea::Border).y;
        const float dockTop = std::string(theme) == "modern" ? header : HudTop - 432.f * Scale;
        const auto column = [&](const char* window, int n)
        {
            CAPTURE(window);
            const Rml::Vector2f offset = Slot(document, window)->GetAbsoluteOffset(Rml::BoxArea::Border);
            CHECK(offset.x == doctest::Approx(Width - 190.f * Scale * static_cast<float>(n)));
            CHECK(offset.y == doctest::Approx(dockTop));
        };
        column("character", 1);
        column("inventory", 2);
        column("storage", 3);

        // A closed slot takes no space.
        Slot(document, "character")->SetClass("open", false);
        document->UpdateDocument();
        column("inventory", 1);
        column("storage", 2);

        context->UnloadDocument(document);
        context->Update();
    }

    Rml::RemoveContext("window-placement");
    Rml::Shutdown();
    Rml::SetRenderInterface(nullptr);
}
