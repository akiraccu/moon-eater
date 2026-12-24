#include "DuelGame.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Misc/App.h"
#include "PipelineStateCache.h"
#include "DuelArena.h"
#include "DuelAudio.h"
#include "DuelBoss.h"
#include "DuelCamera.h"
#include "DuelFx.h"
#include "DuelHud.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerInput.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "UnrealClient.h"
using namespace Duel;
FDuelGlobals DG;
// ------------------------------------------------------------------ input
ADuelPC::ADuelPC() { PlayerCameraManagerClass = ADuelCam::StaticClass(); bShowMouseCursor = false; }
void ADuelPC::Poll(FDuelInput& I, FMenuIn& M)
{
	auto Dn = [&](FKey K) { return IsInputKeyDown(K); }; auto Pr = [&](FKey K) { const bool N = IsInputKeyDown(K); bool& P = Prev.FindOrAdd(K); const bool R = (N && !P) || (!N && !P && WasInputKeyJustPressed(K)); P = N; return R; }; typedef EKeys E;
	const float LX = GetInputAnalogKeyState(E::Gamepad_LeftX), LY = GetInputAnalogKeyState(E::Gamepad_LeftY), RX = GetInputAnalogKeyState(E::Gamepad_RightX), RY = GetInputAnalogKeyState(E::Gamepad_RightY); FVector2D L(LX, LY), R(RX, RY); auto DZ = [](FVector2D V, float D) { const float S = V.Size(); return S < D ? FVector2D::ZeroVector : V / S * FMath::Min((S - D) / (.95f - D), 1.f); }; L = DZ(L, .18f); R = DZ(R, .15f); FVector2D K(Dn(E::D) - Dn(E::A), Dn(E::W) - Dn(E::S)); if (!K.IsZero()) { K.Normalize(); bPad = false; if (Dn(E::LeftAlt)) K *= .45f; }
	if (!L.IsNearlyZero() || !R.IsNearlyZero()) bPad = true; I.Move = K.IsZero() ? L : K; I.Look = R * FVector2D(R.Size(), R.Size()); float MX = 0, MY = 0; GetInputMouseDelta(MX, MY); if (FMath::Abs(MX) + FMath::Abs(MY) > 2) bPad = false; DG.Cam->MouseIn = FVector2D(MX, MY) * 1.1f; DG.Cam->LookIn = I.Look;
	const bool pRB = Pr(E::Gamepad_RightShoulder), pLB = Pr(E::Gamepad_LeftShoulder), pA = Pr(E::Gamepad_FaceButton_Bottom), pB = Pr(E::Gamepad_FaceButton_Right), pX = Pr(E::Gamepad_FaceButton_Left), pY = Pr(E::Gamepad_FaceButton_Top), pRT = Pr(E::Gamepad_RightTrigger), pLT = Pr(E::Gamepad_LeftTrigger), pR3 = Pr(E::Gamepad_RightThumbstick), pSt = Pr(E::Gamepad_Special_Right), pBk = Pr(E::Gamepad_Special_Left), dU = Pr(E::Gamepad_DPad_Up), dD = Pr(E::Gamepad_DPad_Down), dL = Pr(E::Gamepad_DPad_Left), dR = Pr(E::Gamepad_DPad_Right);
	if (pRB || pLB || pA || pB || pX || pY || pRT || pLT || pR3 || pSt || dU || dD || dL || dR) bPad = true; const bool mL = Pr(E::LeftMouseButton), mR = Pr(E::RightMouseButton), kSh = Pr(E::LeftShift), kSp = Pr(E::SpaceBar), kCt = Pr(E::LeftControl), kR = Pr(E::R), kQ = Pr(E::Q), kM = Pr(E::MiddleMouseButton), kTab = Pr(E::Tab), kE = Pr(E::E), kF = Pr(E::F), kEsc = Pr(E::Escape), kEnt = Pr(E::Enter), kU = Pr(E::Up), kD = Pr(E::Down), kL = Pr(E::Left), kRt = Pr(E::Right); if (mL || mR || kSh || kSp || kCt || kEsc || kEnt || kR) bPad = false;
	I.AtkHeld = Dn(E::Gamepad_RightShoulder) || Dn(E::LeftMouseButton); I.GuardHeld = Dn(E::Gamepad_LeftShoulder) || Dn(E::RightMouseButton); I.DodgeHeld = Dn(E::Gamepad_FaceButton_Right) || Dn(E::LeftShift); I.Guard = pLB || mR; const bool Atk = pRB || mL; I.Art = (Atk && I.GuardHeld) || kF; I.Atk = Atk && !I.GuardHeld; I.Dodge = pB || kSh; I.Jump = pA || kSp; I.Heal = dU || pX || kR; I.Tool = pRT || kCt; I.Lock = pR3 || kM || kQ; I.NextTool = pY || kE;
	int32 D = 0; if (Dn(E::Up) || L.Y > .6f || Dn(E::Gamepad_DPad_Up) || Dn(E::W)) D = 1; else if (Dn(E::Down) || L.Y < -.6f || Dn(E::Gamepad_DPad_Down) || Dn(E::S)) D = 2; else if (Dn(E::Left) || L.X < -.6f || Dn(E::Gamepad_DPad_Left) || Dn(E::A)) D = 3; else if (Dn(E::Right) || L.X > .6f || Dn(E::Gamepad_DPad_Right) || Dn(E::D)) D = 4;
	bool Fire = false; if (D != RepD) { RepD = D; RepT = .38f; Fire = D > 0; } else if (D) { RepT -= DG.Game->RealDt; if (RepT <= 0) { RepT = .11f; Fire = true; } } if (Fire) { M.Up = D == 1; M.Down = D == 2; M.Left = D == 3; M.Right = D == 4; }
	M.Ok = pA || kEnt || kSp; M.Back = pB || kEsc; M.TabL = pLB || kQ; M.TabR = pRB || kE || kTab; M.Start = pSt || kEsc; M.DieP = pLB || mL; M.ResP = pRB || mR; M.Any = pA || pB || pX || pY || pSt || kEnt || kSp || mL || mR || kEsc; (void)pBk; (void)kU; (void)kD; (void)kL; (void)kRt;
}
void ADuelPC::SetRumble(float A, float T) { if (!bPad) return; PlayDynamicForceFeedback(A, T, true, true, true, true, EDynamicForceFeedbackAction::Start, 0); }
// ------------------------------------------------------------------ setup
ADuelGame::ADuelGame() { PlayerControllerClass = ADuelPC::StaticClass(); DefaultPawnClass = nullptr; HUDClass = nullptr; PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.TickGroup = TG_PrePhysics; bStartPlayersAsSpectators = false; }
void ADuelGame::BeginPlay()
{
	Super::BeginPlay(); LoadClips(); if (GetWorld()->GetFirstPlayerController()) AddTickPrerequisiteActor(GetWorld()->GetFirstPlayerController()); UWorld* W = GetWorld(); DG = FDuelGlobals(); DG.Game = this; DG.PC = Cast<ADuelPC>(W->GetFirstPlayerController()); if (!DG.PC) return; DG.Cam = Cast<ADuelCam>(DG.PC->PlayerCameraManager); LoadOpt();
	DG.A = W->SpawnActor<ADuelAudio>(); DG.A->Setup(); DG.Fx = W->SpawnActor<ADuelFx>(); DG.Arena = W->SpawnActor<ADuelArena>(); DG.Arena->Setup(); DG.P = W->SpawnActor<ADuelPlayer>(); DG.B = W->SpawnActor<ADuelBoss>(); DG.P->Foe = DG.B; DG.B->Foe = DG.P; DG.P->Setup(); DG.B->Setup();
	if (GEngine && GEngine->GameViewport) { SAssignNew(Hud, SDuelHud); Hud->Init(); GEngine->GameViewport->AddViewportWidgetContent(Hud.ToSharedRef(), 10); } DG.PC->SetInputMode(FInputModeGameOnly()); ApplyOpt(); bReady = true; const TCHAR* CL = FCommandLine::Get(); FString St; FParse::Value(CL, TEXT("-duelstart="), St); if (FParse::Value(CL, TEXT("-duelbot="), BotSkill)) bBot = true; FParse::Value(CL, TEXT("-shotdir="), ShotDir); FParse::Value(CL, TEXT("-shotevery="), ShotEvery); FParse::Value(CL, TEXT("-shotfrom="), ShotFrom); FParse::Value(CL, TEXT("-shotto="), ShotTo); FParse::Value(CL, TEXT("-quitat="), QuitAt); FParse::Value(CL, TEXT("-force="), SForce); FParse::Value(CL, TEXT("-dbgcam="), DbgCam); if (FParse::Value(CL, TEXT("-keys="), Scenario, false)) { TArray<FString> T; Scenario.ParseIntoArray(T, TEXT(",")); for (const FString& s : T) { int32 c = 0; while (c < s.Len() && (FChar::IsDigit(s[c]) || s[c] == '.')) c++; FKeyEv e; e.T = FCString::Atof(*s.Left(c)); e.M = s[c]; FString K = s.Mid(c + 1), V; if (K.Split(TEXT(":"), &K, &V)) e.V = FCString::Atof(*V); e.K = FKey(*K); if (!e.K.IsValid()) UE_LOG(LogDuel, Error, TEXT("bad key %s"), *K); KeyEv.Add(e); } } bGod = FParse::Param(CL, TEXT("god")); bPassive = FParse::Param(CL, TEXT("duelpassive")); if (FParse::Value(CL, TEXT("-duelmusic="), OptMusic)) ApplyOpt(); if (FParse::Value(CL, TEXT("-duelrec="), RecTo)) { FApp::SetUnfocusedVolumeMultiplier(1.f); FApp::SetVolumeMultiplier(1.f); UAudioMixerBlueprintLibrary::StartRecordingOutput(this, 60.f); } bForceResp = FParse::Param(CL, TEXT("botres")); int32 Seed = 0; if (FParse::Value(CL, TEXT("-seed="), Seed)) { FMath::RandInit(Seed); FMath::SRandInit(Seed); } else { FMath::RandInit(FPlatformTime::Cycles()); FMath::SRandInit(FPlatformTime::Cycles()); }
	GEngine->bEnableOnScreenDebugMessages = false; StartMode = St; ToTitle(); DG.Arena->RecaptureSky(); FadeV = 1; WarmT0 = FPlatformTime::Seconds();
	UE_LOG(LogDuel, Display, TEXT("Duel ready. start=%s bot=%d"), *St, bBot);
}
void ADuelGame::Launch()
{
	const FString St = StartMode; int32 Ph = 1; FParse::Value(FCommandLine::Get(), TEXT("-duelphase="), Ph); ToTitle();
	if (St == TEXT("walk")) StartWalk(); else if (St == TEXT("intro")) StartIntro(); else if (St == TEXT("fight")) { StartFight(true); if (Ph == 2) { DG.B->Markers = 1; DG.B->SetPhase(2); DG.Arena->SetMood(1, 1); DG.A->Music("mus_p2", "mus_p2x", .1f, .2f); } } else if (St == TEXT("turn")) { StartFight(true); StartTurn(); } else if (St == TEXT("break") || St == TEXT("final")) { StartFight(true); if (St == TEXT("final")) { DG.B->Markers = 1; DG.B->SetPhase(2); DG.Arena->SetMood(1, 1); } DG.P->Teleport(FVector(-200, 0, 0), 0); DG.B->Teleport(FVector(60, 0, 0), 180); DG.B->St = EBoss::Neutral; DG.B->Break(); } else if (St == TEXT("death")) { StartFight(true); DG.P->Teleport(FVector(-200, 0, 0), 0); DG.P->HP = 0; DG.P->Die(); }
}
bool ADuelGame::Warm()
{   // hold on black until the driver has its shaders, then rehearse every effect and hidden mesh once so nothing hitches mid-fight
	FadeV = FadeTo = 1; WarmV += FMath::Min(FApp::GetDeltaTime(), .05); WarmN++; const double El = FPlatformTime::Seconds() - WarmT0; const bool Q = PipelineStateCache::NumActivePrecacheRequests() == 0; WarmQ = Q ? WarmQ + 1 : 0; if (WarmF == 0) { if ((WarmQ < 25 || WarmN < 40) && El < 40) return true; }
	WarmF++; const FMinimalViewInfo& V = DG.Cam->Last; const FVector F = V.Rotation.Vector(), R = FRotationMatrix(V.Rotation).GetScaledAxis(EAxis::Y), C = V.Location + F * 620; ADuelBoss* B = DG.B;
	if (WarmF == 1) { DG.Arena->CutTorii(); B->ShowGhost(true, C + F * 200); B->Dissolve(.5f); }
	if (WarmF == 30) { DG.Arena->SetMood(1, 1); B->Dissolve(0); }
	if (WarmF % 10 == 2) { auto& X = *DG.Fx; const FLinearColor Rd(1.f, .2f, .1f); X.Deflect(C, FVector::UpVector, 1.f); X.Block(C, FVector::UpVector, true); X.Blood(C, R, 1.f); X.PostureBreak(C); X.Splash(C, 1.f); X.Slam(C, 1.f, WarmF > 30); X.Glint(C, 1.f, Rd); X.Gather(C, 1.f, Rd); X.Burst(C, Rd); X.Resurrect(C); X.Sink(C); X.Erupt(C); X.Dodge(C, R); X.Embers(C, 200, 30, Rd); X.Cut(C, R, 200); X.Petals(C, 30, 200); X.Heal(C); X.WaveTick(C, R, 0, .016f, WarmF > 30); X.Dust(C, 1.f); X.EchoHit(C); X.Smoke(C, 60, Rd); X.Light(C, Rd, 5, 400, .3f); for (int32 i = 0; i < 6; i++) X.TrailPoint(990 + WarmF, C + R * i * 30, C + R * i * 30 + FVector(0, 0, 90), 0); }
	DG.Fx->Step(1 / 60.f); DG.Arena->Step(1 / 60.f, 1 / 60.f); if (WarmF < 62 || (!Q && El < 40)) return true;
	B->ShowGhost(false, C); DG.Fx->Step(4.f); DG.Arena->Step(60, 60); DG.Fx->Clear(); bWarm = true; UE_LOG(LogDuel, Display, TEXT("warm-up %.1fs, %d frames"), El, WarmN); Launch(); return false;
}
void ADuelGame::EndPlay(const EEndPlayReason::Type R)
{
	if (!ShotDir.IsEmpty() && AllFT.Num()) { TArray<float> S = AllFT; S.Sort(); double Sm = 0; int32 Slow20 = 0; for (float f : S) { Sm += f; Slow20 += f > .020f; } FFileHelper::SaveStringToFile(FString::Printf(TEXT("frames %d avg %.2f p50 %.2f p99 %.2f p999 %.2f max %.1f over20ms %d"), S.Num(), 1000 * Sm / S.Num(), 1000 * S[S.Num() / 2], 1000 * S[S.Num() * 99 / 100], 1000 * S[S.Num() * 999 / 1000], 1000 * S.Last(), Slow20), *(ShotDir / TEXT("stats.txt"))); ShotDir.Empty(); }
	 if (Hud && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(Hud.ToSharedRef()); Hud.Reset(); DG = FDuelGlobals(); Super::EndPlay(R); }
#define OPT(X) X(OptMaster) X(OptMusic) X(OptFx) X(OptShake) X(OptSens) X(OptRumble) X(OptBright) X(BestT)
#define OPTI(X) X(OptInvert) X(OptWindow) X(OptReflect) X(OptVSync) X(Tries) X(Wins)
void ADuelGame::LoadOpt() {
#define X(n) GConfig->GetFloat(TEXT("Duel"), TEXT(#n), n, GGameUserSettingsIni);
	OPT(X)
#undef X
#define X(n) GConfig->GetInt(TEXT("Duel"), TEXT(#n), n, GGameUserSettingsIni);
	OPTI(X)
#undef X
}
void ADuelGame::SaveOpt() {
#define X(n) GConfig->SetFloat(TEXT("Duel"), TEXT(#n), n, GGameUserSettingsIni);
	OPT(X)
#undef X
#define X(n) GConfig->SetInt(TEXT("Duel"), TEXT(#n), n, GGameUserSettingsIni);
	OPTI(X)
#undef X
	GConfig->Flush(false, GGameUserSettingsIni);
}
void ADuelGame::ApplyOpt()
{
	DG.A->VMaster = OptMaster; DG.A->VMusic = OptMusic; DG.A->VFx = OptFx; DG.Cam->ShakeAmt = OptShake; DG.Cam->SensX = DG.Cam->SensY = OptSens; DG.Cam->bInvert = OptInvert != 0; DG.Arena->bReflect = true; DG.Arena->ReflScale = OptReflect == 0 ? .35f : OptReflect == 1 ? .5f : OptReflect == 2 ? .66f : 1.f; DG.Arena->PP->Settings.AutoExposureBias = .80f + FMath::Log2(OptBright); if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync"))) V->Set(OptVSync, ECVF_SetByGameSetting);
	static int32 Last = -1; if (Last != OptWindow && !FParse::Param(FCommandLine::Get(), TEXT("RenderOffscreen")) && !GIsEditor && !FParse::Param(FCommandLine::Get(), TEXT("windowed"))) { if (Last >= 0 || OptWindow) if (UGameUserSettings* U = GEngine->GetGameUserSettings()) { U->SetFullscreenMode(OptWindow ? EWindowMode::Windowed : EWindowMode::WindowedFullscreen); U->SetScreenResolution(OptWindow ? FIntPoint(1600, 900) : U->GetDesktopResolution()); U->ApplyResolutionSettings(false); } } Last = OptWindow;
}
void ADuelGame::Quit()
{
	SaveOpt(); UKismetSystemLibrary::QuitGame(this, DG.PC, EQuitPreference::Quit, false); }
void ADuelGame::Shake(float V) { DG.Cam->Trauma(V); }
void ADuelGame::Rumble(float A, float T) { if (OptRumble > .01f) DG.PC->SetRumble(A * OptRumble, T); }
// ------------------------------------------------------------------ flow
static void CineBoth(bool b) { DG.P->bCine = b; DG.B->bCine = b; }
void ADuelGame::ToTitle()
{
	S = EGS::Title; ST = 0; bMenu = false; bFinal = false; DG.Arena->ResetStage(); DG.P->ResetP(true); DG.B->ResetB(); CineBoth(true); DG.P->Teleport(FVector(-2300, 40, 0), 0); DG.P->bAutoWalk = true; DG.P->CineVel = FVector::ZeroVector; DG.B->Teleport(FVector(ADuelArena::BossTorii.X, 0, 0), 180); DG.B->PZ = DG.Arena->ToriiTop - 6; DG.B->Start("b_sit", .01f); DG.B->Homing = 0; DG.B->LookW = 0; DG.A->Muffle = 0; DG.A->StopCue(.5f); DG.A->Music("mus_title", NAME_None, 2.f, 1.f); DG.A->Ambience("amb_lake", .8f, 2.f); bWalkIn = false; TitleCard = -1; FadeV = 1; Fade(0, 1.8f);
	DG.Cam->Cine([](float t) { FCamShot C; const FVector H(ADuelArena::BossTorii.X, 0, DG.Arena->ToriiTop - 40); const float d = 4700 - 260 * FMath::Sin(t * .05f); C.P = H - ADuelArena::MoonDir * d; C.P.Y += 240 + 60 * FMath::Sin(t * .07f); C.P.Z = 58 + 10 * FMath::Sin(t * .11f); C.L = FVector(H.X, -420, 560); C.Fov = 44; return C; });
}
void ADuelGame::StartWalk()
{
	S = EGS::Walk; ST = 0; Tries++; SaveOpt(); DG.Arena->ResetStage(); DG.P->ResetP(true); DG.B->ResetB(); DG.B->bCine = true; DG.P->bAutoWalk = false; DG.P->bLocked = false; DG.B->Teleport(FVector(ADuelArena::BossTorii.X, 0, 0), 180); DG.B->PZ = DG.Arena->ToriiTop - 6; DG.B->Start("b_sit", .01f); DG.B->Homing = 0; DG.P->Teleport(FVector(-4350, 0, 0), 0); bWalkIn = true; DG.Cam->EndCine(0); DG.Cam->Yaw = 0; DG.Cam->Pitch = -4; DG.A->Music(NAME_None, NAME_None, 0, 2.5f); DG.A->Ambience("amb_lake", 1.f, 1.f); FadeV = 1; Fade(0, 1.6f); FightT = 0; ResUsed = 0;
}
void ADuelGame::StartIntro()
{
	S = EGS::Intro; ST = 0; bWalkIn = false; SkipT = 0; FMemory::Memzero(bAct); CineBoth(true); DG.P->Rig.StopAction(.1f); DG.P->Act = nullptr; DG.P->bAutoWalk = true; DG.P->bLocked = true; DG.P->Teleport(FVector(-2600, 0, 0), 0); DG.P->CineVel = FVector(165, 0, 0); DG.B->ResetB(); DG.B->bCine = true; DG.B->Teleport(FVector(ADuelArena::BossTorii.X, 0, 0), 180); DG.B->PZ = DG.Arena->ToriiTop - 6; DG.B->Start("b_sit", .01f); DG.B->Homing = 0; DG.A->Music(NAME_None, NAME_None, 0, .6f); DG.A->Cue("mus_intro"); FadeV = 1; Fade(0, 1.4f); Shots();
}
void ADuelGame::Shots()
{
	DG.Cam->Cine([](float t) {
		FCamShot C; const FVector P = DG.P->Pos, B = DG.B->Pos + FVector(0, 0, DG.B->PZ); const FVector Top(ADuelArena::BossTorii.X, 0, DG.Arena->ToriiTop + 70); const FVector M = ADuelArena::MoonDir; auto L = [](float a, float b, float u) { return FMath::Lerp(a, b, Sst(u)); };
		if (t < 3.1f) { C.P = P + FVector(170 - t * 6, 62, 15); C.L = P + FVector(10, 0, 26 + t * 3); C.Fov = 42; C.Focus = 165; C.FStop = 2.2f; }                                        // feet and rings on black glass
		else if (t < 6.f) { const float u = (t - 3.1f) / 2.9f; C.P = P + FVector(560 - 80 * u, -120, 58); C.L = P + FVector(0, 25, 135); C.Fov = 38; C.Focus = 520; C.FStop = 2.8f; }       // the ronin, gates receding behind
		else if (t < 10.f) { const float u = (t - 6) / 4; C.P = Top - M * 3550; C.P.Z = 60; C.L = Top + FVector(0, 0, -240 + 130 * u); C.Fov = L(38, 25, u); }             // first look: a seated figure cut out of the moon
		else if (t < 14.f) { const float u = (t - 10) / 4; C.P = Top - M * (1500 - 190 * u) + FVector(0, 60 - 70 * u, -40); C.L = Top + FVector(0, 0, 25 + 55 * u); C.Fov = L(29, 25, u); }          // he rises
		else if (t < 16.1f) { const float u = (t - 14) / 2.1f; C.P = B + FVector(-430, 130 - 60 * u, 60); C.L = B + FVector(0, 0, 150 - 20 * u); C.Fov = 44; C.Roll = 7 - 10 * u; }              // falling with him
		else if (t < 17.25f) { C.P = FVector(760, -240, 20); C.L = FMath::Lerp(FVector(1500, 0, 520), B + FVector(0, 0, 120), .75); C.Fov = 58; }                                             // from the water
		else if (t < 20.f) { const float u = (t - 17.25f) / 2.75f; C.P = B + FVector(-330 - 40 * u, 74, 15 + 20 * Sst(.3f, 1, u)); C.L = B + FVector(0, 0, L(26, 175, (u - .30f) / .6f)); C.Fov = 40; C.Focus = 340; C.FStop = 3.5f; }   // feet, silence, then the hat lifts
		else if (t < 23.4f) { const float u = (t - 20) / 3.4f; C.P = B + FVector(-520 + 30 * u, -150 + 30 * u, 42); C.L = B + FVector(0, 0, 172); C.Fov = 38; C.Focus = 520; C.FStop = 3; }
		else if (t < 26.3f) { const float u = (t - 23.4f) / 2.9f; C.P = B + FVector(250 - 20 * u, 135, 74); C.L = FMath::Lerp(B, P, .75) + FVector(0, -20, 120); C.Fov = 46; }                    // over his shoulder: the lanterns die
		else if (t < 29.f) { const float u = (t - 26.3f) / 2.7f; C.P = B + FVector(-330 - 20 * u, -300, 62); C.L = B + FVector(-20, 10, 178); C.Fov = t < 27.5f ? L(42, 36, u * 2) : 46; C.Roll = t < 27.5f ? 0 : -4; }   // the draw
		else if (t < 34.2f) { const float u = (t - 29) / 5.2f; C.P = P + FVector(-330 + 60 * u, 118, 46); C.L = FVector(1100, -60, 350); C.Fov = 60 - 3 * u; }                                    // the gate falls, the name appears
		else { const float u = (t - 34.2f) / 2.6f; C.P = P + FVector(200 - 25 * u, -78, 118); C.L = P + FVector(0, 0, 146); C.Fov = 40; C.Focus = 205; C.FStop = 2.4f; }
		return C; });
}
void ADuelGame::EndIntro()
{
	bSeenIntro = true; DG.A->StopCue(ST > 34 ? 2.f : .4f); if (ST < 36) { if (ST < 27.4f) DG.Arena->CutTorii(); DG.Arena->Step(60, 60); DG.Fx->Clear(); } for (int32 i = 0; i < DG.Arena->NumLane(); i++) DG.Arena->KillLantern(i); DG.P->Teleport(FVector(-420, 0, 0), 0); DG.B->PZ = 0; if (FMath::Abs(DG.B->Pos.X - 640) > 160) DG.B->Teleport(FVector(640, 0, 0), 180); TitleCard = -1; DG.B->EndAct(.4f); const bool Skip = ST < 36; StartFight(false); if (Skip) { FadeV = 1; Fade(0, .7f); }
}
void ADuelGame::StartFight(bool bRetry)
{
	if (bRetry) { Tries++; DG.P->ResetP(true); DG.B->ResetB(); DG.Arena->ResetStage(); DG.Arena->CutTorii(); DG.Arena->Step(60, 60); for (int32 i = 0; i < DG.Arena->NumLane(); i++) DG.Arena->KillLantern(i); DG.Fx->Clear(); DG.P->Teleport(FVector(-620, 0, 0), 0); DG.B->Teleport(FVector(560, 0, 0), 180); FadeV = 1; Fade(0, .8f); DG.A->Ambience("amb_lake", .7f, 1.f); SaveOpt(); FightT = 0; ResUsed = 0; }
	S = EGS::Fight; ST = 0; bWalkIn = false; CineBoth(false); DG.P->bAutoWalk = false; DG.P->bLocked = true; DG.B->BeginFight(); DG.B->Think = bRetry ? 1.5f : 1.1f; DG.Cam->EndCine(0.f); DG.Cam->PushIn(); DG.A->Muffle = 0; DG.A->Music("mus_p1", "mus_p1x", .3f, .5f); DG.A->SetHeat(.4f); TS = 1; SlowT = 0; Hurt = 0; bFinal = false;
}
void ADuelGame::Retry() { StartFight(true); }
void ADuelGame::BeginDeathblow()
{
	bFinal = DG.B->Markers <= 1; S = EGS::Deathblow; ST = 0; FMemory::Memzero(bAct); CineBoth(true); DG.B->St = EBoss::Deathblow; const FVector N = Flat(DG.P->Pos - DG.B->Pos).GetSafeNormal(); DB0 = DG.P->Pos; DB1 = DG.B->Pos + N * (bFinal ? 232 : 162); DBy = YawOf(-N); DG.B->Yaw = YawOf(N); DG.P->bGuard = false; DG.P->Yaw = DBy; DG.P->Vel = DG.P->Push = FVector::ZeroVector; DG.B->Vel = DG.B->Push = FVector::ZeroVector; DG.P->Start(bFinal ? "p_final" : "p_dblow", .08f); DG.B->Start(bFinal ? "b_final_v" : "b_dblow_v", .10f); DG.P->Homing = DG.B->Homing = 0; DG.P->Rig.Lean = FVector::ZeroVector; DG.B->ActYaw = DG.B->Yaw; DG.P->ActYaw = DBy; DG.A->Duck(.8f, bFinal ? 5.f : 2.6f); if (bFinal) DG.A->Music(NAME_None, NAME_None, 0, 1.2f);
	const FVector Mid = DG.B->Pos + N * 70; const FVector Sd(-N.Y, N.X, 0); const float Sg = (Sd.X > 0) == (N.X > 0) ? 1 : -1; const bool F = bFinal; const FVector Bp = DG.B->Pos;
	DG.Cam->Cine([=](float t) { FCamShot C; const float a = F ? 62 - t * 7 : 66 - t * 13; const FVector D = Sd * Sg * FMath::Sin(FMath::DegreesToRadians(a)) + N * FMath::Cos(FMath::DegreesToRadians(a)); if (F && t > 2.6f) { const float u = Sst((t - 2.6f) / 5); const FVector H = Bp + FVector(0, 0, 130 + 90 * u); C.P = Bp + (N * .9 + Sd * Sg * .45) * (330 + 230 * u) + FVector(0, 0, 70 - 18 * u); C.L = H; C.Fov = 46 + 6 * u; return C; } const float R = t < .32f ? 420 : F ? 360 - 20 * t : 330 - 24 * t; C.P = Mid + D * R + FVector(0, 0, t < .32f ? 120 : 92 + 10 * t); C.L = Mid + FVector(0, 0, F ? 112 : 118); C.Fov = 48; C.Roll = Sg * (t > 1.2f && !F ? 5 : 2); return C; });
}
void ADuelGame::DeathblowEv(FName E)
{
	const FVector C = DG.B->Chest(), N = Flat(DG.P->Pos - DG.B->Pos).GetSafeNormal(); FVector A, B; DG.P->BladeNow(0, A, B);
	if (E == "stab") { DG.A->Play("db_stab", C, 1.f); DG.Fx->Blood(C, -N + FVector(0, 0, .2), 2.f); DG.Fx->Blood(C, N, 1.3f); Shake(.8f); Slow(.12f, .30f); Rumble(1, .3f); DG.B->Flash = .8f; DG.P->Stop(.10f); DG.B->Stop(.10f); }
	else if (E == "twist") { DG.A->Pool(TEXT("flesh"), 6, C, .9f, .8f); DG.Fx->Blood(C, N, 1.f); Shake(.3f); }
	else if (E == "rip") { DG.A->Play("db_rip", C, 1.f); for (int32 i = 0; i < 4; i++) DG.Fx->Blood(C, (N * .6 + FVector(Rnd(-.6f, .6f), Rnd(-.6f, .6f), .9)).GetSafeNormal(), 2.5f); Shake(1.f); Slow(.15f, .35f); Rumble(1, .4f); DG.B->Flash = .9f; DG.Cam->Punch(3); if (DG.B->Markers > 0) DG.B->Markers--; DG.P->HP = FMath::Min(100.f, DG.P->HP + 0); if (DG.P->Pips < DG.P->PipMax) DG.P->PipCharge = 1; if (DG.P->Pips < DG.P->PipMax) { DG.P->Pips++; DG.P->PipCharge = 0; } }
}
void ADuelGame::StartTurn()
{
	UE_LOG(LogDuel, Display, TEXT("RESULT phase2 t=%.0f php=%.0f gourd=%d"), FightT, DG.P->HP, DG.P->Gourd); S = EGS::Turn; ST = 0; FMemory::Memzero(bAct); CineBoth(true); DG.B->Markers = 1; DG.B->St = EBoss::Cine; DG.B->Posture = 0; DG.P->Posture = 0; DG.P->Act = nullptr; DG.P->Rig.StopAction(.01f); DG.B->Teleport(FVector(420, 0, 0), 180); DG.P->Teleport(FVector(-260, 0, 0), 0); DG.P->bAutoWalk = true; DG.P->CineVel = FVector::ZeroVector; DG.B->Start("b_rise", .01f); DG.B->ActYaw = 180; DG.B->Homing = 0; DG.B->ActHold = 0; DG.A->Music(NAME_None, NAME_None, 0, .5f); DG.A->Cue("mus_turn"); FadeV = 1; Fade(0, .5f);
	DG.Cam->Cine([](float t) { FCamShot C; const FVector B = DG.B->Pos; const FVector M = ADuelArena::MoonDir; const FVector H = B + FVector(0, 0, 205); auto L = [](float a, float b, float u) { return FMath::Lerp(a, b, Sst(u)); };
		if (t < 2.5f) { C.P = B + FVector(-400 + 22 * t, 60, 44); C.L = B + FVector(0, 0, FMath::Max(100.0, DG.B->BonePos("head").Z - 42)); C.Fov = 42; C.Focus = 340; C.FStop = 3.f; } else if (t < 5.8f) { const float u = (t - 2.5f) / 3.3f; C.P = H - M * L(430, 330, u); C.P.Z = FMath::Max(C.P.Z, 60.0); C.L = H + FVector(0, 0, 12); C.Fov = L(50, 42, u); } else { const float u = (t - 5.8f) / 3.6f; C.P = FVector(-460 - 40 * u, 150 - 40 * u, 66); C.L = FVector(420, -30, 215); C.Fov = 62 - 4 * u; } return C; });
}
void ADuelGame::EndTurn() { S = EGS::Fight; ST = 0; CineBoth(false); DG.P->bAutoWalk = false; DG.B->HP = DG.B->HPMax; DG.B->LagHP = 100; DG.B->Posture = 0; DG.B->SetPhase(2); DG.Arena->SetMood(1, 1); DG.B->EndAct(.4f); DG.B->BeginFight(); DG.B->Think = .5f; DG.Cam->EndCine(.8f); DG.B->PZ = 0; }
void ADuelGame::CineEv(FName E)
{
	EvN = E; EvT = 0; const FVector C = DG.B->Chest(); FVector A, B; DG.B->BladeNow(0, A, B);
	if (E == "cut") { DG.Arena->CutTorii(); DG.Fx->Cut(DG.B->Pos + FVector(-40, 0, 165), FVector(-.12, 1, -.13), 900); DG.Fx->Cut(ADuelArena::BossTorii + FVector(-90, 0, 700), FVector(0, 1, -.28), 1700); DG.A->Play2D("slam_1", .5f); DG.A->Play2D("torii_fall", .9f); Shake(.8f); DG.Fx->Petals(DG.B->Pos + FVector(0, 0, 150), 60, 700); }
	else if (E == "eat") { DG.A->Play2D("moon_eat", 1.f); Shake(.5f); DG.Fx->Glint(DG.B->BonePos("head"), 1.5f, FLinearColor(1.f, .5f, .4f)); }
	else if (E == "burst") { DG.A->Play2D("burst", 1.f); Shake(1.25f); Rumble(1, .7f); DG.Fx->Burst(C, FLinearColor(1.f, .08f, .04f)); DG.Fx->Petals(C, 120, 1500); DG.Fx->Embers(DG.B->Pos, 500, 120, FLinearColor(1.f, .16f, .05f)); DG.B->Rig.Impulse(FVector(0, 0, 30000)); DG.P->Rig.Impulse(FVector(-26000, 0, 5000)); }
	else if (E == "kneel") { DG.A->Pool(TEXT("splash"), 4, DG.B->Pos, .8f); DG.Fx->Splash(DG.B->Pos, 1.6f); } else if (E == "fade") { DG.A->Play2D("mus_victory", OptMusic); }
}
void ADuelGame::OnPlayerDeath() { UE_LOG(LogDuel, Display, TEXT("RESULT death t=%.0f mk=%d bhp=%.0f bpo=%.0f pips=%d by=%s"), FightT, DG.B->Markers, DG.B->HP, DG.B->Posture, DG.P->Pips, DG.B->Act ? *DG.B->Act->Name.ToString() : TEXT("-")); S = EGS::Dying; ST = 0; Slow(.25f, .9f); DG.B->St = DG.B->St == EBoss::Sunk || DG.B->PZ < -5 ? DG.B->St : EBoss::Taunt; DG.B->StT = 0; DG.A->Play2D("death", 1.f); DG.A->SetHeat(0); }
void ADuelGame::Win() { UE_LOG(LogDuel, Display, TEXT("RESULT win t=%.0f res=%d defl=%d"), FightT, ResUsed, DG.P->NDeflect); S = EGS::Victory; ST = 0; Wins++; if (BestT <= 0 || FightT < BestT) BestT = FightT; SaveOpt(); }
void ADuelGame::ThrowTool(const FVector& P, int32 T) { FKun K; K.P = P; const FVector Tg = DG.B->Chest(); K.V = (Tg - P).GetSafeNormal() * (T ? 2100 : 3600); K.T = 0; K.K = T; Kun.Add(K); DG.A->Pool(TEXT("throw"), 3, P, .8f); }
void ADuelGame::StepTools(float Dt)
{
	for (int32 i = Kun.Num() - 1; i >= 0; i--) { FKun& K = Kun[i]; const FVector P0 = K.P; K.P += K.V * Dt; K.T += Dt; FDuelPart p; p.Mode = FDuelPart::Streak; p.Cell = 2; p.P = K.P; p.V = K.V * .3; p.S0 = K.K ? 5 : 2.2f; p.S1 = 1; p.Str = .05f; p.Life = .07f; p.C0 = K.K ? FLinearColor(1, .7f, .3f) : FLinearColor(.8f, .9f, 1.f); p.C1 = p.C0; p.I = K.K ? 9 : 4; DG.Fx->Add(p); FVector A, B; float R; DG.B->HurtCapsule(A, B, R); FVector X, Y; FMath::SegmentDistToSegmentSafe(P0, K.P, A, B, X, Y); if (FVector::Dist(X, Y) < R + 12 && DG.B->St != EBoss::Sunk) { if (K.K) { DG.A->Play("burst", X, .5f, 1.6f); Shake(.5f); } DG.B->ToolHit(K.K, X); Kun.RemoveAt(i); } else if (K.T > 1.2f || K.P.Z < 0) { DG.Fx->Splash(K.P, .5f); Kun.RemoveAt(i); } }
}
void ADuelGame::ScreenFx(float Dt)
{
	Hurt = Damp(Hurt, 0, 4.2f, Dt); ADuelArena* A = DG.Arena; ADuelPlayer* P = DG.P; const bool Dead = S == EGS::Dying || S == EGS::Choice; static float Rd = 0, Ds = 0, Dk = 0, Rl = 0, Fl = 0; Rd = Damp(Rd, Dead ? 1.f : 0.f, Dead ? 1.7f : 4.f, Dt); const float Low = P->HP < 32 && S == EGS::Fight ? (.32f + .10f * FMath::Sin(ST * 5)) * (1 - P->HP / 32) : 0; Ds = Damp(Ds, Dead ? .75f : S == EGS::Fade ? .8f : 0.f, 2.2f, Dt); Dk = Damp(Dk, Dead ? .22f : 0.f, 1.6f, Dt);
	const bool Rs = S == EGS::Resurrect; Rl = Damp(Rl, Rs && ST < .55f ? .55f : (S == EGS::Turn && EvN == "burst" && EvT < .25f) ? .5f : 0.f, 9, Dt); Fl = 0; if (EvN == "cut" && EvT < .10f) Fl = .85f * (1 - EvT / .10f); if (EvN == "burst" && EvT < .35f) Fl = .9f * (1 - EvT / .35f); if (Rs && ST < .35f) Fl = .7f * (1 - ST / .35f);
	A->SetPP("RedVig", FMath::Clamp(Rd + Low + Hurt * .55f, 0.f, 1.f)); A->SetPP("Desat", Ds); A->SetPPV("GradeCol", FLinearColor(1.05f, .80f, .76f)); A->SetPP("Dark", FMath::Clamp(Dk + (S == EGS::Turn && ST > 4.4f && EvN != "burst" ? .45f * Sst((ST - 4.4f) / .8f) : 0), 0.f, 1.f)); A->SetPP("Radial", Rl); A->SetPP("Chroma", .05f + Hurt * 1.1f); A->SetPP("Vig", DG.Cam->InCine() ? .55f : .40f); A->SetPPV("Flash", FLinearColor(1.f, EvN == "burst" ? .35f : Rs ? .55f : .96f, EvN == "burst" ? .28f : Rs ? .55f : .92f, Fl));
	FVector2D Sc(.5, .5); if (GEngine && GEngine->GameViewport) { FVector2D V; GEngine->GameViewport->GetViewportSize(V); FVector2D Q; if (V.X > 1 && DG.PC->ProjectWorldLocationToScreen((S == EGS::Turn ? DG.B->Pos : P->Pos) + FVector(0, 0, 100), Q)) Sc = Q / V; } A->SetPPV("Center", FLinearColor(FMath::Clamp(Sc.X, .1, .9), FMath::Clamp(Sc.Y, .1, .9), 0));
}
void ADuelGame::Tick(float Dt)
{
	Super::Tick(Dt); if (!bReady) return; if (!bWarm && Warm()) return; RealDt = FMath::Clamp(Dt, .0005f, .05f); Frame++; SimClock += RealDt; EvT += RealDt; FT.Add(Dt); if (!ShotDir.IsEmpty() && AllFT.Num() < 200000) AllFT.Add(Dt); FadeV = FMath::FInterpConstantTo(FadeV, FadeTo, RealDt, FadeR); ADuelPlayer* P = DG.P; ADuelBoss* B = DG.B; FDuelInput I; FMenuIn M; while (KeyEv.Num() && KeyEv[0].T <= SimClock) { const FKeyEv e = KeyEv[0]; KeyEv.RemoveAt(0); const FInputDeviceId Id = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(); if (e.M == '=') DG.PC->InputKey(FInputKeyEventArgs(nullptr, Id, e.K, e.V, RealDt, 1, 0)); else DG.PC->InputKey(FInputKeyEventArgs(nullptr, Id, e.K, e.M == '+' ? IE_Pressed : IE_Released, 1.f, false, 0)); UE_LOG(LogDuel, Display, TEXT("key %.2f %c%s"), e.T, e.M, *e.K.ToString()); } DG.PC->Poll(I, M); if (bBot) Bot(I); if (Hud) Hud->MenuTick(M, RealDt);
	if (bMenu) { SimDt = 0; DG.A->Step(RealDt); if (QuitAt > 0 && SimClock > QuitAt) Quit(); goto Shot; }
	{
		float Tg = 1; if (SlowT > 0) { SlowT -= RealDt; Tg = SlowS; } TS = SlowT > 0 ? Tg : Damp(TS, 1, 9, RealDt); SimDt = RealDt * TS; ST += RealDt; if (S == EGS::Fight) FightT += RealDt;
		if (SForce >= 0 && S == EGS::Fight && B->St == EBoss::Neutral && ST > .8f) { B->ForceMove(SForce); }
		switch (S)
		{
		case EGS::Walk: P->bLocked = false; if (P->Pos.X > -2050) { if (FadeTo < .5f) Fade(1, .45f); if (FadeV > .98f) StartIntro(); } break;
		case EGS::Intro:
		{
			auto At = [&](int32 i, float t) { if (ST >= t && !bAct[i]) { bAct[i] = true; return true; } return false; }; const float t = ST; if (M.Ok || M.Start || M.Back) SkipT = 2.5f; if (SkipT > 0) SkipT -= RealDt; if (t > .6f && (DG.PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom) || DG.PC->IsInputKeyDown(EKeys::SpaceBar) || DG.PC->IsInputKeyDown(EKeys::Enter))) { GrabT += RealDt; if (GrabT > .55f) { GrabT = 0; EndIntro(); break; } } else GrabT = 0;
			if (At(0, 9.2f)) { P->CineVel = FVector::ZeroVector; } if (At(1, 10.2f)) { B->Start("b_stand", .4f); B->Homing = 0; DG.A->Pool(TEXT("cloth"), 5, P->Pos, .8f, .7f); } if (At(2, 13.8f)) { B->Start("b_fall", .5f); B->Homing = 0; DG.A->Play2D("dash", .6f, .7f); }
			if (t > 13.9f && t < 17.22f) { const float H = DG.Arena->ToriiTop; const float u = t < 16.1f ? .30f * FMath::Square((t - 13.9f) / 2.2f) : .30f + .70f * FMath::Pow((t - 16.1f) / 1.12f, 1.7f); B->PZ = H * (1 - FMath::Clamp(u, 0.f, 1.f)); B->Pos.X = 1750 - 250 * Sst((t - 13.9f) / 2.6f); }
			if (At(3, 17.2f)) { B->PZ = 0; B->Start("b_land", .12f); B->Homing = 0; DG.Arena->Ripple(B->Pos, 1.1f); DG.A->Play2D("ripple", .9f); P->Teleport(FVector(-420, 0, 0), 0); } if (At(4, 18.35f)) { DG.Fx->Slam(B->Pos, 1.8f, false); DG.A->Play2D("shockwave", 1.f); Shake(.8f); DG.Fx->Petals(B->Pos + FVector(0, 0, 60), 80, 1100); DG.Arena->Ripple(B->Pos, 2.4f); }
			if (t > 19.6f && t < 26.1f) { if (!bAct[5]) { bAct[5] = true; B->EndAct(.5f); } B->Vel = FVector(-132 * Sst((t - 19.6f) / .6f) * (1 - Sst((t - 25.6f) / .5f)), 0, 0); B->Yaw = 180; } else if (t > 26.1f && t < 26.2f) B->Vel = FVector::ZeroVector; { const int32 n = FMath::FloorToInt((t - 23.5f) / .20f); if (t > 23.5f) for (int32 k = 0; k <= FMath::Min(n, 13); k++) DG.Arena->KillLantern(13 - k); }
			if (At(6, 26.2f)) { B->Start("b_showcut", .3f); B->Homing = 0; DG.A->Play2D("draw", .8f); } if (At(7, 31.f)) { TitleCard = 0; } if (TitleCard >= 0) TitleCard += RealDt; if (At(8, 34.3f)) { DG.A->Play2D("sheathe", .5f, 1.2f); } if (t > 34.6f) P->Rig.SetStance("p_guard", 5); if (t > 36.9f) EndIntro(); break;
		}
		case EGS::Fight: if (B->Phase == 2 && !bAct[15] && ST > 0) {} if (I.Lock) { P->bLocked = !P->bLocked; DG.A->Play2D("ui_move", .3f); } if (I.NextTool) { P->Tool ^= 1; DG.A->Play2D("ui_move", .4f); } if (M.Start && ST > .3f) { bMenu = true; if (Hud) Hud->OpenMenu(); DG.A->Play2D("ui_open", .7f); } { const float H = B->St == EBoss::Attack || B->St == EBoss::React || B->St == EBoss::Broken ? 1.f : B->St == EBoss::Sunk ? .15f : .45f; DG.A->SetHeat(FMath::Lerp(H, 1.f, P->Chain > 2 ? .6f : 0.f)); } if (P->PipCharge >= 1 && P->Pips < P->PipMax) { P->Pips++; P->PipCharge = 0; DG.A->Play2D("ui_ok", .5f); } break;
		case EGS::Deathblow: { const float U = Sst(ST / .16f); P->Pos = FMath::Lerp(DB0, DB1, (double)U) + (P->Pos - P->Pos); DB0 = DB0; (void)U; if (ST >= .16f) { P->bRootMotion = true; } if (bFinal) { if (ST > 3.0f) { const float u = (ST - 3.0f) / 2.6f; B->Dissolve(Sst(u) * 1.02f); DG.Arena->SetMood(1 - Sst((ST - 3.0f) / 3.0f), 1 - Sst((ST - 3.0f) / 2.2f)); if (u < 1 && FMath::FRand() < .7f) { DG.Fx->Petals(B->Pos + FVector(0, 0, Rnd(20, 180)), 3, 150); DG.Fx->Embers(B->Pos + FVector(0, 0, 60), 60, 2, FLinearColor(1.f, .4f, .2f)); } if (u >= 1) B->SetMeshVis(false); } if (ST > 5.6f) { Win(); } } else if (!P->Act || ST > 2.75f) StartTurn(); break; }
		case EGS::Turn: { const float E = Sst((ST - 2.0f) / 2.4f), Ph = EvN == "burst" ? Sst(EvT / .45f) : 0; DG.Arena->SetMood(E, Ph); if (EvN == "burst" && EvT < 9 && !bAct[1]) { bAct[1] = true; B->Sheen(1); } if (ST > 4.2f && EvN != "burst") for (int32 i = 0; i < 2; i++) DG.Fx->Gather(B->Chest(), 1.6f, FLinearColor(1.f, .12f, .06f)); if (ST > 7.0f && !bAct[2]) { bAct[2] = true; TitleCard = 100; DG.A->Play2D("growl", .8f); } if (!B->Act && !bAct[3]) { bAct[3] = true; B->SetPhase(2); } if (ST > 9.4f) { TitleCard = -1; EndTurn(); } if (ST < .2f) EvN = NAME_None; break; }
		case EGS::Dying: if (ST > 1.5f) { if (P->Pips > 0) { S = EGS::Choice; ST = 0; } else if (ST > 3.6f) { Fade(1, .8f); S = EGS::Fade; ST = 0; } } break;
		case EGS::Choice: if (ST > .65f) { if (M.ResP || (bBot && ST > 1.6f)) { S = EGS::Resurrect; ST = 0; P->Resurrect(); ResUsed++; DG.A->Play2D("resurrect", 1.f); Shake(.6f); Rumble(.9f, .6f); } else if (M.DieP) { DG.A->Play2D("ui_ok", .7f); S = EGS::Fade; ST = 0; Fade(1, 1.f); } } break;
		case EGS::Resurrect: if (ST > .9f) { S = EGS::Fight; ST = 0; if (B->St == EBoss::Taunt) { B->BeginFight(); B->Think = .9f; } } break;
		case EGS::Fade: if (ST > 1.3f) Retry(); break;
		case EGS::Victory: if (ST > 4.f && (M.Ok || M.Start)) { if (ST > 4.2f) { DG.A->Play2D("ui_ok", .7f); ToTitle(); } } break;
		default: break;
		}
		DG.A->Muffle = Damp(DG.A->Muffle, S == EGS::Dying || S == EGS::Choice ? .8f : 0.f, 3, RealDt);
		if (S == EGS::Turn && ST > 0) {} if (B->Phase == 2 && S == EGS::Fight && !bAct[14]) { bAct[14] = true; DG.A->Music("mus_p2", "mus_p2x", .6f, .3f); DG.A->Ambience("amb_eclipse", .8f, 1.5f); }
		if (P->HitStop <= 0 || true) { P->Step(S == EGS::Fight || S == EGS::Walk ? I : FDuelInput(), SimDt, RealDt); B->Step(SimDt, RealDt); } P->Finish(SimDt, RealDt); B->Finish(SimDt, RealDt); B->PostStep(SimDt, RealDt); StepTools(SimDt); DG.Fx->Focus = Flat(DG.Cam->Last.Location + DG.Cam->Last.Rotation.Vector() * 500); DG.Fx->Step(SimDt); DG.Arena->Step(SimDt, RealDt); if (B->Phase == 2 && FMath::FRand() < SimDt * 9) DG.Fx->Embers(B->Pos, 420, 1, FLinearColor(1.f, .18f, .06f)); DG.A->Step(RealDt); ScreenFx(RealDt); const float HA = (S == EGS::Fight || S == EGS::Resurrect || S == EGS::Dying || S == EGS::Choice) ? 1.f : 0.f; HudA = Damp(HudA, HA, HA > .5f ? 3.f : 7.f, RealDt);
	}
Shot:
	if (ShotEvery > 0 && SimClock >= ShotFrom && SimClock <= ShotTo && Frame % ShotEvery == 0) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s/f%05d.png"), *ShotDir, Frame), true, false);
	if (!RecTo.IsEmpty() && QuitAt > 0) { FApp::SetVolumeMultiplier(1.f); if (SimClock > QuitAt - 1.5f) { UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this, EAudioRecordingExportType::WavFile, FPaths::GetBaseFilename(RecTo), FPaths::GetPath(RecTo)); RecTo.Empty(); } }
	if (bBot || ShotEvery) { LogT += RealDt; if (LogT > 2) { LogT = 0; float Mx = 0, Sm = 0; for (float f : FT) { Mx = FMath::Max(Mx, f); Sm += f; } UE_LOG(LogDuel, Display, TEXT("t=%.1f S=%d php=%.0f ppo=%.0f bhp=%.0f bpo=%.0f mk=%d ph=%d defl=%d blk=%d hit=%d mik=%d jmp=%d dist=%.0f mv=%s avg=%.2fms max=%.1fms fx=%d"), SimClock, (int32)S, P->HP, P->Posture, B->HP, B->Posture, B->Markers, B->Phase, P->NDeflect, P->NBlock, P->NHitTaken, P->NMikiri, P->NJump, P->DistTo(B), *B->LastMove, 1000 * Sm / FMath::Max(FT.Num(), 1), Mx * 1000, DG.Fx->NumLive); FT.Reset(); } }
	if (QuitAt > 0 && SimClock > QuitAt) { FString U; for (auto& K : B->Used) U += FString::Printf(TEXT("[%s x%d] "), *K.Key, K.Value); UE_LOG(LogDuel, Display, TEXT("DONE t=%.1f wins=%d deaths=%d moves=%s"), SimClock, Wins, Tries, *U); QuitAt = 0; FPlatformMisc::RequestExit(false); }
}
void ADuelGame::Bot(FDuelInput& I)
{   // a stand-in player for balancing: reads threats and answers with human-ish timing noise
	I = FDuelInput(); ADuelPlayer* P = DG.P; ADuelBoss* B = DG.B; if (S == EGS::Walk) { I.Move.Y = 1; return; } if (S != EGS::Fight) return; if (BotSkill < 0) { const float d = P->DistTo(B); const int32 K = -FMath::RoundToInt(BotSkill); BotNext -= RealDt; const bool Go = BotNext < 0; if (d > 230) I.Move.Y = 1; if (B->St == EBoss::Broken) { if (Go) { I.Atk = true; BotNext = .2f; } return; } if (K == 1) I.GuardHeld = true; else if (K == 2) { if (Go) { I.Guard = true; BotNext = .13f; } I.GuardHeld = BotNext > .06f; } else if (K == 3) { if (Go) { I.Atk = true; BotNext = .12f; } } else if (K == 4) { if (Go) { I.Dodge = true; I.Move = FVector2D(1, 0); BotNext = .45f; } else if (BotNext < .15f) I.Atk = d < 230; } else if (K == 5) { static bool f = false; if (Go) { f = !f; if (f) I.Atk = true; else I.Guard = true; BotNext = .16f; } I.GuardHeld = !f && BotNext > .05f; } else if (K == 6) { if (Go) { I.Art = true; BotNext = .3f; } } return; } const FDuelThreat T = B->NextHit(); const float D = P->DistTo(B); BotGuardT -= RealDt; BotNext -= RealDt; BotRel -= RealDt; if (BotRel > 0) I.GuardHeld = true; static float Seen = 99; static bool bSkip = false; static float Lead = .08f; if (T.T > Seen + .05f || T.T > 5) { bSkip = FMath::FRand() > BotSkill; Lead = .085f + Rnd(-.05f, .05f) * (1.5f - BotSkill); } Seen = T.T; if (DG.Cam) DG.Cam->Yaw = DG.Cam->Yaw;
	if (B->St == EBoss::Broken) { if (D > 260) I.Move.Y = 1; else if (BotNext < 0) { I.Atk = true; BotNext = .2f; } return; }
	if (P->InAir()) { if (BotNext < 0 && B->SweepWindow() && P->AirT > .32f) { I.Jump = true; BotNext = .3f; } return; }
	if (!bSkip && T.T < 1.2f && T.Per == 'T') { if (T.T < .24f && D < 600 && BotNext < 0) { I.Dodge = true; BotNext = .35f; } return; } if (!bSkip && T.Per == 'S' && T.T < 1.f) { if (T.T < .26f && BotNext < 0) { I.Jump = true; BotNext = .3f; } return; } if (!bSkip && T.bRing && T.T < .9f) { if (T.T < .22f && BotNext < 0) { I.Jump = true; BotNext = .4f; } return; }
	if (T.T < 1.f) { if (!bSkip && T.T < Lead && BotGuardT < 0) { I.Guard = true; BotRel = .13f; BotGuardT = .14f; } if (T.T < .45f) return; }
	if (P->HP < 45 && P->Gourd > 0 && (D > 420 || B->St == EBoss::React) && BotNext < 0 && T.T > 1.1f) { I.Heal = true; BotNext = 1.f; return; } if (D > 235) I.Move.Y = 1; else if (BotNext < 0 && (B->St == EBoss::React || B->St == EBoss::Neutral || T.T > .6f)) { I.Atk = true; BotNext = Rnd(.30f, .42f); if (FMath::FRand() < .25f) BotNext = Rnd(.6f, 1.2f); }
}
