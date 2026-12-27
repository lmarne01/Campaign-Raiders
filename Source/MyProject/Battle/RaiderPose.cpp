#include "Battle/RaiderPose.h"

namespace
{
    constexpr int32 HopLength = 6;
    constexpr int32 StrikeLength = 13;
    constexpr int32 CastLength = 12;
    constexpr int32 ShootLength = 14;
    constexpr int32 RaiseLength = 12;
    constexpr int32 HitLength = 6;
    constexpr int32 DefeatLength = 10;

    constexpr int32 StrikeImpact = 7;
    constexpr int32 CastImpact = 6;
    constexpr int32 ShootImpact = 8;
    constexpr int32 RaiseImpact = 5;

    FRaiderPose GetHop(int32 Frame)
    {
        // Crouch, jump, land squashed, stand.
        static const float Travel[HopLength] = { 0.f, 0.3f, 0.6f, 0.85f, 1.f, 1.f };
        static const float Height[HopLength] = { 0.f, 22.f, 32.f, 22.f, 0.f, 0.f };
        static const float Squash[HopLength] = { 0.82f, 1.1f, 1.12f, 1.08f, 0.8f, 1.f };
        static const float Legs[HopLength] = { 0.f, 30.f, 20.f, -20.f, 0.f, 0.f };

        FRaiderPose Pose;
        Pose.Travel = Travel[Frame];
        Pose.Height = Height[Frame];
        Pose.Squash = Squash[Frame];
        Pose.LegSwing = Legs[Frame];
        Pose.WeaponArm = Legs[Frame] * 0.4f;
        Pose.Weapon = -Pose.WeaponArm; // keeps the weapon upright
        Pose.OtherArm = -Legs[Frame] * 0.6f;
        return Pose;
    }

    FRaiderPose GetStrike(int32 Frame)
    {
        FRaiderPose Pose;
        if (Frame < 5)
        {
            // Wind up: weapon back over the shoulder, then wait.
            static const float Amount[5] = { 0.5f, 0.85f, 1.f, 1.f, 1.f };
            Pose.WeaponArm = -52.f * Amount[Frame];
            Pose.Weapon = 86.f * Amount[Frame];
            Pose.Lean = 9.f * Amount[Frame];
        }
        else if (Frame < StrikeImpact)
        {
            // The swing is only two frames. The smear fills in the rest.
            const bool bFirst = Frame == 5;
            Pose.WeaponArm = bFirst ? 8.f : 45.f;
            Pose.Weapon = bFirst ? -46.f : -130.f;
            Pose.Lean = bFirst ? -4.f : -12.f;
            Pose.Forward = bFirst ? 12.f : 20.f;
            Pose.bSmear = true;
        }
        else
        {
            // Impact, held for two frames (hit-stop), then back to standing.
            static const float Amount[StrikeLength - StrikeImpact] = { 1.f, 1.f, 0.55f, 0.25f, 0.08f, 0.f };
            const float A = Amount[Frame - StrikeImpact];
            Pose.WeaponArm = 69.f * A;
            Pose.Weapon = -178.f * A;
            Pose.Lean = -17.f * A;
            Pose.Forward = 25.f * A;
        }
        Pose.OtherArm = -0.25f * Pose.WeaponArm;
        return Pose;
    }

    FRaiderPose GetCast(int32 Frame)
    {
        FRaiderPose Pose;
        if (Frame < 5)
        {
            // Hold the weapon out, upright.
            static const float Amount[5] = { 0.4f, 0.8f, 1.f, 1.f, 1.f };
            Pose.WeaponArm = 80.f * Amount[Frame];
            Pose.Weapon = -80.f * Amount[Frame];
            Pose.Lean = 5.f * Amount[Frame];
        }
        else
        {
            // Push it forward: one frame on the way, impact held for two, then back.
            static const float Amount[CastLength - 5] = { 0.6f, 1.f, 1.f, 0.55f, 0.25f, 0.08f, 0.f };
            const float A = Amount[Frame - 5];
            const bool bPushing = Frame <= CastImpact;
            Pose.WeaponArm = bPushing ? 90.f : 95.f * A;
            Pose.Weapon = bPushing ? -90.f - 25.f * A : -120.f * A;
            Pose.Lean = -8.f * A;
            Pose.Forward = 8.f * A;
        }
        return Pose;
    }

    FRaiderPose GetShoot(int32 Frame)
    {
        // Lift the bow and draw it, aim for three frames, let go, lower it.
        static const float Lift[ShootLength] = { 0.5f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 0.7f, 0.3f, 0.1f, 0.f };
        static const float Hand[ShootLength] = { 45.f, 88.f, 80.f, 66.f, 52.f, 50.f, 50.f, 50.f, 5.f, 0.f, 0.f, 0.f, 0.f, 0.f };
        static const float Lean[ShootLength] = { 0.f, 0.f, 3.f, 6.f, 8.f, 8.f, 8.f, 8.f, -5.f, -3.f, 0.f, 0.f, 0.f, 0.f };
        static const float Recoil[ShootLength] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, -6.f, -4.f, -2.f, 0.f, 0.f, 0.f };

        FRaiderPose Pose;
        Pose.WeaponArm = 88.f * Lift[Frame];
        Pose.Weapon = -Pose.WeaponArm; // keeps the bow upright
        Pose.OtherArm = Hand[Frame];
        Pose.Lean = Lean[Frame];
        Pose.Forward = Recoil[Frame];
        return Pose;
    }

    FRaiderPose GetRaise(int32 Frame)
    {
        // Crouch a little, then thrust the weapon up and hold it.
        static const float Amount[RaiseLength] = { -0.1f, -0.15f, -0.15f, 0.5f, 0.9f, 1.f, 1.f, 1.f, 1.f, 0.6f, 0.2f, 0.f };
        static const float Squash[RaiseLength] = { 0.95f, 0.9f, 0.9f, 1.05f, 1.08f, 1.06f, 1.03f, 1.f, 1.f, 1.f, 1.f, 1.f };

        FRaiderPose Pose;
        Pose.WeaponArm = 150.f * Amount[Frame];
        Pose.Weapon = -Pose.WeaponArm; // points up all the way
        Pose.OtherArm = 30.f * Amount[Frame];
        Pose.Lean = 6.f * Amount[Frame];
        Pose.Squash = Squash[Frame];
        return Pose;
    }

    // Knocked back: held for two white frames, like the attacker's hit-stop.
    FRaiderPose GetHit(int32 Frame)
    {
        static const float Amount[HitLength] = { 1.f, 1.f, 0.55f, 0.3f, 0.1f, 0.f };
        FRaiderPose Pose;
        Pose.Forward = -18.f * Amount[Frame];
        Pose.Lean = 20.f * Amount[Frame];
        Pose.WeaponArm = 25.f * Amount[Frame];
        Pose.OtherArm = 25.f * Amount[Frame];
        Pose.bFlash = Frame < 2;
        return Pose;
    }

    FRaiderPose GetDefeat(int32 Frame)
    {
        static const float Fall[DefeatLength] = { 0.f, 0.f, 15.f, 40.f, 75.f, 90.f, 84.f, 90.f, 90.f, 90.f };
        FRaiderPose Pose = GetHit(FMath::Min(Frame, 1));
        Pose.Fall = Fall[Frame];
        Pose.bFlash = Frame < 2;
        return Pose;
    }

    FRaiderPose GetIdle(int32 Frame)
    {
        // Slow breathing: up for half of the 20 frames, then down.
        static const float Breath[10] = { 1.f, 1.004f, 1.01f, 1.015f, 1.018f, 1.018f, 1.015f, 1.01f, 1.004f, 1.f };
        FRaiderPose Pose;
        Pose.Squash = Breath[(Frame / 2) % 10];
        return Pose;
    }
}

FRaiderPose RaiderPose::Get(ERaiderClip Clip, int32 Frame)
{
    // After its last frame a clip keeps its last pose.
    Frame = FMath::Max(0, Frame);
    if (const int32 Length = GetLength(Clip))
    {
        Frame = FMath::Min(Frame, Length - 1);
    }

    switch (Clip)
    {
    case ERaiderClip::Hop:    return GetHop(Frame);
    case ERaiderClip::Strike: return GetStrike(Frame);
    case ERaiderClip::Cast:   return GetCast(Frame);
    case ERaiderClip::Shoot:  return GetShoot(Frame);
    case ERaiderClip::Raise:  return GetRaise(Frame);
    case ERaiderClip::Hit:    return GetHit(Frame);
    case ERaiderClip::Defeat: return GetDefeat(Frame);
    case ERaiderClip::Idle:   break;
    }
    return GetIdle(Frame);
}

int32 RaiderPose::GetLength(ERaiderClip Clip)
{
    switch (Clip)
    {
    case ERaiderClip::Hop:    return HopLength;
    case ERaiderClip::Strike: return StrikeLength;
    case ERaiderClip::Cast:   return CastLength;
    case ERaiderClip::Shoot:  return ShootLength;
    case ERaiderClip::Raise:  return RaiseLength;
    case ERaiderClip::Hit:    return HitLength;
    case ERaiderClip::Defeat: return DefeatLength;
    case ERaiderClip::Idle:   break;
    }
    return 0;
}

int32 RaiderPose::GetImpactFrame(ERaiderClip Clip)
{
    switch (Clip)
    {
    case ERaiderClip::Strike: return StrikeImpact;
    case ERaiderClip::Cast:   return CastImpact;
    case ERaiderClip::Shoot:  return ShootImpact;
    case ERaiderClip::Raise:  return RaiseImpact;
    default:                  return INDEX_NONE;
    }
}
