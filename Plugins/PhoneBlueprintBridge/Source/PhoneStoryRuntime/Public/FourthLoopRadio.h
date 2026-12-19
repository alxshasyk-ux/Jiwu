#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Blueprint/UserWidget.h"
#include "FourthLoopRadio.generated.h"
UCLASS()
class PHONESTORYRUNTIME_API UFourthRadioCaption : public UUserWidget {
 GENERATED_BODY()
};
class USoundBase;
class UAudioComponent;
class UTextBlock;
class UUserWidget;
UCLASS()
class PHONESTORYRUNTIME_API AFourthLoopRadio : public AActor {
 GENERATED_BODY()
public:
 AFourthLoopRadio();
 UPROPERTY(EditInstanceOnly,BlueprintReadWrite,Category="Radio") TObjectPtr<AActor> RadioActor;
 UPROPERTY(EditInstanceOnly,BlueprintReadWrite,Category="Radio") TObjectPtr<AActor> LoopManager;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Radio") TObjectPtr<USoundBase> Broadcast;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Radio") bool bPlaying=false;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Radio") bool bConsumed=false;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Radio") bool bCompleted=false;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Radio") float Elapsed=0;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Radio") TArray<float> SubtitleTimes;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Radio") TArray<FString> SubtitleLines;
 UFUNCTION(BlueprintCallable,Category="Radio") bool StartRadio();
 virtual void BeginPlay() override;
 virtual void Tick(float Delta) override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
 UPROPERTY() TObjectPtr<UAudioComponent> Audio;
 UPROPERTY() TObjectPtr<UUserWidget> Caption;
 UPROPERTY() TObjectPtr<UTextBlock> Text;
 TMap<TWeakObjectPtr<UObject>,float> TVVolumes;
 int32 PreviousLoop=-1;
 int32 Loop() const;
 bool Looking() const;
 void Stop();
 void DuckTV(bool Duck);
};
