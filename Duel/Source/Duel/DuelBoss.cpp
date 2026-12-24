#include "DuelBoss.h"
#include "DuelPlayer.h"
#include "DuelGame.h"
#include "DuelArena.h"
#include "DuelAudio.h"
#include "DuelFx.h"
#include "DuelCamera.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
using namespace Duel;
static const FLinearColor Cold(.62f, .80f, 1.f), Crimson(1.f, .13f, .08f);
ADuelBoss::ADuelBoss()
{
	Ghost = CreateDefaultSubobject<UPoseableMeshComponent>("Ghost"); Ghost->SetupAttachment(RootComponent); G0 = CreateDefaultSubobject<UStaticMeshComponent>("G0"); G1 = CreateDefaultSubobject<UStaticMeshComponent>("G1"); G0->SetupAttachment(RootComponent); G1->SetupAttachment(RootComponent);
	for (UPrimitiveComponent* C : TArray<UPrimitiveComponent*>{ Ghost,G0,G1 }) { C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true); C->SetCastShadow(false); C->SetVisibility(false); C->BoundsScale = 3; }
}
void ADuelBoss::Setup()
{
	InitFighter(true, 1.28f); TrailC = Cold; TrailI = 1.05f; TrailA = .42f; Ghost->SetSkinnedAssetAndUpdate(Cast<USkeletalMesh>(Mesh->GetSkinnedAsset())); G0->SetStaticMesh(W0->GetStaticMesh()); G1->SetStaticMesh(W1->GetStaticMesh()); UMaterialInterface* M = Asset<UMaterialInterface>(TEXT("/Game/Duel/Mat/M_Ghost.M_Ghost"));
	for (UMeshComponent* C : TArray<UMeshComponent*>{ Ghost,G0,G1 }) for (int32 i = 0; i < C->GetNumMaterials(); i++) { UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(M, this); C->SetMaterial(i, D); GM.Add(D); }
	auto A = [&](std::initializer_list<const TCHAR*> C, float Mn, float Mx, float W, float Cd, int32 Ph, float H = 1.f) { FMove m; for (const TCHAR* c : C) m.C.Add(c); m.Mn = Mn; m.Mx = Mx; m.W = W; m.Cd = Cd; m.Ph = Ph; m.MaxHP = H; m.Last = -99; Moves.Add(m); };
	// ---- phase 1: the reaper's chains. Ph bit 1 = first life, bit 2 = second life
	A({ TEXT("b_a1"),TEXT("b_a2"),TEXT("b_a3") }, 0, 340, 3.f, 0, 3); A({ TEXT("b_a1"),TEXT("b_a2"),TEXT("b_a4") }, 0, 340, 2.6f, 5, 3); A({ TEXT("b_a3"),TEXT("b_a1"),TEXT("b_a2") }, 0, 270, 2.f, 4, 3); A({ TEXT("b_saya1"),TEXT("b_a2"),TEXT("b_a5") }, 0, 300, 2.3f, 6, 3); A({ TEXT("b_a1"),TEXT("b_a3"),TEXT("b_thrust") }, 0, 340, 1.9f, 9, 3); A({ TEXT("b_a1"),TEXT("b_a2"),TEXT("b_sweep") }, 0, 320, 1.8f, 10, 3);
	A({ TEXT("b_a5") }, 220, 420, 1.2f, 7, 3); A({ TEXT("b_thrust") }, 270, 620, 1.7f, 9, 3); A({ TEXT("b_sweep") }, 150, 330, 1.1f, 11, 3); A({ TEXT("b_a4") }, 180, 380, 1.f, 8, 1); A({ TEXT("b_leap") }, 380, 850, 2.2f, 7, 3); A({ TEXT("b_iai") }, 430, 1150, 1.9f, 11, 3); A({ TEXT("b_back"),TEXT("b_waves") }, 0, 260, 1.0f, 15, 3); A({ TEXT("b_waves") }, 620, 1900, 1.9f, 10, 3); A({ TEXT("b_sink") }, 250, 1700, 1.5f, 20, 3, .88f); A({ TEXT("b_flurry") }, 0, 430, 1.7f, 24, 3, .72f); A({ TEXT("b_back"),TEXT("b_iai") }, 0, 280, 1.0f, 17, 3, .8f);
	// ---- phase 2: every heavy cut is answered by its echo
	A({ TEXT("b_eclipse") }, 0, 800, 2.2f, 17, 2); A({ TEXT("b_leap"),TEXT("b_sweep") }, 360, 850, 1.8f, 12, 2); A({ TEXT("b_iai"),TEXT("b_a2"),TEXT("b_a4") }, 400, 1100, 1.6f, 13, 2); A({ TEXT("b_saya1"),TEXT("b_a2"),TEXT("b_a3"),TEXT("b_a1"),TEXT("b_sweep") }, 0, 310, 1.9f, 12, 2); A({ TEXT("b_a1"),TEXT("b_a2"),TEXT("b_a5"),TEXT("b_thrust") }, 0, 330, 1.9f, 12, 2); A({ TEXT("b_a4"),TEXT("b_a3"),TEXT("b_a4") }, 120, 380, 1.6f, 11, 2); A({ TEXT("b_flurry"),TEXT("b_thrust") }, 0, 400, 1.2f, 28, 2, .6f);
	ResetB();
}
void ADuelBoss::ResetB()
{
	St = EBoss::Cine; Markers = 2; HP = HPMax = 100; LagHP = 100; Posture = 0; Act = nullptr; Rig.StopAction(.01f); Q.Reset(); bCine = false; PZ = 0; Stun = 0; HitStop = 0; BlockN = FlinchN = 0; Waves.Reset(); Rings.Reset(); Echo.Reset(); Hist.Reset(); SetReflOnly(false); SetMatV("Glow", FLinearColor(0, 0, 0)); SetMeshVis(true); Dissolve(0); Used.Reset(); bMikiri = false; for (FMove& m : Moves) m.Last = -99; Clock = 0; for (UPrimitiveComponent* C : TArray<UPrimitiveComponent*>{ Ghost,G0,G1 }) C->SetVisibility(false); SetPhase(1); bRootMotion = true; LookW = 1; Pressure = 0;
}
void ADuelBoss::SetPhase(int32 P) { Phase = P; PostMax = P == 1 ? 215 : 260; TrailC = P == 1 ? Cold : FLinearColor(1.f, .30f, .20f); Rig.SetStance(P == 1 ? "b_idle" : "b_idle_2"); Sheen(P == 1 ? 0.f : 1.f); }
void ADuelBoss::Sheen(float V) { SetMat("Glow", 1.f + V * 1.4f); SetMatV("Rim", FMath::Lerp(FLinearColor(.10f, .15f, .26f), FLinearColor(.62f, .05f, .03f), V)); }
void ADuelBoss::BeginFight() { St = EBoss::Neutral; Think = .55f; StT = 0; bCine = false; }
void ADuelBoss::Attack(TArray<FName> C)
{
	if (!C.Num()) return; const FName F = C[0]; C.RemoveAt(0); Q = C; St = EBoss::Attack; StT = 0; if (F == "b_sink") { BeginSink(); return; } Homing = F == "b_thrust" ? 10.f : 8.f; const float R = Phase == 1 ? Rnd(.96f, 1.04f) : Rnd(1.02f, 1.10f); Start(F, .16f, R);
	if ((F == "b_a4" || F == "b_leap") && FMath::FRand() < (Phase == 1 ? .28f : .45f)) ActHold = 0; DG.A->Pool(TEXT("cloth"), 5, Pos, .5f, .8f); FlinchN = 0;
}
void ADuelBoss::ShowGhost(bool b, const FVector& P) { for (UPrimitiveComponent* C : TArray<UPrimitiveComponent*>{ Ghost,G0,G1 }) { C->SetVisibility(b); C->SetWorldLocation(P); } }
void ADuelBoss::ForceMove(int32 i) { if (Moves.IsValidIndex(i)) Attack(Moves[i].C); }
void ADuelBoss::Choose()
{
	const float D = DistTo(Foe); float Sum = 0; TArray<float> W; const int32 Bit = Phase == 1 ? 1 : 2; for (FMove& m : Moves) { float w = 0; if ((m.Ph & Bit) && D >= m.Mn && D <= m.Mx && Clock - m.Last > m.Cd && (Phase == 2 || HP / HPMax <= m.MaxHP)) { w = m.W; if (m.C[0] == LastFirst) w *= .45f; if (m.Last < 0) w *= 1.5f; } W.Add(w); Sum += w; }
	if (Sum <= 0) { Think = .2f; return; } float R = Rnd(0, Sum); for (int32 i = 0; i < W.Num(); i++) { R -= W[i]; if (R <= 0 && W[i] > 0) { Moves[i].Last = Clock; LastFirst = Moves[i].C[0]; FString N; for (FName c : Moves[i].C) N += c.ToString().Mid(2) + TEXT(" "); LastMove = N; Used.FindOrAdd(N)++; Attack(Moves[i].C); return; } }
}
void ADuelBoss::Neutral(float Dt)
{
	const float D = DistTo(Foe); Face(Foe->Pos, 9, Dt); StrafeT -= Dt; if (StrafeT <= 0) { StrafeT = Rnd(1.1f, 2.6f); Strafe = FMath::FRand() < .5f ? -1 : 1; WantD = Rnd(230, 330); } const FVector To = Flat(Foe->Pos - Pos).GetSafeNormal(), S(-To.Y, To.X, 0); FVector V = S * Strafe * 130; if (D > WantD + 60) V = To * FMath::GetMappedRangeValueClamped(FVector2f(0, 420), FVector2f(170, 430), D - WantD) + S * Strafe * 60; else if (D < 170) V = -To * 170 + S * Strafe * 60;
	Vel = Damp(Vel, V, 5, Dt); Think -= Dt; if (Think <= 0 && !DG.P->bDead && !DG.Game->Passive()) Choose();
}
void ADuelBoss::BeginSink() { Start("b_sink", .16f); Homing = 0; bRootMotion = true; }
void ADuelBoss::StepSunk(float Dt)
{   // only his reflection is left standing on the lake
	StT += Dt; Vel = FVector::ZeroVector; const FVector PP = Foe->Pos; if (Sub == 0)
	{
		const float U = StT / SunkLen; const FVector To = Flat(Pos - PP).GetSafeNormal(); const float A = YawOf(To) + 150 * Dt * Strafe; const float R = FMath::Lerp(520.f, 235.f, Sst(U)); const FVector T = PP + Dir(A) * R; const FVector P0 = Pos; Pos = Damp(Pos, T, 3.4f, Dt); Vel = (Pos - P0) / FMath::Max(Dt, 1e-4f); Face(PP, 12, Dt); Pos = P0; Dissolve(FMath::Max(0.f, 1 - StT * 2.6f)); { const float g = Sst(0.f, .4f, StT) * (1.f + .25f * FMath::Sin(StT * 21)); SetMatV("Glow", Phase == 2 ? FLinearColor(1.9f * g, .42f * g, .22f * g) : FLinearColor(.50f * g, .85f * g, 1.65f * g)); } if (FMath::Fmod(StT, .24f) < Dt) { const FVector Ft = Pos + Dir(Yaw + 90) * (FMath::Fmod(StT, .48f) < .24f ? 24 : -24); DG.Arena->Ripple(Ft, .55f); DG.Fx->Splash(Ft, .55f); DG.A->Pool(TEXT("step"), 4, Ft, .55f); }
		if (StT > SunkLen) { Sub = 1; StT = 0; const FVector Lead = PP + Foe->Vel * .30f; ErP = DG.Arena->Clamp(Lead + Flat(Pos - PP).GetSafeNormal() * 165, ADuelArena::Radius, false); Vel = FVector::ZeroVector; DG.A->Play("ripple", ErP, 1.f); DG.A->Play("gather", ErP, .7f, 1.3f); }
	}
	else { Pos = Damp(Pos, ErP, 16, Dt); if (FMath::FRand() < Dt * 26) DG.Arena->Ripple(ErP + FVector(Rnd(-50, 50), Rnd(-50, 50), 0), .3f); if (FMath::FRand() < Dt * 50) DG.Fx->Splash(ErP + FVector(Rnd(-45, 45), Rnd(-45, 45), 0), .35f); Dissolve(Sst(.25f, .5f, StT)); if (StT > .56f) { Pos = ErP; Face(PP, 1000, 1); SetReflOnly(false); SetMatV("Glow", FLinearColor(0, 0, 0)); Dissolve(0); St = EBoss::Attack; Q.Reset(); if (Phase == 2) Q.Add(FMath::RandBool() ? "b_a2" : "b_sweep"); Rig.ResetChains(); Start("b_erupt", .02f); Homing = 0; PZ = -120; } }
}
void ADuelBoss::Step(float Dt, float RealDt)
{
	Clock += Dt; StT += St == EBoss::Sunk ? 0 : Dt; FlinchT += Dt; PerilT += Dt; if (FlinchT > 2.2f) FlinchN = 0; LookPt = Foe->Chest(); LookW = Damp(LookW, St == EBoss::Neutral ? .8f : St == EBoss::Attack ? .45f : 0.f, 6, Dt); if (bFrozen) { Common(Dt, RealDt); return; }
	switch (St)
	{
	case EBoss::Neutral: Neutral(Dt); break;
	case EBoss::Attack:
		if (Act && In("b_sink")) { PZ = -FMath::Square(FMath::Clamp((ActT - .30f) / .8f, 0.f, 1.f)) * 330; } else if (In("b_erupt")) PZ = Damp(PZ, 0, 30, Dt); else PZ = 0;
		if (Act && Q.Num() && ActT >= Act->Chain - .02f && (!DG.P->bDead)) { const FName N = Q[0]; Q.RemoveAt(0); const FName Pv = Act->Name; Homing = 9; Start(N, Pv == "b_back" ? .2f : .13f, Phase == 1 ? Rnd(.97f, 1.04f) : Rnd(1.02f, 1.10f)); if (DistTo(Foe) > 620 && N != "b_waves" && N != "b_iai" && N != "b_thrust") Q.Reset(); }
		else if (Act && !Q.Num() && ActT >= Act->Rec && !Act->bLoop) { EndAct(.30f); St = EBoss::Neutral; Think = Phase == 1 ? Rnd(.35f, 1.0f) : Rnd(.15f, .65f); } break;
	case EBoss::React: Stun -= Dt; if (Stun <= 0 && (!Act || ActT >= Act->Rec)) { if (Q.Num()) { TArray<FName> C = Q; Attack(C); } else { EndAct(.22f); St = EBoss::Neutral; Think = Phase == 1 ? Rnd(.10f, .45f) : Rnd(.02f, .30f); } } break;
	case EBoss::Sunk: StepSunk(Dt); break;
	case EBoss::Broken: if (StT > 3.4f) { St = EBoss::Neutral; Posture = PostMax * .55f; HP = FMath::Max(HP, 14.f); Think = .3f; EndAct(.3f); } break;
	case EBoss::Taunt: { Q.Reset(); if (!Act || ActT > Act->Rec) { if (Act) EndAct(.3f); const FVector To = Flat(Foe->Pos - Pos); Face(Foe->Pos, 3, Dt); const FVector S(-To.GetSafeNormal().Y, To.GetSafeNormal().X, 0); Vel = Damp(Vel, To.Size() < 420 ? -To.GetSafeNormal() * 130 : S * 70, 4, Dt); } } break;
	default: break;
	}
	{ const float V = HP / HPMax; const float K = V > .75f ? 1.f : V > .5f ? .66f : V > .25f ? .33f : .10f; if ((St == EBoss::Neutral || St == EBoss::Attack || St == EBoss::Sunk || St == EBoss::Taunt) && PostT > .25f) Posture = FMath::Max(0.f, Posture - 8.6f * K * (St == EBoss::Attack ? .45f : 1.f) * Dt); }
	if (St == EBoss::Attack || St == EBoss::React) if (bMikiri && In("b_thrust")) { const FDuelEv* H = Act->FirstHit(); if (ActT > H->T + .03f) ActHold = .05f; }
	Common(Dt, RealDt); Pos = DG.Arena->Clamp(Pos, ADuelArena::Radius, St == EBoss::Cine); Projectiles(Dt);
	if (!Busy() && !DG.P->bDead && St != EBoss::Sunk && !bCine) { const FVector To = Flat(Foe->Pos - Pos); const float L = To.Size(); if (L < 138 && L > 1 && Foe->PZ < 60) { const FVector N = To / L; Pos -= N * (138 - L) * .18; } }
}
void ADuelBoss::PostStep(float Dt, float RealDt)
{
	Now += Dt; if (Phase == 2 || Echo.Num()) { FHist H; if (Hist.Num() > 110) { H = MoveTemp(Hist[0]); Hist.RemoveAt(0, 1, EAllowShrinking::No); } H.T = Now; H.L = Rig.Local; H.W = MeshWorld(); H.A = W0->GetComponentTransform(); H.B = W1->GetComponentTransform(); Hist.Add(MoveTemp(H)); } EchoStep(Dt);
}
void ADuelBoss::EchoStep(float Dt)
{
	bool bShow = false; const double Vt = Now - EchoDelay; for (int32 i = Echo.Num() - 1; i >= 0; i--)
	{
		FEcho& E = Echo[i]; if (Vt < E.T0 - .22) continue; if (Vt > E.T1 + .20) { Echo.RemoveAt(i); continue; } int32 k = Hist.Num() - 1; while (k > 0 && Hist[k].T > Vt) k--; if (!Hist.Num()) continue; const FHist& H = Hist[k]; if (!E.bStarted) { E.bStarted = true; DG.A->Pool(TEXT("swing_big"), 6, H.A.GetLocation(), .55f, .82f); }
		if (!bShow) { bShow = true; Ghost->BoneSpaceTransforms = H.L; Ghost->SetWorldTransform(H.W); Ghost->MarkRefreshTransformDirty(); Ghost->RefreshBoneTransforms(); G0->SetWorldTransform(H.A); G1->SetWorldTransform(H.B); const float Op = Sst(E.T0 - .22, E.T0 - .02, Vt) * (1 - Sst(E.T1 + .04, E.T1 + .20, Vt)); for (auto& m : GM) m->SetScalarParameterValue("Op", Op); }
		const FDuelEv& Ev = E.C->Ev[E.Ev]; const int32 W = Ev.bSaya; const int32 k0 = FMath::Max(0, k - 1); for (int32 s = 1; s <= 5; s++) { FTransform T; T.Blend(W ? Hist[k0].B : Hist[k0].A, W ? H.B : H.A, s / 5.f); FVector A, B; Blade(W, T, A, B); if (Vt > E.T0 - .08 && Vt < E.T1 + .05) { DG.Fx->TrailPoint(5000000 + E.Id, FMath::Lerp(A, B, .25), B, (5 - s) / 5.f * Dt - Dt); FDuelTrail& Tr = DG.Fx->Trail(5000000 + E.Id); Tr.C = Crimson; Tr.I = 2.6f; Tr.A = .7f; Tr.Life = .22f; } if (E.bHit || Vt < E.T0 || Vt > E.T1 + .02) continue; FVector HA, HB, P, Q; float R; Foe->HurtCapsule(HA, HB, R); FMath::SegmentDistToSegmentSafe(A, B, HA, HB, P, Q); if (FVector::Dist(P, Q) < R + 16) { E.bHit = true; FDuelHit h = E.H; h.P = P; h.From = H.W.GetLocation(); h.bEcho = true; h.Dmg *= .75f; h.Post *= .8f; h.bHeavy = false; Foe->ReceiveHit(h, this); } }
	}
	if (Ghost->IsVisible() != bShow) for (UPrimitiveComponent* C : TArray<UPrimitiveComponent*>{ Ghost,G0,G1 }) C->SetVisibility(bShow);
}
void ADuelBoss::Projectiles(float Dt)
{
	for (int32 i = Waves.Num() - 1; i >= 0; i--)
	{
		FWave& w = Waves[i]; w.T += Dt; w.P += w.D * 1750 * Dt; DG.Fx->WaveTick(w.P, w.D, w.Roll, Dt, w.bRed); if (FMath::FRand() < Dt * 40) DG.Arena->Ripple(w.P, .18f); const FVector C = Foe->Pos + FVector(0, 0, Foe->PZ + 95); const FVector D = C - w.P; const float Ah = D | w.D; if (!w.bHit && FMath::Abs(Ah) < 40 + 1750 * Dt) { const FVector R(-w.D.Y, w.D.X, 0); const float a = FMath::DegreesToRadians(w.Roll); const float X = D | R, Z = D.Z; const float Al = X * FMath::Cos(a) + Z * FMath::Sin(a), Ac = -X * FMath::Sin(a) + Z * FMath::Cos(a); const float HZ = 78 * FMath::Abs(FMath::Cos(a)) + 24 * FMath::Abs(FMath::Sin(a)); if (FMath::Abs(Al) < 100 && FMath::Abs(Ac) < HZ + 8) { FDuelHit h; h.Dmg = .85f; h.Post = .95f; h.Dir = i & 1 ? 'L' : 'R'; h.bRanged = true; h.P = w.P; h.From = Foe->Pos - w.D * 200; h.Clip = "wave"; const EHitRes r = Foe->ReceiveHit(h, this); if (r != EHitRes::Miss) { w.bHit = true; w.T = 9; DG.Fx->Splash(w.P, 1.3f); } } }
		if (w.T > 1.7f) Waves.RemoveAt(i);
	}
	for (int32 i = Rings.Num() - 1; i >= 0; i--)
	{
		FRing& r = Rings[i]; const float R0 = r.R; r.R += r.V * Dt; const float D = Flat(Foe->Pos - r.P).Size(); for (int32 k = 0; k < 5; k++) { const float a = Rnd(0, 6.283f); const FVector P = r.P + FVector(FMath::Cos(a), FMath::Sin(a), 0) * r.R; FDuelPart p; p.B = EFx::Alpha; p.Mode = FDuelPart::Up; p.Cell = 7; p.P = FVector(P.X, P.Y, 0); p.S0 = 10; p.S1 = 34; p.Life = .26f; p.C0 = p.C1 = FLinearColor(.95f, .25f, .18f, .34f); p.I = .7f; DG.Fx->Add(p); } if (!r.bHit && D > R0 - 25 && D < r.R + 15 && Foe->PZ < 30) { r.bHit = true; FDuelHit h; h.Dmg = .95f; h.Post = 1.1f; h.Dir = 'U'; h.bRanged = true; h.P = Foe->Pos + FVector(0, 0, 40); h.From = r.P; h.Clip = "ring"; Foe->ReceiveHit(h, this); } if (r.R > r.Mx) Rings.RemoveAt(i);
	}
}
void ADuelBoss::OnActEnd()
{
	if (Clip("b_sink") && St == EBoss::Attack && PZ < -200) { St = EBoss::Sunk; Sub = 0; StT = 0; SunkLen = Phase == 1 ? Rnd(1.3f, 2.1f) : Rnd(.8f, 1.6f); PZ = 0; SetReflOnly(true); Dissolve(1); Rig.ResetChains(); Strafe = FMath::RandBool() ? 1 : -1; return; } if (St == EBoss::Attack && !Q.Num()) { St = EBoss::Neutral; Think = Rnd(.2f, .7f); }
}
void ADuelBoss::OnEv(const FDuelEv& E)
{
	ADuelFighter::OnEv(E); FVector A, B; BladeNow(0, A, B); const FVector G(Pos.X, Pos.Y, 0); const bool Red = Phase == 2; const FLinearColor C = Red ? Crimson : Cold;
	if (E.E == "whoosh" && Phase == 2 && !bCine && (Act->FirstHit())) { int32 k = -1; for (int32 i = 0; i < Act->Ev.Num(); i++) if (Act->Ev[i].E == "hit" && Act->Ev[i].bHeavy && Act->Ev[i].T >= ActT - .02f && Act->Ev[i].T < ActT + .2f) k = i; if (k >= 0 && !In("b_erupt")) { const FDuelEv& H = Act->Ev[k]; FEcho e; e.T0 = Now + (H.T - ActT) / ActRate; e.T1 = Now + (H.T1 - ActT) / ActRate; e.C = Act; e.Ev = k; e.bHit = false; e.Id = ++EchoId; e.H.Dmg = H.Dmg; e.H.Post = H.Post; e.H.Dir = H.Dir; e.H.Clip = "echo"; Echo.Add(e); } }
	if (E.E == "peril") { PerilT = 0; PerilK = E.Per ? E.Per : Act->Per; DG.A->Play2D("peril", 1.f); DG.Fx->Glint(B, .8f, FLinearColor(1.f, .2f, .12f)); }
	else if (E.E == "glint") { DG.Fx->Glint(FMath::Lerp(A, B, .25), 1.2f, Red ? FLinearColor(1, .5f, .4f) : FLinearColor(.8f, .92f, 1.f)); DG.A->Play("glint", A, 1.f); }
	else if (E.E == "charge" || E.E == "gather") { DG.A->Play("gather", B, .75f); for (int32 i = 0; i < 6; i++) DG.Fx->Gather(FMath::Lerp(A, B, .6), 1.f, C); }
	else if (E.E == "dash") { DG.A->Play("dash", Pos, .9f); DG.Fx->Dodge(Pos, -Fwd()); DG.Fx->Splash(G, 1.6f); }
	else if (E.E == "ring") { DG.A->Play("shockwave", G, .8f); DG.Arena->Ripple(B, 1.6f); }
	else if (E.E == "bigring") { DG.A->Play("shockwave", G, 1.f); FRing r; r.P = FVector(B.X, B.Y, 0); r.R = 60; r.V = 1150; r.Mx = 1900; r.bHit = false; Rings.Add(r); DG.Arena->Ripple(B, 2.2f); DG.Game->Shake(.9f); }
	else if (E.E == "wave") { FWave w; w.P = Pos + FVector(0, 0, 112) + Fwd() * 120; const FVector Aim = Flat(Foe->Pos + Foe->Vel * .12f - Pos).GetSafeNormal(); w.D = (Aim | Fwd()) > .6 ? Aim : Fwd(); w.Roll = E.Roll; w.T = 0; w.bHit = false; w.bRed = Red; Waves.Add(w); DG.A->Pool(TEXT("wave"), 3, w.P, 1.f); DG.Fx->Glint(w.P, .8f, C); }
	else if (E.E == "sink") { DG.A->Play("sink", G, 1.f); DG.Fx->Sink(Pos); }
	else if (E.E == "erupt") { DG.A->Play("erupt", G, 1.f); DG.Fx->Erupt(G); DG.Game->Shake(.7f); }
	else if (E.E == "cut" || E.E == "eat" || E.E == "burst" || E.E == "kneel" || E.E == "fade") DG.Game->CineEv(E.E);
}
bool ADuelBoss::ThrustThreat() const { if (!In("b_thrust") || bMikiri) return false; const FDuelEv* H = Act->FirstHit(); return ActT > H->T - .42f && ActT < H->T1 && !HitDone.Num(); }
bool ADuelBoss::SweepWindow() const { return In("b_sweep") && ActT > Act->FirstHit()->T - .30f && ActT < Act->Len - .25f; }
void ADuelBoss::Mikiri() { bMikiri = true; for (int32 i = 0; i < Act->Ev.Num(); i++) HitDone.Add(i); Homing = 0; Q.Reset(); }
void ADuelBoss::MikiriStomp()
{
	FVector A, B; BladeNow(0, A, B); const FVector P = FMath::Lerp(A, B, .7); DG.Fx->Deflect(FVector(P.X, P.Y, FMath::Max(P.Z, 14.0)), FVector::UpVector, 1.35f); DG.Fx->Slam(FVector(P.X, P.Y, 0), .7f, Phase == 2); DG.A->Pool(TEXT("deflect_big"), 4, P, 1.f); DG.A->Pool(TEXT("slam"), 3, P, .8f); DG.Game->Shake(.8f); DG.Game->Slow(.30f, .32f); DG.Game->Rumble(1, .2f); DG.Cam->Punch(3.f); Stop(.12f); Foe->Stop(.12f); bMikiri = false; AddPosture(33, true); Flash = .5f; if (Posture >= PostMax) { Break(); return; } St = EBoss::React; Stun = 1.05f; Start("b_def_x", .12f, .55f); Homing = 0; Q.Reset();
}
void ADuelBoss::OnDeflected(const FDuelHit& H)
{
	if (St == EBoss::Cine || St == EBoss::Deathblow || St == EBoss::Dead) return; const float V = (H.bRanged ? 2.2f : H.bEcho ? 6.f : 8.2f) * H.Post * (H.Per == 'T' ? 1.5f : 1.f); AddPosture(V, true); if (H.bRanged) { if (Posture >= PostMax) Posture = PostMax - 1; return; } Rig.Kick(FVector(-2.5, H.Dir == 'L' ? -5 : 5, H.Dir == 'D' ? 3 : 0)); Rig.Impulse(-Fwd() * 3000); if (Posture >= PostMax) { Break(); return; } if (H.bEcho) return;
	const FDuelEv* L = nullptr; if (Act) for (const FDuelEv& e : Act->Ev) if (e.E == "hit") L = &e; const bool bLast = Act && L && ActT >= L->T - .01f && !Q.Num(); if (bLast && !H.bHeavy && St == EBoss::Attack) { St = EBoss::React; Stun = Phase == 1 ? .50f : .36f; Start("b_def_x", .07f, .9f); Homing = 0; PushV(-Fwd() * 240); FlinchN = 0; }
}
void ADuelBoss::OnHitPlayer() { Hits++; if (DG.P->In("p_knock")) Q.Reset(); }
void ADuelBoss::OnPlayerHeal() { if (St == EBoss::Neutral && FMath::FRand() < (Phase == 1 ? .75f : .95f)) { const float D = DistTo(Foe); Think = 9; if (D > 520) Attack({ "b_iai" }); else if (D > 330) Attack({ "b_thrust" }); else Attack({ "b_a3","b_a1","b_a2" }); } }
void ADuelBoss::Hurt(float D) { HP -= D; DG.P->PipCharge = FMath::Min(1.f, DG.P->PipCharge + D * .012f); if (HP <= 0) { HP = 0; Posture = PostMax; Break(); } }
void ADuelBoss::Break() { if (St == EBoss::Broken) return; if (St == EBoss::Sunk) { SetReflOnly(false); SetMatV("Glow", FLinearColor(0, 0, 0)); Dissolve(0); } PZ = 0; St = EBoss::Broken; StT = 0; Q.Reset(); Echo.Reset(); bMikiri = false; Posture = PostMax; Start("b_break", .09f); Homing = 0; DG.Fx->PostureBreak(Chest()); DG.A->Play2D("posture_break", 1.f); DG.A->Duck(.55f, .9f); DG.Game->Shake(1.f); DG.Game->Slow(.22f, .55f); DG.Game->Rumble(1, .35f); DG.Cam->Punch(4.f); }
EHitRes ADuelBoss::ReceiveHit(const FDuelHit& H, ADuelFighter* By)
{
	if (St == EBoss::Cine || St == EBoss::Sunk || St == EBoss::Deathblow || St == EBoss::Dead || St == EBoss::Broken || In("b_sink")) return EHitRes::Miss; const FVector N = Flat(Foe->Pos - Pos).GetSafeNormal(); const FVector C = Chest(); FVector A, B; BladeNow(0, A, B); const FVector Cb = (H.P + C) * .5 + N * 34;
	if (H.Dir == 'K') { AddPosture(21, true); DG.A->Pool(TEXT("armor"), 3, C, 1.f); DG.A->Pool(TEXT("block"), 6, C, .5f); DG.Fx->Block(C + N * 30, N, false); DG.Game->Shake(.4f); Rig.Kick(FVector(-9, 0, 0)); Flash = .4f; Stop(.08f); if (Posture >= PostMax) Break(); else if (St == EBoss::Attack) { St = EBoss::React; Stun = .5f; Q.Reset(); Start("b_hit", .06f); } return EHitRes::Hit; }
	const bool Behind = FMath::Abs(AngTo(Foe->Pos)) > 115; bool Open = Behind; bool Armour = false;
	if (St == EBoss::Attack && Act) { const FDuelEv* L = nullptr; for (const FDuelEv& e : Act->Ev) if (e.E == "hit" || e.E == "wave") L = &e; Armour = !(L && !Q.Num() && ActT > L->T1 + .08f); Open = true; } if (St == EBoss::React) { if (In("b_def_x") || In("b_hit")) Open = FlinchN < (Phase == 1 ? 4 : 3); if (Act && (In("b_def_r") || In("b_def_l"))) Open = false; if (In("b_counter")) { Open = true; Armour = true; } } if (St == EBoss::Taunt) Open = true;
	if (!Open)
	{
		BlockN++; const bool bDef = BlockN >= NeedDef && !(H.Clip == "p_art_ichi"); Face(Foe->Pos, 30, .1f); DG.Game->Shake(.18f);
		if (bDef) { BlockN = 0; NeedDef = FMath::RandRange(Phase == 1 ? 3 : 2, 5); St = EBoss::React; Stun = 0; Start("b_def_x", .05f); Q = { FMath::FRand() < .5f ? FName("b_counter") : FMath::FRand() < .5f ? FName("b_saya1") : FName("b_a3"),"b_a1" }; if (FMath::FRand() < .4f) Q.Add("b_a4"); DG.Fx->Deflect(Cb, N, 1.05f, true); DG.A->Pool(TEXT("bossdeflect"), 5, Cb, 1.f); AddPosture(2, false); DG.Game->Shake(.45f); DG.Game->Rumble(.7f, .14f); return EHitRes::Deflect; }
		AddPosture((H.Clip == "p_art_ichi" ? 11.f : H.Clip == "p_art_whirl" ? 5.f : 3.6f) * H.Post, true); St = EBoss::React; Stun = 0; Start(H.Dir == 'L' ? "b_def_l" : "b_def_r", .06f); Homing = 6; Q.Reset(); PushV(-N * 120); DG.Fx->Block(Cb, N, false); DG.A->Pool(TEXT("block"), 6, Cb, .9f, .94f); DG.P->PipCharge = FMath::Min(1.f, DG.P->PipCharge + .012f); if (Posture >= PostMax) Break(); return EHitRes::Block;
	}
	const float D = 3.5f * H.Dmg * (Armour ? .62f : 1.f) * (Behind ? 1.15f : 1.f); AddPosture((Armour ? 2.f : 4.6f) * H.Post, true); Flash = .55f; Rig.Kick(FVector(-3.5, H.Dir == 'L' ? -5 : 5, 0) * (Armour ? .6f : 1.f)); DG.Fx->Blood(H.P * .6 + C * .4, (N * .5 + FVector(-N.Y, N.X, .2) * (H.Dir == 'L' ? -1 : 1)).GetSafeNormal(), 1.f); DG.A->Pool(TEXT("flesh"), 6, C, .9f, .92f); if (FMath::FRand() < .4f) DG.A->Pool(TEXT("armor"), 3, C, .5f); Stop(.04f); FlinchT = 0; Hurt(D); if (St == EBoss::Broken) return EHitRes::Hit; if (Posture >= PostMax) { Break(); return EHitRes::Hit; }
	if (!Armour && St != EBoss::Taunt) { FlinchN++; if (FlinchN <= (Phase == 1 ? 4 : 3)) { St = EBoss::React; Stun = .16f; Start("b_hit", .06f); Homing = 0; PushV(-N * 150); Q.Reset(); } else { St = EBoss::React; Stun = 0; Q = { "b_counter" }; } } return EHitRes::Hit;
}
void ADuelBoss::OnHitResult(const FDuelEv& E, EHitRes R, const FDuelHit& H) { if (R == EHitRes::Hit) DmgDealt += H.Dmg; }
void ADuelBoss::ToolHit(int32 T, const FVector& P)
{
	if (St == EBoss::Cine || St == EBoss::Sunk || St == EBoss::Deathblow || St == EBoss::Dead || St == EBoss::Broken) return; const FVector N = Flat(Foe->Pos - Pos).GetSafeNormal(); const bool Air = In("b_leap") && ActT > .3f && ActT < 1.f;
	if (T == 1) { DG.Fx->Burst(P, FLinearColor(1.f, .75f, .35f)); if (Air || St != EBoss::Attack || (Act && Act->FirstHit() && ActT < Act->FirstHit()->T - .1f)) { St = EBoss::React; Stun = .95f; Q.Reset(); Start("b_hit", .08f, .5f); PZ = 0; AddPosture(6, true); FlinchN = 0; if (Posture >= PostMax) Break(); } return; }
	if (Air) { St = EBoss::React; Stun = .8f; Q.Reset(); Start("b_hit", .1f, .55f); AddPosture(16, true); Hurt(3); DG.Fx->Blood(P, N, .8f); DG.A->Pool(TEXT("flesh"), 6, P, .9f); if (St != EBoss::Broken && Posture >= PostMax) Break(); return; } if (St == EBoss::Neutral) { AddPosture(3, false); St = EBoss::React; Stun = 0; Start("b_def_r", .06f); DG.Fx->Block(P, N, false); DG.A->Pool(TEXT("block"), 6, P, .7f, 1.3f); } else { Hurt(1.2f); DG.Fx->Blood(P, N, .4f); DG.A->Pool(TEXT("flesh"), 6, P, .6f); }
}
FDuelThreat ADuelBoss::NextHit() const
{
	FDuelThreat R; if (Act && !bMikiri && (St == EBoss::Attack || In("b_counter"))) for (int32 i = 0; i < Act->Ev.Num(); i++) { const FDuelEv& e = Act->Ev[i]; if (e.E != "hit" || HitDone.Contains(i) || e.T1 < ActT) continue; const float T = (e.T - ActT) / ActRate + ActHold + FMath::Max(HitStop, 0.f); if (T < R.T) { R.T = T; R.T1 = (e.T1 - ActT) / ActRate; R.Per = e.Per; R.bHeavy = e.bHeavy; } }
	const double Vt = Now - EchoDelay; for (const FEcho& e : Echo) if (!e.bHit && e.T1 > Vt && e.T0 - Vt < R.T) { R = FDuelThreat(); R.T = e.T0 - Vt; R.T1 = e.T1 - Vt; } for (const FWave& w : Waves) if (!w.bHit) { const float T = (((Foe->Pos - w.P) | w.D) - 40) / 1750; if (T > -.02f && T < R.T) { R = FDuelThreat(); R.T = T; R.T1 = T + .05f; } } for (const FRing& r : Rings) if (!r.bHit) { const float T = (Flat(Foe->Pos - r.P).Size() - 20 - r.R) / r.V; if (T > -.02f && T < R.T) { R = FDuelThreat(); R.T = T; R.T1 = T + .05f; R.bRing = true; } } if (St == EBoss::Sunk && Sub == 1) { const float T = .56f - StT + .06f; if (T < R.T) { R.T = T; R.T1 = T + .15f; } } return R;
}
