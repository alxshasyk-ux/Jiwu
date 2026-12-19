#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PromptLayoutSubsystem.generated.h"

class UWidget;
class UUserWidget;
class ULocalPlayer;

UCLASS()
class UPromptLayoutSubsystem : public UGameInstanceSubsystem
{
 GENERATED_BODY()
public:
 virtual void Initialize(FSubsystemCollectionBase& Collection) override;
 virtual void Deinitialize() override;
 bool HasOpenItemScreen() const;
private:
 TSet<TWeakObjectPtr<UUserWidget>> ItemScreens;
 void Added(UWidget* Widget, ULocalPlayer* Player);
 void Removed(UWidget* Widget);
 void Refresh();
 TWeakObjectPtr<UUserWidget> Inspect, Interact, PaperInteract;
};
