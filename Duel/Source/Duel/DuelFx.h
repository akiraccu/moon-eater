#pragma once
#include "DuelCore.h"
#include "Components/MeshComponent.h"
#include "GameFramework/Actor.h"
#include "DynamicMeshBuilder.h"
#include "DuelFx.generated.h"
class UMaterialInterface; class UPointLightComponent;
enum class EFx : uint8 { Add, Alpha, Front, Trail, Num };
struct FDuelFxBatch { TArray<FDynamicMeshVertex> V; TArray<uint32> I; };
/** Draws camera-built quads and ribbons in one go. */
UCLASS() class UDuelFxMesh : public UMeshComponent
{
	GENERATED_BODY()
public:
	UDuelFxMesh(); FDuelFxBatch Batch[(int32)EFx::Num]; UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> Mats;
	virtual FPrimitiveSceneProxy* CreateSceneProxy() override; virtual FBoxSphereBounds CalcBounds(const FTransform&) const override { return FBoxSphereBounds(FVector::ZeroVector, FVector(100000), 170000); }
	virtual void SendRenderDynamicData_Concurrent() override; virtual int32 GetNumMaterials() const override { return Mats.Num(); } virtual UMaterialInterface* GetMaterial(int32 i) const override { return Mats.IsValidIndex(i) ? Mats[i].Get() : nullptr; }
	virtual void GetUsedMaterials(TArray<UMaterialInterface*>& O, bool) const override { for (auto& M : Mats) O.Add(M); }
};
struct FDuelPart
{
	enum EMode : uint8 { Bill, Streak, Ground, Up, Flare, Petal, Plane };
	FVector P = FVector::ZeroVector, V = FVector::ZeroVector, X = FVector::ForwardVector, Y = FVector::RightVector; FLinearColor C0 = FLinearColor::White, C1 = FLinearColor::White; float S0 = 10, S1 = 10, Age = 0, Life = 1, I = 1, Drag = 0, Grav = 0, Rot = 0, RotV = 0, Asp = 1, Str = .02f, Fade = 1.f, In = 0, Turb = 0;
	uint8 Cell = 0, Mode = Bill; EFx B = EFx::Add; bool bWater = false;
};
struct FDuelTrail { struct S { FVector A, B; float T; }; TArray<S> P; FLinearColor C = FLinearColor(.8f, .9f, 1.f); float I = 1.4f, A = .8f, Life = .20f; bool bAdd = false; };
UCLASS() class ADuelFx : public AActor
{
	GENERATED_BODY()
public:
	ADuelFx(); virtual void BeginPlay() override;
	void Step(float Dt); void Build(const FVector& Cam, const FRotator& Rot);
	FDuelPart& Add(const FDuelPart& P) { if (Parts.Num() > 5000) Parts.RemoveAt(0, 200, EAllowShrinking::No); return Parts.Add_GetRef(P); }
	void Deflect(const FVector& P, const FVector& N, float S, bool bBoss = false); void Block(const FVector& P, const FVector& N, bool bSaya); void Blood(const FVector& P, const FVector& D, float S); void PostureBreak(const FVector& P); void Splash(const FVector& P, float S); void Step(const FVector& P, float S); void Slam(const FVector& P, float S, bool bRed); void Glint(const FVector& P, float S, FLinearColor C);
	void Gather(const FVector& P, float S, FLinearColor C); void Burst(const FVector& P, FLinearColor C); void Resurrect(const FVector& P); void Sink(const FVector& P); void Erupt(const FVector& P); void Dodge(const FVector& P, const FVector& D); void Embers(const FVector& P, float R, int32 N, FLinearColor C); void Cut(const FVector& P, const FVector& X, float L); void Petals(const FVector& P, int32 N, float Sp); void Heal(const FVector& P); void WaveTick(const FVector& P, const FVector& Fwd, float Roll, float Dt, bool bRed); void Dust(const FVector& P, float S); void EchoHit(const FVector& P); void Smoke(const FVector& P, float S, FLinearColor C);
	void Light(const FVector& P, FLinearColor C, float I, float R, float Life);
	FDuelTrail& Trail(int32 Id) { return Trails.FindOrAdd(Id); } void TrailPoint(int32 Id, const FVector& A, const FVector& B, float Back) { FDuelTrail& T = Trail(Id); T.P.Add({ A,B,Back }); }
	void Clear() { Parts.Reset(); Trails.Reset(); }
	float PetalPhase = 0, PetalRate = 1; FVector Focus = FVector::ZeroVector; TArray<FDuelPart> Parts; float SparkAmt = 1.f; UPROPERTY() TObjectPtr<UDuelFxMesh> Mesh; int32 NumLive = 0;
private:
	TMap<int32, FDuelTrail> Trails; struct FL { float T = 1, L = 1, I = 0; }; FL Ls[6]; UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lights; int32 NextL = 0; float PetAcc = 0, MistAcc = 0;
	void Quad(EFx B, const FVector& P, const FVector& X, const FVector& Y, uint8 Cell, FLinearColor C, float A, float I);
};
