#pragma once

#include "CoreMinimal.h"

// The animations a raider can play. Idle repeats; the others play once.
enum class ERaiderClip : uint8
{
    Idle,
    Hop,     // one hex of a move
    Strike,  // a swing at a unit next to it
    Cast,    // the weapon held out, then pushed forward: spells
    Shoot,   // the weapon aimed, and drawn like a bow
    Raise,   // the weapon lifted overhead: heals and buffs
    Hit,     // knocked back
    Defeat   // falls over backwards
};

// Where a raider's parts are in one frame. Angles are in degrees and swing
// forward when positive. Distances are in cm.
struct FRaiderPose
{
    float Travel = 0.f;       // Hop: how far along the way to the next hex, 0 to 1
    float Height = 0.f;
    float Squash = 1.f;       // height of the figure: below 1 squashed, above 1 stretched
    float Forward = 0.f;      // lunge, or knocked back when negative
    float Lean = 0.f;         // of the body, backwards when positive
    float Fall = 0.f;         // of the whole figure, backwards when positive
    float LegSwing = 0.f;     // the legs swing in opposite directions
    float WeaponArm = 0.f;
    float OtherArm = 0.f;
    float Weapon = 0.f;       // in the hand, on top of the arm's angle
    bool bSmear = false;      // show the arc behind the weapon
    bool bFlash = false;      // draw the figure white
};

// Stop-motion: poses are held, and change 12 times per second. Every clip is a
// list of poses, so all timing here is counted in frames.
namespace RaiderPose
{
    constexpr float FramesPerSecond = 12.f;

    MYPROJECT_API FRaiderPose Get(ERaiderClip Clip, int32 Frame);

    // How many frames a clip has. Idle has 0: it never ends.
    MYPROJECT_API int32 GetLength(ERaiderClip Clip);

    // The frame in which an action lands, or its projectile leaves. INDEX_NONE
    // for clips that are not an action.
    MYPROJECT_API int32 GetImpactFrame(ERaiderClip Clip);
}
