#include "DuelFighter.h"
#include "DuelGame.h"
#include "DuelArena.h"
#include "DuelAudio.h"
#include "DuelFx.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
using namespace Duel;
ADuelFighter::ADuelFighter()
{
	PrimaryActorTick.bCanEverTick = false; RootComponent = CreateDefaultSubobject<USceneComponent>("Root"); Mesh = CreateDefaultSubobject<UPoseableMeshComponent>("Mesh"); Mesh->SetupAttachment(RootComponent); W0 = CreateDefaultSubobject<UStaticMeshComponent>("W0"); W1 = CreateDefaultSubobject<UStaticMeshComponent>("W1");
	for (UPrimitiveComponent* C : TArray<UPrimitiveComponent*>{ Mesh,W0,W1 }) { if (C != Mesh) C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetMobility(EComponentMobility::Movable); C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true); C->BoundsScale = 3; }
}
void ADuelFighter::InitFighter(bool bB, float S)
{
	bBossKind = bB; Scale = S; Mesh->SetSkinnedAssetAndUpdate(Asset<USkeletalMesh>(bB ? TEXT("/Game/Duel/Fighters/SK_Boss.SK_Boss") : TEXT("/Game/Duel/Fighters/SK_Player.SK_Player"))); Mesh->SetCastShadow(true); W0->SetStaticMesh(Asset<UStaticMesh>(bB ? TEXT("/Game/Duel/Props/SM_Odachi.SM_Odachi") : TEXT("/Game/Duel/Props/SM_Katana.SM_Katana"))); if (bB) W1->SetStaticMesh(Asset<UStaticMesh>(TEXT("/Game/Duel/Props/SM_Saya.SM_Saya")));
	for (UMeshComponent* C : TArray<UMeshComponent*>{ Mesh,W0,W1 }) for (int32 i = 0; i < C->GetNumMaterials(); i++) if (C->GetMaterial(i)) MIDs.Add(C->CreateDynamicMaterialInstance(i));
	for (UPrimitiveComponent* C : TArray<UPrimitiveComponent*>{ Mesh,W0,W1 }) { C->LightingChannels.bChannel1 = true; C->MarkRenderStateDirty(); } Rig.Init(Mesh); Rig.SetStance(bB ? TEXT("b_idle") : TEXT("p_idle"));
}
FTransform ADuelFighter::MeshWorldAt(const FVector& P, float Y) const { return FTransform(FRotator(0, Y - 90, 0), P + FVector(0, 0, PZ), FVector(Scale)); }
FTransform ADuelFighter::MeshWorld() const { return MeshWorldAt(Pos, Yaw); }
void ADuelFighter::Blade(int32 W, const FTransform& T, FVector& A, FVector& B) const { if (bBossKind && W == 1) { A = T.TransformPosition(FVector(2, 0, 0)); B = T.TransformPosition(FVector(112, 0, 0)); } else { A = T.TransformPosition(FVector(bBossKind ? 14 : 9, 0, 0)); B = T.TransformPosition(FVector(bBossKind ? 135 : 79, 0, 0)); } }
void ADuelFighter::BladeNow(int32 W, FVector& A, FVector& B) const { Blade(W, Rig.CS(Rig.Wpn[W]) * MeshWorld(), A, B); }
void ADuelFighter::HurtCapsule(FVector& A, FVector& B, float& R) const { const FVector H = BonePos("head"), P = BonePos("pelvis"); A = H + FVector(0, 0, 6); B = P - FVector(0, 0, 72 * Scale); B.Z = FMath::Max(B.Z, 8.0); R = (bBossKind ? 27 : 24) * Scale; }
void ADuelFighter::Teleport(const FVector& P, float Y) { Pos = P; Yaw = Y; PZ = VZ = 0; Vel = Push = FVector::ZeroVector; Rig.ResetChains(); }
void ADuelFighter::Start(FName C, float Blend, float Rate, bool bU, float From)
{
	const FDuelClip* K = Clip(C); if (!K) return; bHoldLast = false; Act = K; ActT = From; ActRate = Rate; bUpper = bU; EvI = 0; while (EvI < K->Ev.Num() && K->Ev[EvI].T < From) EvI++; HitDone.Reset(); ActYaw = Yaw; Warp = 1; ActHold = 0; TrailId++; Rig.Play(K, Blend, bU); const FDuelEv* H = K->FirstHit(); HomeEnd = H ? H->T - .05f : 0; WarpTo = 0;
	if (H && Foe && !bU) { FVector P; float Y; K->Root(H->T, P, Y); if (P.X > 20) { const float Ideal = bBossKind ? 185.f : 138.f; const float D = DistTo(Foe) - Ideal; Warp = FMath::Clamp(D / (float)P.X, bBossKind ? .15f : .2f, bBossKind ? 1.45f : 1.7f); WarpTo = H->T1; } }
}
void ADuelFighter::EndAct(float Blend) { Act = nullptr; bUpper = false; ActHold = 0; Rig.StopAction(Blend); }
void ADuelFighter::AddPosture(float V, bool bCan) { const float M = PostMax; if (bCan) Posture = FMath::Min(Posture + V, M); else Posture = FMath::Max(Posture, FMath::Min(Posture + V, M * .985f)); if (V > 0) PostT = 0; }
void ADuelFighter::SetMat(FName N, float V) { for (auto& M : MIDs) if (M) M->SetScalarParameterValue(N, V); }
void ADuelFighter::SetMatV(FName N, FLinearColor V) { for (auto& M : MIDs) if (M) M->SetVectorParameterValue(N, V); }
void ADuelFighter::Dissolve(float D) { SetMat("Dissolve", D); }
void ADuelFighter::SetMeshVis(bool b) { Mesh->SetVisibility(b); W0->SetVisibility(b); W1->SetVisibility(b); }
void ADuelFighter::SetReflOnly(bool b) { for (UPrimitiveComponent* C : TArray<UPrimitiveComponent*>{ Mesh,W0,W1 }) { C->SetVisibleInSceneCaptureOnly(b); C->SetCastShadow(!b); } }
void ADuelFighter::OnEv(const FDuelEv& E)
{
	const FVector G(Pos.X, Pos.Y, 0); FVector A, B; BladeNow(E.bSaya, A, B);
	if (E.E == "whoosh") { if (E.bBig) DG.A->Pool(TEXT("swing_big"), 6, B, bBossKind ? .85f : .6f, bBossKind ? 1.f : 1.12f); else if (E.bSaya) DG.A->Pool(TEXT("swing_saya"), 3, B, .8f); else DG.A->Pool(TEXT("swing"), 6, B, bBossKind ? .8f : .55f, bBossKind ? .9f : 1.f); DG.A->Pool(TEXT("cloth"), 5, Pos, .32f); }
	else if (E.E == "foot") { const FVector P = G + Fwd() * 40 * Scale; DG.A->Pool(TEXT("step"), 8, P, bBossKind ? .8f : .5f, bBossKind ? .82f : 1.f); DG.Fx->Step(P, bBossKind ? 1.8f : 1.2f); }
	else if (E.E == "land" || E.E == "jump") { DG.A->Pool(TEXT("land"), 4, G, bBossKind ? .9f : .6f, bBossKind ? .85f : 1.05f); DG.Fx->Splash(G, bBossKind ? 1.5f : .9f); }
	else if (E.E == "knee" || E.E == "body") { DG.A->Pool(TEXT("splash"), 4, G, .7f); DG.Fx->Splash(G + Fwd() * 20, 1.f); DG.A->Pool(TEXT("cloth"), 5, Pos, .5f); }
	else if (E.E == "slam") { DG.A->Pool(TEXT("slam"), 3, B, bBossKind ? 1.f : .7f, bBossKind ? 1.f : 1.15f); DG.Fx->Slam(FVector(B.X, B.Y, 0), bBossKind ? 1.f : .7f, DG.Arena->Phase > .5f); DG.Game->Shake(bBossKind ? .55f : .3f); }
	else if (E.E == "dodge") { DG.A->Pool(TEXT("dodge"), 4, Pos, .7f); }
	else if (E.E == "sheathe") DG.A->Play("sheathe", B, .8f);
}
void ADuelFighter::Common(float Dt, float RealDt)
{
	if (HitStop > 0) { HitStop -= Dt; Dt *= StopScale; } LocalDt = Dt; PostT += Dt; Flash = Damp(Flash, 0, 11, RealDt); LagHP = LagHP > HP ? Damp(LagHP, HP, 2.2f, Dt) : HP;
	if (Act)
	{
		float DtA = Dt * ActRate; if (ActHold > 0) { const float U = FMath::Min(ActHold, Dt); ActHold -= U; DtA *= .10f; } if (bHoldLast) DtA = FMath::Clamp(Act->Len - .03f - ActT, 0.f, DtA); const float T0 = ActT; ActT += DtA; const float TL = Act->bLoop ? ActT : FMath::Min(ActT, Act->Len);
		if (bBossKind && !bUpper && bRootMotion && Foe && !bCine && T0 < HomeEnd && WarpTo > 0) if (const FDuelEv* H = Act->FirstHit())
		{   // keep measuring the lunge against where the target is about to be, until just before the blade lands
			FVector A, B; float y; Act->Root(T0, A, y); Act->Root(H->T, B, y); const float Rem = B.X - A.X; const float Left = FMath::Max(H->T - T0, .02f) / FMath::Max(ActRate, .1f); const FVector To = Flat(Foe->Pos + Foe->Vel * FMath::Min(Left, .30f) * .75f - Pos); const bool bGap = Act->Name == "b_leap" || Act->Name == "b_iai" || Act->Name == "b_thrust"; if (Rem > 12) Warp = Damp(Warp, FMath::Clamp((To.Size() - 185.f) / Rem, .10f, bGap ? 2.3f : 1.7f), 14, Dt);
		}
		if (!bUpper)
		{
			if (bRootMotion)
			{
				FVector P0, P1; float Y0, Y1; Act->Root(T0, P0, Y0); Act->Root(TL, P1, Y1); if (Foe && T0 < HomeEnd && Homing > 0) ActYaw = AngDamp(ActYaw, YawOf(Foe->Pos - Pos), Homing * FMath::Clamp((HomeEnd - T0) / .12f, .25f, 1.f), Dt);
				FVector D = P1 - P0; if (T0 < WarpTo) D *= Warp; const FQuat Q(FVector::UpVector, FMath::DegreesToRadians(ActYaw)); D = Q.RotateVector(D); if (Foe && !bCine) { const FVector To = Flat(Foe->Pos - Pos); const float L = To.Size(), Mn = bBossKind ? 148.f : 122.f; if (L < Mn + 25 && (D | To) > 0 && Foe->PZ < 90) D -= To / FMath::Max(L, 1.f) * (D | (To / FMath::Max(L, 1.f))) * FMath::Clamp((Mn + 25 - L) / 25, 0.f, 1.f); } Pos += D; Yaw = ActYaw + Y1;
			}
			Vel = FMath::Lerp(Vel, FVector::ZeroVector, 1 - FMath::Exp(-14 * Dt));
		}
		const FDuelClip* Cur = Act; while (Act == Cur && EvI < Act->Ev.Num() && Act->Ev[EvI].T <= ActT) { const FDuelEv& E = Act->Ev[EvI++]; if (E.E != "hit") OnEv(E); }
		if (Act == Cur) for (int32 i = 0; i < Act->Ev.Num() && Act == Cur; i++)
		{   // swept blade test across the frame, on the authored arc
			const FDuelEv& E = Act->Ev[i]; if (E.E != "hit" || ActT < E.T - .11f || T0 > E.T1 + .07f) continue; const bool Kick = E.Dir == 'K'; const int32 W = E.bSaya ? 1 : 0; const int32 N = FMath::Clamp(FMath::CeilToInt((ActT - T0) / .0035f), 1, 14); const FTransform MW = MeshWorld(); FVector HA(0), HB(0); float HR = 0; if (Foe) Foe->HurtCapsule(HA, HB, HR);
			for (int32 k = 1; k <= N && Act == Cur; k++)
			{
				const float t = FMath::Lerp(T0, ActT, float(k) / N); FVector A, B; Blade(W, Rig.ClipWeapon(Act, FMath::Min(t, Act->Len), W) * MW, A, B); if (!Kick) DG.Fx->TrailPoint(TrailId * 4 + W + (bBossKind ? 1 : 0) * 1000000, FMath::Lerp(A, B, .42), B, (ActT - t) / FMath::Max(ActRate, .1f) - Dt);
				if (!Foe || HitDone.Contains(i) || t < E.T || t > E.T1) continue; if (Kick) { A = BonePos("foot_r"); B = BonePos("foot_l"); } FVector P, Q; FMath::SegmentDistToSegmentSafe(A, B, HA, HB, P, Q); const float Tol = (bBossKind ? 15.f : 20.f) + (Kick ? 34 : 0); if (FVector::Dist(P, Q) > HR + Tol) continue; if (FMath::Abs(AngTo(Foe->Pos)) > 105 && !Kick && FMath::Abs(FMath::FindDeltaAngleDegrees(ActYaw, YawOf(Foe->Pos - Pos))) > 95) continue;
				HitDone.Add(i); FDuelHit H; H.Dmg = E.Dmg; H.Post = E.Post; H.Dir = E.Dir; H.Per = E.Per; H.bHeavy = E.bHeavy; H.bSaya = E.bSaya; H.P = P; H.From = Pos; H.Clip = Act->Name; const EHitRes R = Foe->ReceiveHit(H, this); OnHitResult(E, R, H);
			}
			FDuelTrail& T = DG.Fx->Trail(TrailId * 4 + W + (bBossKind ? 1 : 0) * 1000000); T.C = E.Per ? FLinearColor(1.f, .16f, .10f) : TrailC; T.I = TrailI * (E.bHeavy ? 1.5f : 1.f); T.A = TrailA * (E.bSaya ? .5f : 1.f); T.Life = bBossKind ? .17f : .14f;
		}
		if (Act == Cur && !Act->bLoop && ActT >= Act->Len) { const bool U = bUpper; EndAct(U ? .2f : .25f); OnActEnd(); }
	}
	Pos += Push * Dt; Push *= FMath::Exp(-8.5f * Dt); if (!Busy()) Pos += Vel * Dt;
}
void ADuelFighter::Finish(float Dt, float RealDt)
{
	FVector LV = FQuat(FVector::UpVector, FMath::DegreesToRadians(-Yaw)).RotateVector(Vel) / Scale; if (LocalDt <= 1e-6f) LV = FVector::ZeroVector; Rig.WindScale = 1; const float Real = HitStop > 0 ? LocalDt : Dt;
	Rig.Update(LocalDt, FMath::Max(Real, 1e-5f), ActT, LV, MeshWorld(), LookW > 0 ? &LookPt : nullptr, LookW); const FTransform MW = MeshWorld(); SetActorLocation(Pos + FVector(0, 0, PZ)); Mesh->SetWorldTransform(MW); W0->SetWorldTransform(Rig.CS(Rig.Wpn[0]) * MW); if (bBossKind) W1->SetWorldTransform(Rig.CS(Rig.Wpn[1]) * MW); SetMat("Flash", Flash);
	if (!Busy() && PZ < 2 && Rig.Moving > .5f) { const float P = Rig.LocoPhase; auto Cross = [&](float X) { return (PrevPhase < X && P >= X) || (P < PrevPhase && (X > PrevPhase || X <= P)); }; for (int32 s = 0; s < 2; s++) if (Cross(s ? .55f : .05f)) { const float Sp = Vel.Size2D(); const FVector F = BonePos(s ? "ball_r" : "ball_l"); const float K = FMath::GetMappedRangeValueClamped(FVector2f(100, 760), FVector2f(.35f, 1.f), Sp); DG.A->Pool(TEXT("step"), 8, F, K * (bBossKind ? .75f : .42f), bBossKind ? .82f : 1.05f); DG.Fx->Step(F, K * (bBossKind ? 1.5f : 1.f)); } }
	PrevPhase = Rig.LocoPhase;
}
