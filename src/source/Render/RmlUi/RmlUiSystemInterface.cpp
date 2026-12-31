#include "stdafx.h"
#include "RmlUiSystemInterface.h"

#include "Core/Utilities/Log/MuLogger.h"
#include <SDL3/SDL.h>
#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Core.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>

#if defined(__ANDROID__)
#include "Core/Platform/Android/AndroidScreen.h"
#include "UI/RmlBridge/RmlElementBox.h"
#endif

#include <array>
#include <chrono>
#include <cmath>

namespace
{
    // RmlUi animation and double-click timing must advance independently of game pause/ticks.
    const std::chrono::steady_clock::time_point g_StartTime = std::chrono::steady_clock::now();

#if defined(__ANDROID__)
    // Room the phone's keyboard leaves under a field it pans into view, in dp.
    constexpr float KeyboardMarginDp = 12.0f;
    // How far outside a field's laid-out box the caret RmlUi reports may lie (a field scrolled sideways).
    constexpr float CaretSlackPx = 2.0f;

    // The keyboards the game asks for: values of Android's android.text.InputType.
    namespace AndroidInputType
    {
    constexpr int Text = 0x1 | 0x4000 | 0x8000 | 0x10000; // SDL's own for text: sentences, corrected, completed
    constexpr int HiddenPassword = 0x1 | 0x80;            // offers no words
    constexpr int VisiblePassword = 0x1 | 0x90;
    constexpr int Number = 0x2;
    } // namespace AndroidInputType
    constexpr std::array<const char*, 2> TextEntryTags = {"input", "textarea"};

    bool IsTextEntry(const Rml::Element& element)
    {
        const Rml::String& tag = element.GetTagName();
        return tag == "input" || tag == "textarea";
    }

    // Whether `caret` (layout coordinates: before the transforms that scale a docked window) is in the field's box.
    bool HoldsCaret(Rml::Element& field, Rml::Vector2f caret)
    {
        const Rml::Vector2f offset = field.GetAbsoluteOffset(Rml::BoxArea::Border);
        const Rml::Vector2f size = field.GetBox().GetSize(Rml::BoxArea::Border);
        return caret.x >= offset.x - CaretSlackPx && caret.x <= offset.x + size.x + CaretSlackPx &&
               caret.y >= offset.y - CaretSlackPx && caret.y <= offset.y + size.y + CaretSlackPx;
    }

    // The text field whose caret RmlUi reports: the focused one, or (RmlUi asks for the keyboard before it records
    // the new focus) the visible field whose laid-out box holds the caret. RmlUi gives the caret in layout
    // coordinates, which a docked window's scale transform leaves out, so no point of the screen finds it.
    Rml::Element* FieldOfCaret(Rml::Context& context, Rml::Vector2f caret)
    {
        Rml::Element* focused = context.GetFocusElement();
        if (focused && IsTextEntry(*focused) && HoldsCaret(*focused, caret))
            return focused;
        for (int i = 0; i < context.GetNumDocuments(); ++i)
        {
            Rml::ElementDocument* document = context.GetDocument(i);
            if (!document || !document->IsVisible())
                continue;
            for (const char* tag : TextEntryTags)
            {
                Rml::ElementList fields;
                document->GetElementsByTagName(fields, tag);
                for (Rml::Element* field : fields)
                {
                    if (field->IsVisible(true) && HoldsCaret(*field, caret))
                        return field;
                }
            }
        }
        return nullptr;
    }

    Rml::Element* FieldOfCaret(Rml::Vector2f caret, Rml::Context*& owner)
    {
        for (int i = 0; i < Rml::GetNumContexts(); ++i)
        {
            owner = Rml::GetContext(i);
            if (Rml::Element* field = owner ? FieldOfCaret(*owner, caret) : nullptr)
                return field;
        }
        owner = nullptr;
        return nullptr;
    }

    // The area SDL pans the screen to when the phone's keyboard opens: the whole field where it is drawn (through
    // the window's scale), with a margin under it, so the keyboard covers none of it.
    bool KeyboardArea(Rml::Element& field, const Rml::Context& context, SDL_Rect& area)
    {
        Rml::Vector2f offset;
        Rml::Vector2f size;
        if (!UI::RmlBridge::DrawnBox(field, Rml::BoxArea::Border, offset, size))
            return false;
        const float margin = KeyboardMarginDp * context.GetDensityIndependentPixelRatio();
        area = {static_cast<int>(std::floor(offset.x)), static_cast<int>(std::floor(offset.y)),
                static_cast<int>(std::ceil(size.x)), static_cast<int>(std::ceil(size.y + margin))};
        return true;
    }
#endif
}

RmlUiSystemInterface::RmlUiSystemInterface(SDL_Window* window) : m_Window(window)
{
}

double RmlUiSystemInterface::GetElapsedTime()
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - g_StartTime).count();
}

bool RmlUiSystemInterface::LogMessage(Rml::Log::Type type, const Rml::String& message)
{
    const auto logger = mu::log::Get("ui");
    switch (type)
    {
        case Rml::Log::LT_ERROR:
        case Rml::Log::LT_ASSERT:  MU_LOG_ERROR(logger, "[RmlUi] {}", message); break;
        case Rml::Log::LT_WARNING: MU_LOG_WARN(logger, "[RmlUi] {}", message);  break;
        case Rml::Log::LT_DEBUG:   MU_LOG_DEBUG(logger, "[RmlUi] {}", message); break;
        default:                   MU_LOG_INFO(logger, "[RmlUi] {}", message);  break;
    }
    return true; // continue execution -- never break into the debugger from here
}

void RmlUiSystemInterface::SetClipboardText(const Rml::String& text)
{
    // SDL3's clipboard API (UTF-8, cross-platform) rather than raw Win32 OpenClipboard/
    // SetClipboardData -- consistent with this engine's SDL-based platform abstraction and its
    // existing portability discipline (GdiText.cpp etc.).
    SDL_SetClipboardText(text.c_str());
}

void RmlUiSystemInterface::GetClipboardText(Rml::String& text)
{
    char* clipboard = SDL_GetClipboardText();
    text = clipboard ? clipboard : "";
    if (clipboard) SDL_free(clipboard);
}

#if defined(__ANDROID__)
void RmlUiSystemInterface::StartTextInput(const Rml::Element* field, const SDL_Rect& area)
{
    int type = AndroidInputType::Text;
    if (field && m_IsNumericField && m_IsNumericField(*field))
        type = AndroidInputType::Number;
    else if (field && field->GetAttribute<Rml::String>("type", "") == "password")
        type = AndroidInputType::HiddenPassword;
    else if (field && field->GetAttribute<Rml::String>("inputmode", "") == "password") // shown as text for now
        type = AndroidInputType::VisiblePassword;

    // SDL leaves a keyboard that is already open as it is, with the last field's type.
    const bool retype = SDL_TextInputActive(m_Window) && type != m_KeyboardType;
    m_KeyboardType = type;
    const SDL_PropertiesID properties = SDL_CreateProperties();
    SDL_SetNumberProperty(properties, SDL_PROP_TEXTINPUT_ANDROID_INPUTTYPE_NUMBER, type);
    SDL_StartTextInputWithProperties(m_Window, properties);
    SDL_DestroyProperties(properties);
    if (retype)
        Core::Platform::Android::RetypeKeyboard(type, area.x, area.y, area.w, area.h);
}
#endif

void RmlUiSystemInterface::ActivateKeyboard(Rml::Vector2f caret_position, float line_height)
{
    // RmlUi supplies the caret rectangle in window pixels, as SDL_SetTextInputArea requires.
    m_TextInputActive = true;
    m_StopTextInputPending = false;
    if (!m_Window) return;
    SDL_Rect rect = {static_cast<int>(caret_position.x), static_cast<int>(caret_position.y), 1,
                     static_cast<int>(line_height)};
#if defined(__ANDROID__)
    Rml::Context* context = nullptr;
    Rml::Element* field = FieldOfCaret(caret_position, context);
    if (field)
        KeyboardArea(*field, *context, rect);
#endif
    SDL_SetTextInputArea(m_Window, &rect, 0);
#if defined(__ANDROID__)
    StartTextInput(field, rect);
#else
    SDL_StartTextInput(m_Window);
#endif
}

void RmlUiSystemInterface::DeactivateKeyboard()
{
    m_TextInputActive = false;
    if (!m_Window) return;
#if defined(__ANDROID__)
    m_StopTextInputPending = true;
#else
    SDL_StopTextInput(m_Window);
#endif
}

bool RmlUiSystemInterface::WasKeyboardClosedBySystem() const
{
#if defined(__ANDROID__)
    return m_TextInputActive && m_Window && !SDL_TextInputActive(m_Window);
#else
    return false;
#endif
}

void RmlUiSystemInterface::FlushTextInput()
{
    if (!m_StopTextInputPending) return;
    m_StopTextInputPending = false;
    if (m_Window && !m_TextInputActive)
        SDL_StopTextInput(m_Window);
}
