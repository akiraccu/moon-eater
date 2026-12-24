#include "DuelArena.h"
#include "DuelGame.h"
#include "DuelFx.h"
#include "DuelAudio.h"
#include "DuelBoss.h"
#include "DuelCamera.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SceneView.h"
using namespace Duel;
const FVector ADuelArena::BossTorii(1750, 0, 0); const FVector ADuelArena::MoonDir = FVector(1, -.10, .235).GetSafeNormal();
ADuelArena::ADuelArena()
{
	PrimaryActorTick.bCanEverTick = false; RootComponent = CreateDefaultSubobject<USceneComponent>("Root"); RootComponent->SetMobility(EComponentMobility::Movable);
	Moon = CreateDefaultSubobject<UDirectionalLightComponent>("Moon"); Fill = CreateDefaultSubobject<UDirectionalLightComponent>("Fill"); Sky = CreateDefaultSubobject<USkyLightComponent>("Sky"); Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>("Fog"); PP = CreateDefaultSubobject<UPostProcessComponent>("PP"); Cap = CreateDefaultSubobject<USceneCaptureComponent2D>("Cap");
	Key = CreateDefaultSubobject<UPointLightComponent>("Key"); RimB = CreateDefaultSubobject<UPointLightComponent>("RimB"); RimP = CreateDefaultSubobject<UPointLightComponent>("RimP"); for (UPointLightComponent* L : TArray<UPointLightComponent*>{ Key,RimB,RimP }) { L->SetIntensityUnits(ELightUnits::Unitless); L->bUseInverseSquaredFalloff = false; L->LightFalloffExponent = 1.6f; L->SetCastShadows(false); L->LightingChannels.bChannel0 = false; L->LightingChannels.bChannel1 = true; L->SpecularScale = .8f; L->SourceRadius = 30; }
	for (USceneComponent* C : TArray<USceneComponent*>{ Moon,Fill,Sky,Fog,PP,Cap,Key,RimB,RimP }) { C->SetupAttachment(RootComponent); C->SetMobility(EComponentMobility::Movable); }
}
UStaticMeshComponent* ADuelArena::Put(const TCHAR* N, const FVector& P, const FRotator& R, float S, bool bShadow)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Asset<UStaticMesh>(*FString::Printf(TEXT("/Game/Duel/Props/%s.%s"), N, N))); C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(bShadow); C->RegisterComponent(); C->SetWorldTransform(FTransform(R, P, FVector(S))); Card(C); return C;
}
UInstancedStaticMeshComponent* ADuelArena::Many(const TCHAR* N) { UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Asset<UStaticMesh>(*FString::Printf(TEXT("/Game/Duel/Props/%s.%s"), N, N))); C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->RegisterComponent(); Card(C); return C; }
void ADuelArena::Card(UStaticMeshComponent* C)
{   // foliage shares one dynamic material per surface so the whole lake can turn red together
	for (int32 i = 0; i < C->GetNumMaterials(); i++) { UMaterialInterface* M = C->GetMaterial(i); if (!M || !M->GetBaseMaterial() || M->GetBaseMaterial()->GetName() != TEXT("M_Card")) continue; auto* D = CardM.Find(M); if (!D) D = &CardM.Add(M, UMaterialInstanceDynamic::Create(M, this)); C->SetMaterial(i, *D); }
}
void ADuelArena::Setup()
{
	FMath::RandInit(77); FRandomStream R(20);
	Moon->SetIntensity(5.2f); Moon->SetLightColor(FLinearColor(.62f, .76f, 1.f)); Moon->SetWorldRotation((-MoonDir + FVector(0, 0, -.30)).Rotation()); Moon->SetCastShadows(true); Moon->DynamicShadowDistanceMovableLight = 6000; Moon->LightSourceAngle = 1.2f; Moon->SpecularScale = 1.f; Moon->MarkRenderStateDirty();
	Fill->SetIntensity(1.15f); Fill->SetLightColor(FLinearColor(.50f, .62f, .95f)); Fill->SetWorldRotation(FRotator(-34, 28, 0)); Fill->SetCastShadows(false); Fill->SpecularScale = .35f; Fill->ForwardShadingPriority = -1; Fill->MarkRenderStateDirty();
	Fog->SetFogDensity(.010f); Fog->SetFogHeightFalloff(.10f); Fog->SetStartDistance(900); Fog->SetFogMaxOpacity(.96f); Fog->SetWorldLocation(FVector(0, 0, 0)); Fog->SetDirectionalInscatteringExponent(12); Fog->SetDirectionalInscatteringStartDistance(1200);
	// sky
	UStaticMeshComponent* S = NewObject<UStaticMeshComponent>(this); S->SetMobility(EComponentMobility::Movable); S->SetStaticMesh(Asset<UStaticMesh>(TEXT("/Engine/BasicShapes/Sphere.Sphere"))); S->SetupAttachment(RootComponent); S->SetCollisionEnabled(ECollisionEnabled::NoCollision); S->SetCastShadow(false); S->RegisterComponent(); S->SetWorldScale3D(FVector(3200)); SkyM = UMaterialInstanceDynamic::Create(Asset<UMaterialInterface>(TEXT("/Game/Duel/Mat/M_Sky.M_Sky")), this); SkyM->SetVectorParameterValue("MoonDir", FLinearColor(MoonDir)); SkyM->SetScalarParameterValue("MoonBright", .72f); SkyM->SetScalarParameterValue("CoronaBright", .55f); S->SetMaterial(0, SkyM); S->bAffectDynamicIndirectLighting = false;
	// lake
	UStaticMeshComponent* W = NewObject<UStaticMeshComponent>(this); W->SetMobility(EComponentMobility::Movable); W->SetStaticMesh(Asset<UStaticMesh>(TEXT("/Engine/BasicShapes/Plane.Plane"))); W->SetupAttachment(RootComponent); W->SetCollisionEnabled(ECollisionEnabled::NoCollision); W->SetCastShadow(false); W->RegisterComponent(); W->SetWorldScale3D(FVector(1500, 1500, 1)); Water = UMaterialInstanceDynamic::Create(Asset<UMaterialInterface>(TEXT("/Game/Duel/Mat/M_Water.M_Water")), this); W->SetMaterial(0, Water); W->bHiddenInSceneCapture = true;
	Rips.Init(FVector4(0, 0, -1000, 0), 24);
	for (int32 k = 0; k < 2; k++) { UStaticMeshComponent* Mn = Put(k ? TEXT("SM_Mountain1") : TEXT("SM_Mountain0"), FVector(0, 0, -30), FRotator(0, k ? 140 : 20, 0), 1.f, false); for (int32 i = 0; i < Mn->GetNumMaterials(); i++) if (UMaterialInstanceDynamic* D = Mn->CreateDynamicMaterialInstance(i)) { MtM.Add(D); FLinearColor b(0, 0, 0), e(0, 0, 0); D->GetVectorParameterValue(FName("Base"), b); D->GetVectorParameterValue(FName("Emis"), e); MtB.Add(b); FLinearColor r(0, 0, 0); D->GetVectorParameterValue(FName("Rim"), r); MtE.Add(e); MtR.Add(r); } }
	for (int32 i = 0; i < 4; i++) Put(TEXT("SM_Torii"), FVector(-4300 + i * 760, 0, -6), FRotator(0, 90, 0), .92f + .05f * i);
	const float TS = 1.42f; TWhole = Put(TEXT("SM_Torii"), BossTorii, FRotator(0, 90, 0), TS); TLow = Put(TEXT("SM_ToriiLower"), BossTorii, FRotator(0, 90, 0), TS); TUp = Put(TEXT("SM_ToriiUpper"), BossTorii, FRotator(0, 90, 0), TS); ToriiTop = 585 * TS;
	auto Lan = [&](const TCHAR* N, const FVector& P, float Sc, float I, float Rad, float H, bool bLane) { UStaticMeshComponent* M = Put(N, P, FRotator(R.FRandRange(-4, 4), R.FRandRange(0, 360), R.FRandRange(-4, 4)), Sc, false); for (int32 i = 0; i < M->GetNumMaterials(); i++) M->CreateDynamicMaterialInstance(i); UPointLightComponent* L = NewObject<UPointLightComponent>(this); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(RootComponent); L->RegisterComponent(); L->SetIntensityUnits(ELightUnits::Unitless); L->bUseInverseSquaredFalloff = false; L->SetLightFalloffExponent(4.f); L->SetWorldLocation(P + FVector(0, 0, H)); L->SetLightColor(FLinearColor(1.f, .46f, .16f)); L->SetIntensity(I); L->SetAttenuationRadius(Rad); L->SetCastShadows(false); FLan X{ M,L,I,R.FRandRange(0,9),1,P }; (bLane ? Lane : Lans).Add(X); };
	for (int32 i = 0; i < 7; i++) for (int32 s = -1; s <= 1; s += 2) Lan(TEXT("SM_FloatLantern"), FVector(-3900 + i * 480, s * (300 + R.FRandRange(-25, 40)), -4), 1.25f, 2.6f, 620, 40, true);
	for (int32 i = 0; i < 8; i++) { const float a = (i + .5f) * 45 + R.FRandRange(-8, 8); if (FMath::Abs(FMath::FindDeltaAngleDegrees(a, 180.f)) < 20) continue; Lan(TEXT("SM_StoneLantern"), Dir(a) * R.FRandRange(1950, 2150) + FVector(0, 0, -30), 1.f, 3.4f, 1050, 190, false); }
	for (int32 i = 0; i < 26; i++) { const float a = R.FRandRange(0, 360), r = R.FRandRange(2500, 6200); const FVector P = Dir(a) * r + FVector(0, 0, -4); if (i < 8) Lan(TEXT("SM_FloatLantern"), P, 1.5f, 2.f, 500, 50, false); else Put(TEXT("SM_FloatLantern"), P, FRotator(0, a, 0), 1.5f, false); }
	const FVector TP(1150, -1980, -20); Put(TEXT("SM_Rock2"), TP + FVector(0, 0, -30), FRotator(0, 30, 0), 1.9f); Put(TEXT("SM_Cherry"), TP + FVector(0, 0, 60), FRotator(0, 200, 0), 1.55f); Put(TEXT("SM_Rock0"), TP + FVector(-260, 80, -60), FRotator(0, 90, 0), 1.1f);
	{ UPointLightComponent* L = NewObject<UPointLightComponent>(this); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(RootComponent); L->RegisterComponent(); L->SetIntensityUnits(ELightUnits::Unitless); L->bUseInverseSquaredFalloff = false; L->SetLightFalloffExponent(3); L->SetWorldLocation(TP + FVector(-420, 520, 260)); L->SetLightColor(FLinearColor(.80f, .72f, 1.f)); L->SetIntensity(3.6f); L->SetAttenuationRadius(1500); L->SetCastShadows(false); }
	const TCHAR* Rk[3] = { TEXT("SM_Rock0"),TEXT("SM_Rock1"),TEXT("SM_Rock2") }; for (int32 i = 0; i < 22; i++) { const float a = R.FRandRange(0, 360); if (FMath::Abs(FMath::FindDeltaAngleDegrees(a, 180.f)) < 16 || FMath::Abs(FMath::FindDeltaAngleDegrees(a, 0.f)) < 18) continue; Put(Rk[i % 3], Dir(a) * R.FRandRange(2350, 4600) + FVector(0, 0, R.FRandRange(-120, -30)), FRotator(R.FRandRange(-9, 9), R.FRandRange(0, 360), 0), R.FRandRange(.8f, 2.4f)); }
	UInstancedStaticMeshComponent* Rd = Many(TEXT("SM_Reeds")); UInstancedStaticMeshComponent* Li = Many(TEXT("SM_Lily"));
	for (int32 i = 0; i < 150; i++) { const float a = R.FRandRange(0, 360); if (FMath::Abs(FMath::FindDeltaAngleDegrees(a, 0.f)) < 14) continue; const float r = 2050 + 3400 * FMath::Pow(R.FRand(), 1.6f); FVector P = Dir(a) * r; if (P.X < -1500 && FMath::Abs(P.Y) < 520) P.Y = FMath::Sign(P.Y + .01) * R.FRandRange(560, 900); Rd->AddInstance(FTransform(FRotator(0, R.FRandRange(0, 360), 0), P + FVector(0, 0, -8), FVector(R.FRandRange(.8f, 1.5f))), true); }
	for (int32 i = 0; i < 190; i++) { FVector P; if (i < 90) P = FVector(R.FRandRange(-4400, -1500), (R.FRand() < .5f ? -1 : 1) * R.FRandRange(330, 620), 0); else { const float a = R.FRandRange(0, 360); if (FMath::Abs(FMath::FindDeltaAngleDegrees(a, 0.f)) < 8) continue; P = Dir(a) * (1900 + 900 * FMath::Square(R.FRand())); } Li->AddInstance(FTransform(FRotator(R.FRandRange(-8, 8), R.FRandRange(0, 360), 0), P + FVector(0, 0, -6), FVector(R.FRandRange(.55f, .95f))), true); }
	for (int32 i = 0; i < 26; i++) { const float a = R.FRandRange(0, 360), r = i < 9 ? R.FRandRange(1780, 1900) : R.FRandRange(1950, 3300); if (FMath::Abs(FMath::FindDeltaAngleDegrees(a, 180.f)) < 14) continue; const bool O = i % 4 == 0; const FRotator Q = FRotationMatrix::MakeFromX(FVector(R.FRandRange(-.28f, .28f), R.FRandRange(-.28f, .28f), -1)).Rotator(); Put(O ? TEXT("SM_Odachi") : TEXT("SM_Katana"), Dir(a) * r + FVector(0, 0, O ? 92 : 50), Q, O ? 1.15f : 1.05f); }
	// grade
	FPostProcessSettings& Z = PP->Settings; PP->bUnbound = true;
	Z.bOverride_AutoExposureMethod = true; Z.AutoExposureMethod = AEM_Manual; Z.bOverride_AutoExposureApplyPhysicalCameraExposure = true; Z.AutoExposureApplyPhysicalCameraExposure = false; Z.bOverride_AutoExposureBias = true; Z.AutoExposureBias = .80f;
	Z.bOverride_DynamicGlobalIlluminationMethod = true; Z.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::None; Z.bOverride_ReflectionMethod = true; Z.ReflectionMethod = EReflectionMethod::None;
	Z.bOverride_BloomIntensity = true; Z.BloomIntensity = .85f; Z.bOverride_BloomThreshold = true; Z.BloomThreshold = .9f; Z.bOverride_LensFlareIntensity = true; Z.LensFlareIntensity = 0; Z.bOverride_MotionBlurAmount = true; Z.MotionBlurAmount = .42f; Z.bOverride_MotionBlurMax = true; Z.MotionBlurMax = 3.5f; Z.bOverride_FilmGrainIntensity = true; Z.FilmGrainIntensity = .16f; Z.bOverride_VignetteIntensity = true; Z.VignetteIntensity = 0;
	Z.bOverride_ColorSaturation = true; Z.ColorSaturation = FVector4(.94, .94, .96, 1); Z.bOverride_ColorContrast = true; Z.ColorContrast = FVector4(1.08, 1.08, 1.08, 1); Z.bOverride_ColorGainShadows = true; Z.ColorGainShadows = FVector4(.94, .98, 1.10, 1); Z.bOverride_AmbientOcclusionIntensity = true; Z.AmbientOcclusionIntensity = .65f; Z.bOverride_AmbientOcclusionRadius = true; Z.AmbientOcclusionRadius = 70; Z.bOverride_DepthOfFieldFstop = true; Z.bOverride_DepthOfFieldFocalDistance = true; Z.DepthOfFieldFstop = 0; Z.DepthOfFieldFocalDistance = 0;
	PPM = UMaterialInstanceDynamic::Create(Asset<UMaterialInterface>(TEXT("/Game/Duel/Mat/M_PP.M_PP")), this); Z.AddBlendable(PPM, 1.f);
	// mirror pass
	RT = NewObject<UTextureRenderTarget2D>(this); RT->RenderTargetFormat = RTF_RGBA16f; RT->ClearColor = FLinearColor::Black; RT->bAutoGenerateMips = false; RT->InitAutoFormat(960, 540); RT->UpdateResourceImmediate(true); Cap->TextureTarget = RT; Cap->CaptureSource = ESceneCaptureSource::SCS_SceneColorHDRNoAlpha; Cap->bCaptureEveryFrame = true; Cap->bCaptureOnMovement = false; Cap->bAlwaysPersistRenderingState = true; Cap->bEnableClipPlane = true; Cap->ClipPlaneBase = FVector(0, 0, -1); Cap->ClipPlaneNormal = FVector::UpVector; Cap->LODDistanceFactor = 1.5f; Cap->PostProcessBlendWeight = 0;
	Cap->ShowFlags.SetMotionBlur(false); Cap->ShowFlags.SetBloom(false); Cap->ShowFlags.SetAmbientOcclusion(false); Cap->ShowFlags.SetVolumetricFog(false); Cap->ShowFlags.SetScreenSpaceReflections(false); Cap->ShowFlags.SetLumenGlobalIllumination(false); Cap->ShowFlags.SetLumenReflections(false); Cap->ShowFlags.SetEyeAdaptation(false); Cap->ShowFlags.SetContactShadows(false); Cap->ShowFlags.SetDistanceFieldAO(false); Cap->ShowFlags.SetTemporalAA(false); Cap->ShowFlags.SetAntiAliasing(false);
	Water->SetTextureParameterValue("Refl", RT); Water->SetScalarParameterValue("HasRefl", 1); Sky->SourceType = SLS_CapturedScene; Sky->SetIntensity(1.6f); Sky->bLowerHemisphereIsBlack = false; Sky->SetCastShadows(false); Sky->SkyDistanceThreshold = 50000; ResetStage();
}
void ADuelArena::RecaptureSky() { Sky->RecaptureSky(); }
void ADuelArena::SetMood(float E, float Ph)
{
	const bool bWas = Phase > .5f; Eclipse = E; Phase = Ph; if ((Ph > .95f && !bRedSky) || (Ph < .05f && bRedSky)) { bRedSky = Ph > .5f; bRecap = true; } (void)bWas; SkyM->SetScalarParameterValue("Eclipse", E); SkyM->SetScalarParameterValue("Phase", Ph); const FLinearColor Cold(.62f, .76f, 1.f), Red(1.f, .20f, .12f); const float Lit = 1 - Sst(.1f, .95f, E); Moon->SetIntensity(5.2f * FMath::Max(Lit, 0.f) + 4.4f * Sst(.6f, 1.f, Ph)); Moon->SetLightColor(FMath::Lerp(Cold, Red, Ph)); Fill->SetIntensity(FMath::Lerp(1.15f, .85f, Ph)); Fill->SetLightColor(FMath::Lerp(FLinearColor(.50f, .62f, .95f), FLinearColor(.95f, .46f, .46f), Ph));
	Fog->SetFogInscatteringColor(FMath::Lerp(FLinearColor(.018f, .031f, .062f), FLinearColor(.060f, .0085f, .0075f), Ph)); Fog->SetDirectionalInscatteringColor(FMath::Lerp(FLinearColor(.09f, .13f, .23f) * Lit, FLinearColor(.26f, .030f, .016f), Ph)); Water->SetVectorParameterValue("Horizon", FMath::Lerp(FLinearColor(.020f, .034f, .066f), FLinearColor(.085f, .010f, .008f), Ph)); Water->SetVectorParameterValue("Tint", FMath::Lerp(FLinearColor(.86f, .93f, 1.05f), FLinearColor(1.1f, .84f, .82f), Ph)); for (auto& K : CardM) K.Value->SetScalarParameterValue("Phase", Ph); for (int32 i = 0; i < MtM.Num(); i++) { auto Rd = [&](FLinearColor c) { const float l = c.R * .3f + c.G * .5f + c.B * .3f; return FMath::Lerp(c, FLinearColor(l * 1.5f, l * .16f, l * .15f), Ph); }; MtM[i]->SetVectorParameterValue("Base", Rd(MtB[i])); MtM[i]->SetVectorParameterValue("Emis", Rd(MtE[i])); MtM[i]->SetVectorParameterValue("Rim", Rd(MtR[i])); }
	Sky->SetLightColor(FMath::Lerp(FLinearColor(.72f, .84f, 1.f), FLinearColor(1.f, .55f, .5f), Ph)); if (DG.Fx) DG.Fx->PetalPhase = Ph;
}
void ADuelArena::ResetStage() { TWhole->SetVisibility(true); TLow->SetVisibility(false); TUp->SetVisibility(false); TorT = -1; for (TArray<FLan>* A : { &Lane,&Lans }) for (FLan& l : *A) l.On = 1; SetMood(0, 0); }
void ADuelArena::Ripple(const FVector& P, float S) { Rips[Rip] = FVector4(P.X, P.Y, GT, S); Water->SetVectorParameterValue(*FString::Printf(TEXT("Rip%d"), Rip), FLinearColor(P.X, P.Y, GT, S)); Rip = (Rip + 1) % 24; }
void ADuelArena::KillLantern(int32 i) { if (!Lane.IsValidIndex(i) || Lane[i].On < .5f) return; Lane[i].On = 0; for (int32 k = 0; k < 5; k++) DG.Fx->Smoke(Lane[i].P + FVector(0, 0, 45), 1.1f, FLinearColor(.4f, .45f, .55f, .30f)); DG.A->Play(*FString::Printf(TEXT("lantern_%d"), i % 3), Lane[i].P, .8f); }
void ADuelArena::CutTorii() { TWhole->SetVisibility(false); TLow->SetVisibility(true); TUp->SetVisibility(true); TorT = 0; bTorSplash = false; TUp->SetWorldTransform(FTransform(FRotator(0, 90, 0), BossTorii, FVector(1.42f))); }
void ADuelArena::SetPP(FName N, float V) { PPM->SetScalarParameterValue(N, V); }
void ADuelArena::SetPPV(FName N, FLinearColor V) { PPM->SetVectorParameterValue(N, V); }
FVector ADuelArena::Clamp(const FVector& P, float Rad, bool bLane) const
{
	FVector Q = P; if (bLane && P.X < -1300) { const float W = FMath::Lerp(250.f, 900.f, Sst(-1900, -1300, P.X)); Q.Y = FMath::Clamp(P.Y, -W, W); Q.X = FMath::Max(P.X, -4650.0); return Q; } const FVector F = Flat(P); const float L = F.Size(); if (L > Rad) { Q.X *= Rad / L; Q.Y *= Rad / L; } return Q;
}
void ADuelArena::Step(float Dt, float RealDt)
{
	if (bRecap) { bRecap = false; Sky->RecaptureSky(); } GT += Dt; Water->SetScalarParameterValue("GT", GT);
	for (TArray<FLan>* A : { &Lane,&Lans }) for (FLan& l : *A) { const float F = .86f + .10f * FMath::Sin(GT * 7.3f + l.Ph) + .07f * FMath::Sin(GT * 17.1f + l.Ph * 3); const float Cur = l.L->Intensity, Tg = l.I * F * l.On; l.L->SetIntensity(Damp(Cur, Tg, l.On > .5f ? 20 : 9, Dt)); for (int32 i = 0; i < l.M->GetNumMaterials(); i++) if (UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(l.M->GetMaterial(i))) if (D->Parent->GetName().Contains(TEXT("glow"))) D->SetScalarParameterValue("EmisStr", (A == &Lane ? 1.25f : 2.6f) * l.L->Intensity / FMath::Max(l.I, .01f)); if (A == &Lane) l.M->SetWorldLocation(l.P + FVector(0, 0, 1.6 * FMath::Sin(GT * .9f + l.Ph))); }
	if (TorT >= 0)
	{   // the cut slides open, hangs, then the crown falls into the lake
		TorT += Dt; const float T = TorT; const float Sl = 210 * Sst(0, 1, (T - .55f) / 2.0f) * FMath::Square(FMath::Clamp((T - .55f) / 2.0f, 0.f, 1.f)) , F = FMath::Max(T - 2.35f, 0.f); const float Fall = 490 * F * F; FVector P = BossTorii + FVector(-Fall * .05, Sl * .92 + F * 130, -Sl * .30 - Fall); const float Z = FMath::Max(P.Z, -520.0); if (P.Z < -430 && !bTorSplash) { bTorSplash = true; for (int32 k = -3; k <= 3; k++) DG.Fx->Slam(FVector(BossTorii.X, k * 150 + 120, 0), 1.7f, false); DG.Fx->Dust(FVector(BossTorii.X, 100, 40), 3.f); DG.Game->Shake(1.2f); } if (T > 2.9f) P.Z = FMath::Max(Z - (T - 2.9f) * 26, -900.0); else P.Z = Z;
		TUp->SetWorldLocationAndRotation(P, FRotator(0, 90, 0).Quaternion() * FQuat(FVector::RightVector, FMath::DegreesToRadians(-(4 * Sl / 210 + 22 * FMath::Min(F, .8f)))));
		const float Heat = FMath::Exp(-T * .9f) * 1.6f; for (UStaticMeshComponent* C : { TLow.Get(),TUp.Get() }) for (int32 i = 0; i < C->GetNumMaterials(); i++) if (C->GetMaterial(i)->GetName().Contains(TEXT("cut_glow")) || C->GetMaterialSlotNames()[i] == TEXT("cut_glow")) { UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(C->GetMaterial(i)); if (!D) D = C->CreateDynamicMaterialInstance(i); D->SetScalarParameterValue("Heat", Heat); }
	}
}
void ADuelArena::SyncReflection(FMinimalViewInfo V)
{
	{   // stage lighting that only touches the fighters: a soft key by the lens and a hard edge from behind each of them
		const FVector B = DG.B->Pos + FVector(0, 0, DG.B->PZ), P = DG.P->Pos + FVector(0, 0, DG.P->PZ), C = V.Location; const FLinearColor Edge = FMath::Lerp(FLinearColor(.60f, .78f, 1.f), FLinearColor(1.f, .24f, .15f), Phase); const float Cin = DG.Cam->InCine() ? .55f : 1.f; const FVector R = FRotationMatrix(V.Rotation).GetScaledAxis(EAxis::Y); Key->SetWorldLocation(FMath::Lerp(C, (B + P) * .5, .15) + FVector(0, 0, 170) - R * 130); Key->SetAttenuationRadius(1500); Key->SetLightColor(FMath::Lerp(FLinearColor(.80f, .88f, 1.f), FLinearColor(1.f, .74f, .68f), Phase)); Key->SetIntensity(1.35f * Cin * KeyAmt);
		for (int32 i = 0; i < 2; i++) { const FVector T = i ? P : B; const FVector D = Flat(T - C).GetSafeNormal(); UPointLightComponent* L = i ? RimP : RimB; L->SetWorldLocation(T + D * 190 + R * (i ? -120 : 150) + FVector(0, 0, i ? 280 : 350)); L->SetAttenuationRadius(i ? 420 : 560); L->SetLightColor(Edge); L->SetIntensity((i ? 4.2f : 4.4f) * Cin * KeyAmt); }
	}
	ULocalPlayer* LP = DG.PC ? DG.PC->GetLocalPlayer() : nullptr; if (!LP || !LP->ViewportClient || !LP->ViewportClient->Viewport) return; const FIntPoint S = LP->ViewportClient->Viewport->GetSizeXY(); if (S.X < 16 || S.Y < 16) return; const FIntPoint D(FMath::Clamp(int32(S.X * ReflScale) & ~7, 320, 2560), FMath::Clamp(int32(S.Y * ReflScale) & ~7, 180, 1440)); if (RT->SizeX != D.X || RT->SizeY != D.Y) RT->ResizeTarget(D.X, D.Y);
	Cap->SetVisibility(bReflect); Cap->bCaptureEveryFrame = bReflect; Cap->SetWorldLocationAndRotation(FVector(V.Location.X, V.Location.Y, -V.Location.Z), FRotator(-V.Rotation.Pitch, V.Rotation.Yaw, -V.Rotation.Roll)); FSceneViewProjectionData PD; PD.SetViewRectangle(FIntRect(0, 0, S.X, S.Y)); FMinimalViewInfo::CalculateProjectionMatrixGivenView(V, LP->AspectRatioAxisConstraint, LP->ViewportClient->Viewport, PD); Cap->bUseCustomProjectionMatrix = true; Cap->CustomProjectionMatrix = PD.ProjectionMatrix; Cap->FOVAngle = V.FOV;
}
