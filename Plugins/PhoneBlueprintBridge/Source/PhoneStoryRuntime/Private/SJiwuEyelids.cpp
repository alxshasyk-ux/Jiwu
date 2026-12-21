#include "SJiwuEyelids.h"

#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include <cmath>

namespace JiwuBlink
{
    // Monotone cubic interpolation, with independent acceleration on the way back up.
    template<int N>
    static float Sample(const float (&Keys)[N], float T)
    {
        const float At = FMath::Clamp(T, 0.f, 1.f) * (N - 1);
        const int I = FMath::Min(int(At), N - 2);
        const auto Slope = [&Keys](int J)
        {
            if (J == 0) return (4 * Keys[1] - 3 * Keys[0] - Keys[2]) * .5f;
            if (J == N - 1) return (3 * Keys[J] - 4 * Keys[J-1] + Keys[J-2]) * .5f;
            const float A = Keys[J] - Keys[J-1], B = Keys[J+1] - Keys[J];
            return 2 * A * B / (A + B);
        };
        const float U = At - I, V = 1 - U;
        return ((2*U + 1)*Keys[I] + U*Slope(I))*V*V + ((3 - 2*U)*Keys[I+1] - V*Slope(I+1))*U*U;
    }

    float Close(float T)
    {
        static constexpr float Keys[] = { 1, .978f,.950f,.918f,.883f,.846f,.808f,.767f,.722f,.671f,
            .614f,.550f,.480f,.405f,.327f,.251f,.179f,.116f,.065f,.025f,0 };
        return Sample(Keys, T);
    }

    float Open(float T)
    {
        static constexpr float Keys[] = { 0,.010f,.025f,.045f,.068f,.094f,.121f,.149f,.179f,.212f,
            .250f,.293f,.342f,.396f,.453f,.511f,.569f,.625f,.679f,.729f,.774f,.813f,.846f,.873f,
            .896f,.917f,.935f,.950f,.963f,.974f,.984f,.993f,1 };
        return Sample(Keys, T);
    }

    float Quick(float Seconds)
    {
        static constexpr float Down[] = { 1,.917f,.751f,.528f,.282f,.092f,0 };
        static constexpr float Up[] = { 0,.077f,.206f,.367f,.535f,.680f,.794f,.874f,.928f,.969f,1 };
        const float Frame = Seconds * 60;
        return Frame < 6 ? Sample(Down, Frame / 6) : Sample(Up, (Frame - 8) / 10);
    }

    // Integrate the gap between two curves through a soft point-spread function.
    // A lookup table keeps the expensive part independent of the display resolution.
    struct FSoftEdge
    {
        static constexpr int Scale = 1024;
        static constexpr int Last = 12 * Scale;
        float Table[Last + 1];

        FSoftEdge()
        {
            for (int I = 0; I <= Last; ++I)
            {
                const float X = (float(I) / Scale - 6.f) * .70710678f;
                Table[I] = .5f + .454f * std::erf(X) + .046f * std::erf(X / 1.7f);
            }
        }
        float operator()(float Value) const
        {
            return Table[FMath::Clamp(FMath::RoundToInt((Value + 6) * Scale), 0, Last)];
        }
    };

    constexpr int Columns = 96, Rows = 96;
}

void SJiwuEyelids::Construct(const FArguments&)
{
    using namespace JiwuBlink;
    Indices.Reserve(Columns * Rows * 6);
    for (int X = 0; X < Columns; ++X)
    {
        for (int Y = 0; Y < Rows; ++Y)
        {
            const SlateIndex A = X * (Rows + 1) + Y, B = A + Rows + 1;
            Indices.Append({ A, B, SlateIndex(A+1), SlateIndex(A+1), B, SlateIndex(B+1) });
        }
    }
}

void SJiwuEyelids::SetAperture(float Value)
{
    if (Aperture != Value)
    {
        Aperture = Value;
        Invalidate(EInvalidateWidgetReason::Paint);
    }
}

int32 SJiwuEyelids::OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&,
                           FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const
{
    using namespace JiwuBlink;
    if (Aperture >= 1) return Layer;
    const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
    if (Aperture <= 0)
    {
        FSlateDrawElement::MakeBox(Out, Layer, Geo.ToPaintGeometry(), White,
                                   ESlateDrawEffect::None, FLinearColor::Black);
        return Layer;
    }

    static const FSoftEdge Edge;
    const float P = Aperture, C = 1 - P;
    const float Arch = (.211f + .192f * FMath::Pow(FMath::Sin(PI * P), 1.16f)) * (1 - FMath::Exp(-6*C));
    const float Clear = .35f * FMath::Exp(-15.2f * C);
    const float Radius = .052f + .035f * FMath::SmoothStep(.40f, .985f, P)
                               + .034f * (1 - FMath::SmoothStep(.018f, .272f, P));
    const float Tip = .061f * (1 - FMath::SmoothStep(.16f, .60f, P));
    const FVector2f Size(Geo.GetLocalSize());
    const auto& Transform = Geo.GetAccumulatedRenderTransform();
    TArray<FSlateVertex> Vertices;
    Vertices.Reserve((Columns+1) * (Rows+1));
    for (int I = 0; I <= Columns; ++I)
    {
        const float U = float(I) / Columns, X = 2*U - 1, XX = X*X;
        const float Upper = XX * (.659f + XX * (.211f + .130f*XX)) + .014f * X * (1-XX);
        const float Lower = XX * (.805f + XX * (.125f + .070f*XX)) - .010f * X * (1-XX);
        const float Top = .700f*C + .615f*Arch*Upper - Clear;
        const float Bottom = 1 - .300f*C - .385f*Arch*Lower + Clear;
        const float W = .00003f + Tip * XX, Gap = Bottom - Top;
        const float Rounded = Gap >= W ? Gap : Gap <= -W ? 0 : .25f * FMath::Square(Gap+W)/W;
        const float Offset = (Rounded - Gap) * .5f;
        const float Inv = 1 / (Radius * (1 + .159f*XX));
        for (int J = 0; J <= Rows; ++J)
        {
            const float V = float(J) / Rows;
            const float Light = Edge((V - Top + Offset) * Inv) - Edge((V - Bottom - Offset) * Inv);
            const uint8 Alpha = uint8(FMath::RoundToInt(255.f * (1 - Light)));
            Vertices.Add(FSlateVertex::Make(Transform, Size * FVector2f(U,V), FVector2f(.5f,.5f), FColor(0,0,0,Alpha)));
        }
    }
    const auto Handle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*White, Size, 1.f);
    FSlateDrawElement::MakeCustomVerts(Out, Layer, Handle, Vertices, Indices, nullptr, 0, 0);
    return Layer;
}
