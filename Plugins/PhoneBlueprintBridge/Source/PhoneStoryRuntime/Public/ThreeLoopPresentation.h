#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ThreeLoopPresentation.generated.h"
class UBoxComponent;
class USceneComponent;
class UStaticMeshComponent;
class UTimelineComponent;
UCLASS()
class PHONESTORYRUNTIME_API AThreeLoopPresentation : public AActor {
 GENERATED_BODY()
public:
 AThreeLoopPresentation();
 virtual void BeginPlay() override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 virtual void Tick(float DeltaSeconds) override;
 UPROPERTY(EditAnywhere,Category="Rounds") TObjectPtr<AActor> LoopManager;
 UPROPERTY(EditAnywhere,Category="Rounds") TObjectPtr<AActor> PaperMan;
 UPROPERTY(EditAnywhere,Category="Rounds") TObjectPtr<AActor> Basin;
 UPROPERTY(EditAnywhere,Category="Rounds") TObjectPtr<AActor> BedroomDoor;
 UPROPERTY(EditAnywhere,Category="Rounds") TArray<TObjectPtr<AActor>> FuneralActors;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Rounds") TObjectPtr<UBoxComponent> BedroomPassTrigger;
 UPROPERTY(EditAnywhere,Category="Rounds") FName CrackTimelineName=TEXT("Timeline");
 UPROPERTY(EditAnywhere,Category="Head") FVector HeadForwardAxis=FVector(0,1,0);
 UPROPERTY(EditAnywhere,Category="Head") FTransform HeadBodyOffset;
 UPROPERTY(EditAnywhere,Category="Head") float HeadTurnSpeed=2.5f;
 UPROPERTY(EditAnywhere,Category="Head") float MaxHeadYaw=80.f;
 UPROPERTY(BlueprintReadOnly,Category="Rounds") bool BedroomCrackTriggered=false;
 UPROPERTY(BlueprintReadOnly,Category="Head") float HeadYaw=0;
 UPROPERTY(BlueprintReadOnly,Category="Head") float HeadPitch=0;
private:
 TWeakObjectPtr<AActor> HallEncounter;
 TWeakObjectPtr<AActor> HallEntranceLight;
 TWeakObjectPtr<APlayerController> ScareController;
 TWeakObjectPtr<USceneComponent> ScareFillLight;
 void UpdateHallScare();
 void ReleaseHallScare();
 int32 LastLoop=INDEX_NONE;
 UPROPERTY() TObjectPtr<UStaticMeshComponent> Head;
 UPROPERTY() TObjectPtr<USceneComponent> Body;
 UPROPERTY() TObjectPtr<USceneComponent> HeadPivot;
 UPROPERTY() TObjectPtr<UTimelineComponent> CrackTimeline;
 FTransform BodyRest;
 UPROPERTY() TObjectPtr<USceneComponent> BedroomLeaf;
 UPROPERTY() TObjectPtr<class USoundWave> BedroomSlamSound;
 UPROPERTY() TObjectPtr<class USoundWave> BedroomKnockSound;
 FVector BedroomPassDirection = FVector::ZeroVector;
 bool bBedroomKnockPlayed = false;
 FRotator BedroomClosedRotation;
 float SlamProgress = 0.f;
 TMap<TWeakObjectPtr<AActor>,bool> OriginalCollision;
 void ApplyRound(int32 Loop);
};
