#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SecondLoopFlow.generated.h"
class USceneComponent;
UCLASS()
class PHONESTORYRUNTIME_API ASecondLoopFlow : public AActor {
 GENERATED_BODY()
public:
 ASecondLoopFlow();
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
 UPROPERTY(EditAnywhere,Category="Second Loop") TObjectPtr<AActor> LoopManager;
 UPROPERTY(EditAnywhere,Category="Second Loop") TObjectPtr<AActor> TaskManager;
 UPROPERTY(EditAnywhere,Category="Second Loop") TObjectPtr<AActor> Basin;
 UPROPERTY(EditAnywhere,Category="Second Loop") TObjectPtr<AActor> Statue;
 UPROPERTY(EditAnywhere,Category="Second Loop") TObjectPtr<AActor> Bagua;
 UFUNCTION() void HandleBaguaFlashFinished();
 UPROPERTY(EditAnywhere,Category="Second Loop") TObjectPtr<AActor> BedroomDoor;
 UPROPERTY(EditAnywhere,Category="Second Loop") TObjectPtr<AActor> SealedDoor;
 UPROPERTY(EditAnywhere,Category="Second Loop") TObjectPtr<USceneComponent> SealToRemove;
private:
 int32 LastLoop=0;
 bool RecordedIncense=false,AppliedOffering=false,FlashFinished=false,StatueTurned=false;
};
