#include "DuelPlayer.h"
#include "DuelBoss.h"
#include "DuelGame.h"
#include "DuelArena.h"
#include "DuelAudio.h"
#include "DuelFx.h"
#include "DuelCamera.h"
using namespace Duel;
void ADuelPlayer::Setup() { InitFighter(false, 1.f); TrailC = FLinearColor(.86f, .93f, 1.f); ResetP(true); }
void ADuelPlayer::ResetP(bool bFull)
{
	HP = HPMax = 100; LagHP = 100; PostMax = 100; Posture = 0; bAir = bGuard = bSprint = bDead = false; Combo = 0; HealLeft = 0; IFrame = 0; Buf = FBuf(); PZ = VZ = 0; Act = nullptr; Rig.StopAction(.01f); Rig.SetStance("p_idle"); bCine = false; LookW = 1; DblT = -1; Spam = 0; bRootMotion = true; bLocked = true; Chain = 0; HitStop = 0;
	if (bFull) { Gourd = GourdMax; Emblems = 15; Pips = 1; PipCharge = 0; NDeflect = NBlock = NHitTaken = NMikiri = NJump = 0; }
}
bool ADuelPlayer::Can(ECancel C) const
{
	if (bDead || bCine) return false; if (!Act || bUpper) return bUpper && (In("p_heal") || In("p_throw")) ? (C == CDodge || C == CGuard || C == CMove || C == CJump) && ActT > (In("p_heal") ? .15f : .30f) : true;
	const FDuelEv* H = Act->FirstHit(); const float T = ActT; const FName N = Act->Name; const FString S = N.ToString();
	if (S.StartsWith(TEXT("p_def_"))) return C == CGuard ? T > .03f : C == CMove ? T > Act->Rec : T > .09f;
	if (N == "p_blk") return C == CGuard ? true : C == CMove ? T > Act->Rec : T > .16f;
	if (S.StartsWith(TEXT("p_dodge"))) return C == CAttack ? T > .20f : C == CGuard ? T > .22f : C == CMove ? T > Act->Rec : T > .33f;
	if (S.StartsWith(TEXT("p_hit"))) return C == CGuard ? T > .20f : C == CDodge ? T > .24f : T > Act->Rec;
	if (N == "p_knock") return (C == CDodge || C == CGuard) ? T > .78f : T > Act->Rec; if (N == "p_gbreak") return (C == CDodge || C == CJump) ? T > .62f : T > Act->Rec; if (N == "p_deflected") return C == CGuard ? T > .11f : C == CDodge ? T > .16f : T > Act->Rec;
	if (N == "p_mikiri") return C == CAttack || C == CGuard || C == CDodge ? T > .42f : T > Act->Rec; if (N == "p_dblow" || N == "p_final" || N == "p_die") return false; if (N == "p_res") return T > Act->Rec; if (N == "p_land") return true;
	if (H) { const FDuelEv* L = H; for (const FDuelEv& e : Act->Ev) if (e.E == "hit") L = &e; if (C == CGuard) return T < H->T - .06f || T > L->T1 + .015f; if (C == CDodge || C == CJump) return T < H->T - .10f || T > L->T1 + .05f; if (C == CAttack) return T > FMath::Min(Act->Chain, Act->Rec); return T > Act->Rec; }
	return T > Act->Rec;
}
void ADuelPlayer::DoGuardPress()
{   // the window shrinks when the button is mashed, exactly like the source material: 12, 8, 6, 4 frames
	if (LastPress > .5f) Spam = 0; else Spam++; static const float W[4] = { .200f,.133f,.100f,.067f }; DefWin = LastPress < .08f && Spam > 1 ? 0.f : W[FMath::Min(Spam, 3)]; GuardT = 0; LastPress = 0; DG.A->Pool(TEXT("cloth"), 5, Chest(), .35f, 1.2f);
}
float ADuelPlayer::DefWindow() const { return DefWin; }
void ADuelPlayer::TryActions(const FDuelInput& In_)
{
	const float BW = .25f; ADuelBoss* B = DG.B; const bool bFight = DG.Game->Fighting();
	if (Buf.Guard < .22f && bAir) { if (In("p_jump") || In("p_fall") || !Busy()) { Buf.Guard = 9; DoGuardPress(); } }
	else if (Buf.Guard < .22f && Can(CGuard)) { Buf.Guard = 9; if (Busy() && !In("p_blk") && !Act->Name.ToString().StartsWith(TEXT("p_def_"))) EndAct(.10f); if (bUpper) EndAct(.1f); DoGuardPress(); }
	if (In_.GuardHeld && !bGuard && Can(CGuard) && Busy() && !bAir && ActT > .3f && !Act->Name.ToString().StartsWith(TEXT("p_def_")) && !In("p_blk")) { EndAct(.14f); }
	if (Buf.Dodge < BW && Can(CDodge) && !bAir)
	{
		Buf.Dodge = 9; const bool Fw = WishDir.IsNearlyZero(.1) || (WishDir | (B->Pos - Pos).GetSafeNormal()) > .55;
		if (bFight && Fw && B->ThrustThreat() && DistTo(B) < 620 && FMath::Abs(AngTo(B->Pos)) < 80) { B->Mikiri(); Start("p_mikiri", .07f); IFrame = .5f; NMikiri++; bCine = false; HomeEnd = .16f; WarpTo = .2f; Warp = FMath::Clamp((DistTo(B) - 135) / 46.f, .2f, 5.f); return; }
		FName D = "p_dodge_f"; if (!WishDir.IsNearlyZero(.1)) { if (bLocked) { const float A = FMath::FindDeltaAngleDegrees(YawOf(B->Pos - Pos), YawOf(WishDir)); D = FMath::Abs(A) < 50 ? "p_dodge_f" : FMath::Abs(A) > 130 ? "p_dodge_b" : A > 0 ? "p_dodge_r" : "p_dodge_l"; const float Off = D == "p_dodge_f" ? 0 : D == "p_dodge_b" ? 180 : D == "p_dodge_r" ? 90 : -90; Yaw = YawOf(WishDir) - Off; } else Yaw = YawOf(WishDir); } else if (bLocked) D = "p_dodge_b";
		Start(D, .06f); Homing = 0; IFrame = .24f; DG.A->Pool(TEXT("dodge"), 4, Pos, .75f); DG.Fx->Dodge(Pos, -Dir(YawOf(WishDir.IsNearlyZero(.1) ? -Fwd() : WishDir))); return;
	}
	if (Buf.Jump < BW && Can(CJump) && !bAir) { Buf.Jump = 9; if (Act) EndAct(.08f); bAir = true; VZ = 575; PZ = 1; AirT = 0; bJumpKicked = false; Start("p_jump", .07f); bRootMotion = false; Vel = WishDir * FMath::Max(Vel.Size2D() * .9f, 360.f) * (WishDir.IsNearlyZero(.1) ? 0 : 1); DG.A->Pool(TEXT("dodge"), 4, Pos, .5f, 1.15f); DG.A->Pool(TEXT("splash"), 4, Pos, .4f, 1.2f); DG.Fx->Splash(Pos, .8f); return; }
	if (bAir)
	{
		const bool Near = DistTo(B) < 250 && bFight; if ((Buf.Jump < BW || Buf.Atk < BW) && Near && !bJumpKicked && B->SweepWindow()) { Buf.Jump = Buf.Atk = 9; bJumpKicked = true; Start("p_jumpkick", .06f); bRootMotion = false; VZ = 260; Vel = (B->Pos - Pos).GetSafeNormal2D() * 330; return; }
		if (Buf.Atk < BW && !In("p_airatk") && !In("p_jumpkick") && AirT > .12f) { Buf.Atk = 9; Start("p_airatk", .09f); bRootMotion = false; if (bLocked) Vel = Vel * .5f + (B->Pos - Pos).GetSafeNormal2D() * FMath::Clamp(DistTo(B) - 140, 0.f, 260.f); } if (Buf.Tool < BW && AirT > .1f && !In("p_airatk")) { Buf.Tool = 9; ThrowTool(); } return;
	}
	if (Buf.Atk < BW && Can(CAttack))
	{
		if (bFight && B->DeathblowReady() && DistTo(B) < 340) { Buf.Atk = 9; DG.Game->BeginDeathblow(); return; }
		Buf.Atk = 9; Homing = bLocked ? 16 : 0; if (!bLocked && !WishDir.IsNearlyZero(.1)) Yaw = YawOf(WishDir); if (bSprint && Vel.Size2D() > 560) { Start("p_sprintatk", .10f); Combo = 1; bSprint = false; } else { static const FName A[5] = { "p_atk1","p_atk2","p_atk3","p_atk4","p_atk5" }; const bool Cont = Act && !bUpper && Combo > 0 && (Act->Name.ToString().StartsWith(TEXT("p_atk")) || In("p_sprintatk") || In("p_art_ichi")); const int32 i = Cont ? Combo % 5 : 0; Start(A[i], Cont ? .10f : .08f); Combo = i + 1; } bWantThrust = true; return;
	}
	if (Buf.Art < BW && Can(CAttack)) { Buf.Art = 9; Homing = 14; Start(Art == 0 ? "p_art_ichi" : "p_art_whirl", .10f); Combo = 0; ArtFx = 0; return; }
	if (Buf.Heal < BW && Can(CItem) && !bGuard) { Buf.Heal = 9; if (Gourd > 0) { if (Busy()) EndAct(.1f); Start("p_heal", .14f, 1.12f, true); DG.A->Play("gourd", Chest(), .8f); B->OnPlayerHeal(); } else DG.A->Play2D("ui_no", .5f); return; }
	if (Buf.Tool < BW && Can(CItem)) { Buf.Tool = 9; ThrowTool(); }
}
void ADuelPlayer::ThrowTool() { const int32 Cost = Tool ? 3 : 1; if (Emblems < Cost) { DG.A->Play2D("ui_no", .5f); return; } Emblems -= Cost; Start("p_throw", .07f, 1.15f, true); }
void ADuelPlayer::OnEv(const FDuelEv& E)
{
	ADuelFighter::OnEv(E); const FName N = Act->Name;
	if (E.E == "drink") { Gourd--; HealLeft = 50; DG.A->Play("heal", Chest(), .8f); DG.Fx->Heal(Chest()); }
	else if (E.E == "throw") { const FVector P = BonePos("hand_l"); DG.Game->ThrowTool(P, Tool); }
	else if (E.E == "stomp") { DG.B->MikiriStomp(); }
	else if (E.E == "slam" && N == "p_art_ichi") { Posture = FMath::Max(0.f, Posture - 22); DG.Fx->Heal(Chest() - FVector(0, 0, 20)); }
	else if (E.E == "whoosh" && (N == "p_thrust" || N == "p_art_ichi")) DG.A->Play("dash", Pos, .4f, 1.2f);
	else if (E.E == "stab" || E.E == "twist" || E.E == "rip") DG.Game->DeathblowEv(E.E);
}
void ADuelPlayer::OnActEnd() { Homing = 9; bRootMotion = true; if (bAir) { Start("p_fall", .18f); bRootMotion = false; } }
void ADuelPlayer::Step(const FDuelInput& I, float Dt, float RealDt)
{
	auto T = [&](bool b, float& v) { v = b ? 0.f : v + RealDt; }; T(I.Atk, Buf.Atk); T(I.Dodge, Buf.Dodge); T(I.Jump, Buf.Jump); T(I.Heal, Buf.Heal); T(I.Tool, Buf.Tool); T(I.Art, Buf.Art); T(I.Guard, Buf.Guard);
	GuardT += Dt; LastPress += Dt; SinceDef += Dt; IFrame -= Dt; ChainT += Dt; if (ChainT > 1.6f) Chain = 0; DodgeHoldT = I.DodgeHeld ? DodgeHoldT + RealDt : 0; ADuelBoss* B = DG.B; WishDir = FVector::ZeroVector; const float MM = FMath::Min(I.Move.Size(), 1.f);
	if (MM > .15f) { const FRotator C(0, DG.Cam->ViewYaw(), 0); WishDir = (FRotationMatrix(C).GetScaledAxis(EAxis::X) * I.Move.Y + FRotationMatrix(C).GetScaledAxis(EAxis::Y) * I.Move.X).GetSafeNormal2D(); }
	if (!bDead && !bCine) TryActions(I);
	// hold the attack button to turn the first cut into a thrust
	if (bWantThrust && In("p_atk1") && ActT > .135f) { if (I.AtkHeld) { const float D = DistTo(B); Start("p_thrust", .13f); (void)D; } bWantThrust = false; } if (!I.AtkHeld) bWantThrust = false;
	bGuard = I.GuardHeld && !bAir && !bDead && !bCine && (!Busy() || In("p_blk") || (Act && Act->Name.ToString().StartsWith(TEXT("p_def_")))) && !(bUpper && In("p_heal")); if (!bGuard && GuardT < FMath::Max(DefWin, .10f) && !Busy() && !bAir && !bDead) bGuard = true;
	bSprint = !bGuard && !Busy() && !bUpper && !bAir && DodgeHoldT > .28f && MM > .3f && !bCine;
	if (bAir)
	{
		AirT += LocalDt; VZ -= 1320 * LocalDt; PZ += VZ * LocalDt; if (PZ <= 0 && VZ < 0) { PZ = 0; VZ = 0; bAir = false; bRootMotion = true; Homing = 9; if (!bDead) Start("p_land", .06f); DG.A->Pool(TEXT("land"), 4, Pos, .6f); DG.A->Pool(TEXT("splash"), 4, Pos, .35f); DG.Fx->Splash(Pos, .95f); }
	}
	else if (!Busy() && !bDead)
	{
		float Sp = bGuard ? 205 : bUpper && In("p_heal") ? 165 : bSprint ? 760 : 485; Sp *= MM < .6f && !bSprint ? .5f : 1.f; const FVector Tg = WishDir * (MM > .15f ? Sp : 0); if (bAutoWalk) { Vel = Damp(Vel, CineVel, 7.f, LocalDt); if (!CineVel.IsNearlyZero()) Yaw = AngDamp(Yaw, YawOf(CineVel), 8, LocalDt); } else Vel = Damp(Vel, Tg, bSprint ? 7.f : Tg.IsNearlyZero() ? 13.f : 11.f, LocalDt);
		if (bAutoWalk) {} else if (bLocked && !bSprint && !DG.Game->bWalkIn) Face(B->Pos, 14, LocalDt); else if (!WishDir.IsNearlyZero(.1)) Yaw = AngDamp(Yaw, YawOf(WishDir), 11, LocalDt); if (In("p_land") && ActT > .10f) EndAct(.2f);
	}
	if (Busy() && In("p_land") && MM > .2f && ActT > .06f) { EndAct(.18f); } if (Busy() && MM > .2f && Can(CMove) && !In("p_land") && !bAir && !bDead) { Homing = 9; EndAct(.24f); }
	if (!Act || bUpper) Rig.SetStance(bGuard ? "p_guard" : bSprint ? "p_carry" : DG.Game->Fighting() && Flat(Vel).Size() < 520 ? "p_idle_c" : "p_idle", bGuard ? 26.f : 8.f);
	const FVector LV = FQuat(FVector::UpVector, FMath::DegreesToRadians(-Yaw)).RotateVector(Vel); FVector Ln(0, 0, 0); if (!Busy() && !bAir) { Ln.X = LV.X * .011f * (bSprint ? 1.35f : .8f); Ln.Y = LV.Y * .009f; } Rig.Lean = Damp(Rig.Lean, Ln, 9, LocalDt);
	LookPt = B->Chest() + FVector(0, 0, 20); LookW = Damp(LookW, bDead || bCine || !bLocked || bSprint ? 0.f : Busy() ? .35f : .85f, 8, Dt);
	if (HealLeft > 0) { const float A = FMath::Min(HealLeft, 90 * Dt); HealLeft -= A; HP = FMath::Min(HP + A, HPMax); }
	// posture recovery: never while swinging, sprinting or staggered; far faster with the guard raised, slower when wounded
	{ const float V = HP / HPMax; const float K = V > .75f ? 1.f : V > .5f ? .66f : V > .25f ? .36f : .14f; const bool Idle = !Busy() && !bAir && !bSprint; if (Idle && PostT > .95f) Posture = FMath::Max(0.f, Posture - (bGuard ? 34.f : 11.f) * K * Dt); }
	Common(Dt, RealDt); Pos = DG.Arena->Clamp(Pos, ADuelArena::Radius, DG.Game->LaneOpen());
	if (HP < 30 && !bDead && (BreathT -= RealDt) < 0) { BreathT = 2.6f; DG.A->Pool2D(TEXT("breath"), 4, .30f); }
}
void ADuelPlayer::React(const FDuelHit& H, bool bHeavy)
{
	const FVector Away = Flat(Pos - H.From).GetSafeNormal(); Yaw = YawOf(-Away); if (bHeavy) { Start("p_knock", .05f); IFrame = 1.0f; PushV(Away * 260); } else { Start(H.Dir == 'L' ? "p_hit_l" : "p_hit_r", .04f); PushV(Away * 420); IFrame = .16f; } Homing = 0; Combo = 0; if (bAir) { bAir = false; PZ = 0; VZ = 0; } bRootMotion = true;
}
EHitRes ADuelPlayer::ReceiveHit(const FDuelHit& H, ADuelFighter* By)
{
	ADuelBoss* B = DG.B; if (bDead || bCine || DG.Game->GodMode()) return EHitRes::Miss; if (H.Per == 'S' && PZ > 38) { NJump++; return EHitRes::Miss; } if (IFrame > 0) return EHitRes::Miss;
	const FVector N = Flat(H.From - Pos).GetSafeNormal(); const bool Facing = FMath::Abs(AngTo(H.From)) < 105; FVector A, Bb, P1, P2, HA, HB; BladeNow(0, A, Bb); FVector C = H.P; if (!H.bRanged && !H.bEcho) { B->BladeNow(H.bSaya, HA, HB); FMath::SegmentDistToSegmentSafe(A, Bb, HA, HB, P1, P2); C = (P1 + P2) * .5; } else C = (A + Bb) * .5; const FVector Ct = Pos + FVector(0, 0, PZ + 118) + N * 42; if (FVector::Dist(C, Ct) > 62) C = Ct + (C - Ct).GetClampedToMaxSize(62);
	const bool DefOk = Facing && GuardT <= DefWin && (bGuard || GuardT < DefWin) && !(Busy() && !In("p_blk") && !(bAir && (In("p_jump") || In("p_fall"))) && !Act->Name.ToString().StartsWith(TEXT("p_def_"))) && H.Per != 'S';
	if (DefOk)
	{
		NDeflect++; Chain = ChainT < 1.6f ? Chain + 1 : 1; ChainT = 0; SinceDef = 0; Spam = 0; LastPress = 9; const bool Big = H.bHeavy || H.Per == 'T'; AddPosture(4.5f * H.Post, false); const TCHAR* D = H.Dir == 'R' ? TEXT("p_def_l") : H.Dir == 'L' ? TEXT("p_def_r") : H.Dir == 'D' ? TEXT("p_def_u") : H.Dir == 'U' ? TEXT("p_def_d") : (NDeflect & 1) ? TEXT("p_def_r") : TEXT("p_def_l"); const bool Mv = Vel.Size2D() > 150 && !bAir; Start(D, .045f, 1.f, Mv); if (bAir) { bRootMotion = false; VZ = FMath::Max(VZ, 120.f); } Homing = 14; HomeEnd = .1f; PushV(-N * (Big ? 330 : 150)); Rig.Kick(FVector(-3, H.Dir == 'L' ? 5 : -5, 0) * (Big ? 1.7f : 1.f)); Rig.Impulse(-N * 5200);
		DG.Fx->Deflect(C, (N + FVector(0, 0, .25)).GetSafeNormal(), Big ? 1.32f : 1.f); if (H.bEcho) { DG.Fx->EchoHit(C); DG.A->Pool(TEXT("echo"), 4, C, .9f); } if (H.bSaya) DG.A->Pool(TEXT("saya"), 5, C, .7f); DG.A->Pool(TEXT("deflect"), 8, C, Big ? 1.f : .95f, 1.f + .012f * FMath::Min(Chain, 8)); if (Big) DG.A->Pool(TEXT("deflect_big"), 4, C, 1.f); DG.A->Pool(TEXT("splash"), 4, Pos, .22f); const float HS = Big ? .085f : .055f; Stop(HS); if (By && !H.bRanged && !H.bEcho) By->Stop(HS); DG.Game->Shake(Big ? .55f : .30f); DG.Game->Rumble(Big ? .9f : .6f, .12f); DG.Cam->Punch(Big ? 2.4f : 1.3f); B->OnDeflected(H); return EHitRes::Deflect;
	}
	if (bGuard && Facing && H.Per == 0)
	{
		NBlock++; Chain = 0; AddPosture(19.f * H.Post, true); PushV(-N * (H.bHeavy ? 620 : 380)); Rig.Kick(FVector(-6, H.Dir == 'L' ? 7 : -7, 0)); DG.Fx->Block(C, N, H.bSaya); DG.A->Pool(TEXT("block"), 6, C, .95f); if (H.bSaya) DG.A->Pool(TEXT("saya"), 5, C, .8f); if (H.bEcho) DG.A->Pool(TEXT("echo"), 4, C, .7f); Stop(.05f); if (By && !H.bRanged && !H.bEcho) By->Stop(.05f); DG.Game->Shake(.24f); DG.Game->Rumble(.45f, .1f);
		if (Posture >= PostMax) { Posture = PostMax * .55f; Start("p_gbreak", .06f); bGuard = false; DG.Fx->PostureBreak(C); DG.A->Play("guard_break", C, 1.f); DG.Game->Shake(.8f); DG.Game->Slow(.35f, .35f); HP = FMath::Max(1.f, HP - 4); } else { Start("p_blk", .05f); Homing = 14; HomeEnd = .1f; } return EHitRes::Block;
	}
	const float D = H.Dmg * (H.Per ? 34.f : 29.f) * (In("p_gbreak") ? 1.3f : 1.f) * DG.Game->DmgMul(); HP -= D; NHitTaken++; Chain = 0; HealLeft = 0; AddPosture(9 * H.Post, false); Flash = .8f; DG.Fx->Blood(Chest() + N * 14, (-N + (H.Dir == 'L' ? Right() : -Right()) * .6 + FVector(0, 0, .15)).GetSafeNormal(), H.bHeavy ? 1.5f : 1.1f); DG.A->Pool(TEXT("flesh"), 6, Chest(), 1.f); DG.A->Duck(.35f, .2f); const float HS = H.bHeavy || H.Per ? .11f : .075f; Stop(HS); if (By && !H.bRanged && !H.bEcho) By->Stop(HS); DG.Game->Shake(H.bHeavy ? .9f : .6f); DG.Game->Rumble(1.f, .2f); DG.Game->HurtFlash(H.bHeavy ? 1.f : .7f); B->OnHitPlayer();
	if (HP <= 0) { HP = 0; Die(); return EHitRes::Hit; } React(H, H.bHeavy || H.Per != 0); return EHitRes::Hit;
}
void ADuelPlayer::Die() { bDead = true; bGuard = false; bAir = false; PZ = 0; HealLeft = 0; Start("p_die", .08f); bHoldLast = true; Homing = 0; bRootMotion = true; DG.Game->OnPlayerDeath(); }
void ADuelPlayer::Resurrect() { bDead = false; HP = 50; LagHP = 50; Posture = 0; Pips--; IFrame = 2.2f; Start("p_res", .10f); Homing = 0; DG.Fx->Resurrect(Pos + FVector(0, 0, 90)); }
void ADuelPlayer::OnHitResult(const FDuelEv& E, EHitRes R, const FDuelHit& H)
{
	if (R == EHitRes::Miss) return; if (R == EHitRes::Hit) { Stop(H.Dmg > 1.3f ? .085f : .055f); DG.Game->Shake(.22f); DG.Game->Rumble(.35f, .08f); } else Stop(.045f);
	if (R == EHitRes::Deflect) { Start("p_deflected", .05f); Homing = 0; Combo = 0; PushV(-Fwd() * 330); AddPosture(9, true); if (Posture >= PostMax) { Posture = PostMax * .55f; Start("p_gbreak", .06f); DG.A->Play("guard_break", Chest(), 1.f); DG.Fx->PostureBreak(Chest()); } }
}
