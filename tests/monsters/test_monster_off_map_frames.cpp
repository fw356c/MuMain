#include "stdafx.h"

// Monsters of other maps on the map a server places them on: Season 2 servers fill the Arena's pens with monsters
// of Kalima, Kanturu, Aida, Blood Castle and others. Each takes its own model there, as on its home map, and
// runs its frames there: its update, its visual effects, its attack effects with and without a skill, and its draw,
// in each animation, without the map code of its home map (Kalima's attack effects run on Kalima only).

#include "MonsterCreationScope.h"
#include "MonsterLookRecorder.h"

#include "Core/Globals/_define.h"
#include "Core/Globals/_enum.h"
#include "Engine/AI/ZzzAI.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Render/Models/ZzzBMD.h"

#include <doctest.h>

#include <memory>

void MoveCharacterVisual(CHARACTER* c, OBJECT* o);
void AttackEffect(CHARACTER* c);
void MoveCharacter(CHARACTER* c, OBJECT* o);

namespace
{
constexpr int ArenaServerMap = 6;
// The monsters of the Arena's pens in the Season 2 server data (OpenMU, VersionSeason2/MonsterSetBase/006.txt).
constexpr int ArenaPenMonsters[] = {64,  99, 351, 300, 303, 273, 268, 173, 290, 75,  430, 433, 355,
                                    306, 67, 72,  74,  357, 360, 429, 428, 274, 353, 432, 356, 283};
constexpr int NoSkill = 0xFFFF;
constexpr int EnergyBall = 17;
constexpr int FramesPerAction = 40;
constexpr float FrameStep = 0.25f;
constexpr float DyingAlpha = 0.4f;
// The unknown monsters' body (Monsters.json, unknownMonsters).
constexpr int UnknownLook = MODEL_MONSTER01 + static_cast<int>(MONSTER_MODEL_GHOST);

// The hero's machine the game has while it runs: the arrows of a monster's crossbow take its packet serial.
class CharacterMachineScope
{
public:
    CharacterMachineScope() : m_previous(CharacterMachine), m_machine(std::make_unique<CHARACTER_MACHINE>())
    {
        CharacterMachine = m_machine.get();
    }
    ~CharacterMachineScope()
    {
        CharacterMachine = m_previous;
    }
    CharacterMachineScope(const CharacterMachineScope&) = delete;
    CharacterMachineScope& operator=(const CharacterMachineScope&) = delete;

private:
    CHARACTER_MACHINE* m_previous;
    std::unique_ptr<CHARACTER_MACHINE> m_machine;
};

void RunFrames(CHARACTER& character, int skill)
{
    OBJECT& object = character.Object;
    for (const int action :
         {MONSTER01_STOP1, MONSTER01_WALK, MONSTER01_ATTACK1, MONSTER01_ATTACK2, MONSTER01_SHOCK, MONSTER01_DIE})
    {
        character.Skill = skill;
        object.Alpha = action == MONSTER01_DIE ? DyingAlpha : 1.f;
        SetAction(&object, action);
        for (int frame = 0; frame < FramesPerAction; ++frame)
        {
            object.Live = true;
            object.Visible = true;
            character.AttackTime = frame;
            MoveCharacter(&character, &object);
            MoveCharacterVisual(&character, &object);
            AttackEffect(&character);
            MonsterRecorder::RecordMonster(character, {.action = action, .frame = frame * FrameStep});
        }
    }
}
} // namespace

TEST_CASE("Monsters of other maps in the Arena's pens take their own model and run their frames there "
          "[monsters][recorder]")
{
    MonsterRecorder::CreationScope scope(0);
    const MonsterRecorder::ShippedLooks looks;
    const CharacterMachineScope machine;
    for (const int number : ArenaPenMonsters)
    {
        for (const int skill : {NoSkill, EnergyBall})
        {
            CAPTURE(number);
            CAPTURE(skill);
            scope.SetServerMap(ArenaServerMap, 0);
            CHARACTER* character = scope.Create(number);
            REQUIRE(character != nullptr);
            CHECK(character->Object.Type != UnknownLook);
            CHECK(Models[character->Object.Type].NumMeshs > 0);
            RunFrames(*character, skill);
        }
    }
    scope.SetServerMap(0, 0);
}
