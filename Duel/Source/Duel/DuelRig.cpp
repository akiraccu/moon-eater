#include "DuelRig.h"
#include "Engine/SkeletalMesh.h"
#include "ReferenceSkeleton.h"
using namespace Duel;

void FDuelRig::Init(UPoseableMeshComponent* InMesh)
{
	Mesh = InMesh; const USkeletalMesh* SK = Cast<USkeletalMesh>(Mesh->GetSkinnedAsset()); const FReferenceSkeleton& R = SK->GetRefSkeleton(); const int32 N = R.GetNum();
	Ref = R.GetRefBonePose(); Local = Ref; Comp.SetNum(N); Parent.SetNum(N); Names.SetNum(N); Kind.SetNumZeroed(N); Off.SetNum(N);
	for (int32 i = 0; i < N; i++) { Parent[i] = R.GetParentIndex(i); Names[i] = R.GetBoneName(i); Index.Add(Names[i], i); }
	iPelvis = Find("pelvis"); for (int32 k = 0; k < 5; k++) iSp[k] = Find(*FString::Printf(TEXT("spine_0%d"), k + 1)); iNeck[0] = Find("neck_01"); iNeck[1] = Find("neck_02"); iHead = Find("head"); Wpn[0] = Find("wpn_r"); Wpn[1] = Find("wpn_l");
	TMap<FString, int32> GI;
	for (int32 i = 0; i < N; i++)
	{
		const FString S = Names[i].ToString(); const int32 P = Parent[i];
		if (S.StartsWith(TEXT("p_")) || S.StartsWith(TEXT("b_")))
		{
			Kind[i] = 4; TArray<FString> T; S.ParseIntoArray(T, TEXT("_")); const FString G = T[0] + TEXT("_") + T[1]; const int32 Col = FCString::Atoi(*T[2]), Row = FCString::Atoi(*T[3]);
			int32* g = GI.Find(G); if (!g) { FGroup X; X.Name = G; g = &GI.Add(G, Groups.Add(X)); }
			FGroup& X = Groups[*g]; if (Row == 0) { FChain C; C.Group = *g; C.Col = Col; X.Ch.Add(Chains.Add(C)); } for (int32 ci : X.Ch) if (Chains[ci].Col == Col) Chains[ci].B.Add(i);
			continue;
		}
		if (i == 0 || i == iPelvis) Kind[i] = 0; else if (S.StartsWith(TEXT("thigh_"))) Kind[i] = 1; else if (S.StartsWith(TEXT("spine_"))) Kind[i] = 2; else if (S == TEXT("clavicle_l")) Kind[i] = 5; else if (S.StartsWith(TEXT("ik_"))) Kind[i] = 1; else if (P >= 0) Kind[i] = Kind[P] == 2 ? 3 : Kind[P];
	}
	auto Cfg = [&](const TCHAR* G, float St, float Da, float Gr, float Wi, float Ra, float Tip, int32 Co, bool Cl = false) { if (int32* g = GI.Find(G)) { FGroup& X = Groups[*g]; X.Stiff = St; X.Dampen = Da; X.Grav = Gr; X.Wind = Wi; X.Rad = Ra; X.Tip = Tip; X.Collide = Co; X.bClosed = Cl; } };
	Cfg(TEXT("p_coat"), .030f, .050f, 1.f, .8f, 3.f, 0, 1); Cfg(TEXT("p_scarf0"), .004f, .022f, .62f, 1.9f, 2.f, 0, 1); Cfg(TEXT("p_scarf1"), .004f, .022f, .62f, 2.1f, 2.f, 0, 1); Cfg(TEXT("p_hair"), .03f, .03f, 1.f, 1.f, 2.f, 0, 1);
	Cfg(TEXT("b_hak"), .048f, .065f, 1.1f, .5f, 4.f, 0, 1, true); Cfg(TEXT("b_tas"), .10f, .05f, 1.3f, .15f, 4.f, 0, 1); Cfg(TEXT("b_shide0"), .02f, .03f, .8f, 1.6f, 1.f, 0, 1); Cfg(TEXT("b_shide1"), .02f, .03f, .8f, 1.6f, 1.f, 0, 1);
	Cfg(TEXT("b_hao"), .018f, .060f, .75f, 1.6f, 4.f, 0, 1); Cfg(TEXT("b_slv"), .035f, .06f, .9f, .9f, 2.f, 0, 1); Cfg(TEXT("b_hair"), .020f, .060f, .70f, 1.5f, 3.f, 0, 1); Cfg(TEXT("b_lock"), .030f, .06f, .9f, 1.0f, 2.f, 0, 1);
	for (FChain& C : Chains) { for (int32 k = 0; k < C.B.Num(); k++) C.L.Add(k + 1 < C.B.Num() ? Ref[C.B[k + 1]].GetTranslation().Size() : (C.L.Num() ? C.L.Last() : 12.f)); C.TipLocal = C.B.Num() > 1 ? Ref[C.B.Last()].GetTranslation() : FVector(0, 0, 0); if (C.TipLocal.IsNearlyZero()) C.TipLocal = FVector(12, 0, 0); C.P.SetNum(C.B.Num() + 1); C.O.SetNum(C.B.Num() + 1); }
	auto Cap = [&](const TCHAR* a, const TCHAR* b, float r) { const int32 x = Find(a), y = Find(b); if (x >= 0 && y >= 0) Caps.Add({ x,y,r }); };
	const bool bBoss = GI.Contains(TEXT("b_hak")); const float Lg = bBoss ? 1.12f : 1.f;
	Cap(TEXT("pelvis"), TEXT("spine_03"), 15.5f); Cap(TEXT("spine_03"), TEXT("spine_05"), 16.5f); Cap(TEXT("thigh_l"), TEXT("calf_l"), 10.5f * Lg); Cap(TEXT("thigh_r"), TEXT("calf_r"), 10.5f * Lg); Cap(TEXT("calf_l"), TEXT("foot_l"), 8.f * Lg); Cap(TEXT("calf_r"), TEXT("foot_r"), 8.f * Lg); Cap(TEXT("neck_01"), TEXT("head"), 10.f); Cap(TEXT("upperarm_l"), TEXT("lowerarm_l"), 6.5f); Cap(TEXT("upperarm_r"), TEXT("lowerarm_r"), 6.5f); Cap(TEXT("foot_l"), TEXT("ball_l"), 7.f); Cap(TEXT("foot_r"), TEXT("ball_r"), 7.f);
	Prev = Local; Prev2 = Local; UE_LOG(LogDuel, Display, TEXT("Rig %s: %d bones, %d chains, %d groups"), *SK->GetName(), N, Chains.Num(), Groups.Num());
}
const TArray<int16>& FDuelRig::MapOf(const FDuelClip* C) const
{
	if (const TArray<int16>* M = Maps.Find(C)) return *M; TArray<int16> M; M.Init(-1, Names.Num()); for (int32 i = 0; i < C->Bones.Num(); i++) { const int32 b = Find(C->Bones[i]); if (b >= 0) M[b] = i; } return Maps.Add(C, MoveTemp(M));
}
void FDuelRig::SamplePose(const FDuelClip* C, float T, TArray<FTransform>& Out) const
{
	const TArray<int16>& M = MapOf(C); Out.SetNum(Names.Num(), EAllowShrinking::No); if (C->bLoop) T = FMath::Fmod(T, C->Len); FVector P; FQuat Q;
	for (int32 i = 0; i < Names.Num(); i++) { if (M[i] >= 0 && i > 0) { C->Sample(T, M[i], P, Q); Out[i] = FTransform(Q, P); } else Out[i] = i ? Ref[i] : FTransform::Identity; }
}
static void BlendInto(TArray<FTransform>& A, const TArray<FTransform>& B, float W) { if (W <= 0) return; for (int32 i = 0; i < A.Num(); i++) { FTransform X; X.Blend(A[i], B[i], W); A[i] = X; } }
void FDuelRig::SetStance(FName N, float Rate)
{
	const FDuelClip* C = Clip(N); if (!C) return; for (FStance& S : Stances) S.Rate = Rate; if (Stances.Num() && Stances.Last().C == C) return;
	FStance S; S.C = C; S.Rate = Rate; S.W = Stances.Num() ? 0.f : 1.f; const int32 I = Stances.IndexOfByPredicate([&](const FStance& x) { return x.C == C; }); if (I != INDEX_NONE) { S = Stances[I]; S.Rate = Rate; Stances.RemoveAt(I); } Stances.Add(S);
}
/** legs from one pose, upper body from another; the upper body keeps its own component-space aim so the sword line never wobbles with the hips */
void FDuelRig::Layer(const TArray<FTransform>& Lg, const TArray<FTransform>& Up, float W, TArray<FTransform>& Out) const
{
	Out = Up; if (W <= .001f) return; const FTransform PL = Lg[iPelvis], PU = Up[iPelvis]; FTransform PB; PB.Blend(PU, PL, W); Out[iPelvis] = PB;
	for (int32 i = 1; i < Out.Num(); i++) if (Kind[i] == 1) { FTransform X; X.Blend(Up[i], Lg[i], W); Out[i] = X; }
	FQuat CU = PU.GetRotation(), CO = PB.GetRotation(); static const float F[5] = { .45f,.75f,.92f,1.f,1.f };
	for (int32 k = 0; k < 5; k++) { const int32 b = iSp[k]; CU = CU * Up[b].GetRotation(); const FQuat Natural = CO * Up[b].GetRotation(); const FQuat Want = FQuat::Slerp(Natural, CU, F[k]); Out[b].SetRotation((CO.Inverse() * Want).GetNormalized()); CO = Want; }
}
void FDuelRig::BasePose(float Dt, const FVector& Vel, TArray<FTransform>& Out)
{
	// stance blend stack
	float Sum = 0; for (int32 i = 0; i < Stances.Num(); i++) { FStance& S = Stances[i]; S.T += Dt; const bool bTop = i == Stances.Num() - 1; S.W = Damp(S.W, bTop ? 1.f : 0.f, S.Rate, Dt); Sum += S.W; } Stances.RemoveAll([&](const FStance& S) { return S.W < .004f && S.C != Stances.Last().C; });
	float Acc = 0; for (const FStance& S : Stances) { SamplePose(S.C, S.T, Acc == 0 ? A : Tmp); if (Acc > 0) BlendInto(A, Tmp, S.W / (Acc + S.W)); Acc += S.W; }
	if (Act && bUpperOnly) SamplePose(Act, StanceBob, A);
	SmVel = Damp(SmVel, Vel, 14.f, Dt); const float Sp = SmVel.Size2D(); Moving = Damp(Moving, Sst(20.f, 130.f, Sp), 16.f, Dt); if (Moving < .003f) { Out = A; LocoPhase = 0; return; }
	// eight directions, two speeds, all sampled at the same foot phase
	static const TCHAR* DN[8] = { TEXT("fwd"),TEXT("fwd_right"),TEXT("right"),TEXT("bwd_right"),TEXT("bwd"),TEXT("bwd_left"),TEXT("left"),TEXT("fwd_left") }; static const FDuelClip* W8[8] = {}; static const FDuelClip* J8[8] = {}; if (!W8[0]) for (int32 k = 0; k < 8; k++) { W8[k] = Clip(*(FString(TEXT("walk_")) + DN[k])); J8[k] = Clip(*(FString(TEXT("jog_")) + DN[k])); }
	float An = FMath::Fmod(YawOf(SmVel) + 360.f, 360.f) / 45.f; const int32 I0 = (int32)An % 8, I1 = (I0 + 1) % 8; const float U = An - FMath::FloorToFloat(An); const float Jg = Sst(230.f, 430.f, Sp);
	auto CycleLen = [&](const FDuelClip* C) { return C->Speed * C->Len / C->Cyc; }; const float Stride = FMath::Lerp(FMath::Lerp(CycleLen(W8[I0]), CycleLen(W8[I1]), U), FMath::Lerp(CycleLen(J8[I0]), CycleLen(J8[I1]), U), Jg);
	const float RateF = FMath::Clamp(Sp / Stride, .55f, 2.6f); LocoPhase = FMath::Frac(LocoPhase + Dt * RateF); auto S = [&](const FDuelClip* C, TArray<FTransform>& O) { SamplePose(C, FMath::Frac(C->T0 + LocoPhase / C->Cyc) * C->Len, O); };
	if (Jg < .999f) { S(W8[I0], B); if (U > .01f) { S(W8[I1], Tmp); BlendInto(B, Tmp, U); } } if (Jg > .001f) { S(J8[I0], C1); if (U > .01f) { S(J8[I1], Tmp); BlendInto(C1, Tmp, U); } if (Jg >= .999f) B = C1; else BlendInto(B, C1, Jg); }
	Layer(B, A, Moving, Out);
	// a run needs the free arm and some shoulder counter-swing
	if (!(Act && bUpperOnly)) { const float Run = Sst(480.f, 680.f, Sp) * Moving; if (Run > 0) for (int32 i = 0; i < Out.Num(); i++) if (Kind[i] == 5 && i != Wpn[1]) { FTransform X; X.Blend(Out[i], B[i], Run * .85f); Out[i] = X; } const FQuat Sway(FVector::UpVector, FMath::Sin(LocoPhase * 2 * PI) * .10f * Moving * Jg); Out[iSp[2]].SetRotation(Out[iSp[2]].GetRotation() * FQuat(Out[iSp[2]].GetRotation().UnrotateVector(FVector::ForwardVector), FMath::Sin(LocoPhase * 2 * PI) * .07f * Moving * Jg)); }
}
void FDuelRig::Play(const FDuelClip* C, float Blend, bool bUpper, float) { Act = C; bUpperOnly = bUpper; BlendLen = Blend; bWantInert = true; }
void FDuelRig::StopAction(float Blend) { if (!Act) return; Act = nullptr; bUpperOnly = false; BlendLen = Blend; bWantInert = true; }

/** quintic inertialisation (position offset decays with its own velocity) */
static float Quint(float X0, float V0, float T, float T1)
{
	if (X0 <= 1e-6f) return 0; if (V0 > 0) V0 = 0; if (V0 != 0) T1 = FMath::Min(T1, -5 * X0 / V0); if (T >= T1 || T1 < 1e-4f) return 0; const float T2 = T1 * T1, T3 = T2 * T1, T4 = T3 * T1, T5 = T4 * T1; float A0 = (-8 * V0 * T1 - 20 * X0) / T2; if (A0 < 0) A0 = 0;
	const float A = -(A0 * T2 + 6 * V0 * T1 + 12 * X0) / (2 * T5), B = (3 * A0 * T2 + 16 * V0 * T1 + 30 * X0) / (2 * T4), C = -(3 * A0 * T2 + 12 * V0 * T1 + 20 * X0) / (2 * T3); return ((((A * T + B) * T + C) * T + A0 * .5f) * T + V0) * T + X0;
}
void FDuelRig::Update(float Dt, float RealDt, float ActT, const FVector& Vel, const FTransform& MeshWorld, const FVector* LookAt, float LookW)
{
	World = MeshWorld; const int32 N = Names.Num(); static TArray<FTransform> Tgt; StanceBob = ActT; const FDuelClip* Full = (Act && !bUpperOnly) ? Act : nullptr;
	if (Full) { SamplePose(Full, ActT, Tgt); SmVel = Vel; Moving = 0; for (FStance& S : Stances) S.T += Dt; for (int32 i = 0; i < Stances.Num() - 1; i++) Stances[i].W *= .8f; if (Stances.Num()) Stances.Last().W = 1; } else BasePose(Dt, Vel, Tgt);
	if (bWantInert)
	{
		bWantInert = false; BlendT = 0; const float H = FMath::Max(PrevDt, 1e-3f);
		for (int32 i = 1; i < N; i++) if (Kind[i] != 4)
		{
			FOff& O = Off[i]; const FVector X = Prev[i].GetTranslation() - Tgt[i].GetTranslation(), X1 = Prev2[i].GetTranslation() - Tgt[i].GetTranslation(); O.PM = X.Size(); O.PD = O.PM > 1e-4f ? X / O.PM : FVector::ZeroVector; O.PVm = O.PM > 1e-4f ? (O.PM - (X1 | O.PD)) / H : 0;
			FQuat Q = Prev[i].GetRotation() * Tgt[i].GetRotation().Inverse(); if (Q.W < 0) Q = Q * -1.f; FVector Ax; double An; Q.ToAxisAndAngle(Ax, An); if (An > PI) { An = 2 * PI - An; Ax = -Ax; } O.Ax = Ax; O.A0 = An; FQuat Q1 = Prev2[i].GetRotation() * Tgt[i].GetRotation().Inverse(); if (Q1.W < 0) Q1 = Q1 * -1.f; const float Tw = 2 * FMath::Atan2((FVector(Q1.X, Q1.Y, Q1.Z) | Ax), Q1.W); O.AV = FMath::Clamp((O.A0 - Tw) / H, -40.f, 40.f);
		}
	}
	else BlendT += Dt;
	if (BlendT < BlendLen) for (int32 i = 1; i < N; i++) if (Kind[i] != 4) { const FOff& O = Off[i]; const float P = Quint(O.PM, O.PVm, BlendT, BlendLen), An = Quint(O.A0, O.AV, BlendT, BlendLen); if (P > 0) Tgt[i].AddToTranslation(O.PD * P); if (An > 0) Tgt[i].SetRotation((FQuat(O.Ax, An) * Tgt[i].GetRotation()).GetNormalized()); }
	if (Dt > 1e-5f) { Prev2 = Prev; Prev = Tgt; PrevDt = Dt; }
	Local = Tgt;
	// procedural layer: impact recoil, whole-body lean, look-at
	Recoil.Step(RealDt, 210.f, .42f); const FVector K = Recoil.X; auto RotCS = [&](int32 b, const FQuat& Delta) { FQuat P = FQuat::Identity; for (int32 q = Parent[b]; q >= 0; q = Parent[q]) P = Local[q].GetRotation() * P; Local[b].SetRotation((P.Inverse() * Delta * P * Local[b].GetRotation()).GetNormalized()); };
	auto Eul = [](float Pitch, float Yaw, float Roll) { return FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaw)) * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-Pitch)) * FQuat(FVector::RightVector, FMath::DegreesToRadians(-Roll)); }; // component space: +Y forward, -X right
	if (!K.IsNearlyZero(.05)) { RotCS(iSp[1], Eul(K.X * .4f, K.Y * .4f, K.Z * .4f)); RotCS(iSp[3], Eul(K.X * .6f, K.Y * .6f, K.Z * .6f)); RotCS(iNeck[0], Eul(-K.X * HeadAmt, -K.Y * HeadAmt, -K.Z * HeadAmt)); }
	if (!Lean.IsNearlyZero(.05)) { const FQuat L = Eul(Lean.X, 0, Lean.Y); Local[iPelvis].SetRotation(L * Local[iPelvis].GetRotation()); const FVector P = Local[iPelvis].GetTranslation(); Local[iPelvis].SetTranslation(L.RotateVector(P * FVector(1, 1, .35)) + FVector(0, 0, P.Z * .65)); }
	float TY = 0, TP = 0; if (LookAt && LookW > 0) { const FVector H = World.InverseTransformPosition(*LookAt) - FVector(0, 0, 160); const float Y = YawOf(FVector(H.Y, -H.X, 0)); if (FMath::Abs(Y) < 115) { TY = FMath::Clamp(Y, -62.f, 62.f) * LookW; TP = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(H.Z, H.Size2D())), -30.f, 30.f) * LookW; } }
	LookYaw = Damp(LookYaw, TY, 7.f, RealDt); LookPitch = Damp(LookPitch, TP, 7.f, RealDt);
	auto FK = [&]() { Comp[0] = Local[0]; for (int32 i = 1; i < N; i++) if (Kind[i] != 4) Comp[i] = Local[i] * Comp[Parent[i]]; }; FK();
	if (FMath::Abs(LookYaw) > .3f || FMath::Abs(LookPitch) > .3f)
	{   // subtract what the pose already turns
		const FVector HF = Comp[iHead].GetRotation().RotateVector(Ref[iHead].GetRotation().UnrotateVector(FVector::ForwardVector)); (void)HF; const FQuat HR = Comp[iHead].GetRotation(); FQuat Rf = FQuat::Identity; for (int32 q = iHead; q >= 0; q = Parent[q]) Rf = Ref[q].GetRotation() * Rf; const FVector Fw = (HR * Rf.Inverse()).RotateVector(FVector(0, 1, 0)); const float Cur = YawOf(FVector(Fw.Y, -Fw.X, 0)), CP = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Fw.Z, -1., 1.)));
		const float W = LookAt ? LookW : 0; const float DY = FMath::Clamp(LookYaw - Cur * W, -55.f, 55.f), DP = FMath::Clamp(LookPitch - CP * W * .6f, -25.f, 25.f); RotCS(iNeck[0], Eul(-DP * .3f, DY * .35f, 0)); RotCS(iNeck[1], Eul(-DP * .3f, DY * .3f, 0)); RotCS(iHead, Eul(-DP * .4f, DY * .35f, 0)); FK();
	}
	if (bSim && Chains.Num()) SimChains(RealDt); else for (int32 i = 1; i < N; i++) if (Kind[i] == 4) { Local[i] = Ref[i]; Comp[i] = Ref[i] * Comp[Parent[i]]; }
	Mesh->BoneSpaceTransforms = Local; Mesh->MarkRefreshTransformDirty(); Mesh->RefreshBoneTransforms();
}
void FDuelRig::SimChains(float Dt)
{
	const float Sc = World.GetScale3D().X; const FVector Wd = FVector(.35, 1, 0).GetSafeNormal(); WindT += Dt; Dt = FMath::Min(Dt, .05f);
	auto RootOf = [&](const FChain& C, FTransform& T) { T = Ref[C.B[0]] * Comp[Parent[C.B[0]]] * World; };
	if (bChainsReset) { for (FChain& C : Chains) { FTransform T; RootOf(C, T); for (int32 k = 0; k < C.B.Num(); k++) { if (k) T = Ref[C.B[k]] * T; C.P[k] = C.O[k] = T.GetTranslation(); } C.P.Last() = C.O.Last() = T.TransformPosition(C.TipLocal); } }
	for (FGroup& G : Groups) if (G.Lat.Num() == 0 && G.Ch.Num() > 1) { const int32 R = Chains[G.Ch[0]].P.Num(); const int32 M = G.bClosed ? G.Ch.Num() : G.Ch.Num() - 1; G.Lat.SetNum(M); for (int32 c = 0; c < M; c++) for (int32 k = 0; k < R; k++) { const FChain& a = Chains[G.Ch[c]]; const FChain& b = Chains[G.Ch[(c + 1) % G.Ch.Num()]]; G.Lat[c].Add((a.P[FMath::Min(k, a.P.Num() - 1)] - b.P[FMath::Min(k, b.P.Num() - 1)]).Size()); } }
	bChainsReset = false; if (Chains.Num() && (Chains[0].P[0] - (Ref[Chains[0].B[0]] * Comp[Parent[Chains[0].B[0]]] * World).GetTranslation()).SizeSquared() > 250.f * 250.f) { bChainsReset = true; SimChains(0); return; }
	TArray<FVector, TInlineAllocator<16>> CA, CB; TArray<float, TInlineAllocator<16>> CR; for (const FCap& c : Caps) { CA.Add(World.TransformPosition(Comp[c.A].GetTranslation())); CB.Add(World.TransformPosition(Comp[c.B].GetTranslation())); CR.Add(c.R * Sc); }
	TArray<FTransform, TInlineAllocator<64>> Rt, Rt0; for (const FChain& C : Chains) { FTransform T; RootOf(C, T); Rt.Add(T); }
	const int32 Sub = FMath::Clamp(FMath::CeilToInt(Dt * 110), 1, 4); const float H = Dt / Sub; if (Dt < 1e-5f) return; const FVector Imp = ChainImpulse; ChainImpulse = FVector::ZeroVector;
	TArray<FVector, TInlineAllocator<64>> R0; for (const FChain& C : Chains) R0.Add(C.P[0]);
	for (int32 s = 0; s < Sub; s++)
	{
		const float U = float(s + 1) / Sub; const float Gust = .55f + .45f * FMath::Sin(WindT * .9f) + .35f * FMath::Sin(WindT * 2.3f + 1); 
		for (int32 ci = 0; ci < Chains.Num(); ci++)
		{
			FChain& C = Chains[ci]; const FGroup& G = Groups[C.Group]; const float Dm = FMath::Pow(1 - G.Dampen, H * 60); C.P[0] = C.O[0] = FMath::Lerp(R0[ci], Rt[ci].GetTranslation(), (double)U); FTransform T = Rt[ci]; T.SetTranslation(C.P[0]);
			for (int32 k = 1; k < C.P.Num(); k++)
			{
				FVector V = (C.P[k] - C.O[k]) * Dm; const float VM = V.Size(); if (VM > 17 * Sc) V *= 17 * Sc / VM; C.O[k] = C.P[k]; const float Ph = WindT * 3.1f + k * .8f + ci * 1.7f; const FVector Wi = (Wd * (Gust * 210 + 90 * FMath::Sin(Ph)) + FVector(FMath::Sin(Ph * 1.3f), FMath::Cos(Ph * .9f), .7f * FMath::Sin(Ph * 1.7f)) * 80) * G.Wind * WindScale; C.P[k] += V + (FVector(0, 0, -980 * G.Grav) + Wi) * (H * H) * Sc; if (s == 0) C.P[k] += Imp * H * G.Wind * .09f;
			}
		}
		for (int32 it = 0; it < 3; it++)
		{
			for (const FGroup& G : Groups) if (G.Lat.Num()) for (int32 c = 0; c < G.Lat.Num(); c++) { FChain& a = Chains[G.Ch[c]]; FChain& b = Chains[G.Ch[(c + 1) % G.Ch.Num()]]; for (int32 k = 1; k < FMath::Min(a.P.Num(), b.P.Num()); k++) { const FVector D = b.P[k] - a.P[k]; const float L = D.Size(), R = G.Lat[c][k]; const float T = L > R * 1.12f ? R * 1.12f : L < R * .55f ? R * .55f : L; if (T != L && L > .01f) { const FVector X = D * ((L - T) / L * .5f); a.P[k] += X; b.P[k] -= X; } } }
			for (int32 ci = 0; ci < Chains.Num(); ci++)
			{
				FChain& C = Chains[ci]; const FGroup& G = Groups[C.Group]; FTransform T = Rt[ci]; T.SetTranslation(C.P[0]);
				for (int32 k = 1; k < C.P.Num(); k++)
				{
					const FVector Rest = k < C.B.Num() ? T.TransformPosition(Ref[C.B[k]].GetTranslation()) : T.TransformPosition(C.TipLocal); const float St = 1 - FMath::Pow(1 - G.Stiff * FMath::Lerp(2.6f, .7f, float(k) / C.P.Num()), H * 60); C.P[k] += (Rest - C.P[k]) * St;
					if (G.Collide) for (int32 q = 0; q < CA.Num(); q++) { const FVector X = FMath::ClosestPointOnSegment(C.P[k], CA[q], CB[q]); FVector D = C.P[k] - X; const float R = CR[q] + G.Rad * Sc * .5f, L = D.Size(); if (L < R && L > .01f) { C.P[k] = X + D * (R / L); C.O[k] = FMath::Lerp(C.O[k], C.P[k], .25); } }
					if (C.P[k].Z < 1.5) { C.P[k].Z = 1.5; C.O[k].X = FMath::Lerp(C.O[k].X, C.P[k].X, .3); C.O[k].Y = FMath::Lerp(C.O[k].Y, C.P[k].Y, .3); }
					FVector D = C.P[k] - C.P[k - 1]; const float L = C.L[k - 1] * Sc, M = D.Size(); if (M > .001f) C.P[k] = C.P[k - 1] + D * (L / M);
					const FVector RD = (Rest - T.GetTranslation()).GetSafeNormal(), ND = (C.P[k] - C.P[k - 1]).GetSafeNormal(); const FQuat Q = FQuat::FindBetweenNormals(RD, ND); T.SetRotation(Q * T.GetRotation()); T.SetTranslation(C.P[k]); if (k < C.B.Num()) T.SetRotation(T.GetRotation() * Ref[C.B[k]].GetRotation());
				}
			}
		}
	}
	const FTransform WI = World.Inverse();
	for (int32 ci = 0; ci < Chains.Num(); ci++)
	{
		FChain& C = Chains[ci]; FTransform T = Rt[ci]; int32 Pa = Parent[C.B[0]];
		for (int32 k = 0; k < C.B.Num(); k++)
		{
			const int32 b = C.B[k]; if (k) { T.SetRotation(T.GetRotation() * Ref[b].GetRotation()); } T.SetTranslation(C.P[k]); const FVector RD = T.TransformVectorNoScale(k + 1 < C.B.Num() ? Ref[C.B[k + 1]].GetTranslation() : C.TipLocal).GetSafeNormal(), ND = (C.P[k + 1] - C.P[k]).GetSafeNormal(); if (!ND.IsNearlyZero()) T.SetRotation((FQuat::FindBetweenNormals(RD, ND) * T.GetRotation()).GetNormalized());
			FTransform CSx = T * WI; CSx.SetScale3D(FVector::OneVector); Comp[b] = CSx; Local[b] = CSx.GetRelativeTransform(Comp[Pa]); Local[b].SetScale3D(FVector::OneVector); Pa = b;
		}
	}
}
FTransform FDuelRig::ClipWeapon(const FDuelClip* C, float T, int32 W) const
{
	const TArray<int16>& M = MapOf(C); if (C->bLoop) T = FMath::Fmod(T, C->Len); FTransform X = FTransform::Identity; FVector P; FQuat Q; for (int32 b = Wpn[W]; b > 0; b = Parent[b]) { if (M[b] >= 0) { C->Sample(T, M[b], P, Q); X = X * FTransform(Q, P); } else X = X * Ref[b]; } return X;
}
