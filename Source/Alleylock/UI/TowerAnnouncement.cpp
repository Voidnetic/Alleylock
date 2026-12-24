#include "UI/TowerAnnouncement.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"

namespace
{
	/** The diamond lands whole and breaks this long after the popup appears (seconds). */
	constexpr float CrackAt = 0.28f;
}

void UTowerAnnouncement::Draw(UCanvas* Canvas, float Age, bool bFriendly, int32 TowersLeft)
{
	if (Age < 0.f || Age >= Duration || !Begin(Canvas))
	{
		return;
	}
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float S = FMath::Min(H / 1080.f, W / 1100.f);
	const FVector2D Centre(W * 0.5f, H * TextHeight);
	const FLinearColor Colour = bFriendly ? FriendlyColour : EnemyColour;
	const float Alpha = Neon::Ramp(Age, 0.f, 0.12f) * (1.f - Neon::Ramp(Age, Duration - 0.45f, 0.45f));
	const float Hit = FMath::Exp(-5.f * Age); // 1 when it lands, then dies away

	// A soft dark band behind the text with a hint of the colour, fading out to both sides.
	const FLinearColor Dark = FMath::Lerp(FLinearColor(0.004f, 0.004f, 0.02f), Colour, 0.05f);
	const float Half = 62.f * S;
	DrawQuad(FVector2D(0.f, Centre.Y - Half * 2.f), FVector2D(W, Centre.Y), Neon::Faded(Dark, 0.f), Neon::Faded(Dark, 0.6f * Alpha));
	DrawQuad(FVector2D(0.f, Centre.Y), FVector2D(W, Centre.Y + Half * 2.f), Neon::Faded(Dark, 0.6f * Alpha), Neon::Faded(Dark, 0.f));

	DrawDiamond(Centre - FVector2D(0.f, 92.f * S), S, Age, Alpha, Colour);

	// The name of what happened slams in; an underline shoots out from the middle.
	const float Scale = 1.f + 0.55f * FMath::Exp(-14.f * Age);
	DrawGlowLabel(bFriendly ? FriendlyText : EnemyText, Centre, FMath::Max(12, FMath::RoundToInt(44.f * S)), Scale,
		Neon::Faded(FMath::Lerp(Colour, FLinearColor::White, 0.22f + 0.7f * Hit), Alpha), Colour, 4.f * S, Alpha);

	const float Reach = 430.f * S * FMath::InterpEaseOut(0.f, 1.f, Neon::Ramp(Age, 0.08f, 0.5f), 3.f);
	TArray<FVector2D> Line;
	for (int32 Index = 0; Index <= 16; ++Index)
	{
		Line.Add(Centre + FVector2D(FMath::Lerp(-Reach, Reach, Index / 16.f), 42.f * S));
	}
	DrawGlowLine(Line, false, 2.2f * S, [&](const FVector2D& P)
	{
		return Neon::Faded(Colour, Alpha * (1.f - FMath::Abs(P.X - Centre.X) / FMath::Max(Reach, 1.f)));
	});

	const FString Caption = TowersLeft <= 0 ? FString(TEXT("CORE EXPOSED"))
		: FString::Printf(TEXT("%d %s LEFT"), TowersLeft, TowersLeft == 1 ? TEXT("TOWER") : TEXT("TOWERS"));
	DrawSpacedLabel(Caption, Centre + FVector2D(0.f, 64.f * S), FMath::Max(8, FMath::RoundToInt(16.f * S)), 6.f * S,
		FLinearColor(0.85f, 0.88f, 1.f, 0.9f * Alpha * Neon::Ramp(Age, 0.35f, 0.25f)));
	End();
}

void UTowerAnnouncement::DrawDiamond(const FVector2D& Centre, float S, float Age, float Alpha, const FLinearColor& Colour)
{
	const auto Plain = [&Colour](const FVector2D&) { return Colour; };
	const float Broken = FMath::InterpEaseOut(0.f, 1.f, Neon::Ramp(Age, CrackAt, 0.7f), 3.f);
	const float Radius = 34.f * S * (1.f + 1.2f * FMath::Exp(-16.f * Age));

	// Right half: top corner, right corner, bottom corner and a jagged crack back up. The left half shares the crack.
	const TArray<FVector2D> Crack = { FVector2D(0.f, 1.f), FVector2D(-0.2f, 0.42f), FVector2D(0.18f, 0.1f), FVector2D(-0.14f, -0.36f), FVector2D(0.f, -1.f) };
	for (const float Side : { -1.f, 1.f })
	{
		const float Turn = FMath::DegreesToRadians(Side * 16.f * Broken);
		const FVector2D Shift(Side * 15.f * S * Broken, 7.f * S * Broken);
		const auto Place = [&](const FVector2D& P)
		{
			return Centre + Shift + FVector2D(P.X * FMath::Cos(Turn) - P.Y * FMath::Sin(Turn), P.X * FMath::Sin(Turn) + P.Y * FMath::Cos(Turn)) * Radius;
		};
		TArray<FVector2D> Edge = { Place(FVector2D(0.f, -1.f)), Place(FVector2D(Side, 0.f)), Place(FVector2D(0.f, 1.f)) };

		// Dim glass inside, brighter while it is still whole.
		TArray<FCanvasUVTri> Glass;
		const FLinearColor Fill = Neon::Faded(Colour, Alpha * FMath::Lerp(0.5f, 0.2f, Broken));
		for (int32 Index = 0; Index + 1 < Crack.Num(); ++Index)
		{
			Neon::AddTriangle(Glass, Edge[1], Place(Crack[Index]), Place(Crack[Index + 1]), Fill, Fill, Fill);
		}
		DrawTriangles(Glass);

		if (Age >= CrackAt)
		{
			for (int32 Index = 1; Index + 1 < Crack.Num(); ++Index)
			{
				Edge.Add(Place(Crack[Index]));
			}
			DrawNeon(Edge, true, 2.6f * S, Alpha, Plain);
		}
		else
		{
			DrawNeon(Edge, false, 2.6f * S, Alpha, Plain);
		}
	}

	// The moment it breaks: a ring of light and splinters.
	const float Burst = Neon::Ramp(Age, CrackAt, 0.6f);
	if (Burst <= 0.f || Burst >= 1.f)
	{
		return;
	}
	const float Out = FMath::InterpEaseOut(0.f, 1.f, Burst, 2.f);
	const float Fade = FMath::Square(1.f - Burst);
	DrawNeon(Neon::MakeArc(Centre, S * FMath::Lerp(34.f, 150.f, Out), 0.f, 356.f), true, 4.f * S * (1.f - Burst), 0.8f * Fade, Plain);
	for (int32 Index = 0; Index < 12; ++Index)
	{
		const float Angle = FMath::DegreesToRadians(Index * 30.f + 11.f * (Index % 3));
		const FVector2D Way(FMath::Cos(Angle), FMath::Sin(Angle));
		const float Far = S * FMath::Lerp(30.f, 95.f + 28.f * (Index % 4), Out);
		DrawGlowLine({ Centre + Way * Far, Centre + Way * (Far + 16.f * S * (1.f - Burst)) }, false, 2.4f * S,
			[&](const FVector2D&) { return Neon::Faded(FMath::Lerp(Colour, FLinearColor::White, 0.5f), Fade); });
	}
}
