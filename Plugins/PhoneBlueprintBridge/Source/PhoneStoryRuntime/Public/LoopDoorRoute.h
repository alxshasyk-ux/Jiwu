#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LoopDoorRoute.generated.h"
class APawn;
class APlayerController;
class UCameraComponent;
UCLASS()
class PHONESTORYRUNTIME_API ALoopDoorRoute : public AActor {
 GENERATED_BODY()
public:
 ALoopDoorRoute();
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 UPROPERTY(EditAnywhere,Category="Loop Route") TObjectPtr<AActor> ExitDoor;
 UPROPERTY(EditAnywhere,Category="Loop Route") TObjectPtr<AActor> ArrivalDoor;
 UPROPERTY(EditAnywhere,Category="Loop Route") TObjectPtr<AActor> NextDoor;
 UPROPERTY(EditAnywhere,Category="Loop Route") TObjectPtr<AActor> LoopManager;
 UPROPERTY(EditAnywhere,Category="Loop Route|Walk") bool EnableWalkSequence=true;
 UPROPERTY(EditAnywhere,Category="Loop Route|Walk",meta=(ClampMin="50")) float WalkSpeed=260;
 UPROPERTY(EditAnywhere,Category="Loop Route|Walk",meta=(ClampMin="100")) float ArrivalWalkDistance=460;
 UPROPERTY(EditAnywhere,Category="Loop Route|Walk",meta=(ClampMin="0",ClampMax="3")) float WalkBobAmplitude=.7f;
 UPROPERTY(BlueprintReadOnly,Category="Loop Route") bool AutoWalking=false;
 UPROPERTY(BlueprintReadOnly,Category="Loop Route") bool HasTeleported=false;
private:
 void StartWalk(APawn* Pawn,const FVector& Forward);
 void StopWalk();
 void UpdateWalk(APawn* Pawn,float DeltaSeconds);
 UPROPERTY() TObjectPtr<APlayerController> WalkController;
 UPROPERTY() TObjectPtr<UCameraComponent> WalkCamera;
 FVector OriginalCameraLocation=FVector::ZeroVector,WalkDirection=FVector::ZeroVector,ArrivalStart=FVector::ZeroVector,PreviousPawnLocation=FVector::ZeroVector;
 float WalkElapsed=0,SequenceSpeed=260;
 bool SuppressedMoveInput=false,ArrivalDoorCleared=false,HavePreviousLocation=false;
 bool AwaitingNextDoor=false,WasNextDoorOpen=false,ExitDoorWasOpened=false;
 int32 LastLoop=0;
};
