#include "Render/Renderer/GpuDeviceFeatures.h"

#include <SDL3/SDL_gpu.h>

namespace Render
{

namespace
{
GpuDeviceFeatures s_currentFeatures;
}

GpuDeviceFeatures GpuDeviceFeaturesFromProperties(SDL_PropertiesID props)
{
    GpuDeviceFeatures features;
    features.depthClamp = SDL_GetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_DEPTH_CLAMPING_BOOLEAN, true);
    features.anisotropy = SDL_GetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_ANISOTROPY_BOOLEAN, true);
    return features;
}

const GpuDeviceFeatures& CurrentGpuDeviceFeatures()
{
    return s_currentFeatures;
}

void SetCurrentGpuDeviceFeatures(const GpuDeviceFeatures& features)
{
    s_currentFeatures = features;
}

bool PipelineDepthClip()
{
    return !s_currentFeatures.depthClamp;
}

} // namespace Render
