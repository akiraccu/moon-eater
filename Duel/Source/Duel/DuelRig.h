#pragma once
#include "DuelCore.h"
#include "Components/PoseableMeshComponent.h"
/** Pose evaluation for one fighter: locomotion + stance layering, action clips, inertialised transitions, impact springs, look-at and simulated cloth / hair. */
class FDuelRig
{
public:
	void Init(UPoseableMeshComponent* InMesh);
	void SetStance(FName Clip, float Rate = 9.f);
	void Play(const FDuelClip* C, float Blend, bool bUpper = false, float StartT = 0.f);
	void StopAction(float Blend);
	void Kick(FVector RotDeg, float Head = .5f) { Recoil.V += RotDeg * 26; HeadAmt = Head; }
	/** Dt: fighter-local time step; clip time is owned by the fighter. LocalVel: X fwd, Y right, cm/s, unscaled */
	void Update(float Dt, float RealDt, float ActionT, const FVector& LocalVel, const FTransform& MeshWorld, const FVector* LookAt, float LookWeight);
	/** weapon frame (0 right, 1 left) in component space from the pure clip at time T, without blending */
	FTransform ClipWeapon(const FDuelClip* C, float T, int32 Which) const;
	const FTransform& CS(int32 B) const { return Comp[B]; }
	FTransform BoneWorld(FName N) const { const int32 I = Find(N); return I >= 0 ? Comp[I] * World : World; }
	int32 Find(FName N) const { const int32* I = Index.Find(N); return I ? *I : -1; }
	int32 Wpn[2] = { -1,-1 }; const FDuelClip* Act = nullptr; bool bUpperOnly = false;
	TArray<FTransform> Local, Comp; TArray<FTransform> Ref; TArray<int32> Parent; TArray<FName> Names; FTransform World;
	float LocoPhase = 0, Moving = 0, WindScale = 1.f, StanceBob = 0; FVector Lean = FVector::ZeroVector; bool bSim = true; bool bLegsClip = false;
	void ResetChains() { bChainsReset = true; }
	void Impulse(const FVector& V) { ChainImpulse += V; }
private:
	const TArray<int16>& MapOf(const FDuelClip* C) const;
	void SamplePose(const FDuelClip* C, float T, TArray<FTransform>& Out) const;
	void BasePose(float Dt, const FVector& Vel, TArray<FTransform>& Out);
	void Layer(const TArray<FTransform>& Legs, const TArray<FTransform>& Upper, float W, TArray<FTransform>& Out) const;
	void SimChains(float Dt);
	UPoseableMeshComponent* Mesh = nullptr; TMap<FName, int32> Index; mutable TMap<const FDuelClip*, TArray<int16>> Maps;
	struct FStance { const FDuelClip* C; float T = 0, W = 0, Rate = 9; }; TArray<FStance> Stances;
	struct FOff { FVector P0, PV; FVector Ax; float A0 = 0, AV = 0; float PM = 0, PVm = 0; FVector PD; }; TArray<FOff> Off; float BlendT = 0, BlendLen = 0; TArray<FTransform> Prev, Prev2; float PrevDt = 0.016f; bool bWantInert = false;
	TArray<uint8> Kind; // 0 root/pelvis, 1 legs, 2 spine chain, 3 upper, 4 chain bone, 5 left arm subtree
	int32 iPelvis = -1, iSp[5], iNeck[2], iHead = -1; TArray<FTransform> A, B, C1, Tmp; Duel::FSpring Recoil; float HeadAmt = .5f; float LookYaw = 0, LookPitch = 0; FVector SmVel = FVector::ZeroVector;
	struct FChain { TArray<int32> B; TArray<FVector> P, O; TArray<float> L; int32 Group = 0, Col = 0; FVector TipLocal; };
	struct FGroup { FString Name; TArray<int32> Ch; bool bClosed = false; float Stiff = .03f, Dampen = .04f, Grav = 1.f, Wind = 1.f, Rad = 2.f, Tip = 0.f; TArray<TArray<float>> Lat; int32 Collide = 1; };
	TArray<FChain> Chains; TArray<FGroup> Groups; bool bChainsReset = true; FVector ChainImpulse = FVector::ZeroVector; float SimAcc = 0, WindT = 0;
	struct FCap { int32 A, B; float R; }; TArray<FCap> Caps;
};
