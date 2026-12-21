#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

// The same aperture curves as the 60 Hz transparent preview, sampled in continuous time.
namespace JiwuBlink
{
    float Close(float T);
    float Open(float T);
    float Quick(float Seconds);
}

/** Black, soft-edged eyelids over a transparent central aperture. */
class SJiwuEyelids final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SJiwuEyelids) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&);
    void SetAperture(float Value);

private:
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry&, const FSlateRect&,
                          FSlateWindowElementList&, int32, const FWidgetStyle&, bool) const override;

    float Aperture = 1.f;
    TArray<SlateIndex> Indices;
};
