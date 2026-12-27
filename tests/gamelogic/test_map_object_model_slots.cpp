#include "stdafx.h"
#include "doctest.h"

// Map objects whose type names no model slot: the Arena's object file (World7) has a damaged record of type -515 in
// the corner the monster pens are in. Drawing it read Models[-515], memory outside the models, and the draw's model
// LOD crashed on the pointer it found there whenever the camera looked at that corner.

#include "Core/Globals/_define.h"
#include "Core/Globals/_enum.h"
#include "Engine/Object/ZzzObject.h"
#include "Render/Models/ZzzBMD.h"
#include "World/MapInfra/MapManager.h"
#include "World/MapInfra/w_MapProcess.h"
#include "../data/ClientDataScope.h"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <vector>

namespace
{
constexpr int DamagedArenaType = -515;
constexpr int ArenaWorld = 6;
// The records of World7/EncTerrain7.obj, the damaged one among them.
constexpr int ArenaObjectRecords = 1489;

// The map objects there are now, block by block.
std::vector<const OBJECT*> MapObjects()
{
    std::vector<const OBJECT*> objects;
    for (const OBJECT_BLOCK& block : ObjectBlock)
    {
        for (const OBJECT* o = block.Head; o != nullptr; o = o->Next)
            objects.push_back(o);
    }
    return objects;
}

// Deletes the map objects the test created.
void DeleteMapObjects()
{
    for (OBJECT_BLOCK& block : ObjectBlock)
    {
        while (block.Tail != nullptr)
            DeleteObject(block.Tail, &block);
    }
}

// The world a test loads map objects for, with the maps' processing the game sets up at startup; both given back
// afterwards.
class WorldScope
{
public:
    explicit WorldScope(int world) : m_previousWorld(gMapManager.WorldActive), m_previousMapProcess(g_MapProcess)
    {
        gMapManager.WorldActive = world;
        g_MapProcess = MapProcess::Make();
    }
    ~WorldScope()
    {
        g_MapProcess = m_previousMapProcess;
        gMapManager.WorldActive = m_previousWorld;
    }
    WorldScope(const WorldScope&) = delete;
    WorldScope& operator=(const WorldScope&) = delete;

private:
    int m_previousWorld;
    MapProcessPtr m_previousMapProcess;
};
} // namespace

TEST_CASE("A map object of a type that names no model slot is not created [objects]")
{
    const WorldScope arena(ArenaWorld);
    REQUIRE(MapObjects().empty());
    vec3_t position{0.f, 0.f, 0.f};
    vec3_t angle{0.f, 0.f, 0.f};

    CHECK(CreateObject(DamagedArenaType, position, angle) == nullptr);
    CHECK(CreateObject(MAX_MODELS, position, angle) == nullptr);
    CHECK(MapObjects().empty());
    DeleteMapObjects();
}

TEST_CASE("The Arena's map objects are all of model slots, its damaged record left out [objects]")
{
    ClientDataScope data{std::filesystem::path(MU_TEST_DATA_DIR).parent_path()};
    const WorldScope arena(ArenaWorld);
    REQUIRE(MapObjects().empty());

    wchar_t file[] = L"Data\\World7\\EncTerrain7.obj";
    REQUIRE(OpenObjectsEnc(file) >= 0);

    const std::vector<const OBJECT*> objects = MapObjects();
    CHECK(objects.size() == ArenaObjectRecords - 1);
    for (const OBJECT* o : objects)
    {
        CAPTURE(o->Type);
        CHECK(o->Type >= 0);
        CHECK(o->Type < MAX_MODELS);
    }
    DeleteMapObjects();
}

TEST_CASE("Drawing an object whose type names no model slot draws nothing and reads no model [objects]")
{
    // The models with room before them, as the game allocates them; the slot the damaged type reaches holds a model
    // whose glTF model points at memory no process has, as the memory before the models did in the crash.
    constexpr int SlotsBefore = 1024;
    const std::unique_ptr<BMD[]> models(new BMD[MAX_MODELS + SlotsBefore]);
    BMD* const previousModels = Models;
    Models = models.get() + SlotsBefore;
    constexpr std::uintptr_t Unmapped = 0x10;
    Models[DamagedArenaType].GltfModel =
        std::shared_ptr<const void>(reinterpret_cast<const void*>(Unmapped), [](const void*) {});

    OBJECT damaged{};
    damaged.Live = true;
    damaged.Visible = true;
    damaged.Type = DamagedArenaType;
    damaged.Scale = 1.f;
    damaged.Alpha = 1.f;
    RenderObject(&damaged);
    CHECK(Models[DamagedArenaType].ActiveLod == 0);

    Models[DamagedArenaType].GltfModel.reset();
    Models = previousModels;
}
