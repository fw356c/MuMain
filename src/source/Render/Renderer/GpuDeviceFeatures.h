#pragma once

#include <SDL3/SDL_properties.h>

namespace Render
{

// The optional Vulkan features the GPU device was created with, for the pipelines and samplers that use them. A
// target may drop one when SDL can't create a device that has it (TargetOptionalGpuFeatures, GpuDevice.h).
struct GpuDeviceFeatures
{
    bool depthClamp = true;
    bool anisotropy = true;
};

// The features the device creation properties ask for; SDL asks for each one that isn't set.
[[nodiscard]] GpuDeviceFeatures GpuDeviceFeaturesFromProperties(SDL_PropertiesID props);

// The features of the device the renderer created; all of them before it has one.
[[nodiscard]] const GpuDeviceFeatures& CurrentGpuDeviceFeatures();
void SetCurrentGpuDeviceFeatures(const GpuDeviceFeatures& features);

// The rasterizer's enable_depth_clip for every pipeline: the game's pipelines clamp depth instead of clipping it at
// the near and far planes, except on a device without depth clamping, where SDL requires depth clipping.
[[nodiscard]] bool PipelineDepthClip();

} // namespace Render
