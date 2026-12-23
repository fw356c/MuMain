#include "Render/Renderer/GpuDevice.h"

#include <SDL3/SDL_gpu.h>

#include <array>

namespace Render
{

// SDL picks the driver (Vulkan on a phone). SDL asks Vulkan for indirect draws with a first instance and for clip
// distances by default, and refuses a device without them; many phone GPUs (Mali, PowerVR, older Adreno) lack one.
// No draw is indirect, and Android ships the vertex shaders compiled without clip distances (MU_NO_CLIP_DISTANCE,
// src/shaders/compiled/no_clip_distance), so it doesn't ask for either.
void AddTargetGpuDeviceProperties(SDL_PropertiesID props)
{
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_INDIRECT_DRAW_FIRST_INSTANCE_BOOLEAN, false);
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_CLIP_DISTANCE_BOOLEAN, false);
}

// The game uses these where the GPU has them, and does without where it doesn't: its pipelines clamp depth, and clip
// it at the near and far planes instead (Render::PipelineDepthClip); its textures are filtered without anisotropy.
std::span<const OptionalGpuFeature> TargetOptionalGpuFeatures()
{
    static constexpr std::array<OptionalGpuFeature, 2> Features{{
        {SDL_PROP_GPU_DEVICE_CREATE_FEATURE_DEPTH_CLAMPING_BOOLEAN, "depth clamping"},
        {SDL_PROP_GPU_DEVICE_CREATE_FEATURE_ANISOTROPY_BOOLEAN, "anisotropic filtering"},
    }};
    return Features;
}

bool TargetFramesMayWait()
{
    return true;
}

} // namespace Render
