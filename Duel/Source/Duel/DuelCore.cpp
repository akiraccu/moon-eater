#include "DuelCore.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
DEFINE_LOG_CATEGORY(LogDuel);
static TMap<FName, TUniquePtr<FDuelClip>> GClips;

void FDuelClip::Sample(float T, int32 B, FVector& P, FQuat& Q) const
{
	const int32 NB = Bones.Num(); float F = FMath::Clamp(T / FMath::Max(Len, 1e-4f), 0.f, 1.f) * (N - 1); int32 I = FMath::Min((int32)F, N - 2); if (I < 0) I = 0; const float U = F - I;
	const float* A = &D[(I * NB + B) * 7]; const float* C = N > 1 ? A + NB * 7 : A; const float V = 1 - U;
	P = FVector(A[0] * V + C[0] * U, A[1] * V + C[1] * U, A[2] * V + C[2] * U);
	const float S = (A[3] * C[3] + A[4] * C[4] + A[5] * C[5] + A[6] * C[6]) < 0 ? -U : U; Q = FQuat(A[3] * V + C[3] * S, A[4] * V + C[4] * S, A[5] * V + C[5] * S, A[6] * V + C[6] * S); Q.Normalize();
}
void FDuelClip::Root(float T, FVector& P, float& Yaw) const
{
	// yaw is interpolated on the raw angle so multi-turn spins never take the short way round
	const int32 NB = Bones.Num(); const float F = FMath::Clamp(T / FMath::Max(Len, 1e-4f), 0.f, 1.f) * (N - 1); const int32 I = FMath::Clamp((int32)F, 0, N - 2); const float U = F - I; const float* A = &D[I * NB * 7]; const float* C = A + NB * 7;
	P = FVector(FMath::Lerp(A[1], C[1], U), -FMath::Lerp(A[0], C[0], U), 0);
	const float Y0 = 2 * FMath::RadiansToDegrees(FMath::Atan2(A[5], A[6])), Y1 = 2 * FMath::RadiansToDegrees(FMath::Atan2(C[5], C[6])); Yaw = Y0 + FMath::FindDeltaAngleDegrees(Y0, Y1) * U;
}
namespace Duel
{
	void LoadClips()
	{
		if (GClips.Num()) return;
		const FString Dir = FPaths::ProjectContentDir() / TEXT("Duel/Anim/");
		for (const TCHAR* F : { TEXT("player"), TEXT("boss"), TEXT("loco") })
		{
			FString S; TArray<TSharedPtr<FJsonValue>> A;
			if (!FFileHelper::LoadFileToString(S, *(Dir + F + TEXT(".json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), A)) { UE_LOG(LogDuel, Error, TEXT("Missing clip manifest %s"), *(Dir + F)); continue; }
			for (const auto& V : A)
			{
				const auto& O = V->AsObject(); TUniquePtr<FDuelClip> C = MakeUnique<FDuelClip>(); C->Name = *O->GetStringField(TEXT("name")); C->N = O->GetIntegerField(TEXT("N")); C->Len = O->GetNumberField(TEXT("T")); C->bLoop = O->GetBoolField(TEXT("loop"));
				for (const auto& B : O->GetArrayField(TEXT("bones"))) C->Bones.Add(*B->AsString());
				const auto& M = O->GetObjectField(TEXT("meta")); double X;
				if (M->TryGetNumberField(TEXT("chain"), X)) C->Chain = X; if (M->TryGetNumberField(TEXT("rec"), X)) C->Rec = X; if (M->TryGetNumberField(TEXT("cyc"), X)) C->Cyc = (int32)X; if (M->TryGetNumberField(TEXT("t0"), X)) C->T0 = X; if (M->TryGetNumberField(TEXT("speed"), X)) C->Speed = X;
				FString P; if (M->TryGetStringField(TEXT("per"), P) && P.Len()) C->Per = P[0];
				for (const auto& EV : O->GetArrayField(TEXT("ev")))
				{
					const auto& E = EV->AsObject(); FDuelEv e; e.E = *E->GetStringField(TEXT("e")); e.T = E->GetNumberField(TEXT("t")); e.T1 = E->TryGetNumberField(TEXT("t1"), X) ? X : e.T;
					if (E->TryGetNumberField(TEXT("dmg"), X)) e.Dmg = X; if (E->TryGetNumberField(TEXT("post"), X)) e.Post = X; if (E->TryGetNumberField(TEXT("roll"), X)) e.Roll = X; if (E->TryGetNumberField(TEXT("v"), X)) e.V = (int32)X;
					if (E->TryGetStringField(TEXT("dir"), P) && P.Len()) e.Dir = P[0]; if (E->TryGetStringField(TEXT("per"), P) && P.Len()) e.Per = P[0];
					e.bSaya = E->TryGetNumberField(TEXT("saya"), X) && X > 0; e.bHeavy = E->TryGetNumberField(TEXT("heavy"), X) && X > 0; e.bBig = E->TryGetNumberField(TEXT("big"), X) && X > 0; C->Ev.Add(e);
				}
				C->Ev.StableSort([](const FDuelEv& a, const FDuelEv& b) { return a.T < b.T; });
				TArray<uint8> Raw; if (!FFileHelper::LoadFileToArray(Raw, *(Dir + C->Name.ToString() + TEXT(".bin"))) || Raw.Num() != C->N * C->Bones.Num() * 28) { UE_LOG(LogDuel, Error, TEXT("Bad clip %s"), *C->Name.ToString()); continue; }
				C->D.SetNumUninitialized(Raw.Num() / 4); FMemory::Memcpy(C->D.GetData(), Raw.GetData(), Raw.Num()); GClips.Add(C->Name, MoveTemp(C));
			}
		}
		UE_LOG(LogDuel, Display, TEXT("Loaded %d clips"), GClips.Num());
	}
	const FDuelClip* Clip(FName N) { const TUniquePtr<FDuelClip>* C = GClips.Find(N); if (!C) UE_LOG(LogDuel, Error, TEXT("No clip %s"), *N.ToString()); return C ? C->Get() : nullptr; }
}
