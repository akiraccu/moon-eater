#pragma once
#include "DuelRig.h"
#include "GameFramework/Actor.h"
#include "DuelFighter.generated.h"
class UStaticMeshComponent; class UMaterialInstanceDynamic;
enum class EHitRes : uint8 { Miss, Deflect, Block, Hit, Mikiri };
struct FDuelHit { float Dmg = 1, Post = 1; TCHAR Dir = 'R', Per = 0; bool bHeavy = false, bSaya = false, bEcho = false, bRanged = false; FVector P = FVector::ZeroVector, From = FVector::ZeroVector; FName Clip; };
UCLASS() class ADuelFighter : public AActor
{
	GENERATED_BODY()
public:
	ADuelFighter(); void InitFighter(bool bBoss, float Scale); void Common(float Dt, float RealDt); void Finish(float Dt, float RealDt);
	void Start(FName Clip, float Blend = .12f, float Rate = 1.f, bool bUpper = false, float From = 0.f); void EndAct(float Blend = .22f); bool In(FName C) const { return Act && Act->Name == C; } bool Busy() const { return Act && !bUpper; }
	virtual void OnEv(const FDuelEv& E); virtual EHitRes ReceiveHit(const FDuelHit& H, ADuelFighter* By) { return EHitRes::Miss; } virtual void OnHitResult(const FDuelEv& E, EHitRes R, const FDuelHit& H) {} virtual void OnActEnd() {}
	FVector Fwd() const { return Duel::Dir(Yaw); } FVector Right() const { return Duel::Dir(Yaw + 90); } FTransform MeshWorld() const; FTransform MeshWorldAt(const FVector& P, float Y) const; void Blade(int32 W, const FTransform& T, FVector& A, FVector& B) const; void BladeNow(int32 W, FVector& A, FVector& B) const; FVector BonePos(FName N) const { return Rig.BoneWorld(N).GetTranslation(); } FVector Chest() const { return BonePos("spine_04"); }
	void HurtCapsule(FVector& A, FVector& B, float& R) const; float DistTo(const ADuelFighter* O) const { return Duel::Flat(O->Pos - Pos).Size(); } float AngTo(const FVector& P) const { return FMath::FindDeltaAngleDegrees(Yaw, Duel::YawOf(P - Pos)); } void Face(const FVector& P, float Rate, float Dt) { Yaw = Duel::AngDamp(Yaw, Duel::YawOf(P - Pos), Rate, Dt); }
	void Stop(float T, float Sc = .04f) { HitStop = FMath::Max(HitStop, T); StopScale = Sc; } void PushV(const FVector& V) { Push += V; } void Teleport(const FVector& P, float Y); void AddPosture(float V, bool bCanBreak); float PostF() const { return Posture / PostMax; } void SetFlash(float V) { Flash = V; } void SetMeshVis(bool b); void SetReflOnly(bool b); void Dissolve(float D);
	FVector Pos = FVector::ZeroVector; float Yaw = 0, PZ = 0, VZ = 0; FVector Vel = FVector::ZeroVector, Push = FVector::ZeroVector; float HP = 100, HPMax = 100, Posture = 0, PostMax = 100, PostT = 9, Scale = 1; const FDuelClip* Act = nullptr; float ActT = 0, ActRate = 1, ActYaw = 0, Warp = 1, ActHold = 0; bool bUpper = false, bHoldLast = false; int32 EvI = 0; float HitStop = 0, StopScale = .04f, LocalDt = 0; float Flash = 0; bool bBossKind = false, bRootMotion = true, bCine = false; float Homing = 9; float HomeEnd = 0; ADuelFighter* Foe = nullptr; FDuelRig Rig; TSet<int32> HitDone; FVector LookPt = FVector::ZeroVector; float LookW = 1; FLinearColor TrailC = FLinearColor(.85f, .92f, 1.f); float TrailI = .85f, TrailA = .34f; float WarpTo = 0; float DeadT = 0; float LagHP = 100;
	UPROPERTY() TObjectPtr<UPoseableMeshComponent> Mesh; UPROPERTY() TObjectPtr<UStaticMeshComponent> W0; UPROPERTY() TObjectPtr<UStaticMeshComponent> W1; UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> MIDs; void SetMat(FName N, float V); void SetMatV(FName N, FLinearColor V);
protected:
	int32 TrailId = 0; float PrevPhase = 0; float RegenMul = 1;
};
