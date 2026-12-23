#include "stdafx.h"
#include "RmlUiSystemInterface.h"

#include "Core/Utilities/Log/MuLogger.h"
#include <SDL3/SDL.h>
#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Core.h>
#include <RmlUi/Core/Element.h>

#include <chrono>
#include <cmath>

namespace
{
    // RmlUi animation and double-click timing must advance independently of game pause/ticks.
    const std::chrono::steady_clock::time_point g_StartTime = std::chrono::steady_clock::now();

#if defined(__ANDROID__)
    // Room the phone's keyboard leaves under a field it pans into view, in dp.
    constexpr float KeyboardMarginDp = 12.0f;

    // The text field the caret at `caret` is in: the focus may not have moved to it yet when the
    // field asks for the keyboard (RmlUi sends Focus before it records the new focus).
    Rml::Element* FieldAtCaret(Rml::Context& context, const SDL_Rect& caret)
    {
        const Rml::Vector2f point{static_cast<float>(caret.x) + 0.5f, static_cast<float>(caret.y) + caret.h * 0.5f};
        for (Rml::Element* element = context.GetElementAtPoint(point); element; element = element->GetParentNode())
        {
            const Rml::String& tag = element->GetTagName();
            if (tag == "input" || tag == "textarea")
                return element;
        }
        return nullptr;
    }

    // The area SDL pans the screen to when the phone's keyboard opens: the whole field with a margin
    // under it, not only the caret, so the keyboard doesn't cover the field's lower half.
    SDL_Rect KeyboardArea(const SDL_Rect& caret)
    {
        for (int i = 0; i < Rml::GetNumContexts(); ++i)
        {
            Rml::Context* context = Rml::GetContext(i);
            Rml::Element* field = context ? FieldAtCaret(*context, caret) : nullptr;
            if (!field)
                continue;
            const Rml::Vector2f offset = field->GetAbsoluteOffset(Rml::BoxArea::Border);
            const Rml::Vector2f size = field->GetBox().GetSize(Rml::BoxArea::Border);
            const float margin = KeyboardMarginDp * context->GetDensityIndependentPixelRatio();
            const SDL_Rect fieldArea = {static_cast<int>(std::floor(offset.x)), static_cast<int>(std::floor(offset.y)),
                                        static_cast<int>(std::ceil(size.x)),
                                        static_cast<int>(std::ceil(size.y + margin))};
            SDL_Rect area = caret;
            SDL_GetRectUnion(&fieldArea, &caret, &area);
            return area;
        }
        return caret;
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

void RmlUiSystemInterface::ActivateKeyboard(Rml::Vector2f caret_position, float line_height)
{
    // RmlUi supplies the caret rectangle in window pixels, as SDL_SetTextInputArea requires.
    m_TextInputActive = true;
    m_StopTextInputPending = false;
    if (!m_Window) return;
    SDL_Rect rect = {static_cast<int>(caret_position.x), static_cast<int>(caret_position.y), 1,
                     static_cast<int>(line_height)};
#if defined(__ANDROID__)
    rect = KeyboardArea(rect);
#endif
    SDL_SetTextInputArea(m_Window, &rect, 0);
#if defined(__ANDROID__)
    if (m_IsNumericField && m_IsNumericField())
    {
        const SDL_PropertiesID properties = SDL_CreateProperties();
        SDL_SetNumberProperty(properties, SDL_PROP_TEXTINPUT_TYPE_NUMBER, SDL_TEXTINPUT_TYPE_NUMBER);
        SDL_StartTextInputWithProperties(m_Window, properties);
        SDL_DestroyProperties(properties);
        return;
    }
#endif
    SDL_StartTextInput(m_Window);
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
