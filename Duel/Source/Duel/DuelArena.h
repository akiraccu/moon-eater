#pragma once
#include "DuelCore.h"
#include "GameFramework/Actor.h"
#include "Camera/CameraTypes.h"
#include "DuelArena.generated.h"
class UMaterialInstanceDynamic; class UStaticMeshComponent; class UPointLightComponent; class USceneCaptureComponent2D; class UDirectionalLightComponent; class USkyLightComponent; class UExponentialHeightFogComponent; class UPostProcessComponent; class UInstancedStaticMeshComponent; class UStaticMesh;
/** The mirror lake: sky, moon, water, torii, tree, lanterns, grade. Everything is placed here in code. */
UCLASS() class ADuelArena : public AActor
{
	GENERATED_BODY()
public:
	ADuelArena(); void Setup(); void Step(float Dt, float RealDt); void SyncReflection(FMinimalViewInfo V);
	void Ripple(const FVector& P, float S); void SetMood(float Eclipse, float Phase); void RecaptureSky(); void ResetStage(); void KillLantern(int32 i); int32 NumLane() const { return Lane.Num(); } void CutTorii(); void SetPP(FName N, float V); void SetPPV(FName N, FLinearColor V);
	FVector Clamp(const FVector& P, float R, bool bLane) const; static constexpr float Radius = 1720.f; static const FVector BossTorii; static const FVector MoonDir; float ToriiTop = 0; float Eclipse = 0, Phase = 0; float ReflScale = .6f; bool bReflect = true;
	UPROPERTY() TObjectPtr<UPostProcessComponent> PP; UPROPERTY() TObjectPtr<UDirectionalLightComponent> Moon; UPROPERTY() TObjectPtr<UDirectionalLightComponent> Fill; UPROPERTY() TObjectPtr<USkyLightComponent> Sky; UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog; UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Cap; UPROPERTY() TObjectPtr<UPointLightComponent> Key; UPROPERTY() TObjectPtr<UPointLightComponent> RimB; UPROPERTY() TObjectPtr<UPointLightComponent> RimP; float GT = 0, KeyAmt = 1;
	UStaticMeshComponent* Put(const TCHAR* Mesh, const FVector& P, const FRotator& R, float S, bool bShadow = true);
private:
	 UInstancedStaticMeshComponent* Many(const TCHAR* Mesh); void Card(UStaticMeshComponent* C);
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Water; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SkyM; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PPM; UPROPERTY() TMap<TObjectPtr<UMaterialInterface>, TObjectPtr<UMaterialInstanceDynamic>> CardM; UPROPERTY() TObjectPtr<UTextureRenderTarget2D> RT;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> TWhole; UPROPERTY() TObjectPtr<UStaticMeshComponent> TLow; UPROPERTY() TObjectPtr<UStaticMeshComponent> TUp; float TorT = -1; bool bTorSplash = false; int32 Rip = 0; TArray<FVector4> Rips;
	struct FLan { UStaticMeshComponent* M; UPointLightComponent* L; float I, Ph, On; FVector P; }; TArray<FLan> Lane, Lans; UPROPERTY() TArray<TObjectPtr<UObject>> Keep; float TreeT = 0; TArray<FLinearColor> MtB, MtE, MtR; UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> MtM; bool bRedSky = false, bRecap = false;
};
