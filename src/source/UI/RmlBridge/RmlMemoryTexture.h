#pragma once

#include <RmlUi/Core/Types.h>

#include <cstdint>
#include <string_view>
#include <vector>

// A picture the game has in memory (a downloaded avatar), shown by an RmlUi document like any other image: bind
// Source() to an <img src>. Each Set() uploads a new texture under a new source ("img:<name>.<serial>"), so the
// document's next sync shows it; the one before is released a few frames later, once no document can still be
// sampling it.
namespace UI::RmlBridge
{
class MemoryTexture
{
public:
    MemoryTexture();
    ~MemoryTexture();
    MemoryTexture(const MemoryTexture&) = delete;
    MemoryTexture& operator=(const MemoryTexture&) = delete;

    // Straight-alpha RGBA, row after row; false when it could not be uploaded (the source then stays as it was).
    // `name` goes into the source: letters, digits and - only (a ':' or '/' would make RmlUi take it for a path).
    bool Set(std::string_view name, const std::vector<std::uint8_t>& rgba, int width, int height);
    // No picture: Source() is empty.
    void Clear();

    // Empty without a picture.
    const Rml::String& Source() const
    {
        return m_source;
    }

    // Once a frame: releases the textures retired long enough ago.
    static void ReleaseRetired();

    // For RmlUiRenderInterface::LoadTexture(): whether `source` names a memory texture, and the raw texture behind it
    // with its size. Null once that texture has been retired.
    static bool IsSource(const Rml::String& source);
    static void* Resolve(const Rml::String& source, int& width, int& height);

private:
    Rml::String m_source;
};
} // namespace UI::RmlBridge
