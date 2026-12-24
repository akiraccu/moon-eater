#pragma once
#include "DuelCore.h"
#include "GameFramework/Actor.h"
#include "DuelAudio.generated.h"
class UAudioComponent; class USoundBase; class USoundAttenuation; class USoundConcurrency;
UCLASS() class ADuelAudio : public AActor
{
	GENERATED_BODY()
public:
	ADuelAudio(); void Setup(); void Step(float RealDt);
	void Play(FName N, const FVector& P, float Vol = 1, float Pitch = 1, float Var = .04f); void Play2D(FName N, float Vol = 1, float Pitch = 1); void Pool(const TCHAR* Base, int32 N, const FVector& P, float Vol = 1, float Pitch = 1); void Pool2D(const TCHAR* Base, int32 N, float Vol = 1, float Pitch = 1);
	/** Bed: base loop; Layer: sample-locked intensity loop that fades with SetHeat */
	void Music(FName Bed, FName Layer, float FadeIn, float FadeOut, float Vol = 1); void Cue(FName N, float Vol = 1); void StopCue(float Fade); void SetHeat(float H) { Heat = H; } void Ambience(FName N, float Vol, float Fade); void Duck(float Amt, float Time) { DuckA = FMath::Max(DuckA, Amt); DuckT = Time; }
	UPROPERTY() TObjectPtr<class USubmixEffectDynamicsProcessorPreset> Lim; float VMaster = 1, VMusic = .8f, VFx = 1; float Muffle = 0; int32 Count = 0;
private:
	USoundBase* Get(FName N); UPROPERTY() TMap<FName, TObjectPtr<USoundBase>> Cache; UPROPERTY() TObjectPtr<USoundAttenuation> Att; UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Mus; UPROPERTY() TObjectPtr<UAudioComponent> CueC; UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Amb;
	struct FM { float V = 0, T = 0, R = 1; bool bLayer = false; }; TArray<FM> MV; FM CueV; TArray<FM> AV; float Heat = 0, HeatS = 0, DuckA = 0, DuckT = 0; TMap<FString, int32> LastPool;
};
