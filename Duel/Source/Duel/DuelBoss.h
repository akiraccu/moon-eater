#pragma once
#include "DuelFighter.h"
#include "DuelBoss.generated.h"
enum class EBoss : uint8 { Cine, Neutral, Attack, React, Sunk, Broken, Deathblow, Dead, Taunt };
struct FDuelThreat { float T = 99, T1 = 99; TCHAR Per = 0; bool bHeavy = false, bRing = false; };
UCLASS() class ADuelBoss : public ADuelFighter
{
	GENERATED_BODY()
public:
	ADuelBoss(); void Setup(); void ResetB(); void Step(float Dt, float RealDt); void PostStep(float Dt, float RealDt); virtual void OnEv(const FDuelEv& E) override; virtual EHitRes ReceiveHit(const FDuelHit& H, ADuelFighter* By) override; virtual void OnHitResult(const FDuelEv& E, EHitRes R, const FDuelHit& H) override; virtual void OnActEnd() override;
	void OnDeflected(const FDuelHit& H); void OnHitPlayer(); void OnPlayerHeal(); bool ThrustThreat() const; bool SweepWindow() const; void Mikiri(); void MikiriStomp(); bool DeathblowReady() const { return St == EBoss::Broken; } void Break(); FDuelThreat NextHit() const; void BeginFight(); void SetPhase(int32 P); void Hurt(float D); void ToolHit(int32 T, const FVector& P); void Sheen(float V); void Attack(TArray<FName> C); void ForceMove(int32 i); void ShowGhost(bool b, const FVector& P);
	EBoss St = EBoss::Cine; int32 Phase = 1, Markers = 2; float Think = 1, StT = 0; TArray<FName> Q; float Stun = 0; float DmgDealt = 0; int32 Hits = 0; bool bFrozen = false; FString LastMove; TMap<FString, int32> Used; float PerilT = 9; TCHAR PerilK = 0;
private:
	struct FMove { TArray<FName> C; float Mn, Mx, W, Cd; int32 Ph; float MaxHP; float Last; }; TArray<FMove> Moves; void Choose(); void Neutral(float Dt); void BeginSink(); void StepSunk(float Dt); void Projectiles(float Dt); int32 BlockN = 0, NeedDef = 4, FlinchN = 0; float FlinchT = 9, Strafe = 1, StrafeT = 0, Clock = 0; float WantD = 260; bool bMikiri = false; int32 Sub = 0; float SunkLen = 1.5f; FVector ErP; FName LastFirst; int32 Pressure = 0;
	struct FWave { FVector P, D; float Roll, T; bool bHit, bRed; }; TArray<FWave> Waves; struct FRing { FVector P; float R, V, Mx; bool bHit; }; TArray<FRing> Rings;
	struct FHist { double T; TArray<FTransform> L; FTransform W, A, B; }; TArray<FHist> Hist; struct FEcho { double T0, T1; const FDuelClip* C; int32 Ev; bool bHit; int32 Id; FDuelHit H; bool bStarted = false; }; TArray<FEcho> Echo; double Now = 0; void EchoStep(float Dt); int32 EchoId = 0;
	UPROPERTY() TObjectPtr<UPoseableMeshComponent> Ghost; UPROPERTY() TObjectPtr<UStaticMeshComponent> G0; UPROPERTY() TObjectPtr<UStaticMeshComponent> G1; UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> GM; static constexpr float EchoDelay = .58f;
};
