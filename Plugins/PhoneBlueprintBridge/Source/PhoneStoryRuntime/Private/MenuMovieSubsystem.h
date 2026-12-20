#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MenuMovieSubsystem.generated.h"

class UImage;
class ULocalPlayer;
class UMediaPlayer;
class UMediaTexture;
class UUserWidget;
class UWidget;

UCLASS()
class UMenuMovieSubsystem : public UGameInstanceSubsystem
{
 GENERATED_BODY()
public:
 virtual void Initialize(FSubsystemCollectionBase& Collection) override;
 virtual void Deinitialize() override;
private:
 void Added(UWidget* Widget, ULocalPlayer*);
 void Removed(UWidget* Widget);
 bool Update(float Delta);
 void Stop();
 FTSTicker::FDelegateHandle Ticker;
 TWeakObjectPtr<UUserWidget> Menu;
 TWeakObjectPtr<UImage> Background;
 UPROPERTY(Transient) TObjectPtr<UMediaPlayer> Player;
 UPROPERTY(Transient) TObjectPtr<UMediaTexture> Video;
 UPROPERTY(Transient) TObjectPtr<UObject> Poster;
};
