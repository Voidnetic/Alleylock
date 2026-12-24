#include "UI/NeonPainter.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "GlobalRenderResources.h"
#include "Rendering/SlateRenderer.h"

TArray<FVector2D> Neon::MakeArc(const FVector2D& Centre, float Radius, float StartDegrees, float SweepDegrees)
{
	TArray<FVector2D> Points;
	const int32 NumSegments = FMath::Max(8, FMath::CeilToInt(SweepDegrees / 4.f));
	for (int32 Index = 0; Index <= NumSegments; ++Index)
	{
		const float Angle = FMath::DegreesToRadians(StartDegrees + SweepDegrees * Index / NumSegments);
		Points.Add(Centre + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
	}
	return Points;
}

TArray<FVector2D> Neon::CutBox(const FBox2D& Box, float Cut)
{
	return { Box.Min, FVector2D(Box.Max.X - Cut, Box.Min.Y), FVector2D(Box.Max.X, Box.Min.Y + Cut),
		Box.Max, FVector2D(Box.Min.X + Cut, Box.Max.Y), FVector2D(Box.Min.X, Box.Max.Y - Cut) };
}

bool Neon::AnyJustPressed(const APlayerController* PC, std::initializer_list<FKey> Keys)
{
	for (const FKey& Key : Keys)
	{
		if (PC->WasInputKeyJustPressed(Key))
		{
			return true;
		}
	}
	return false;
}

void Neon::AddTriangle(TArray<FCanvasUVTri>& Out, const FVector2D& A, const FVector2D& B, const FVector2D& C,
	const FLinearColor& ColourA, const FLinearColor& ColourB, const FLinearColor& ColourC)
{
	FCanvasUVTri& Tri = Out.AddDefaulted_GetRef();
	Tri.V0_Pos = A;
	Tri.V1_Pos = B;
	Tri.V2_Pos = C;
	Tri.V0_Color = ColourA;
	Tri.V1_Color = ColourB;
	Tri.V2_Color = ColourC;
}

bool UNeonPainter::Begin(UCanvas* Canvas)
{
	if (!Canvas || Canvas->ClipX <= 0.f || Canvas->ClipY <= 0.f)
	{
		return false;
	}
	Target = Canvas;
	if (!Font)
	{
		Font = LoadObject<UFont>(nullptr, TEXT("/Game/UI/Fonts/F_HeroSelect.F_HeroSelect"));
		if (!Font)
		{
			Font = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
		}
	}
	return true;
}

void UNeonPainter::End()
{
	Target = nullptr;
}

void UNeonPainter::DrawGlowLabel(const FString& Text, const FVector2D& Centre, int32 FontSize, float Scale, const FLinearColor& Face, const FLinearColor& Glow, float GlowSize, float GlowAlpha)
{
	// Faint copies in two rings around the text.
	for (int32 Copy = 0; Copy < 16; ++Copy)
	{
		const bool bNear = Copy < 8;
		const float Angle = 2.f * PI * (Copy + (bNear ? 0.f : 0.5f)) / 8.f;
		DrawLabel(Text, Centre + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * GlowSize * (bNear ? 1.f : 2.2f), FontSize, Scale,
			Neon::Faded(Glow, GlowAlpha * (bNear ? 0.12f : 0.05f)));
	}
	DrawLabel(Text, Centre, FontSize, Scale, Face);
}

void UNeonPainter::DrawGlowLine(const TArray<FVector2D>& Points, bool bClosed, float HalfWidth, TFunctionRef<FLinearColor(const FVector2D&)> Mid, bool bFadeEnds)
{
	const int32 Num = Points.Num();
	if (Num < 2)
	{
		return;
	}

	// Sideways offset at every point: along the bisector, so the pieces join without gaps.
	TArray<FVector2D> Offsets;
	for (int32 Index = 0; Index < Num; ++Index)
	{
		const bool bFirst = Index == 0 && !bClosed;
		const bool bLast = Index == Num - 1 && !bClosed;
		const FVector2D In = (Points[Index] - Points[(Index + Num - 1) % Num]).GetSafeNormal();
		const FVector2D Out = (Points[(Index + 1) % Num] - Points[Index]).GetSafeNormal();
		const FVector2D A = bFirst ? Out : In;
		const FVector2D B = bLast ? In : Out;
		const FVector2D NormalA(-A.Y, A.X);
		const FVector2D NormalB(-B.Y, B.X);
		Offsets.Add((NormalA + NormalB) * (HalfWidth / FMath::Max(1.f + FVector2D::DotProduct(NormalA, NormalB), 0.5f)));
	}

	TArray<FCanvasUVTri> Triangles;
	for (int32 Index = 0; Index < (bClosed ? Num : Num - 1); ++Index)
	{
		const int32 Next = (Index + 1) % Num;
		FLinearColor C0 = Mid(Points[Index]);
		FLinearColor C1 = Mid(Points[Next]);
		if (bFadeEnds)
		{
			const auto EndFade = [Num](int32 Point) { return FMath::SmoothStep(0.f, 0.16f, FMath::Min(Point, Num - 1 - Point) / float(Num - 1)); };
			C0.A *= EndFade(Index);
			C1.A *= EndFade(Next);
		}
		// Two bands on each side: it falls off quickly at first and then slowly, like light does.
		const FLinearColor M0 = Neon::Faded(C0, C0.A * 0.3f);
		const FLinearColor M1 = Neon::Faded(C1, C1.A * 0.3f);
		const FLinearColor E0 = Neon::Faded(C0, 0.f);
		const FLinearColor E1 = Neon::Faded(C1, 0.f);
		for (const float Side : { -1.f, 1.f })
		{
			const FVector2D Edge0 = Points[Index] + Offsets[Index] * Side;
			const FVector2D Edge1 = Points[Next] + Offsets[Next] * Side;
			const FVector2D Band0 = Points[Index] + Offsets[Index] * Side * 0.4f;
			const FVector2D Band1 = Points[Next] + Offsets[Next] * Side * 0.4f;
			Neon::AddTriangle(Triangles, Points[Index], Points[Next], Band1, C0, C1, M1);
			Neon::AddTriangle(Triangles, Points[Index], Band1, Band0, C0, M1, M0);
			Neon::AddTriangle(Triangles, Band0, Band1, Edge1, M0, M1, E1);
			Neon::AddTriangle(Triangles, Band0, Edge1, Edge0, M0, E1, E0);
		}
	}
	DrawTriangles(Triangles);
}

void UNeonPainter::DrawNeon(const TArray<FVector2D>& Points, bool bClosed, float Thickness, float Alpha, TFunctionRef<FLinearColor(const FVector2D&)> Colour)
{
	DrawGlowLine(Points, bClosed, Thickness * 6.f, [&](const FVector2D& P) { return Neon::Faded(Colour(P), 0.75f * Alpha); }, !bClosed);
	DrawGlowLine(Points, bClosed, Thickness * 1.6f, [&](const FVector2D& P) { return Neon::Faded(Colour(P), Alpha); });
	DrawGlowLine(Points, bClosed, Thickness * 0.8f, [&](const FVector2D& P) { return Neon::Faded(FMath::Lerp(Colour(P), FLinearColor::White, 0.75f), Alpha); });
}

void UNeonPainter::DrawQuad(const FVector2D& Min, const FVector2D& Max, const FLinearColor& Top, const FLinearColor& Bottom)
{
	TArray<FCanvasUVTri> Triangles;
	Neon::AddTriangle(Triangles, Min, FVector2D(Max.X, Min.Y), Max, Top, Top, Bottom);
	Neon::AddTriangle(Triangles, Min, Max, FVector2D(Min.X, Max.Y), Top, Bottom, Bottom);
	DrawTriangles(Triangles);
}

void UNeonPainter::DrawTriangles(const TArray<FCanvasUVTri>& Triangles)
{
	if (Target && Triangles.Num() > 0)
	{
		FCanvasTriangleItem Item(Triangles, GWhiteTexture);
		Item.BlendMode = SE_BLEND_Translucent;
		Target->DrawItem(Item);
	}
}

void UNeonPainter::FillShape(const TArray<FVector2D>& Points, const FLinearColor& Top, const FLinearColor& Bottom)
{
	const FBox2D Bounds(Points);
	const auto ColourAt = [&](const FVector2D& P)
	{
		return FMath::Lerp(Top, Bottom, float((P.Y - Bounds.Min.Y) / FMath::Max(Bounds.GetSize().Y, 1.0)));
	};
	TArray<FCanvasUVTri> Triangles;
	for (int32 Index = 1; Index + 1 < Points.Num(); ++Index)
	{
		Neon::AddTriangle(Triangles, Points[0], Points[Index], Points[Index + 1], ColourAt(Points[0]), ColourAt(Points[Index]), ColourAt(Points[Index + 1]));
	}
	DrawTriangles(Triangles);
}

void UNeonPainter::DrawPicture(const UTexture2D* Picture, const FBox2D& Box, const FLinearColor& Tint)
{
	if (Target && Picture && Picture->GetResource() && Tint.A > 0.f)
	{
		FCanvasTileItem Item(Box.Min, Picture->GetResource(), Box.GetSize(), Tint);
		Item.BlendMode = SE_BLEND_Translucent;
		Target->DrawItem(Item);
	}
}

void UNeonPainter::DrawLeftLabel(const FString& Text, const FVector2D& LeftMiddle, int32 FontSize, const FLinearColor& Colour)
{
	DrawLabel(Text, LeftMiddle + FVector2D(Measure(Text, FontSize).X * 0.5f, 0.f), FontSize, 1.f, Colour);
}

void UNeonPainter::DrawLabel(const FString& Text, const FVector2D& Centre, int32 FontSize, float Scale, const FLinearColor& Colour)
{
	if (!Font || !Target || Colour.A <= 0.f)
	{
		return;
	}
	const FSlateFontInfo FontInfo(Font, FontSize, TEXT("Bold"));
	FCanvasTextItem Item(Centre, FText::FromString(Text), FontInfo, Colour);
	Item.Scale = FVector2D(Scale, Scale);
	Item.bCentreX = true;
	Item.bCentreY = true;
	Item.BlendMode = SE_BLEND_Translucent;
	Target->DrawItem(Item);
}

float UNeonPainter::DrawSpacedLabel(const FString& Text, const FVector2D& Centre, int32 FontSize, float Gap, const FLinearColor& Colour)
{
	TArray<float> Widths;
	float Total = Gap * FMath::Max(Text.Len() - 1, 0);
	for (const TCHAR Letter : Text)
	{
		Total += Widths.Add_GetRef(Measure(FString::Chr(Letter), FontSize).X);
	}
	float X = Centre.X - Total * 0.5f;
	for (int32 Index = 0; Index < Text.Len(); ++Index)
	{
		DrawLabel(Text.Mid(Index, 1), FVector2D(X + Widths[Index] * 0.5f, Centre.Y), FontSize, 1.f, Colour);
		X += Widths[Index] + Gap;
	}
	return Total;
}

FVector2D UNeonPainter::Measure(const FString& Text, int32 FontSize) const
{
	if (Font && FSlateApplication::IsInitialized())
	{
		return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, FSlateFontInfo(Font, FontSize, TEXT("Bold")));
	}
	return FVector2D(Text.Len() * FontSize * 0.85f, FontSize * 1.3f);
}
