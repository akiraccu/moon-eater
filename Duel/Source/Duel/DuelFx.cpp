#include "DuelFx.h"
#include "DuelGame.h"
#include "DuelArena.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialRenderProxy.h"
#include "PrimitiveSceneProxy.h"
#include "SceneManagement.h"
#include "SceneInterface.h"
using namespace Duel;
class FDuelFxProxy final : public FPrimitiveSceneProxy
{
public:
	FDuelFxBatch B[(int32)EFx::Num]; FMaterialRenderProxy* M[(int32)EFx::Num]; FMaterialRelevance Rel;
	FDuelFxProxy(const UDuelFxMesh* C) : FPrimitiveSceneProxy(C) { for (int32 i = 0; i < (int32)EFx::Num; i++) M[i] = C->GetMaterial(i)->GetRenderProxy(); Rel = C->GetMaterialRelevance(GetScene().GetShaderPlatform()); }
	virtual SIZE_T GetTypeHash() const override { static size_t U; return reinterpret_cast<size_t>(&U); }
	virtual void GetDynamicMeshElements(const TArray<const FSceneView*>& Views, const FSceneViewFamily& F, uint32 Vis, FMeshElementCollector& Col) const override
	{
		for (int32 v = 0; v < Views.Num(); v++) if (Vis & (1 << v)) for (int32 i = 0; i < (int32)EFx::Num; i++) if (B[i].I.Num()) { FDynamicMeshBuilder D(Views[v]->GetFeatureLevel(), 2); D.AddVertices(B[i].V); D.AddTriangles(B[i].I); D.GetMesh(FMatrix::Identity, M[i], SDPG_World, true, false, v, Col); }
	}
	virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* V) const override { FPrimitiveViewRelevance R; R.bDrawRelevance = IsShown(V); R.bDynamicRelevance = true; R.bRenderInMainPass = true; Rel.SetPrimitiveViewRelevance(R); R.bTranslucentSelfShadow = false; return R; }
	virtual uint32 GetMemoryFootprint() const override { return sizeof(*this); }
};
UDuelFxMesh::UDuelFxMesh() { PrimaryComponentTick.bCanEverTick = false; SetCollisionEnabled(ECollisionEnabled::NoCollision); CastShadow = false; bUseAsOccluder = false; }
FPrimitiveSceneProxy* UDuelFxMesh::CreateSceneProxy() { return Mats.Num() == (int32)EFx::Num ? new FDuelFxProxy(this) : nullptr; }
void UDuelFxMesh::SendRenderDynamicData_Concurrent()
{
	Super::SendRenderDynamicData_Concurrent(); if (!SceneProxy) return; FDuelFxProxy* P = (FDuelFxProxy*)SceneProxy; TArray<FDuelFxBatch> D; for (auto& b : Batch) D.Add(MoveTemp(b));
	ENQUEUE_RENDER_COMMAND(DuelFx)([P, D = MoveTemp(D)](FRHICommandListImmediate&) mutable { for (int32 i = 0; i < D.Num(); i++) P->B[i] = MoveTemp(D[i]); });
}
ADuelFx::ADuelFx() { PrimaryActorTick.bCanEverTick = false; Mesh = CreateDefaultSubobject<UDuelFxMesh>("Fx"); RootComponent = Mesh; for (int32 i = 0; i < 6; i++) { UPointLightComponent* L = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("L%d"), i)); L->SetupAttachment(Mesh); L->SetMobility(EComponentMobility::Movable); L->SetIntensityUnits(ELightUnits::Unitless); L->bUseInverseSquaredFalloff = false; L->SetLightFalloffExponent(3.f); L->SetIntensity(0); L->SetVisibility(false); L->SetCastShadows(i < 1); Lights.Add(L); } }
void ADuelFx::BeginPlay() { Super::BeginPlay(); for (const TCHAR* N : { TEXT("M_FxAdd"), TEXT("M_FxAlpha"), TEXT("M_FxFront"), TEXT("M_Trail") }) Mesh->Mats.Add(Asset<UMaterialInterface>(*FString::Printf(TEXT("/Game/Duel/Mat/%s.%s"), N, N))); Mesh->MarkRenderStateDirty(); }
void ADuelFx::Light(const FVector& P, FLinearColor C, float I, float R, float Life) { const int32 i = NextL; NextL = (NextL + 1) % 6; UPointLightComponent* L = Lights[i]; L->SetWorldLocation(P); L->SetLightColor(C); L->SetAttenuationRadius(R); L->SetIntensity(I); L->SetVisibility(true); Ls[i] = { 0,Life,I }; }
void ADuelFx::Quad(EFx B, const FVector& P, const FVector& X, const FVector& Y, uint8 Cell, FLinearColor C, float A, float I)
{
	FDuelFxBatch& T = Mesh->Batch[(int32)B]; const uint32 b = T.V.Num(); const float U = (Cell % 4) * .25f, V = (Cell / 4) * .25f; const FColor K(FMath::Clamp(C.R, 0.f, 1.f) * 255, FMath::Clamp(C.G, 0.f, 1.f) * 255, FMath::Clamp(C.B, 0.f, 1.f) * 255, FMath::Clamp(A, 0.f, 1.f) * 255);
	const FVector c[4] = { P - X + Y, P + X + Y, P + X - Y, P - X - Y }; const float u[4] = { 0,1,1,0 }, v[4] = { 0,0,1,1 };
	for (int32 i = 0; i < 4; i++) { FDynamicMeshVertex q; q.Position = FVector3f(c[i]); q.TextureCoordinate[0] = FVector2f(U + u[i] * .25f, V + v[i] * .25f); q.TextureCoordinate[1] = FVector2f(I, 1); q.SetTangents(FVector3f(1, 0, 0), FVector3f(0, 1, 0), FVector3f(0, 0, 1)); q.Color = K; T.V.Add(q); }
	T.I.Append({ b,b + 1,b + 2,b,b + 2,b + 3 });
}
void ADuelFx::Step(float Dt)
{
	for (int32 i = 0; i < 6; i++) if (Ls[i].T < Ls[i].L) { Ls[i].T += Dt; const float U = FMath::Clamp(Ls[i].T / Ls[i].L, 0.f, 1.f); Lights[i]->SetIntensity(Ls[i].I * FMath::Square(1 - U)); if (U >= 1) Lights[i]->SetVisibility(false); }
	const FVector Wind = FVector(.35, 1, 0).GetSafeNormal() * 95;
	for (int32 i = Parts.Num() - 1; i >= 0; i--)
	{
		FDuelPart& p = Parts[i]; p.Age += Dt; if (p.Age >= p.Life) { Parts.RemoveAtSwap(i, 1, EAllowShrinking::No); continue; } if (p.Age < 0) continue;
		if (p.Turb > 0) { const float s = p.Rot * 1.7f + p.Age * 1.9f; p.V += ((Wind + FVector(FMath::Sin(s) * 60, FMath::Cos(s * 1.3f) * 45, FMath::Sin(s * .8f) * 26 - 48)) - p.V) * FMath::Min(p.Turb * Dt, 1.f); }
		p.V.Z -= 980 * p.Grav * Dt; p.V *= FMath::Exp(-p.Drag * Dt); p.P += p.V * Dt; p.Rot += p.RotV * Dt;
		if (p.P.Z < 1.2 && p.V.Z < 0 && p.Mode != FDuelPart::Ground) { if (p.Mode == FDuelPart::Petal) { p.P.Z = 1.2; p.V = Wind * .06; p.RotV *= .2f; p.Turb = 0; p.Grav = 0; p.X = FVector(FMath::Cos(p.Rot), FMath::Sin(p.Rot), 0); p.Y = FVector(-FMath::Sin(p.Rot), FMath::Cos(p.Rot), 0); p.Str = 0; } else if (p.bWater) { if (FMath::FRand() < .16f && DG.Arena) DG.Arena->Ripple(p.P, .10f); p.V.Z *= -.28; p.V.X *= .5; p.V.Y *= .5; p.P.Z = 1.4; p.Age = FMath::Max(p.Age, p.Life * .72f); } }
	}
	for (auto It = Trails.CreateIterator(); It; ++It) { FDuelTrail& T = It.Value(); for (auto& s : T.P) s.T += Dt; T.P.RemoveAll([&](const FDuelTrail::S& s) { return s.T > T.Life; }); }
	// the tree never stops shedding: petals ride the wind across the lake
	PetAcc += Dt * 24 * PetalRate; while (PetAcc > 1) { PetAcc -= 1; FDuelPart p; p.B = EFx::Alpha; p.Mode = FDuelPart::Petal; p.Cell = 8; p.P = Focus + FVector(Rnd(-1500, 1300), Rnd(-1900, 600), Rnd(150, 900)); p.V = Wind; p.S0 = p.S1 = Rnd(2.4f, 4.4f); p.Life = Rnd(7, 13); p.Turb = 1.6f; p.Rot = Rnd(0, 6.28f); p.RotV = Rnd(-4, 4); p.Fade = .15f; p.In = .6f; const float s = Rnd(.55f, 1.f); p.C0 = p.C1 = FMath::Lerp(FLinearColor(.78f, .58f, .70f), FLinearColor(.75f, .03f, .035f), PetalPhase) * s; p.I = .42f; p.Str = 1; Add(p); }
	MistAcc += Dt * 1.6f; while (MistAcc > 1) { MistAcc -= 1; FDuelPart p; p.B = EFx::Alpha; p.Cell = 4 + FMath::RandBool(); const float a = Rnd(0, 6.28f), r = Rnd(500, 2600); p.P = Focus + FVector(FMath::Cos(a) * r, FMath::Sin(a) * r, Rnd(25, 90)); p.V = Wind * Rnd(.25f, .6f); p.S0 = Rnd(260, 420); p.S1 = p.S0 * 1.5f; p.Asp = 2.6f; p.Life = Rnd(9, 15); p.In = 3.5f; p.Fade = 1.2f; p.C0 = p.C1 = FMath::Lerp(FLinearColor(.30f, .42f, .66f), FLinearColor(.42f, .06f, .05f), PetalPhase); p.C0.A = p.C1.A = .10f; p.I = .22f; Add(p); }
	NumLive = Parts.Num();
}
void ADuelFx::Build(const FVector& Cam, const FRotator& Rot)
{
	for (auto& b : Mesh->Batch) { b.V.Reset(); b.I.Reset(); } const FRotationMatrix RM(Rot); const FVector F = RM.GetScaledAxis(EAxis::X), R = RM.GetScaledAxis(EAxis::Y), U = RM.GetScaledAxis(EAxis::Z);
	TArray<TPair<float, int32>> Ord; for (int32 i = 0; i < Parts.Num(); i++) if (Parts[i].Age >= 0) Ord.Add({ Parts[i].B == EFx::Alpha ? -(float)((Parts[i].P - Cam) | F) : 0.f,i }); Ord.StableSort([](const TPair<float, int32>& a, const TPair<float, int32>& b) { return a.Key < b.Key; });
	for (const auto& o : Ord)
	{
		const FDuelPart& p = Parts[o.Value]; const float T = p.Age / p.Life; float A = FMath::Pow(1 - T, p.Fade); if (p.In > 0) A *= Sst(p.Age / p.In); const FLinearColor C = FMath::Lerp(p.C0, p.C1, T); A *= C.A; const float S = FMath::Lerp(p.S0, p.S1, 1 - FMath::Square(1 - T)); if (S <= 0) continue; const FVector D = (p.P - Cam); const float Dp = D | F; if (Dp < 8) continue; if (p.Mode != FDuelPart::Ground) A *= Sst(25.f, 40.f + FMath::Min(S, 130.f), Dp); if (A < .004f) continue;
		switch (p.Mode)
		{
		case FDuelPart::Bill: { const float c = FMath::Cos(p.Rot), s = FMath::Sin(p.Rot); Quad(p.B, p.P, (R * c + U * s) * S * p.Asp, (U * c - R * s) * S, p.Cell, C, A, p.I); break; }
		case FDuelPart::Streak: { const float Sp = p.V.Size(); if (Sp < 1) break; const FVector X = p.V / Sp; const FVector Y = (X ^ D.GetSafeNormal()).GetSafeNormal(); Quad(p.B, p.P, X * FMath::Max(S, Sp * p.Str), Y * S, p.Cell, C, A, p.I); break; }
		case FDuelPart::Ground: { const float c = FMath::Cos(p.Rot), s = FMath::Sin(p.Rot); Quad(p.B, p.P, FVector(c, s, 0) * S, FVector(-s, c, 0) * S * p.Asp, p.Cell, C, A, p.I); break; }
		case FDuelPart::Up: { const FVector X = FVector(R.X, R.Y, 0).GetSafeNormal(); Quad(p.B, p.P + FVector(0, 0, S), X * S * p.Asp, FVector(0, 0, S), p.Cell, C, A, p.I); break; }
		case FDuelPart::Flare: Quad(p.B, p.P, R * S * p.Asp, U * S, p.Cell, C, A, p.I); break;
		case FDuelPart::Petal: { FVector X = p.X, Y = p.Y; if (p.Str > 0) { const FQuat q(FVector(.4, .5, .76).GetSafeNormal(), p.Rot); const FQuat q2(FVector::ForwardVector, p.Rot * .73f + p.S0); X = (q * q2).RotateVector(FVector::ForwardVector); Y = (q * q2).RotateVector(FVector::RightVector); } Quad(p.B, p.P, X * S * .72, Y * S, p.Cell, C, A, p.I); break; }
		case FDuelPart::Plane: Quad(p.B, p.P, p.X * S * p.Asp, p.Y * S, p.Cell, C, A, p.I); break;
		}
	}
	for (auto& KV : Trails)
	{
		FDuelTrail& T = KV.Value; if (T.P.Num() < 2) continue; T.P.StableSort([](const FDuelTrail::S& a, const FDuelTrail::S& b) { return a.T < b.T; }); FDuelFxBatch& B = Mesh->Batch[(int32)(T.bAdd ? EFx::Trail : EFx::Trail)]; const FColor K(FMath::Min(T.C.R, 1.f) * 255, FMath::Min(T.C.G, 1.f) * 255, FMath::Min(T.C.B, 1.f) * 255, T.A * 255);
		for (int32 i = 0; i < T.P.Num(); i++)
		{
			const uint32 b = B.V.Num(); const float u = FMath::Clamp(T.P[i].T / T.Life, 0.f, 1.f); for (int32 k = 0; k < 3; k++) { FDynamicMeshVertex q; const float v = k * .5f; q.Position = FVector3f(FMath::Lerp(T.P[i].A, T.P[i].B, (double)v)); q.TextureCoordinate[0] = FVector2f(u, v); q.TextureCoordinate[1] = FVector2f(T.I, 1); q.SetTangents(FVector3f(1, 0, 0), FVector3f(0, 1, 0), FVector3f(0, 0, 1)); q.Color = K; B.V.Add(q); }
			if (i + 1 < T.P.Num() && T.P[i + 1].T - T.P[i].T < .06f) for (uint32 k = 0; k < 2; k++) B.I.Append({ b + k,b + k + 1,b + k + 3,b + k + 1,b + k + 4,b + k + 3 });
		}
	}
	Mesh->MarkRenderDynamicDataDirty();
}
// ------------------------------------------------------------------ recipes
#define PT FDuelPart p
static FVector Cone(const FVector& D, float Deg) { return FMath::VRandCone(D.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector), FMath::DegreesToRadians(Deg)); }
void ADuelFx::Deflect(const FVector& P, const FVector& N, float S, bool bBoss)
{
	const FLinearColor Hot(1.f, .86f, .55f), Org(1.f, .42f, .09f), Red(1.f, .13f, .03f);
	{ PT; p.B = EFx::Front; p.P = P; p.Cell = 0; p.S0 = 62 * S; p.S1 = 20 * S; p.Life = .10f; p.C0 = Hot; p.C1 = Org; p.I = 34; p.Fade = 1.2f; Add(p); }                                       // blinding core
	{ PT; p.B = EFx::Front; p.P = P; p.Cell = 1; p.S0 = 70 * S; p.S1 = 175 * S; p.Life = .15f; p.C0 = Hot; p.C1 = Org; p.I = 15; p.Rot = Rnd(0, 6.28f); p.Fade = 1.6f; Add(p); p.S1 = 120 * S; p.Life = .22f; p.Rot = Rnd(0, 6.28f); p.C0 = Org; p.C1 = Red; p.I = 7; Add(p); }
	{ PT; p.B = EFx::Front; p.P = P; p.Cell = 0; p.S0 = 190 * S; p.S1 = 240 * S; p.Life = .24f; p.C0 = Org; p.C1 = Red; p.I = .85f; p.Fade = 1.5f; Add(p); }                                        // haze
	{ PT; p.B = EFx::Front; p.P = P; p.Cell = 3; p.S0 = 20 * S; p.S1 = 118 * S; p.Life = .17f; p.C0 = Hot; p.C1 = Org; p.I = 1.05f; p.Fade = 1.9f; Add(p); p.P += FVector(0, 0, 9 * S); p.S1 = 165 * S; p.Life = .24f; p.I = .30f; Add(p); }   // ring and its ghost
	{ PT; p.B = EFx::Front; p.P = P; p.Cell = 11; p.Mode = FDuelPart::Flare; p.S0 = 26 * S; p.S1 = 9 * S; p.Asp = 34; p.Life = .20f; p.C0 = FLinearColor(1.f, .30f, .08f); p.C1 = Red; p.I = 6.5f; p.Fade = 1.3f; Add(p); }                   // anamorphic streak
	const int32 Nk = FMath::RoundToInt(46 * S * SparkAmt); for (int32 i = 0; i < Nk; i++) { PT; p.Mode = FDuelPart::Streak; p.Cell = 2; p.P = P; const bool Fast = i % 3 == 0; p.V = (Cone(N, Fast ? 78 : 115) + FVector(0, 0, .30)) * Rnd(260, Fast ? 1250 : 720) * FMath::Sqrt(S); p.S0 = Rnd(.7f, 1.5f); p.S1 = .25f; p.Str = Rnd(.012f, .022f); p.Life = Rnd(.18f, .62f); p.Drag = Rnd(1.6f, 3.6f); p.Grav = Rnd(.7f, 1.2f); p.C0 = FLinearColor(1.f, .80f, .42f); p.C1 = FLinearColor(1.f, .18f, .02f); p.I = Rnd(9, 26); p.Fade = .8f; p.Age = -Rnd(0, .02f); p.bWater = true; Add(p); }
	for (int32 i = 0; i < 9 * S; i++) { PT; p.P = P; p.Cell = 9; p.V = Cone(N, 120) * Rnd(60, 260); p.S0 = Rnd(1.6f, 3.4f); p.S1 = .3f; p.Life = Rnd(.4f, 1.1f); p.Drag = 2.2f; p.Grav = .22f; p.C0 = FLinearColor(1, .6f, .2f); p.C1 = Red; p.I = 9; Add(p); }
	for (int32 i = 0; i < 2; i++) { PT; p.B = EFx::Alpha; p.Cell = 4 + i; p.P = P; p.V = N * Rnd(20, 70) + FVector(0, 0, 30); p.S0 = 14 * S; p.S1 = 62 * S; p.Life = .55f; p.Drag = 2; p.C0 = p.C1 = FLinearColor(.55f, .42f, .34f, .17f); p.I = .6f; p.Rot = Rnd(0, 6); p.RotV = Rnd(-1, 1); Add(p); }
	Light(P + N * 18, FLinearColor(1.f, .50f, .18f), 46 * S, 950 * S, .20f); if (DG.Arena) DG.Arena->Ripple(P, .22f * S);
}
void ADuelFx::Block(const FVector& P, const FVector& N, bool bSaya)
{
	const FLinearColor C(1.f, .62f, .28f); { PT; p.B = EFx::Front; p.P = P; p.Cell = 1; p.S0 = 24; p.S1 = 58; p.Life = .11f; p.C0 = C; p.C1 = C; p.I = 6; p.Rot = Rnd(0, 6); Add(p); p.Cell = 0; p.S0 = 30; p.S1 = 12; p.I = 6; p.Life = .08f; Add(p); }
	for (int32 i = 0; i < 15 * SparkAmt; i++) { PT; p.Mode = FDuelPart::Streak; p.Cell = 2; p.P = P; p.V = (Cone(N, 95) + FVector(0, 0, .2)) * Rnd(160, 560); p.S0 = Rnd(.6f, 1.1f); p.S1 = .2f; p.Str = .014f; p.Life = Rnd(.12f, .34f); p.Drag = 3; p.Grav = 1; p.C0 = C; p.C1 = FLinearColor(1, .16f, .02f); p.I = Rnd(5, 12); p.bWater = true; Add(p); }
	for (int32 i = 0; i < (bSaya ? 8 : 4); i++) { PT; p.B = EFx::Alpha; p.Cell = bSaya ? 12 : 5; p.P = P; p.V = Cone(N, 90) * Rnd(60, 260); p.S0 = bSaya ? Rnd(1, 2.6f) : 10; p.S1 = bSaya ? 1 : 34; p.Life = Rnd(.3f, .6f); p.Drag = 2; p.Grav = bSaya ? 1.1f : 0; p.C0 = p.C1 = bSaya ? FLinearColor(.02f, .02f, .03f, 1.f) : FLinearColor(.5f, .5f, .55f, .14f); p.I = .6f; p.Rot = Rnd(0, 6); p.RotV = Rnd(-9, 9); Add(p); }
	Light(P + N * 15, FLinearColor(1.f, .5f, .2f), 9, 480, .12f);
}
void ADuelFx::Blood(const FVector& P, const FVector& D, float S)
{
	const FLinearColor B(.33f, .006f, .008f, .95f), B2(.12f, .002f, .003f, .9f); for (int32 i = 0; i < 26 * S; i++) { PT; p.B = EFx::Alpha; p.Mode = FDuelPart::Streak; p.Cell = i % 3 ? 6 : 2; p.P = P; p.V = (Cone(D, 34) + FVector(0, 0, .28)) * Rnd(130, 780) * FMath::Sqrt(S); p.S0 = Rnd(1.1f, 3.4f); p.S1 = .6f; p.Str = .015f; p.Life = Rnd(.25f, .75f); p.Drag = 1.8f; p.Grav = 1.25f; p.C0 = B; p.C1 = B2; p.I = .8f; p.Fade = .35f; p.bWater = true; Add(p); }
	for (int32 i = 0; i < 3 + 2 * S; i++) { PT; p.B = EFx::Alpha; p.Cell = 13 + i % 2; p.P = P + D * 8; p.V = D * Rnd(60, 260); p.S0 = 9 * S; p.S1 = Rnd(30, 52) * S; p.Life = Rnd(.16f, .30f); p.Drag = 5; p.C0 = B; p.C1 = B2; p.I = .75f; p.Rot = Rnd(0, 6); p.Fade = .8f; Add(p); } { PT; p.B = EFx::Alpha; p.Cell = 5; p.P = P; p.V = D * 90; p.S0 = 14 * S; p.S1 = 70 * S; p.Life = .5f; p.Drag = 3; p.C0 = p.C1 = FLinearColor(.25f, .01f, .012f, .32f); p.I = .6f; Add(p); }
	{ PT; p.B = EFx::Front; p.P = P; p.Cell = 1; p.S0 = 14; p.S1 = 44 * S; p.Life = .07f; p.C0 = p.C1 = FLinearColor(1, .82f, .7f); p.I = 4; p.Rot = Rnd(0, 6); Add(p); }
}
void ADuelFx::PostureBreak(const FVector& P)
{
	Deflect(P, FVector::UpVector, 1.55f); for (int32 i = 0; i < 46; i++) { PT; p.B = i % 2 ? EFx::Front : EFx::Add; p.Cell = 12; p.P = P; p.V = FMath::VRand() * Rnd(200, 980); p.S0 = Rnd(1.5f, 6); p.S1 = .5f; p.Life = Rnd(.4f, 1.0f); p.Drag = 2.4f; p.Grav = .5f; p.C0 = FLinearColor(1, .62f, .18f); p.C1 = FLinearColor(1, .12f, .02f); p.I = Rnd(3, 9); p.Rot = Rnd(0, 6); p.RotV = Rnd(-14, 14); Add(p); }
	{ PT; p.B = EFx::Front; p.P = P; p.Cell = 15; p.S0 = 30; p.S1 = 330; p.Life = .36f; p.C0 = FLinearColor(1, .55f, .15f); p.C1 = FLinearColor(1, .08f, .02f); p.I = .75f; p.Fade = 2.2f; Add(p); }
}
void ADuelFx::Splash(const FVector& P, float S)
{
	const FLinearColor W = FMath::Lerp(FLinearColor(.50f, .62f, .85f), FLinearColor(.80f, .22f, .18f), PetalPhase); { PT; p.B = EFx::Alpha; p.Mode = FDuelPart::Up; p.Cell = 7; p.P = FVector(P.X, P.Y, 0); p.S0 = 14 * S; p.S1 = 52 * S; p.Asp = 1.25f; p.Life = .42f; p.C0 = p.C1 = FLinearColor(W.R, W.G, W.B, .55f); p.I = .55f; p.Fade = 1.2f; Add(p); }
	for (int32 i = 0; i < 20 * S; i++) { PT; p.B = EFx::Alpha; p.Mode = FDuelPart::Streak; p.Cell = 6; const float a = Rnd(0, 6.28f); p.P = FVector(P.X, P.Y, 2) + FVector(FMath::Cos(a), FMath::Sin(a), 0) * Rnd(2, 16) * S; p.V = FVector(FMath::Cos(a), FMath::Sin(a), 0) * Rnd(30, 190) * S + FVector(0, 0, Rnd(110, 400) * FMath::Sqrt(S)); p.S0 = Rnd(.6f, 1.8f); p.S1 = .4f; p.Str = .012f; p.Life = Rnd(.35f, .85f); p.Grav = 1.1f; p.Drag = .7f; p.C0 = p.C1 = FLinearColor(W.R, W.G, W.B, .85f); p.I = Rnd(.5f, 1.3f); p.Fade = .5f; p.bWater = true; Add(p); }
	if (DG.Arena) DG.Arena->Ripple(P, FMath::Min(.45f * S, 1.6f));
}
void ADuelFx::Step(const FVector& P, float S) { const FLinearColor W = FMath::Lerp(FLinearColor(.50f, .62f, .85f), FLinearColor(.80f, .22f, .18f), PetalPhase); for (int32 i = 0; i < 6 * S; i++) { PT; p.B = EFx::Alpha; p.Mode = FDuelPart::Streak; p.Cell = 6; p.P = FVector(P.X, P.Y, 2); p.V = FVector(Rnd(-90, 90), Rnd(-90, 90), Rnd(60, 190)) * S; p.S0 = Rnd(.4f, 1.f); p.S1 = .3f; p.Str = .012f; p.Life = Rnd(.2f, .45f); p.Grav = 1.1f; p.C0 = p.C1 = FLinearColor(W.R, W.G, W.B, .7f); p.I = .7f; Add(p); } if (DG.Arena) DG.Arena->Ripple(P, .26f * S); }
void ADuelFx::Slam(const FVector& P, float S, bool bRed)
{
	Splash(P, 2.0f * S); for (int32 i = 0; i < 7; i++) { const float a = i * 6.283f / 7 + Rnd(-.4f, .4f); PT; p.B = EFx::Alpha; p.Mode = FDuelPart::Up; p.Cell = 7; p.P = FVector(P.X, P.Y, 0) + FVector(FMath::Cos(a), FMath::Sin(a), 0) * 60 * S; p.V = FVector(FMath::Cos(a), FMath::Sin(a), 0) * 260 * S; p.Drag = 3; p.S0 = 10 * S; p.S1 = Rnd(24, 58) * S; p.Asp = Rnd(1.1f, 1.7f); p.Life = Rnd(.28f, .5f); p.In = .04f; p.Fade = 1.5f; p.C0 = p.C1 = bRed ? FLinearColor(.8f, .25f, .2f, .30f) : FLinearColor(.5f, .62f, .85f, .30f); p.I = .5f; Add(p); }
	for (int32 i = 0; i < 6; i++) { PT; p.B = EFx::Alpha; p.Cell = 4 + i % 2; p.P = FVector(P.X, P.Y, 20) + FVector(Rnd(-60, 60), Rnd(-60, 60), 0) * S; p.V = FVector(Rnd(-160, 160), Rnd(-160, 160), Rnd(20, 90)); p.Drag = 2; p.S0 = 40 * S; p.S1 = 170 * S; p.Life = Rnd(.7f, 1.2f); p.C0 = p.C1 = bRed ? FLinearColor(.5f, .10f, .08f, .22f) : FLinearColor(.45f, .55f, .75f, .20f); p.I = .4f; p.Rot = Rnd(0, 6); Add(p); }
	{ PT; p.Mode = FDuelPart::Ground; p.Cell = 3; p.P = FVector(P.X, P.Y, 4); p.S0 = 40 * S; p.S1 = 420 * S; p.Life = .5f; p.C0 = bRed ? FLinearColor(1, .22f, .1f) : FLinearColor(.6f, .8f, 1.f); p.C1 = p.C0; p.I = .55f; p.Fade = 1.7f; Add(p); } Light(P + FVector(0, 0, 60), bRed ? FLinearColor(1, .2f, .1f) : FLinearColor(.5f, .7f, 1.f), 10 * S, 900, .3f);
}
void ADuelFx::Glint(const FVector& P, float S, FLinearColor C) { PT; p.B = EFx::Front; p.P = P; p.Cell = 1; p.S0 = 8 * S; p.S1 = 60 * S; p.Life = .34f; p.In = .05f; p.C0 = p.C1 = C; p.I = 14; p.Rot = .4f; p.RotV = 1.5f; Add(p); p.Cell = 11; p.Mode = FDuelPart::Flare; p.S0 = 12 * S; p.S1 = 5 * S; p.Asp = 22; p.I = 7; Add(p); p.Mode = FDuelPart::Bill; p.Asp = 1; p.Cell = 0; p.S0 = 40 * S; p.S1 = 60 * S; p.I = 1.6f; Add(p); Light(P, C, 12, 600, .3f); }
void ADuelFx::Gather(const FVector& P, float S, FLinearColor C) { for (int32 i = 0; i < 5; i++) { const FVector D = FMath::VRand(); PT; p.Mode = FDuelPart::Streak; p.Cell = 2; const float L = Rnd(.25f, .5f), R = Rnd(90, 230) * S; p.P = P + D * R; p.V = -D * R / L; p.S0 = .4f; p.S1 = 1.8f; p.Str = .03f; p.Life = L; p.In = .1f; p.Fade = .3f; p.C0 = p.C1 = C; p.I = 7; Add(p); } }
void ADuelFx::Burst(const FVector& P, FLinearColor C)
{
	{ PT; p.B = EFx::Front; p.P = P; p.Cell = 0; p.S0 = 220; p.S1 = 520; p.Life = .5f; p.C0 = FLinearColor(1, .8f, .7f); p.C1 = C; p.I = 16; p.Fade = 2; Add(p); p.Cell = 15; p.S0 = 60; p.S1 = 1500; p.Life = .9f; p.I = 3; Add(p); p.Cell = 11; p.Mode = FDuelPart::Flare; p.S0 = 90; p.S1 = 20; p.Asp = 40; p.Life = .7f; p.I = 9; Add(p); }
	for (int32 i = 0; i < 130; i++) { PT; p.Mode = FDuelPart::Streak; p.Cell = 2; p.P = P; p.V = FMath::VRand() * Rnd(300, 2200); p.V.Z = FMath::Abs(p.V.Z) * .7; p.S0 = Rnd(1, 2.6f); p.S1 = .3f; p.Str = .02f; p.Life = Rnd(.5f, 1.5f); p.Drag = 1.6f; p.Grav = .4f; p.C0 = FLinearColor(1, .5f, .35f); p.C1 = C; p.I = Rnd(8, 20); Add(p); } Slam(FVector(P.X, P.Y, 0), 2.2f, true); Light(P, C, 60, 3000, 1.f);
}
void ADuelFx::Resurrect(const FVector& P)
{
	const FLinearColor C(1.f, .20f, .22f), W(1.f, .72f, .74f); for (int32 k = 0; k < 3; k++) { PT; p.B = EFx::Front; p.Cell = 0; p.Mode = FDuelPart::Up; p.P = P + FVector(0, 0, -220); p.S0 = 900; p.S1 = 1000; p.Asp = k == 0 ? .035f : k == 1 ? .10f : .24f; p.Life = 1.7f; p.In = .12f; p.C0 = k ? C : W; p.C1 = C; p.I = k == 0 ? 9 : k == 1 ? 2.4f : .8f; p.Fade = 1.3f; Add(p); }
	for (int32 i = 0; i < 70; i++) { PT; p.B = EFx::Front; p.Cell = 8; p.Mode = FDuelPart::Petal; p.Str = 1; p.P = P + FVector(Rnd(-60, 60), Rnd(-60, 60), Rnd(-60, 60)); p.V = FVector(Rnd(-260, 260), Rnd(-260, 260), Rnd(60, 520)); p.Drag = 1.4f; p.Grav = .12f; p.S0 = Rnd(3, 6); p.S1 = 2; p.Life = Rnd(1.f, 2.4f); p.Rot = Rnd(0, 6); p.RotV = Rnd(-6, 6); p.C0 = FLinearColor(1, .62f, .70f); p.C1 = C; p.I = 1.7f; Add(p); } { PT; p.B = EFx::Front; p.P = P; p.Cell = 3; p.S0 = 40; p.S1 = 420; p.Life = .7f; p.C0 = W; p.C1 = C; p.I = 2.5f; Add(p); } Light(P, C, 40, 1400, 1.4f); Splash(P, 1.6f);
}
void ADuelFx::Sink(const FVector& P) { for (int32 k = 0; k < 4; k++) if (DG.Arena) DG.Arena->Ripple(P + FVector(Rnd(-30, 30), Rnd(-30, 30), 0), .5f); for (int32 i = 0; i < 14; i++) { PT; p.B = EFx::Alpha; p.Cell = 4 + i % 2; p.P = P + FVector(Rnd(-45, 45), Rnd(-45, 45), Rnd(5, 150)); p.V = FVector(Rnd(-30, 30), Rnd(-30, 30), Rnd(-60, 10)); p.S0 = 30; p.S1 = 95; p.Life = Rnd(.7f, 1.4f); p.In = .15f; p.C0 = p.C1 = FLinearColor(.16f, .24f, .42f, .45f); p.I = .35f; p.Rot = Rnd(0, 6); Add(p); } }
void ADuelFx::Erupt(const FVector& P) { Slam(P, 1.35f, PetalPhase > .5f); for (int32 i = 0; i < 60; i++) { PT; p.B = EFx::Alpha; p.Mode = FDuelPart::Streak; p.Cell = 6; p.P = FVector(P.X + Rnd(-40, 40), P.Y + Rnd(-40, 40), 5); p.V = FVector(Rnd(-190, 190), Rnd(-190, 190), Rnd(400, 1050)); p.S0 = Rnd(1.2f, 3.6f); p.S1 = .6f; p.Str = .02f; p.Life = Rnd(.6f, 1.4f); p.Grav = 1.2f; p.C0 = p.C1 = FMath::Lerp(FLinearColor(.55f, .68f, .95f, .9f), FLinearColor(.8f, .2f, .16f, .9f), PetalPhase); p.I = Rnd(.7f, 1.7f); p.Fade = .5f; p.bWater = true; Add(p); } }
void ADuelFx::Dodge(const FVector& P, const FVector& D) { Step(P, 1.7f); for (int32 i = 0; i < 4; i++) { PT; p.B = EFx::Alpha; p.Mode = FDuelPart::Up; p.Cell = 7; p.P = FVector(P.X, P.Y, 0) + D * i * 22; p.V = -D * 120; p.Drag = 3; p.S0 = 6; p.S1 = 22 - i * 3; p.Life = .32f; p.Age = -i * .025f; p.C0 = p.C1 = FLinearColor(.5f, .62f, .85f, .5f); p.I = .5f; Add(p); } }
void ADuelFx::Embers(const FVector& P, float R, int32 N, FLinearColor C) { for (int32 i = 0; i < N; i++) { PT; p.Cell = 9; p.P = P + FVector(Rnd(-R, R), Rnd(-R, R), Rnd(0, R * .6f)); p.V = FVector(Rnd(-30, 30), Rnd(20, 90), Rnd(30, 130)); p.S0 = Rnd(1.5f, 3.6f); p.S1 = .4f; p.Life = Rnd(1.2f, 3); p.In = .3f; p.Turb = .4f; p.Rot = Rnd(0, 6); p.Grav = -.10f; p.C0 = C; p.C1 = C * .4f; p.I = Rnd(5, 14); Add(p); } }
void ADuelFx::Cut(const FVector& P, const FVector& X, float L) { PT; p.B = EFx::Front; p.Mode = FDuelPart::Plane; p.Cell = 11; p.P = P; p.X = X.GetSafeNormal(); p.Y = (X ^ FVector(.2, .9, .1)).GetSafeNormal(); p.S0 = 9; p.S1 = 2; p.Asp = L / 9; p.Life = .5f; p.C0 = FLinearColor::White; p.C1 = FLinearColor(1, .6f, .4f); p.I = 26; p.Fade = 1.6f; Add(p); }
void ADuelFx::Petals(const FVector& P, int32 N, float Sp) { for (int32 i = 0; i < N; i++) { PT; p.B = EFx::Alpha; p.Mode = FDuelPart::Petal; p.Cell = 8; p.Str = 1; p.P = P + FMath::VRand() * Rnd(5, 40); p.V = FMath::VRand() * Rnd(.2f, 1.f) * Sp; p.S0 = p.S1 = Rnd(2.6f, 4.6f); p.Life = Rnd(1.6f, 4.f); p.Turb = 1.1f; p.Drag = 1; p.Rot = Rnd(0, 6); p.RotV = Rnd(-7, 7); p.Fade = .3f; p.C0 = p.C1 = FMath::Lerp(FLinearColor(.85f, .62f, .74f), FLinearColor(.8f, .03f, .035f), PetalPhase); p.I = .5f; Add(p); } }
void ADuelFx::Heal(const FVector& P) { for (int32 i = 0; i < 26; i++) { PT; p.Cell = 9; const float a = Rnd(0, 6.28f); p.P = P + FVector(FMath::Cos(a) * 38, FMath::Sin(a) * 38, Rnd(-70, 30)); p.V = FVector(-FMath::Sin(a) * 60, FMath::Cos(a) * 60, Rnd(60, 170)); p.S0 = Rnd(2, 4.5f); p.S1 = .4f; p.Life = Rnd(.6f, 1.3f); p.C0 = FLinearColor(.45f, 1.f, .62f); p.C1 = FLinearColor(.1f, .6f, .4f); p.I = 5; p.Age = -Rnd(0, .3f); Add(p); } Light(P, FLinearColor(.4f, 1.f, .6f), 7, 420, .9f); }
void ADuelFx::WaveTick(const FVector& P, const FVector& F, float Roll, float Dt, bool bRed)
{
	const FVector R = FVector(-F.Y, F.X, 0); const float a = FMath::DegreesToRadians(Roll); const FVector X = R * FMath::Cos(a) + FVector::UpVector * FMath::Sin(a), Y = F; const FLinearColor C = bRed ? FLinearColor(1, .10f, .05f) : FLinearColor(.45f, .72f, 1.f);
	for (int32 k = 0; k < 3; k++) { PT; p.B = EFx::Add; p.Mode = FDuelPart::Plane; p.Cell = 10; p.P = P - F * k * 7; p.X = Y * -1; p.Y = X; p.S0 = 105 - k * 8; p.S1 = p.S0 * 1.02f; p.Life = .05f + .05f * k; p.C0 = k ? C : FLinearColor(.9f, .95f, 1.f); p.C1 = C; p.I = k ? 3.2f : 8.f; Add(p); }
	if (FMath::FRand() < Dt * 60) { PT; p.Mode = FDuelPart::Streak; p.Cell = 2; p.P = P + X * Rnd(-95, 95); p.V = -F * Rnd(60, 300) + FMath::VRand() * 80; p.S0 = 1.4f; p.S1 = .2f; p.Str = .04f; p.Life = Rnd(.2f, .5f); p.C0 = p.C1 = C; p.I = 8; Add(p); }
}
void ADuelFx::Dust(const FVector& P, float S) { for (int32 i = 0; i < 12; i++) { PT; p.B = EFx::Alpha; p.Cell = 4 + i % 2; p.P = P + FVector(Rnd(-90, 90), Rnd(-90, 90), Rnd(0, 60)) * S; p.V = FVector(Rnd(-120, 120), Rnd(-120, 120), Rnd(20, 120)); p.Drag = 1.4f; p.S0 = 40 * S; p.S1 = 190 * S; p.Life = Rnd(1.2f, 2.6f); p.C0 = p.C1 = FLinearColor(.35f, .40f, .52f, .26f); p.I = .35f; p.Rot = Rnd(0, 6); p.RotV = Rnd(-.4f, .4f); Add(p); } }
void ADuelFx::EchoHit(const FVector& P) { const FLinearColor C(1.f, .10f, .08f); { PT; p.B = EFx::Front; p.P = P; p.Cell = 3; p.S0 = 20; p.S1 = 190; p.Life = .32f; p.C0 = p.C1 = C; p.I = 3; Add(p); p.Cell = 1; p.S0 = 40; p.S1 = 120; p.Life = .16f; p.I = 9; Add(p); } for (int32 i = 0; i < 26; i++) { PT; p.Mode = FDuelPart::Streak; p.Cell = 2; p.P = P; p.V = FMath::VRand() * Rnd(150, 700); p.S0 = 1.3f; p.S1 = .2f; p.Str = .018f; p.Life = Rnd(.2f, .6f); p.Drag = 3; p.C0 = FLinearColor(1, .5f, .45f); p.C1 = C; p.I = 12; Add(p); } Light(P, C, 22, 700, .2f); }
void ADuelFx::Smoke(const FVector& P, float S, FLinearColor C) { PT; p.B = EFx::Alpha; p.Cell = 4 + FMath::RandBool(); p.P = P; p.V = FVector(Rnd(-14, 14), Rnd(-14, 14), Rnd(20, 60)); p.S0 = 10 * S; p.S1 = 44 * S; p.Life = Rnd(.7f, 1.5f); p.In = .1f; p.C0 = p.C1 = C; p.I = .4f; p.Rot = Rnd(0, 6); p.RotV = Rnd(-.8f, .8f); Add(p); }
