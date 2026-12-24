#pragma once
#include "DuelGame.h"
#include "Widgets/SLeafWidget.h"
#include "Fonts/SlateFontInfo.h"
#include "Brushes/SlateImageBrush.h"
#include "UObject/StrongObjectPtr.h"
class SDuelHud : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SDuelHud) {} SLATE_END_ARGS()
	void Construct(const FArguments&) { SetCanTick(false); SetVisibility(EVisibility::HitTestInvisible); }
	void Init(); void OpenMenu() { Tab = 0; Row = 0; Confirm = 0; MenuA = 0; Sub = 0; } void MenuTick(const FMenuIn& M, float Dt); virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920, 1080); }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override;
	int32 TRow = 0; bool bTitleOpt = false;
private:
	struct FCtx { const FGeometry* G; FSlateWindowElementList* O; int32 L; float S; FVector2D Off; }; mutable FCtx C; TMap<FName, TSharedPtr<FSlateBrush>> Br; TArray<TStrongObjectPtr<UObject>> Keep; TSharedPtr<const FCompositeFont> Serif, SerifB;
	void Img(const char* N, float X, float Y, float W, float H, FLinearColor Col, float Rot = 0, FVector2D U0 = FVector2D(0, 0), FVector2D U1 = FVector2D(1, 1)) const; void Box(float X, float Y, float W, float H, FLinearColor Col) const { Img("U_white", X, Y, W, H, Col); } float Text(const FString& T, float X, float Y, float Sz, FLinearColor Col, int32 Align = 0, int32 Sp = 0, bool B = false, float Shadow = .7f) const; float TextW(const FString& T, float Sz, int32 Sp, bool B) const; void Nine(const char* N, float X, float Y, float W, float H, float M, FLinearColor Col) const;
	void Posture(float Cx, float Cy, float Half, float F, float Al, bool Boss) const; void Vital(float X, float Y, float W, float H, float F, float Lag, FLinearColor Col, float Al) const; void Hud(float A) const; void Menu() const; void Title() const; void Death() const; void Card() const; void Victory() const; float Key(const FString& Pad, const FString& Kb, const FString& Label, float X, float Y, float A, int32 Align = 0, float Sz = 21) const; void Opts(float X, float Y, float W, float A) const; void OptNav(const FMenuIn& M, int32 N); FString OptVal(int32 i, float& F) const;
	int32 Tab = 0, Row = 0, Confirm = 0, Sub = 0; int32 CRow = 1; float MenuA = 0, T = 0, SelY = 0; float PoA[2] = {}, PoV[2] = {}; 
};
