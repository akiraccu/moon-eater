#pragma once
#include "DuelFighter.h"
#include "DuelPlayer.generated.h"
struct FDuelInput { FVector2D Move = FVector2D::ZeroVector, Look = FVector2D::ZeroVector; bool AtkHeld = false, GuardHeld = false, DodgeHeld = false, Atk = false, Guard = false, Dodge = false, Jump = false, Heal = false, Tool = false, Art = false, Lock = false, NextTool = false; };
class ADuelBoss;
UCLASS() class ADuelPlayer : public ADuelFighter
{
	GENERATED_BODY()
public:
	void Setup(); void Step(const FDuelInput& In, float Dt, float RealDt); void ResetP(bool bFull); virtual void OnEv(const FDuelEv& E) override; virtual EHitRes ReceiveHit(const FDuelHit& H, ADuelFighter* By) override; virtual void OnHitResult(const FDuelEv& E, EHitRes R, const FDuelHit& H) override; virtual void OnActEnd() override;
	void Resurrect(); void Die(); bool InAir() const { return bAir; } float DefWindow() const; bool Vulnerable() const { return In("p_gbreak"); } bool Guarding() const { return bGuard; }
	bool bAir = false, bGuard = false, bSprint = false, bDead = false, bLocked = true, bThrustReady = false; int32 Combo = 0; float GuardT = 9, DefWin = 0, SinceDef = 9; int32 Spam = 0; float IFrame = 0, HealLeft = 0; int32 Gourd = 5, GourdMax = 5, Emblems = 15; int32 Tool = 0, Art = 0; int32 Pips = 1, PipMax = 2; float PipCharge = 0; float TalkT = 0; int32 NDeflect = 0, NBlock = 0, NHitTaken = 0, NMikiri = 0, NJump = 0, Chain = 0; float ChainT = 0; float StunMul = 1; bool bJumpKicked = false; float ArtFx = 0; float AirT = 0; bool bAutoWalk = false; FVector CineVel = FVector::ZeroVector; float FreeYaw = 0; float DblT = -1;
private:
	struct FBuf { float Atk = 9, Dodge = 9, Jump = 9, Heal = 9, Tool = 9, Art = 9, Guard = 9; } Buf; float DodgeHoldT = 0; float LastPress = 9; int32 AlertN = 0; bool bWantThrust = false; FVector WishDir = FVector::ZeroVector; float BreathT = 0;
	enum ECancel { CGuard, CDodge, CAttack, CJump, CMove, CItem }; bool Can(ECancel C) const; void TryActions(const FDuelInput& In); void DoGuardPress(); void React(const FDuelHit& H, bool bHeavy); void ThrowTool();
};
