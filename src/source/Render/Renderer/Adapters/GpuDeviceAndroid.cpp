#include "Render/Renderer/GpuDevice.h"

#include <SDL3/SDL_gpu.h>

namespace Render
{

// SDL picks the driver (Vulkan on a phone). SDL asks Vulkan for depth clamping and indirect draws with a first
// instance by default, and refuses a device without them; many phone GPUs (Mali, PowerVR, older Adreno) lack one,
// and the game uses neither (no pipeline turns depth clipping off, no draw is indirect), so it doesn't ask.
// Clip distances neither: many phone GPUs (Mali among them) lack shaderClipDistance, and Android ships the vertex
// shaders compiled without them (MU_NO_CLIP_DISTANCE, src/shaders/compiled/no_clip_distance).
void AddTargetGpuDeviceProperties(SDL_PropertiesID props)
{
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_DEPTH_CLAMPING_BOOLEAN, false);
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_INDIRECT_DRAW_FIRST_INSTANCE_BOOLEAN, false);
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_CLIP_DISTANCE_BOOLEAN, false);
}

bool TargetFramesMayWait()
{
    return true;
}

} // namespace Render
