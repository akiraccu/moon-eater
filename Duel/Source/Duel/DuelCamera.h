#pragma once
#include "DuelCore.h"
#include "Camera/PlayerCameraManager.h"
#include "DuelCamera.generated.h"
struct FCamShot { FVector P = FVector::ZeroVector, L = FVector::ForwardVector; float Fov = 60, Roll = 0, Focus = 0, FStop = 0; };
UCLASS() class ADuelCam : public APlayerCameraManager
{
	GENERATED_BODY()
public:
	ADuelCam(); virtual void UpdateViewTarget(FTViewTarget& O, float Dt) override; float ViewYaw() const { return Yaw; } void Punch(float D) { PunchV -= D * 34; } void Trauma(float T) { Shake = FMath::Min(Shake + T, 1.25f); } void Cine(TFunction<FCamShot(float)> F) { Shot = F; CineT = 0; } void EndCine(float Blend) { if (Shot) { Shot = nullptr; BlendL = Blend; BlendT = 0; Snap(); } } void Snap() { bSnap = true; } void PushIn() { bPush = true; } bool InCine() const { return (bool)Shot; }
	float CineT = 0, Yaw = 0, Pitch = -9, ShakeAmt = 1, SensX = 1, SensY = 1; bool bInvert = false; FVector2D LookIn = FVector2D::ZeroVector; FVector2D MouseIn = FVector2D::ZeroVector; FMinimalViewInfo Last; float BaseFov = 70;
private:
	TFunction<FCamShot(float)> Shot; float Shake = 0, PunchX = 0, PunchV = 0, ShT = 0, BlendT = 9, BlendL = .01f; bool bSnap = true, bPush = false; float Orb = 0, OrbT = 14; FVector Piv = FVector::ZeroVector; float Dist = 360, Fov = 74, SideS = 1; FMinimalViewInfo From; float IdleT = 0;
};
