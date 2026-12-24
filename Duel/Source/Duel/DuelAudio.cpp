#include "DuelAudio.h"
#include "AudioMixerBlueprintLibrary.h"
#include "SubmixEffects/AudioMixerSubmixEffectDynamicsProcessor.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
using namespace Duel;
ADuelAudio::ADuelAudio() { PrimaryActorTick.bCanEverTick = false; RootComponent = CreateDefaultSubobject<USceneComponent>("Root"); }
void ADuelAudio::Setup()
{
	Lim = NewObject<USubmixEffectDynamicsProcessorPreset>(this); { FSubmixEffectDynamicsProcessorSettings S; S.DynamicsProcessorType = ESubmixEffectDynamicsProcessorType::Limiter; S.PeakMode = ESubmixEffectDynamicsPeakMode::Peak; S.LinkMode = ESubmixEffectDynamicsChannelLinkMode::Peak; S.InputGainDb = -2.0f; S.ThresholdDb = -3.5f; S.KneeBandwidthDb = 2; S.LookAheadMsec = 4; S.AttackTimeMsec = 1; S.ReleaseTimeMsec = 90; S.OutputGainDb = 0.f; Lim->SetSettings(S); UAudioMixerBlueprintLibrary::AddMasterSubmixEffect(this, Lim); Lim->SetSettings(S); }
	Att = NewObject<USoundAttenuation>(this); FSoundAttenuationSettings& A = Att->Attenuation; A.bAttenuate = true; A.bSpatialize = true; A.AttenuationShapeExtents = FVector(900, 0, 0); A.FalloffDistance = 5200; A.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound; A.dBAttenuationAtMax = -26; A.NonSpatializedRadiusStart = 420; A.NonSpatializedRadiusEnd = 160; A.StereoSpread = 120;
}
USoundBase* ADuelAudio::Get(FName N) { if (auto* S = Cache.Find(N)) return *S; USoundBase* S = Asset<USoundBase>(*FString::Printf(TEXT("/Game/Duel/Snd/%s.%s"), *N.ToString(), *N.ToString())); if (!S) UE_LOG(LogDuel, Error, TEXT("No sound %s"), *N.ToString()); Cache.Add(N, S); return S; }
void ADuelAudio::Play(FName N, const FVector& P, float V, float Pi, float Var) { Count++; if (USoundBase* S = Get(N)) UGameplayStatics::PlaySoundAtLocation(this, S, P, FRotator::ZeroRotator, V * VMaster * VFx * Rnd(1 - Var, 1 + Var), Pi * Rnd(1 - Var, 1 + Var), 0, Att); }
void ADuelAudio::Play2D(FName N, float V, float Pi) { Count++; if (USoundBase* S = Get(N)) UGameplayStatics::PlaySound2D(this, S, V * VMaster * VFx, Pi); }
void ADuelAudio::Pool(const TCHAR* B, int32 N, const FVector& P, float V, float Pi) { int32& L = LastPool.FindOrAdd(B, -1); int32 i = FMath::RandRange(0, N - 1); if (i == L) i = (i + 1) % N; L = i; Play(*FString::Printf(TEXT("%s_%d"), B, i), P, V, Pi); }
void ADuelAudio::Pool2D(const TCHAR* B, int32 N, float V, float Pi) { int32& L = LastPool.FindOrAdd(B, -1); int32 i = FMath::RandRange(0, N - 1); if (i == L) i = (i + 1) % N; L = i; Play2D(*FString::Printf(TEXT("%s_%d"), B, i), V, Pi); }
static UAudioComponent* Spawn(UObject* W, USoundBase* S) { UAudioComponent* C = S ? UGameplayStatics::SpawnSound2D(W, S, .0011f, 1, 0, nullptr, false, false) : nullptr; if (C) { C->bAllowSpatialization = false; C->bIsUISound = true; } return C; }
void ADuelAudio::Music(FName Bed, FName Layer, float In, float Out, float V)
{
	for (FM& m : MV) { m.T = 0; m.R = 1 / FMath::Max(Out, .02f); } if (Bed.IsNone()) return; for (FName N : { Bed,Layer }) if (!N.IsNone()) if (UAudioComponent* C = Spawn(this, Get(N))) { Mus.Add(C); FM m; m.T = V; m.R = 1 / FMath::Max(In, .02f); m.bLayer = N == Layer; if (In < .05f) m.V = V; MV.Add(m); }
}
void ADuelAudio::Cue(FName N, float V) { StopCue(.2f); CueC = Spawn(this, Get(N)); CueV.V = CueV.T = V; CueV.R = 50; }
void ADuelAudio::StopCue(float F) { if (CueC) { CueC->FadeOut(F, 0); CueC = nullptr; } }
void ADuelAudio::Ambience(FName N, float V, float F) { for (FM& m : AV) { m.T = 0; m.R = 1 / F; } if (UAudioComponent* C = Spawn(this, Get(N))) { Amb.Add(C); FM m; m.T = V; m.R = 1 / F; AV.Add(m); } }
void ADuelAudio::Step(float Dt)
{
	DuckT -= Dt; if (DuckT <= 0) DuckA = Damp(DuckA, 0, 3.5f, Dt); HeatS = Damp(HeatS, Heat, Heat > HeatS ? 1.6f : .5f, Dt); const float M = VMaster * VMusic * .42f * (1 - DuckA);
	auto Run = [&](TArray<TObjectPtr<UAudioComponent>>& C, TArray<FM>& V, float G, bool bMus) { for (int32 i = C.Num() - 1; i >= 0; i--) { FM& m = V[i]; m.V = FMath::FInterpConstantTo(m.V, m.T, Dt, m.R); if (C[i]) { C[i]->SetVolumeMultiplier(FMath::Max(m.V * G * (m.bLayer ? HeatS : 1.f), .0011f)); C[i]->SetLowPassFilterEnabled(Muffle > .02f); if (Muffle > .02f) C[i]->SetLowPassFilterFrequency(FMath::Lerp(18000.f, 320.f, FMath::Sqrt(Muffle))); } if (m.T <= 0 && m.V <= 0) { if (C[i]) C[i]->Stop(); C.RemoveAt(i); V.RemoveAt(i); } } };
	Run(Mus, MV, M, true); Run(Amb, AV, VMaster * VFx, false); if (CueC) CueC->SetVolumeMultiplier(FMath::Max(CueV.V * VMaster * VMusic * .62f, .0011f));
}
