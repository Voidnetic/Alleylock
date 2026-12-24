#include "UI/TitleScreen.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"

const FLinearColor UTitleScreen::InsideColour(0.012f, 0.012f, 0.034f, 1.f);

namespace TitleScreen
{
	/** After the press: the rings turn until here, then the lock clicks and opens (seconds). */
	constexpr float ClickAt = 0.55f;

	/** A number between 0 and 1 that looks random but is always the same for the same Seed. */
	float Hash(float Seed)
	{
		return FMath::Frac(FMath::Abs(FMath::Sin(Seed * 12.9898f) * 43758.547f));
	}
}

using namespace TitleScreen;
using namespace Neon;

void UTitleScreen::Draw(UCanvas* Canvas, float Age, float PressAge, float EnterDuration, float Flash)
{
	if (!Begin(Canvas))
	{
		return;
	}

	FTitleFrame Frame;
	Frame.W = Canvas->ClipX;
	Frame.H = Canvas->ClipY;
	Frame.S = FMath::Min(Frame.H / 1080.f, Frame.W / 1100.f);
	Frame.Age = Age;
	Frame.PressAge = PressAge;
	Frame.Flash = Flash;
	Frame.Lock = FVector2D(Frame.W * 0.5f, Frame.H * LockHeight);

	// The keyhole ends up just big enough for its round head to reach the furthest corner of the screen.
	const float Cover = FVector2D(Frame.W * 0.5f, Frame.H).Size() / (62.f * Frame.S) * 1.15f;
	Frame.Zoom = PressAge < 0.f ? 0.f : Ramp(PressAge, ClickAt, FMath::Max(EnterDuration - ClickAt - 0.05f, 0.05f));
	Frame.Scale = FMath::Exp(FMath::Loge(Cover) * FMath::Pow(Frame.Zoom, 1.7f));

	// Darker toward the top and bottom, so the name stands out from the grass.
	const FLinearColor Dark(0.004f, 0.004f, 0.02f);
	DrawQuad(FVector2D(0.f, 0.f), FVector2D(Frame.W, Frame.H * 0.3f), Faded(Dark, 0.55f), Faded(Dark, 0.f));
	DrawQuad(FVector2D(0.f, Frame.H * 0.42f), FVector2D(Frame.W, Frame.H), Faded(Dark, 0.f), Faded(Dark, 0.92f));

	// Lightning lights the air as well.
	DrawQuad(FVector2D(0.f, 0.f), FVector2D(Frame.W, Frame.H), FLinearColor(0.55f, 0.5f, 1.f, 0.1f * Flash), FLinearColor(0.4f, 0.3f, 1.f, 0.05f * Flash));

	DrawSparks(Frame);
	DrawName(Frame);
	DrawPrompt(Frame);
	DrawLock(Frame);

	// Fades in from black.
	const float Black = 1.f - FMath::InterpEaseInOut(0.f, 1.f, Ramp(Age, 0.25f, 1.1f), 2.f);
	if (Black > 0.f)
	{
		DrawQuad(FVector2D(0.f, 0.f), FVector2D(Frame.W, Frame.H), FLinearColor(0.f, 0.f, 0.f, Black), FLinearColor(0.f, 0.f, 0.f, Black));
	}
	End();
}

void UTitleScreen::DrawSparks(const FTitleFrame& Frame)
{
	TArray<FCanvasUVTri> Triangles;
	for (int32 Index = 0; Index < SparkCount; ++Index)
	{
		const float RandomA = Hash(Index + 1.f);
		const float RandomB = Hash(Index + 71.f);
		const float Life = FMath::Frac(Frame.Age * FMath::Lerp(0.04f, 0.11f, RandomB) + Hash(Index + 131.f));
		FVector2D Centre(Frame.W * RandomA + 40.f * Frame.S * FMath::Sin(Frame.Age * (0.4f + RandomB) + Index), Frame.H * (1.05f - 0.95f * Life));
		// Pulled past the camera when it rushes forward.
		Centre = Frame.Lock + (Centre - Frame.Lock) * (1.f + 3.f * Frame.Zoom);
		const float Alpha = 0.75f * FMath::Sin(Life * PI) * (0.6f + 0.4f * FMath::Sin(Frame.Age * 3.f + Index * 2.f)) * (1.f - Frame.Zoom);
		const FLinearColor Colour = Index % 3 == 0 ? ColourB : ColourA;

		// A bright diamond inside a much larger faint one.
		const float Radius = Frame.S * FMath::Lerp(1.5f, 4.f, RandomB);
		for (const FVector2D& Layer : { FVector2D(Radius * 4.f, 0.18f), FVector2D(Radius, 1.f) })
		{
			const FVector2D Corners[4] = { Centre + FVector2D(0.f, -Layer.X), Centre + FVector2D(Layer.X, 0.f), Centre + FVector2D(0.f, Layer.X), Centre + FVector2D(-Layer.X, 0.f) };
			for (int32 Corner = 0; Corner < 4; ++Corner)
			{
				AddTriangle(Triangles, Centre, Corners[Corner], Corners[(Corner + 1) % 4],
					Faded(FMath::Lerp(Colour, FLinearColor::White, 0.3f), Alpha * Layer.Y), Faded(Colour, 0.f), Faded(Colour, 0.f));
			}
		}
	}
	DrawTriangles(Triangles);
}

void UTitleScreen::DrawName(const FTitleFrame& Frame)
{
	// Leaves with the rush: flies apart past the camera while fading.
	const float Gone = Ramp(Frame.Zoom, 0.f, 0.55f);
	if (Gone >= 1.f || TitleText.IsEmpty())
	{
		return;
	}
	const float Push = 1.f + 1.6f * Gone * Gone;

	// Font size from the width it should have.
	const float Wanted = FMath::Min(Frame.W * 0.84f, 1180.f * Frame.S);
	float WidthAt100 = 0.f;
	for (const TCHAR Letter : TitleText)
	{
		WidthAt100 += Measure(FString::Chr(Letter), 100).X;
	}
	const float Gap = Wanted * 0.014f;
	const int32 FontSize = FMath::Max(8, FMath::RoundToInt(100.f * (Wanted - Gap * (TitleText.Len() - 1)) / FMath::Max(WidthAt100, 1.f)));

	float Total = Gap * (TitleText.Len() - 1);
	for (const TCHAR Letter : TitleText)
	{
		Total += Measure(FString::Chr(Letter), FontSize).X;
	}

	const float Y = Frame.H * 0.715f;
	float X = Frame.W * 0.5f - Total * 0.5f;
	for (int32 Index = 0; Index < TitleText.Len(); ++Index)
	{
		const FString Letter = TitleText.Mid(Index, 1);
		const float Width = Measure(Letter, FontSize).X;
		const FVector2D Home(X + Width * 0.5f, Y);
		X += Width + Gap;

		// Each letter flickers on like a neon tube, in a mixed-up order.
		const float OnAge = Frame.Age - 1.f - 0.09f * ((Index * 4) % TitleText.Len());
		if (OnAge < 0.f)
		{
			continue;
		}
		const bool bFlickerOff = OnAge < 0.45f && Hash(FMath::FloorToFloat(OnAge * 22.f) + Index * 17.f) < 0.45f;
		float Light = bFlickerOff ? 0.12f : 1.f;

		// A glint runs through the name every few seconds; lightning and the opening lock light it up too.
		const float Along = float(Index) / FMath::Max(TitleText.Len() - 1, 1);
		const float Glint = FMath::Exp(-90.f * FMath::Square(FMath::Frac((Frame.Age - 2.f) / 5.5f) * 3.f - 0.3f - Along));
		const float Click = Frame.PressAge < 0.f ? 0.f : FMath::Exp(-5.f * Frame.PressAge);
		const float Boost = FMath::Clamp(Glint + 0.6f * Frame.Flash + Click, 0.f, 1.f);

		const FLinearColor Neon = FMath::Lerp(ColourA, ColourB, Along);
		const FVector2D Centre = Frame.Lock + (Home - Frame.Lock) * Push;
		const float Alpha = Light * (1.f - Gone);

		// Glow: faint copies in two rings around the letter.
		for (int32 Copy = 0; Copy < 16; ++Copy)
		{
			const float Angle = 2.f * PI * (Copy + (Copy < 8 ? 0.f : 0.5f)) / 8.f;
			const float Radius = (Copy < 8 ? 3.5f : 8.f) * Frame.S * Push;
			DrawLabel(Letter, Centre + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius, FontSize, Push,
				Faded(Neon, Alpha * (Copy < 8 ? 0.12f : 0.05f) * (1.f + 0.8f * Boost)));
		}
		DrawLabel(Letter, Centre + FVector2D(0.f, 4.f * Frame.S), FontSize, Push, Faded(Neon * 0.35f, Alpha)); // a little depth
		DrawLabel(Letter, Centre, FontSize, Push, Faded(FMath::Lerp(Neon, FLinearColor::White, 0.45f + 0.55f * Boost), Alpha));

		// The O holds a small keyhole.
		if (Letter == TEXT("O"))
		{
			const float Unit = Width * 0.092f * Push;
			FillKeyhole(Centre - FVector2D(0.f, Unit * 0.5f), Unit, Faded(FMath::Lerp(ColourB, FLinearColor::White, 0.5f + 0.5f * Boost), Alpha));
		}
	}

	// Thin line under the name that grows from the middle, with a diamond (as on the result screen).
	const float LineGrow = FMath::InterpEaseOut(0.f, 1.f, Ramp(Frame.Age, 1.9f, 0.7f), 3.f);
	if (LineGrow > 0.f)
	{
		const FVector2D Middle = Frame.Lock + (FVector2D(Frame.W * 0.5f, Frame.H * 0.808f) - Frame.Lock) * Push;
		const float Half = Total * 0.42f * LineGrow * Push;
		const float LineAlpha = 0.9f * (1.f - Gone);
		TArray<FVector2D> Line;
		for (int32 Index = 0; Index <= 16; ++Index)
		{
			Line.Add(Middle + FVector2D(Half * (Index / 8.f - 1.f), 0.f));
		}
		DrawGlowLine(Line, false, 2.5f * Frame.S, [&](const FVector2D& P)
		{
			const float Off = (P.X - Middle.X) / FMath::Max(Half, 1.f);
			return Faded(FMath::Lerp(ColourA, ColourB, Off * 0.5f + 0.5f), LineAlpha * (1.f - Off * Off));
		});
		const float R = 7.f * Frame.S;
		TArray<FCanvasUVTri> Diamond;
		const FLinearColor White = Faded(FLinearColor::White, LineAlpha);
		AddTriangle(Diamond, Middle + FVector2D(0.f, -R), Middle + FVector2D(R, 0.f), Middle + FVector2D(-R, 0.f), White, White, White);
		AddTriangle(Diamond, Middle + FVector2D(0.f, R), Middle + FVector2D(R, 0.f), Middle + FVector2D(-R, 0.f), White, White, White);
		DrawTriangles(Diamond);
	}
}

void UTitleScreen::DrawPrompt(const FTitleFrame& Frame)
{
	float Alpha = Ramp(Frame.Age, 2.3f, 0.6f) * (0.6f + 0.4f * FMath::Sin(Frame.Age * 3.2f));
	if (Frame.PressAge >= 0.f)
	{
		// Blinks fast to confirm the press, then goes.
		Alpha = Frame.PressAge < 0.4f && FMath::Frac(Frame.PressAge * 10.f) < 0.55f ? 1.f : 0.f;
	}
	if (Alpha <= 0.f)
	{
		return;
	}
	const FVector2D Centre(Frame.W * 0.5f, Frame.H * 0.875f);
	const int32 FontSize = FMath::Max(8, FMath::RoundToInt(25.f * Frame.S));
	const float Width = DrawSpacedLabel(PromptText, Centre, FontSize, 7.f * Frame.S, Faded(FLinearColor::White, Alpha));

	// Arrowheads on both sides, breathing in and out.
	const float Half = Width * 0.5f + (30.f + 5.f * FMath::Sin(Frame.Age * 3.2f)) * Frame.S;
	const float Size = 9.f * Frame.S;
	for (const float Side : { -1.f, 1.f })
	{
		const FVector2D Tip = Centre + FVector2D(Side * Half, 0.f);
		DrawGlowLine({ Tip + FVector2D(Side * Size, -Size), Tip, Tip + FVector2D(Side * Size, Size) }, false, 2.6f * Frame.S,
			[&](const FVector2D&) { return Faded(Side < 0.f ? ColourA : ColourB, Alpha); });
	}
	DrawSpacedLabel(TEXT("ENTER / CLICK"), Centre + FVector2D(0.f, 42.f * Frame.S), FMath::Max(7, FMath::RoundToInt(11.f * Frame.S)), 3.f * Frame.S,
		FLinearColor(0.6f, 0.62f, 0.75f, 0.8f * Ramp(Frame.Age, 2.6f, 0.6f) * (Frame.PressAge < 0.f ? 1.f : 0.f)));
}

void UTitleScreen::DrawLock(const FTitleFrame& Frame)
{
	const float Appear = FMath::InterpEaseOut(0.f, 1.f, Ramp(Frame.Age, 0.5f, 1.2f), 3.f);
	if (Appear <= 0.f)
	{
		return;
	}
	const float S = Frame.S;
	const FVector2D C = Frame.Lock;
	const float SinceClick = Frame.PressAge - ClickAt;
	const float Click = SinceClick >= 0.f ? FMath::Exp(-6.f * SinceClick) : 0.f;
	const float Breath = 0.85f + 0.15f * FMath::Sin(Frame.Age * 1.8f);
	const float Light = FMath::Clamp(Breath + 0.3f * Frame.Flash + Click, 0.f, 1.4f);

	// Cyan at the top, violet at the bottom, whatever the size.
	const auto MakeColour = [&](float Radius)
	{
		return [this, C, Radius](const FVector2D& P) { return FMath::Lerp(ColourA, ColourB, FMath::Clamp((P.Y - C.Y) / (2.f * Radius) + 0.5f, 0.f, 1.f)); };
	};

	// Idle: every ring turns at its own speed. Pressed: each spins on to the angle where its gap points up.
	const float IdleAge = Frame.PressAge < 0.f ? Frame.Age : Frame.Age - Frame.PressAge;
	const float Turn = Frame.PressAge < 0.f ? 0.f : FMath::InterpEaseInOut(0.f, 1.f, Ramp(Frame.PressAge, 0.f, ClickAt), 3.f);
	const auto RingAngle = [&](float Speed, float Step)
	{
		const float From = IdleAge * Speed;
		const float To = Speed > 0.f ? (FMath::CeilToFloat(From / Step) + 1.f) * Step : (FMath::FloorToFloat(From / Step) - 1.f) * Step;
		return FMath::Lerp(From, To, Turn);
	};

	// The rings: arcs with gaps. They race outward together with the keyhole.
	const float RingAlpha = Appear * Light * (1.f - Ramp(Frame.Zoom, 0.35f, 0.4f));
	if (RingAlpha > 0.f)
	{
		struct FRing { float Radius; float Thickness; int32 Arcs; float Gap; float Speed; };
		const FRing Rings[] = { { 206.f, 6.f, 3, 26.f, 11.f }, { 176.f, 2.6f, 2, 50.f, -17.f }, { 150.f, 4.f, 4, 40.f, 23.f } };
		for (const FRing& Ring : Rings)
		{
			const float Radius = Ring.Radius * S * Frame.Scale * FMath::Lerp(1.35f, 1.f, Appear);
			const float Step = 360.f / Ring.Arcs;
			const float Angle = RingAngle(Ring.Speed, Step);
			for (int32 Arc = 0; Arc < Ring.Arcs; ++Arc)
			{
				DrawNeon(MakeArc(C, Radius, -90.f + Ring.Gap * 0.5f + Angle + Step * Arc, Step - Ring.Gap), false,
					Ring.Thickness * S * FMath::Sqrt(Frame.Scale), RingAlpha * 0.85f, MakeColour(Radius));
			}
		}

		// Fine marks outside, like on a safe's dial.
		const float DialRadius = 232.f * S * Frame.Scale;
		const float DialAngle = RingAngle(-5.f, 7.5f);
		for (int32 Mark = 0; Mark < 48; ++Mark)
		{
			const float Angle = FMath::DegreesToRadians(Mark * 7.5f + DialAngle);
			const FVector2D Out(FMath::Cos(Angle), FMath::Sin(Angle));
			const float Length = (Mark % 4 == 0 ? 14.f : 7.f) * S * Frame.Scale;
			DrawGlowLine({ C + Out * DialRadius, C + Out * (DialRadius + Length) }, false, 1.6f * S,
				[&](const FVector2D& P) { return Faded(MakeColour(DialRadius)(P), RingAlpha * (Mark % 4 == 0 ? 0.8f : 0.4f)); });
		}
	}

	// The click: a ring of light bursts outward.
	if (SinceClick >= 0.f && SinceClick < 0.6f)
	{
		const float T = SinceClick / 0.6f;
		const float Radius = S * FMath::Lerp(150.f, 900.f, FMath::InterpEaseOut(0.f, 1.f, T, 2.f));
		DrawNeon(MakeArc(C, Radius, 0.f, 356.f), true, 8.f * S * (1.f - T), FMath::Square(1.f - T), MakeColour(Radius));
	}

	// The keyhole itself. Its inside is almost clear, until it opens.
	const float Unit = 62.f * S * Frame.Scale * FMath::Lerp(0.7f, 1.f, Appear);
	const FVector2D Head = C - FVector2D(0.f, 30.f * S);
	const float Inside = FMath::Lerp(0.22f, 1.f, SinceClick >= 0.f ? Ramp(SinceClick, 0.f, 0.22f) : 0.f);
	FillKeyhole(Head, Unit, Faded(InsideColour, Inside * Appear));
	DrawNeon(MakeKeyhole(Head, Unit), true, 6.5f * S * FMath::Sqrt(Frame.Scale), Appear * Light, MakeColour(Unit * 1.6f));
}

TArray<FVector2D> UTitleScreen::MakeKeyhole(const FVector2D& Head, float Unit)
{
	// The neck is 0.42 wide to each side, which meets the round head 65.2 degrees below its middle.
	TArray<FVector2D> Points = MakeArc(Head, Unit, 65.2f - 310.4f, 310.4f);
	Points.Add(Head + FVector2D(0.8f, 2.2f) * Unit);
	Points.Add(Head + FVector2D(-0.8f, 2.2f) * Unit);
	return Points;
}

void UTitleScreen::FillKeyhole(const FVector2D& Head, float Unit, const FLinearColor& Colour)
{
	const TArray<FVector2D> Points = MakeKeyhole(Head, Unit);
	TArray<FCanvasUVTri> Triangles;
	const int32 NumArc = Points.Num() - 2; // the last two are the foot
	for (int32 Index = 0; Index + 1 < NumArc; ++Index)
	{
		AddTriangle(Triangles, Head, Points[Index], Points[Index + 1], Colour, Colour, Colour);
	}
	const FVector2D& Left = Points[0];
	const FVector2D& Right = Points[NumArc - 1];
	AddTriangle(Triangles, Head, Left, Right, Colour, Colour, Colour);
	AddTriangle(Triangles, Left, Right, Points[NumArc], Colour, Colour, Colour);
	AddTriangle(Triangles, Left, Points[NumArc], Points[NumArc + 1], Colour, Colour, Colour);
	DrawTriangles(Triangles);
}
