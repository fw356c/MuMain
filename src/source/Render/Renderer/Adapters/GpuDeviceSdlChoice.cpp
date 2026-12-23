#include "Render/Renderer/GpuDevice.h"

namespace Render
{

// SDL picks the driver; the target adds no properties of its own.
void AddTargetGpuDeviceProperties(SDL_PropertiesID) {}

// SDL's defaults only.
std::span<const OptionalGpuFeature> TargetOptionalGpuFeatures()
{
    return {};
}

bool TargetFramesMayWait()
{
    return true;
}

} // namespace Render
