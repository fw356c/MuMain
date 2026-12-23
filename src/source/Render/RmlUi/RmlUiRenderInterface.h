#pragma once

#include "stdafx.h"
#include "Render/RmlUi/RmlClipMaskScissor.h"
#include <RmlUi_Renderer_SDL_GPU.h>
#include <functional>
#include <unordered_map>
#include <unordered_set>

// Rml::RenderInterface implementation for the SDL_GPU renderer. Subclasses RmlUi's own vendored
// RenderInterface_SDL_GPU (ThirdParty/RmlUi/Backends/RmlUi_Renderer_SDL_GPU.cpp) and only
// overrides the two methods that need to integrate with this engine's texture cache:
// LoadTexture/ReleaseTexture, and narrows the scissor to the clip mask in force
// (Render::RmlUi::ClipMaskScissor), so content clipped below a CSS transform stays in its box
// without depending on the stencil alone. Everything else (RenderGeometry/GenerateTexture/
// layers/filters, including CSS `transform` support) delegates to the base class's own tested
// pipeline/buffer-pooling code untouched.
class RmlUiRenderInterface : public RenderInterface_SDL_GPU
{
public:
    RmlUiRenderInterface(SDL_GPUDevice* device, SDL_Window* window);

    Rml::TextureHandle LoadTexture(Rml::Vector2i& texture_dimensions, const Rml::String& source) override;
    void ReleaseTexture(Rml::TextureHandle texture_handle) override;

    Rml::CompiledGeometryHandle CompileGeometry(Rml::Span<const Rml::Vertex> vertices,
                                                Rml::Span<const int> indices) override;
    void ReleaseGeometry(Rml::CompiledGeometryHandle geometry) override;
    void EnableScissorRegion(bool enable) override;
    void SetScissorRegion(Rml::Rectanglei region) override;
    void SetTransform(const Rml::Matrix4f* transform) override;
    void EnableClipMask(bool enable) override;
    void RenderToClipMask(Rml::ClipMaskOperation operation, Rml::CompiledGeometryHandle geometry,
                          Rml::Vector2f translation) override;
    Rml::LayerHandle PushLayer() override;
    void CompositeLayers(Rml::LayerHandle source, Rml::LayerHandle destination, Rml::BlendMode blend_mode,
                         Rml::Span<const Rml::CompiledFilterHandle> filters) override;
    Rml::TextureHandle SaveLayerAsTexture() override;
    Rml::CompiledFilterHandle SaveLayerAsMaskImage() override;

    // Texture sources the game draws itself (RmlUiRuntimeHooks::resolveTexture).
    using TextureSourceResolver = std::function<bool(const Rml::String& source, void*& texture, int& width, int& height)>;
    void SetTextureSourceResolver(TextureSourceResolver resolver) { m_ResolveTextureSource = std::move(resolver); }

    using TextureFileResolver = std::function<Rml::String(const Rml::String&)>;
    void SetTextureFileResolver(TextureFileResolver resolver) { m_ResolveTextureFile = std::move(resolver); }

private:
    void ApplyScissor(Render::RmlUi::ClipMaskScissor::Scissor scissor);
    // The layer operations run under RmlUi's own scissor; drawing goes back to the narrower one.
    void UseRmlScissor()
    {
        ApplyScissor(m_ClipScissor.RmlOnly());
    }
    void UseClipScissor()
    {
        ApplyScissor(m_ClipScissor.Effective());
    }

    TextureFileResolver m_ResolveTextureFile;
    TextureSourceResolver m_ResolveTextureSource;
    // RmlUi's own TextureHandle IS the raw SDL_GPUTexture* (see RenderInterface_SDL_GPU.cpp) --
    // ReleaseTexture only gets that value back, not which path created it, so this engine needs
    // its own kind-tracking. FileBacked entries route release through Bitmaps.UnloadImage()
    // (ref-counted -- the underlying SDL_GPUTexture* is owned by this engine's shared texture
    // cache, not by this class, so it must never be handed to the base class's own
    // SDL_ReleaseGPUTexture command). Anything not in this map is assumed base-class-owned
    // (GenerateTexture's font/glyph atlases) and released via
    // RenderInterface_SDL_GPU::ReleaseTexture as before.
    std::unordered_map<Rml::TextureHandle, std::uint32_t> m_FileBackedBitmapIndexByHandle;
    // Owned by their UI::RmlBridge::RenderTarget, which retires them itself; never released here.
    std::unordered_set<Rml::TextureHandle> m_RenderTargetHandles;
    // The bounds of each compiled geometry, which a clip mask narrows the scissor to.
    std::unordered_map<Rml::CompiledGeometryHandle, Rml::Rectanglef> m_GeometryBounds;
    Render::RmlUi::ClipMaskScissor m_ClipScissor;
};
