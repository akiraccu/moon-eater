#pragma once
#include "CoreMinimal.h"
#include "Engine/World.h"
DECLARE_LOG_CATEGORY_EXTERN(LogDuel, Log, All);

struct FDuelEv
{
	FName E; float T = 0, T1 = 0, Dmg = 0, Post = 0, Roll = 0; TCHAR Dir = 'R', Per = 0; bool bSaya = false, bHeavy = false, bBig = false; int32 V = 0;
};
/** One hand-authored clip: local bone transforms at 60 fps, first bone carries root motion. */
struct FDuelClip
{
	FName Name; int32 N = 0; float Len = 0; bool bLoop = false; float Chain = 99, Rec = 99; TCHAR Per = 0; int32 Cyc = 1; float T0 = 0, Speed = 0;
	TArray<FName> Bones; TArray<FDuelEv> Ev; TArray<float> D;
	void Sample(float T, int32 B, FVector& P, FQuat& Q) const;
	/** root motion in actor space (X forward, Y right) and yaw in degrees */
	void Root(float T, FVector& P, float& Yaw) const;
	const FDuelEv* FirstHit() const { for (const FDuelEv& e : Ev) if (e.E == TEXT("hit")) return &e; return nullptr; }
	float EvT(FName E, float Def = -1) const { for (const FDuelEv& e : Ev) if (e.E == E) return e.T; return Def; }
};
namespace Duel
{
	void LoadClips();
	const FDuelClip* Clip(FName N);
	template<class T> T* Asset(const TCHAR* Path) { return LoadObject<T>(nullptr, Path); }
	inline float Rnd(float A, float B) { return FMath::FRandRange(A, B); }
	inline float Sst(float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3 - 2 * X); }
	inline float Sst(float A, float B, float X) { return Sst((X - A) / (B - A)); }
	inline float Damp(float Cur, float Tgt, float Rate, float Dt) { return FMath::Lerp(Tgt, Cur, FMath::Exp(-Rate * Dt)); }
	inline FVector Damp(const FVector& C, const FVector& T, float Rate, float Dt) { return FMath::Lerp(T, C, (double)FMath::Exp(-Rate * Dt)); }
	inline float AngDamp(float C, float T, float Rate, float Dt) { return C + FMath::FindDeltaAngleDegrees(C, T) * (1 - FMath::Exp(-Rate * Dt)); }
	inline FVector Flat(FVector V) { V.Z = 0; return V; }
	inline float YawOf(const FVector& V) { return FMath::RadiansToDegrees(FMath::Atan2(V.Y, V.X)); }
	inline FVector Dir(float Yaw) { const float R = FMath::DegreesToRadians(Yaw); return FVector(FMath::Cos(R), FMath::Sin(R), 0); }
	/** critically damped spring */
	struct FSpring { FVector X = FVector::ZeroVector, V = FVector::ZeroVector; void Step(float Dt, float K, float Z) { const int32 N = FMath::Clamp(FMath::CeilToInt(Dt * 240), 1, 24); const float H = Dt / N; for (int32 i = 0; i < N; i++) { V += (-X * K - V * 2 * Z * FMath::Sqrt(K)) * H; X += V * H; } } };
}
