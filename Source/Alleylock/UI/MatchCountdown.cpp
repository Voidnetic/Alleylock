#include "UI/MatchCountdown.h"
#include "Engine/Canvas.h"

void UMatchCountdown::Draw(UCanvas* Canvas, float Time, int32 Seconds)
{
	if (Time < -Seconds || Time >= FightTime || !Begin(Canvas))
	{
		return;
	}
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float S = FMath::Min(H / 1080.f, W / 1100.f);
	const FVector2D Centre(W * 0.5f, H * CentreHeight);

	// A soft dark band behind it, so it reads on any floor.
	const float Band = 0.55f * Neon::Ramp(Time, -Seconds, 0.25f) * (1.f - Neon::Ramp(Time, FightTime - 0.5f, 0.5f));
	const FLinearColor Dark(0.004f, 0.004f, 0.02f);
	const float Half = 215.f * S;
	DrawQuad(FVector2D(0.f, Centre.Y - Half), FVector2D(W, Centre.Y), Neon::Faded(Dark, 0.f), Neon::Faded(Dark, Band));
	DrawQuad(FVector2D(0.f, Centre.Y), FVector2D(W, Centre.Y + Half), Neon::Faded(Dark, Band), Neon::Faded(Dark, 0.f));

	if (Time < 0.f)
	{
		const int32 Number = FMath::Max(FMath::CeilToInt(-Time), 1);
		DrawNumber(Centre, S, Number, FMath::Clamp(Number + Time, 0.f, 1.f), Seconds);
		DrawSpacedLabel(Caption, Centre - FVector2D(0.f, 200.f * S), FMath::Max(8, FMath::RoundToInt(17.f * S)), 6.f * S,
			FLinearColor(0.85f, 0.88f, 1.f, 0.9f * Neon::Ramp(Time, -Seconds, 0.3f)));
	}
	else
	{
		DrawStart(Centre, S, Time);
	}
	End();
}

void UMatchCountdown::DrawNumber(const FVector2D& Centre, float S, int32 Number, float Age, int32 Seconds)
{
	// Cyan for the first number, violet for the last.
	const FLinearColor Colour = FMath::Lerp(ColourA, ColourB, Seconds > 1 ? float(Seconds - Number) / (Seconds - 1) : 0.f);
	const auto Plain = [&Colour](const FVector2D&) { return Colour; };
	const float Hit = FMath::Exp(-6.f * Age); // 1 when the number lands, then dies away

	// The ring empties clockwise during the second, over a faint full one.
	const float Radius = 128.f * S;
	DrawGlowLine(Neon::MakeArc(Centre, Radius, 0.f, 356.f), true, 2.5f * S, [&](const FVector2D&) { return Neon::Faded(Colour, 0.28f); });
	const float Left = 360.f * (1.f - Age);
	if (Left > 4.f)
	{
		DrawNeon(Neon::MakeArc(Centre, Radius, -90.f + 360.f * Age, Left), false, 5.f * S, 0.85f + 0.15f * Hit, Plain);
	}

	// Outer lock ring: three arcs that snap a sixth of a turn with every number.
	const float Snap = FMath::InterpEaseOut(0.f, 1.f, Neon::Ramp(Age, 0.f, 0.3f), 3.f);
	const float Angle = 60.f * (Seconds - Number + Snap);
	for (int32 Arc = 0; Arc < 3; ++Arc)
	{
		DrawNeon(Neon::MakeArc(Centre, 156.f * S, Angle + 120.f * Arc, 84.f), false, 2.4f * S, 0.55f + 0.45f * Hit, Plain);
	}

	// A ring of light leaves with every number.
	const float Burst = Neon::Ramp(Age, 0.f, 0.55f);
	if (Burst < 1.f)
	{
		DrawNeon(Neon::MakeArc(Centre, S * FMath::Lerp(150.f, 330.f, FMath::InterpEaseOut(0.f, 1.f, Burst, 2.f)), 0.f, 356.f), true,
			4.f * S * (1.f - Burst), 0.8f * FMath::Square(1.f - Burst), Plain);
	}
	DrawSideLines(Centre, 190.f * S, S * (430.f + 90.f * Hit), 2.f * S, 0.5f + 0.5f * Hit);

	const float Alpha = FMath::Min(Age * 12.f, 1.f) * (1.f - Neon::Ramp(Age, 0.82f, 0.18f));
	const float Scale = 1.f + 1.1f * FMath::Exp(-13.f * Age) - 0.15f * Neon::Ramp(Age, 0.82f, 0.18f);
	DrawGlowLabel(FString::FromInt(Number), Centre, FMath::Max(12, FMath::RoundToInt(112.f * S)), Scale,
		Neon::Faded(FMath::Lerp(Colour, FLinearColor::White, 0.55f + 0.45f * Hit), Alpha), Colour, 5.f * S, Alpha);
}

void UMatchCountdown::DrawStart(const FVector2D& Centre, float S, float Age)
{
	const float Alpha = FMath::Min(Age * 15.f, 1.f) * (1.f - Neon::Ramp(Age, FightTime - 0.35f, 0.35f));
	const float Hit = FMath::Exp(-5.f * Age);
	const float Out = FMath::InterpEaseOut(0.f, 1.f, Neon::Ramp(Age, 0.f, 0.6f), 3.f);

	// The lock bursts open: two rings race outward, the lines shoot to the sides.
	for (const FVector2D& Ring : { FVector2D(128.f, 620.f), FVector2D(156.f, 420.f) })
	{
		const float Radius = S * FMath::Lerp(Ring.X, Ring.Y, Out);
		DrawNeon(Neon::MakeArc(Centre, Radius, 0.f, 356.f), true, 7.f * S * (1.f - Out), FMath::Square(1.f - Out),
			[&](const FVector2D& P) { return FMath::Lerp(ColourA, ColourB, FMath::Clamp((P.X - Centre.X) / (2.f * Radius) + 0.5f, 0.f, 1.f)); });
	}
	for (const float Side : { -1.f, 1.f })
	{
		DrawSideLines(Centre + FVector2D(0.f, Side * 92.f * S), 0.f, 760.f * S * Out, 3.f * S, Alpha);
	}

	const float Scale = 1.f + 1.3f * FMath::Exp(-14.f * Age) + 0.05f * Age;
	DrawGlowLabel(StartText, Centre, FMath::Max(12, FMath::RoundToInt(104.f * S)), Scale,
		FLinearColor(1.f, 1.f, 1.f, Alpha), FMath::Lerp(ColourA, ColourB, 0.5f), 7.f * S, Alpha * (1.f + Hit));
}

void UMatchCountdown::DrawSideLines(const FVector2D& Centre, float Inner, float Outer, float Thickness, float Alpha)
{
	for (const float Side : { -1.f, 1.f })
	{
		TArray<FVector2D> Points;
		for (int32 Index = 0; Index <= 8; ++Index)
		{
			Points.Add(Centre + FVector2D(Side * FMath::Lerp(Inner, Outer, Index / 8.f), 0.f));
		}
		DrawGlowLine(Points, false, Thickness, [&](const FVector2D& P)
		{
			const float Along = (FMath::Abs(P.X - Centre.X) - Inner) / FMath::Max(Outer - Inner, 1.f);
			return Neon::Faded(Side < 0.f ? ColourA : ColourB, Alpha * (1.f - Along));
		});
	}
}
