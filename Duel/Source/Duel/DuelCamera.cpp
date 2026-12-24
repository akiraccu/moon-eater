#include "DuelCamera.h"
#include "DuelArena.h"
#include "DuelBoss.h"
#include "DuelFx.h"
#include "DuelGame.h"
#include "DuelPlayer.h"
using namespace Duel;
ADuelCam::ADuelCam() { bIsOrthographic = false; DefaultFOV = 74; }
void ADuelCam::UpdateViewTarget(FTViewTarget& O, float)
{
	if (!DG.Game || !DG.Game->bReady) { O.POV.Location = FVector(-3000, 0, 200); return; } const float Dt = FMath::Clamp(DG.Game->RealDt, 1e-4f, .05f); FMinimalViewInfo V = O.POV; V.PostProcessBlendWeight = 1; V.PostProcessSettings = FPostProcessSettings(); V.bConstrainAspectRatio = false; ADuelPlayer* P = DG.P; ADuelBoss* B = DG.B;
	float Focus = 0, FStop = 0;
	if (Shot) { if (!DG.Game->bMenu) CineT += Dt * DG.Game->CineRate; const FCamShot S = Shot(CineT); V.Location = S.P; V.Rotation = (S.L - S.P).Rotation(); V.Rotation.Roll = S.Roll; V.FOV = S.Fov; Focus = S.Focus; FStop = S.FStop; Yaw = V.Rotation.Yaw; }
	else
	{
		const FVector Pp = P->Pos + FVector(0, 0, P->PZ * .55f + 132); if (bSnap) { Piv = Pp; if (P->bLocked) Yaw = YawOf(B->Pos - P->Pos); Pitch = -8; } Piv.X = Damp((float)Piv.X, Pp.X, 13, Dt); Piv.Y = Damp((float)Piv.Y, Pp.Y, 13, Dt); Piv.Z = Damp((float)Piv.Z, Pp.Z, 7, Dt); float WD = 350, WF = BaseFov, WP = Pitch;
		if (P->bLocked && !DG.Game->bWalkIn)
		{   // keep both fighters framed; lift and widen as the distance closes so the giant never hides the player
			const FVector To = Flat(B->Pos - P->Pos); const float D = To.Size(); const float Tg = YawOf(To); const float N = 1 - Sst(170, 620, D); const float Dv = FMath::FindDeltaAngleDegrees(Tg, Yaw); if (FMath::Abs(Dv) > 5 && FMath::Sign(Dv) != FMath::Sign(OrbT)) OrbT = -OrbT; const float Want = Tg + FMath::Sign(OrbT) * FMath::Lerp(5.f, 22.f, N); if (bSnap) Yaw = Want; Yaw = AngDamp(Yaw, Want, FMath::Abs(Dv) > 60 ? 7.f : 4.6f, Dt); SideS = Damp(SideS, OrbT > 0 ? -1.f : 1.f, 3.f, Dt); WD = FMath::Lerp(300.f, 345.f, N); const float Bh = B->Act && B->In("b_leap") ? 60 : 0; const FVector Lk = B->Pos + FVector(0, 0, 120 + Bh) - (Piv); WP = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Lk.Z * .5f, D + 330)) - FMath::Lerp(1.6f, 5.6f, N), -18.f, 9.f); Pitch = Damp(Pitch, WP, 5, Dt); WF = BaseFov + (D > 700 ? -3 : 0);
		}
		else { const float I = bInvert ? -1 : 1; Yaw += LookIn.X * 190 * SensX * Dt + MouseIn.X * SensX; Pitch = FMath::Clamp(Pitch + (LookIn.Y * 120 * SensY * Dt + MouseIn.Y * SensY) * I, -50.f, 32.f); if (DG.Game->bWalkIn) { WD = 300; if (LookIn.IsNearlyZero(.05) && MouseIn.IsNearlyZero(.01)) { IdleT += Dt; if (IdleT > 1.2f && P->Vel.Size2D() > 60) { Yaw = AngDamp(Yaw, P->Yaw, .8f, Dt); Pitch = Damp(Pitch, -3, .8f, Dt); } } else IdleT = 0; } }
		if (P->bSprint) { WD += 45; WF += 5; } if (P->bDead) { WD = 300; WF = 62; } Dist = bSnap ? WD : Damp(Dist, WD, 5, Dt); if (bPush) { Dist = 560; bPush = false; } Fov = bSnap ? WF : Damp(Fov, WF, 5, Dt); bSnap = false; const FRotator R(Pitch, Yaw, 0); const FRotationMatrix M(R); V.Location = Piv - M.GetScaledAxis(EAxis::X) * Dist + M.GetScaledAxis(EAxis::Y) * 52 * (P->bLocked ? SideS : 1.f) + FVector(0, 0, 14); V.Location.Z = FMath::Max(V.Location.Z, 26.0); V.Rotation = R; V.FOV = Fov;
	}
	if (DG.Game->DbgCam > 0) { const FVector Md = (P->Pos + B->Pos) * .5; const FVector Dd = Flat(B->Pos - P->Pos).GetSafeNormal(); V.Location = Md + FVector(Dd.Y, -Dd.X, 0) * DG.Game->DbgCam + FVector(0, 0, 150); V.Rotation = (Md + FVector(0, 0, 105) - V.Location).Rotation(); V.FOV = 60; }
	{ const float H = Dt; PunchV += (-PunchX * 260 - PunchV * 26) * H; PunchX += PunchV * H; } V.FOV = FMath::Clamp(V.FOV + PunchX, 12.f, 110.f);
	if (BlendT < BlendL) { BlendT += Dt; const float U = Sst(BlendT / BlendL); V.Location = FMath::Lerp(From.Location, V.Location, (double)U); V.Rotation = FQuat::Slerp(From.Rotation.Quaternion(), V.Rotation.Quaternion(), U).Rotator(); V.FOV = FMath::Lerp(From.FOV, V.FOV, U); } else From = V;
	ShT += Dt; Shake = FMath::Max(0.f, Shake - Dt * 2.1f); const float K = Shake * Shake * ShakeAmt; if (K > .0005f) { auto Ns = [&](float s) { return FMath::PerlinNoise1D(ShT * 21 + s * 37.3f); }; V.Rotation.Pitch += Ns(1) * 2.6f * K; V.Rotation.Yaw += Ns(2) * 2.2f * K; V.Rotation.Roll += Ns(3) * 2.8f * K; V.Location += FRotationMatrix(V.Rotation).TransformVector(FVector(0, Ns(4) * 12 * K, Ns(5) * 12 * K)); }
	if (Focus > 0) { auto& Z = V.PostProcessSettings; Z.bOverride_DepthOfFieldFocalDistance = Z.bOverride_DepthOfFieldFstop = Z.bOverride_DepthOfFieldSensorWidth = true; Z.DepthOfFieldFocalDistance = Focus; Z.DepthOfFieldFstop = FStop; Z.DepthOfFieldSensorWidth = 36; } V.DesiredFOV = V.FOV; O.POV = V; Last = V; SetActorLocationAndRotation(V.Location, V.Rotation, false); DG.Arena->SyncReflection(V); DG.Fx->Build(V.Location, V.Rotation);
}
