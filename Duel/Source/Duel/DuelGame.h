#pragma once
#include "DuelPlayer.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "DuelGame.generated.h"
class ADuelFx; class ADuelArena; class ADuelAudio; class ADuelCam; class ADuelGame; class ADuelPC; class ADuelBoss; class SDuelHud;
struct FDuelGlobals { ADuelFx* Fx = nullptr; ADuelArena* Arena = nullptr; ADuelAudio* A = nullptr; ADuelGame* Game = nullptr; ADuelPC* PC = nullptr; ADuelPlayer* P = nullptr; ADuelBoss* B = nullptr; ADuelCam* Cam = nullptr; }; extern FDuelGlobals DG;
struct FMenuIn { bool Up = false, Down = false, Left = false, Right = false, Ok = false, Back = false, TabL = false, TabR = false, Start = false, Any = false; bool DieP = false, ResP = false; };
UCLASS() class ADuelPC : public APlayerController
{
	GENERATED_BODY()
public:
	ADuelPC(); void Poll(FDuelInput& I, FMenuIn& M); bool bPad = false; void SetRumble(float A, float T); float RumT = 0; TMap<FKey, bool> Prev; float RepT = 0; int32 RepD = 0;
};
enum class EGS : uint8 { Title, Walk, Intro, Fight, Deathblow, Turn, Dying, Choice, Resurrect, Fade, Victory };
UCLASS() class ADuelGame : public AGameModeBase
{
	GENERATED_BODY()
public:
	ADuelGame(); virtual void BeginPlay() override; virtual void Tick(float Dt) override; virtual void EndPlay(const EEndPlayReason::Type R) override;
	bool Fighting() const { return S == EGS::Fight; } bool LaneOpen() const { return bWalkIn || S == EGS::Intro || S == EGS::Title; } bool Passive() const { return bPassive; } bool GodMode() const { return bGod || S != EGS::Fight; } float DmgMul() const { return DG.P->Gourd >= 0 ? 1.f : 1.f; } void Shake(float V); void Slow(float Sc, float T) { SlowS = Sc; SlowT = T; } void Rumble(float A, float T); void HurtFlash(float V) { Hurt = FMath::Max(Hurt, V); }
	void BeginDeathblow(); void DeathblowEv(FName E); void CineEv(FName E); void OnPlayerDeath(); void ThrowTool(const FVector& P, int32 T); void StartWalk(); void StartIntro(); void EndIntro(); void StartFight(bool bRetry); void StartTurn(); void EndTurn(); void Retry(); void Win(); void ToTitle(); void Quit(); void SaveOpt(); void LoadOpt(); void ApplyOpt(); void Fade(float To, float Time) { FadeTo = To; FadeR = 1 / FMath::Max(Time, .01f); }
	EGS S = EGS::Title; float ST = 0, RealDt = .016f, SimDt = .016f, CineRate = 1; bool bReady = false, bMenu = false, bWalkIn = false, bGod = false, bBot = false, bSkipHold = false; float SkipT = 0; float FadeV = 1, FadeTo = 0, FadeR = 1; float Hurt = 0, SlowS = 1, SlowT = 0, TS = 1; float FightT = 0, BestT = 0; int32 Tries = 0, Wins = 0; float TitleCard = -1; FVector StartAt; bool bFinal = false; bool bSeenIntro = false; int32 PrevPhaseHUD = 1; float HudA = 0; int32 ResUsed = 0; float DBx = 0; float DbgCam = 0;
	float OptMaster = 1, OptMusic = .8f, OptFx = 1, OptShake = 1, OptSens = 1, OptRumble = 1, OptBright = 1; int32 OptInvert = 0, OptWindow = 0, OptReflect = 2, OptVSync = 1; TSharedPtr<SDuelHud> Hud; float EvT = 9; FName EvN;
private:
	void Bot(FDuelInput& I); void Shots(); struct FKun { FVector P, V; float T; int32 K; }; TArray<FKun> Kun; UPROPERTY() TArray<TObjectPtr<AActor>> KunA; void StepTools(float Dt); void ScreenFx(float Dt); TArray<FString> ShotPlan; int32 Frame = 0; FString ShotDir; int32 ShotEvery = 0; float ShotFrom = 0, ShotTo = 9999; float BotSkill = 1, BotGuardT = 0, BotRel = 0, BotNext = 0; int32 BotErr = 0; float SimClock = 0; FString Scenario; struct FKeyEv { float T = 0; TCHAR M = '+'; FKey K; float V = 0; }; TArray<FKeyEv> KeyEv; float QuitAt = 0; bool bAct[16] = {}; float LogT = 0; float WaitBoss = 0; FVector DB0, DB1; float DBy = 0; float BestHit = 0; int32 SForce = -1; float SForceT = 0; public: bool bWarm = false; float WarmV = 0; private: FString StartMode; double WarmT0 = 0; int32 WarmN = 0, WarmQ = 0, WarmF = 0; bool Warm(); void Launch(); bool bForceResp = false, bPassive = false; FString RecTo; float GrabT = 0; TArray<float> FT, AllFT;
};
