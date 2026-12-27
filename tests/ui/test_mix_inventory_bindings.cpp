#include "stdafx.h"

#include <doctest.h>

#include "UI/Inventory/MixInventory.h"

#include <RmlUi/Core.h>

#include <string>

namespace mu::ui::window
{
struct MixInventoryRmlTestAccess
{
    using Model = CMixInventory::MixInventoryRmlModel;
    using Line = CMixInventory::MixLine;

    static void Bind(CMixInventory& window, Rml::DataModelConstructor& constructor, Model& model)
    {
        window.BindRmlModel(constructor, model);
    }
};
} // namespace mu::ui::window

namespace
{
using Access = mu::ui::window::MixInventoryRmlTestAccess;

struct NullRenderer : Rml::RenderInterface
{
    Rml::CompiledGeometryHandle CompileGeometry(Rml::Span<const Rml::Vertex>, Rml::Span<const int>) override
    {
        return 0;
    }
    void RenderGeometry(Rml::CompiledGeometryHandle, Rml::Vector2f, Rml::TextureHandle) override {}
    void ReleaseGeometry(Rml::CompiledGeometryHandle) override {}
    Rml::TextureHandle LoadTexture(Rml::Vector2i&, const Rml::String&) override
    {
        return 0;
    }
    Rml::TextureHandle GenerateTexture(Rml::Span<const Rml::byte>, Rml::Vector2i) override
    {
        return 0;
    }
    void ReleaseTexture(Rml::TextureHandle) override {}
    void EnableScissorRegion(bool) override {}
    void SetScissorRegion(Rml::Rectanglei) override {}
};

std::string BonusText(Rml::ElementDocument& document)
{
    Rml::ElementList parts;
    document.GetElementsByClassName(parts, "mix-bonus");
    std::string text;
    for (auto* part : parts)
    {
        // The data-for template stays in the document, hidden and empty.
        if (const auto inner = part->GetInnerRML(); !inner.empty())
            text += inner + "|";
    }
    return text;
}
} // namespace

// The server's crafting bonus ("+40% CS = 45%") under the success rate of the chaos machine. Its lines were bound
// before their type was registered, which RmlUi refuses with just a warning, so the window never showed them.
TEST_CASE("CMixInventory shows the server's crafting bonus in the legacy theme's document [ui][mix-inventory]")
{
    NullRenderer renderer;
    Rml::SetRenderInterface(&renderer);
    REQUIRE(Rml::Initialise());
    auto* context = Rml::CreateContext("mix-inventory-bindings", {640, 480});
    REQUIRE(context != nullptr);

    {
        mu::ui::window::CMixInventory window;
        Access::Model model;
        auto constructor = context->CreateDataModel("mix_inventory");
        REQUIRE(constructor);
        Access::Bind(window, constructor, model);

        const auto& variables = Rml::Detail::DataModelConstructorAccessor::GetAllVariables(constructor);
        CHECK(variables.count("bonus_parts") == 1);
        CHECK(variables.count("source_lines") == 1);

        model.showRecipe = true;
        model.showSuccessRate = true;
        model.successRateText = "Chance de sucesso: 5%";
        model.bonusParts = {Access::Line{"+40% CS", "bonus-positive"}, Access::Line{"= 45%", "bonus-total"}};

        auto* document = context->LoadDocument(MU_RMLUI_DIR "/themes/legacy/mix_inventory.rml");
        REQUIRE(document != nullptr);
        context->Update();

        CHECK(BonusText(*document) == "+40% CS|= 45%|");
        document->Close();
        context->Update();
    }

    Rml::RemoveContext("mix-inventory-bindings");
    Rml::Shutdown();
}
