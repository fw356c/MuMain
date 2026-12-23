#include "Render/Renderer/GpuDevice.h"

#include "Render/Renderer/GpuShaderFormats.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_gpu.h>

#include <algorithm>
#include <bit>
#include <cstdint>
#include <string>

namespace Render
{

void FillGpuDeviceProperties(SDL_PropertiesID props, std::string_view configBackend, bool debugMode)
{
    for (const ShaderFormat& entry : kShaderFormats)
    {
        SDL_SetBooleanProperty(props, entry.createProperty, true);
    }
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_DEBUGMODE_BOOLEAN, debugMode);
    AddTargetGpuDeviceProperties(props);
    if (!configBackend.empty() && configBackend != "default")
    {
        SDL_SetStringProperty(props, SDL_PROP_GPU_DEVICE_CREATE_NAME_STRING, std::string(configBackend).c_str());
    }
}

namespace
{
// At most this many optional features: 2^N attempts.
constexpr std::size_t MaxOptionalGpuFeatures = 4;

// Each set of optional features to drop, as a mask (bit i: the i-th feature), fewest first and then in their order.
std::vector<std::uint32_t> DropOrder(std::size_t featureCount)
{
    const std::uint32_t combinations = 1u << std::min(featureCount, MaxOptionalGpuFeatures);
    std::vector<std::uint32_t> masks(combinations);
    for (std::uint32_t mask = 0; mask < combinations; ++mask)
    {
        masks[mask] = mask;
    }
    std::stable_sort(masks.begin(), masks.end(),
                     [](std::uint32_t left, std::uint32_t right) { return std::popcount(left) < std::popcount(right); });
    return masks;
}

std::string AskFor(SDL_PropertiesID props, std::span<const OptionalGpuFeature> optional, std::uint32_t dropMask)
{
    std::string dropped;
    for (std::size_t index = 0; index < optional.size(); ++index)
    {
        const bool drop = index < MaxOptionalGpuFeatures && (dropMask & (1u << index)) != 0;
        SDL_SetBooleanProperty(props, optional[index].createProperty, !drop);
        if (drop)
        {
            dropped += dropped.empty() ? "" : ", ";
            dropped += optional[index].name;
        }
    }
    return dropped;
}
} // namespace

SDL_GPUDevice* CreateGpuDeviceDroppingFeatures(SDL_PropertiesID props, std::span<const OptionalGpuFeature> optional,
                                               CreateGpuDeviceFunction create, std::vector<GpuDeviceAttempt>& failures)
{
    for (const std::uint32_t dropMask : DropOrder(optional.size()))
    {
        std::string dropped = AskFor(props, optional, dropMask);
        if (SDL_GPUDevice* device = create(props))
        {
            return device;
        }
        failures.push_back({std::move(dropped), SDL_GetError()});
    }
    return nullptr;
}

} // namespace Render
