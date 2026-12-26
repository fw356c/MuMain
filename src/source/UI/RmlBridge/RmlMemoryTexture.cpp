#include "stdafx.h"
#include "UI/RmlBridge/RmlMemoryTexture.h"

#include "Render/Renderer/MuRenderer.h"
#include "Render/RmlUi/RmlUiRuntime.h"

#include <RmlUi/Core/Core.h>

#include <string>
#include <unordered_map>

namespace UI::RmlBridge
{
namespace
{
constexpr char SourcePrefix[] = "img:";
constexpr int BytesPerPixel = 4;
constexpr unsigned MaximumChannel = 255;
// As RmlRenderTarget.cpp: a new source is picked up by the view's next sync and applied by RmlUi's next update, so
// the texture before it stays alive a few frames past the switch.
constexpr std::uint64_t RetireLag = 3;

struct Published
{
    std::uint32_t id = 0;
    int width = 0;
    int height = 0;
};

struct Retired
{
    Rml::String source;
    std::uint64_t releaseFrame = 0;
};

std::uint64_t s_frame = 0;
// Never reused, so a stale RmlUi cache entry can never match a new texture.
std::uint64_t s_nextSerial = 1;

std::unordered_map<Rml::String, Published>& PublishedSources()
{
    static std::unordered_map<Rml::String, Published> sources;
    return sources;
}

std::vector<Retired>& RetiredSources()
{
    static std::vector<Retired> retired;
    return retired;
}

void Retire(const Rml::String& source)
{
    if (!source.empty())
        RetiredSources().push_back({source, s_frame + RetireLag});
}

// RmlUi composites premultiplied alpha (RmlUiRenderInterface.cpp).
std::vector<std::uint8_t> Premultiplied(const std::vector<std::uint8_t>& rgba)
{
    std::vector<std::uint8_t> pixels = rgba;
    for (std::size_t i = 0; i + BytesPerPixel <= pixels.size(); i += BytesPerPixel)
    {
        const unsigned alpha = pixels[i + 3];
        for (std::size_t channel = 0; channel < 3; ++channel)
            pixels[i + channel] =
                static_cast<std::uint8_t>((pixels[i + channel] * alpha + MaximumChannel / 2) / MaximumChannel);
    }
    return pixels;
}
} // namespace

MemoryTexture::MemoryTexture()
{
    // Constructed before this owner completes, so a global owner is destroyed before them.
    PublishedSources();
    RetiredSources();
}

MemoryTexture::~MemoryTexture()
{
    Retire(m_source);
}

bool MemoryTexture::Set(std::string_view name, const std::vector<std::uint8_t>& rgba, int width, int height)
{
    const std::size_t expected = static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * BytesPerPixel;
    if (width <= 0 || height <= 0 || rgba.size() != expected)
        return false;
    const std::vector<std::uint8_t> pixels = Premultiplied(rgba);
    const std::uint32_t id = mu::GetRenderer().CreateTexture(static_cast<std::uint32_t>(width),
                                                             static_cast<std::uint32_t>(height), pixels.data());
    if (id == 0)
        return false;
    Retire(m_source);
    m_source = SourcePrefix + Rml::String(name) + "." + std::to_string(s_nextSerial++);
    PublishedSources()[m_source] = {id, width, height};
    return true;
}

void MemoryTexture::Clear()
{
    Retire(m_source);
    m_source.clear();
}

void MemoryTexture::ReleaseRetired()
{
    ++s_frame;
    const bool rmlReady = RmlUiRuntime::Instance().IsCreated();
    auto& retired = RetiredSources();
    for (auto it = retired.begin(); it != retired.end();)
    {
        if (it->releaseFrame > s_frame)
        {
            ++it;
            continue;
        }
        const auto published = PublishedSources().find(it->source);
        if (published != PublishedSources().end())
        {
            // Before the texture goes, so RmlUi's cache never holds a handle the renderer could hand out again.
            if (rmlReady)
                Rml::ReleaseTexture(it->source);
            mu::GetRenderer().ReleaseTexture(published->second.id);
            PublishedSources().erase(published);
        }
        it = retired.erase(it);
    }
}

bool MemoryTexture::IsSource(const Rml::String& source)
{
    return source.rfind(SourcePrefix, 0) == 0;
}

void* MemoryTexture::Resolve(const Rml::String& source, int& width, int& height)
{
    const auto found = PublishedSources().find(source);
    if (found == PublishedSources().end())
        return nullptr;
    width = found->second.width;
    height = found->second.height;
    return mu::GetRenderer().GetRawTexture(found->second.id);
}
} // namespace UI::RmlBridge
