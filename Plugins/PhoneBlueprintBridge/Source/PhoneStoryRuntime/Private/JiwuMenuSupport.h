#pragma once
#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "JiwuMenuSupport.generated.h"
class UUserWidget;
class UWidget;
class ULocalPlayer;
class IInputProcessor;

UCLASS()
class UJiwuMenuSupport : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
private:
    void Added(UWidget* Widget, ULocalPlayer*);
    void Removed(UWidget* Widget);
    void Detach();
    void BindDisplayControls();
    void Refresh();
    bool Update(float Delta);
    void Cycle(int32 Direction, bool bChangeMode);
    UFUNCTION() void PrevSize();
    UFUNCTION() void NextSize();
    UFUNCTION() void PrevMode();
    UFUNCTION() void NextMode();

    TWeakObjectPtr<UUserWidget> Menu;
    TSharedPtr<IInputProcessor> EscapeInput;
    FTSTicker::FDelegateHandle Ticker;
    FIntPoint LastSize = FIntPoint::ZeroValue;
    int32 LastMode = -1;
    FIntPoint WindowedSize = FIntPoint::ZeroValue;
    double ConfirmAt = 0;
    bool bExclusiveAvailable = true;
    bool bBound = false;
    bool bDisplayPageOpen = false;
};
