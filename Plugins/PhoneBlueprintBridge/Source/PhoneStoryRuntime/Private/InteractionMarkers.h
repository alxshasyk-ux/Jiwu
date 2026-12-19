#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "InteractionMarkers.generated.h"

class UCanvasPanel;
class UTexture2D;

UCLASS()
class UInteractionMarkers : public UTickableWorldSubsystem
{
 GENERATED_BODY()
public:
 UInteractionMarkers();
 virtual void Tick(float DeltaTime) override;
 virtual TStatId GetStatId() const override;
 virtual bool IsTickableWhenPaused() const override { return true; }
 virtual void Deinitialize() override;
protected:
 virtual bool DoesSupportWorldType(EWorldType::Type Type) const override;
private:
 UPROPERTY() TObjectPtr<UTexture2D> Icon;
 UPROPERTY(Transient) TObjectPtr<UCanvasPanel> Layer;
 TArray<TWeakObjectPtr<AActor>> Nearby;
 float UntilScan = 0.f;
 void Scan(APawn* Pawn);
};
