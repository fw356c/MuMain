#include <doctest.h>

#include "Render/Renderer/GpuDevice.h"
#include "Render/Renderer/GpuDeviceFeatures.h"
#include "Render/Renderer/GpuShaderFormats.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_gpu.h>

#include <string_view>
#include <utility>
#include <vector>

namespace
{
constexpr const char* kTargetProperty = "test.target.property";
}

// This test's target: it names a driver and adds a property of its own, as a port's adapter would.
void Render::AddTargetGpuDeviceProperties(SDL_PropertiesID props)
{
    SDL_SetStringProperty(props, SDL_PROP_GPU_DEVICE_CREATE_NAME_STRING, "target-driver");
    SDL_SetBooleanProperty(props, kTargetProperty, true);
}

TEST_CASE("A device gets the first shipped shader format it accepts [render][shader_formats]")
{
    const Render::ShaderFormat* vulkan = Render::PickShaderFormat(SDL_GPU_SHADERFORMAT_SPIRV);
    REQUIRE(vulkan != nullptr);
    CHECK(std::string_view(vulkan->extension) == "spv");
    CHECK(std::string_view(vulkan->entrypoint) == "main");

    const Render::ShaderFormat* d3d12 = Render::PickShaderFormat(SDL_GPU_SHADERFORMAT_DXBC | SDL_GPU_SHADERFORMAT_DXIL);
    REQUIRE(d3d12 != nullptr);
    CHECK(d3d12->format == SDL_GPU_SHADERFORMAT_DXIL);
    CHECK(std::string_view(d3d12->extension) == "dxil");

    const Render::ShaderFormat* metal =
        Render::PickShaderFormat(SDL_GPU_SHADERFORMAT_MSL | SDL_GPU_SHADERFORMAT_METALLIB);
    REQUIRE(metal != nullptr);
    CHECK(std::string_view(metal->extension) == "msl");
    CHECK(std::string_view(metal->entrypoint) == "main0");
}

TEST_CASE("A device that accepts no shipped format gets none [render][shader_formats]")
{
    CHECK(Render::PickShaderFormat(SDL_GPU_SHADERFORMAT_DXBC) == nullptr);
    CHECK(Render::PickShaderFormat(SDL_GPU_SHADERFORMAT_METALLIB) == nullptr);
    CHECK(Render::PickShaderFormat(SDL_GPU_SHADERFORMAT_INVALID) == nullptr);
    CHECK(Render::ShaderFormatNames() == "spv, dxil, msl");
}

TEST_CASE("Each shipped format appears once [render][shader_formats]")
{
    SDL_GPUShaderFormat seen = SDL_GPU_SHADERFORMAT_INVALID;
    for (const Render::ShaderFormat& entry : Render::kShaderFormats)
    {
        CHECK((seen & entry.format) == 0);
        seen |= entry.format;
    }
}

TEST_CASE("Device properties ask for every shipped format and keep the target's own [render][shader_formats]")
{
    const SDL_PropertiesID props = SDL_CreateProperties();
    REQUIRE(props != 0);
    Render::FillGpuDeviceProperties(props, "default", true);

    for (const Render::ShaderFormat& entry : Render::kShaderFormats)
    {
        CHECK(SDL_GetBooleanProperty(props, entry.createProperty, false));
    }
    CHECK(SDL_GetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_DEBUGMODE_BOOLEAN, false));
    CHECK(SDL_GetBooleanProperty(props, kTargetProperty, false));
    CHECK(std::string_view(SDL_GetStringProperty(props, SDL_PROP_GPU_DEVICE_CREATE_NAME_STRING, "")) ==
          "target-driver");
    SDL_DestroyProperties(props);
}

TEST_CASE("config.ini's backend overrides the target's driver [render][shader_formats]")
{
    const SDL_PropertiesID props = SDL_CreateProperties();
    REQUIRE(props != 0);
    Render::FillGpuDeviceProperties(props, "direct3d12", false);
    CHECK(std::string_view(SDL_GetStringProperty(props, SDL_PROP_GPU_DEVICE_CREATE_NAME_STRING, "")) == "direct3d12");
    CHECK_FALSE(SDL_GetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_DEBUGMODE_BOOLEAN, true));
    SDL_DestroyProperties(props);

    const SDL_PropertiesID empty = SDL_CreateProperties();
    REQUIRE(empty != 0);
    Render::FillGpuDeviceProperties(empty, "", false);
    CHECK(std::string_view(SDL_GetStringProperty(empty, SDL_PROP_GPU_DEVICE_CREATE_NAME_STRING, "")) ==
          "target-driver");
    SDL_DestroyProperties(empty);
}

namespace
{
constexpr const char* kFirstFeature = "test.feature.first";
constexpr const char* kSecondFeature = "test.feature.second";
constexpr Render::OptionalGpuFeature kOptionalFeatures[] = {{kFirstFeature, "first"}, {kSecondFeature, "second"}};

// A fake device: the attempts' asked-for features, and the attempt that succeeds.
std::vector<std::pair<bool, bool>> s_attempts;
std::size_t s_succeedingAttempt = 0;
SDL_GPUDevice* FakeDevice()
{
    static int device = 0;
    return reinterpret_cast<SDL_GPUDevice*>(&device);
}
SDL_GPUDevice* CreateFakeDevice(SDL_PropertiesID props)
{
    s_attempts.emplace_back(SDL_GetBooleanProperty(props, kFirstFeature, true),
                            SDL_GetBooleanProperty(props, kSecondFeature, true));
    if (s_attempts.size() == s_succeedingAttempt)
    {
        return FakeDevice();
    }
    SDL_SetError("fake attempt %zu failed", s_attempts.size());
    return nullptr;
}
} // namespace

TEST_CASE("A device is created without optional features one, then two at a time [render][gpu_device]")
{
    const SDL_PropertiesID props = SDL_CreateProperties();
    REQUIRE(props != 0);
    s_attempts.clear();
    s_succeedingAttempt = 3;
    std::vector<Render::GpuDeviceAttempt> failures;

    CHECK(Render::CreateGpuDeviceDroppingFeatures(props, kOptionalFeatures, &CreateFakeDevice, failures) ==
          FakeDevice());

    const std::vector<std::pair<bool, bool>> expected{{true, true}, {false, true}, {true, false}};
    CHECK(s_attempts == expected);
    REQUIRE(failures.size() == 2);
    CHECK(failures[0].dropped.empty());
    CHECK(failures[0].error == "fake attempt 1 failed");
    CHECK(failures[1].dropped == "first");
    // The properties keep what the device was created with.
    CHECK(SDL_GetBooleanProperty(props, kFirstFeature, false));
    CHECK_FALSE(SDL_GetBooleanProperty(props, kSecondFeature, true));
    SDL_DestroyProperties(props);
}

TEST_CASE("Every combination fails, then the device is null [render][gpu_device]")
{
    const SDL_PropertiesID props = SDL_CreateProperties();
    REQUIRE(props != 0);
    s_attempts.clear();
    s_succeedingAttempt = 0;
    std::vector<Render::GpuDeviceAttempt> failures;

    CHECK(Render::CreateGpuDeviceDroppingFeatures(props, kOptionalFeatures, &CreateFakeDevice, failures) == nullptr);
    CHECK(s_attempts.size() == 4);
    REQUIRE(failures.size() == 4);
    CHECK(failures[3].dropped == "first, second");
    SDL_DestroyProperties(props);
}

TEST_CASE("Without optional features the device is created once [render][gpu_device]")
{
    const SDL_PropertiesID props = SDL_CreateProperties();
    REQUIRE(props != 0);
    s_attempts.clear();
    s_succeedingAttempt = 0;
    std::vector<Render::GpuDeviceAttempt> failures;

    CHECK(Render::CreateGpuDeviceDroppingFeatures(props, {}, &CreateFakeDevice, failures) == nullptr);
    CHECK(s_attempts.size() == 1);
    CHECK(failures.size() == 1);
    SDL_DestroyProperties(props);
}

TEST_CASE("The device's features follow its creation properties [render][gpu_device]")
{
    const SDL_PropertiesID props = SDL_CreateProperties();
    REQUIRE(props != 0);
    const Render::GpuDeviceFeatures defaults = Render::GpuDeviceFeaturesFromProperties(props);
    CHECK(defaults.depthClamp);
    CHECK(defaults.anisotropy);

    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_DEPTH_CLAMPING_BOOLEAN, false);
    SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_ANISOTROPY_BOOLEAN, false);
    const Render::GpuDeviceFeatures dropped = Render::GpuDeviceFeaturesFromProperties(props);
    CHECK_FALSE(dropped.depthClamp);
    CHECK_FALSE(dropped.anisotropy);

    CHECK_FALSE(Render::PipelineDepthClip());
    Render::SetCurrentGpuDeviceFeatures(dropped);
    CHECK(Render::PipelineDepthClip());
    Render::SetCurrentGpuDeviceFeatures({});
    SDL_DestroyProperties(props);
}
