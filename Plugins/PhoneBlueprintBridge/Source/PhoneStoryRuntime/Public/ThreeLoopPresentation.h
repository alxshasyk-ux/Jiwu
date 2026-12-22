#pragma once
#include "CoreMinimal.h"
#include "Containers/Ticker.h"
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
 // Linear TV gain during the room broadcast. A zero fader would stop media playback.
 UPROPERTY(EditAnywhere,Category="Television",meta=(ClampMin="0.01",ClampMax="1.0"))
 float TVVolumeDuringRadio = 0.2f;
 UPROPERTY(EditAnywhere,Category="Head") FVector HeadForwardAxis=FVector(0,1,0);
 UPROPERTY(EditAnywhere,Category="Head") FTransform HeadBodyOffset;
 UPROPERTY(EditAnywhere,Category="Head") float HeadTurnSpeed=2.5f;
 UPROPERTY(EditAnywhere,Category="Head") float MaxHeadYaw=80.f;
 UPROPERTY(BlueprintReadOnly,Category="Rounds") bool BedroomCrackTriggered=false;
 UPROPERTY(BlueprintReadOnly,Category="Head") float HeadYaw=0;
 UPROPERTY(BlueprintReadOnly,Category="Head") float HeadPitch=0;
private:
 UPROPERTY() TObjectPtr<class USoundWave> HeadTurnSound;
 UPROPERTY(Transient) TObjectPtr<class UAudioComponent> HeadTurnAudio;
 UPROPERTY() TObjectPtr<class USoundWave> BroomSound;
 TWeakObjectPtr<UStaticMeshComponent> Broom;
 FTransform BroomRest;
 ECollisionEnabled::Type BroomCollision = ECollisionEnabled::NoCollision;
 EComponentMobility::Type BroomMobility = EComponentMobility::Static;
 float BroomTime = -1.f;
 void UpdateBroom(int32 Loop, float Dt);
 UPROPERTY() TObjectPtr<class USoundWave> CoffinKick;
 TWeakObjectPtr<UStaticMeshComponent> CoffinLid;
 FTransform LidRest;
 EComponentMobility::Type LidMobility = EComponentMobility::Static;
 float KickTime = -1.f;
 void UpdateCoffinKick(int32 Loop, float Dt);
 UPROPERTY() TObjectPtr<class UMaterialInterface> TelevisionMaterial;
 UPROPERTY(Transient) TObjectPtr<class UMediaPlayer> TelevisionPlayer;
 UPROPERTY(Transient) TObjectPtr<class UMediaTexture> TelevisionTexture;
 UPROPERTY(Transient) TObjectPtr<class UMediaSoundComponent> TelevisionAudio;
 UPROPERTY(Transient) TObjectPtr<UMaterialInterface> OriginalScreen;
 TWeakObjectPtr<UStaticMeshComponent> Television;
 TWeakObjectPtr<class AFourthLoopRadio> RoomRadio;
 bool bTelevisionDucked = false;
 bool bTelevisionTriggered = false;
 void UpdateTelevision();
 UFUNCTION() void PlayTelevisionStatic();
 void StopTelevision();

 // Loop 4 only. Gameplay clock until the cut, real-time media clock during the movie.
 double DemoEndingAt = -1.0;
 double DemoLastProgressAt = 0.0;
 FTimespan DemoLastPosition = FTimespan::Zero();
 bool bDemoFinished = false;
 bool bDemoFallback = false;
 bool bDemoPaused = false;
 bool bDemoInputWasIgnored = false;
 UPROPERTY(Transient) TObjectPtr<UMediaPlayer> DemoPlayer;
 UPROPERTY(Transient) TObjectPtr<UMediaTexture> DemoTexture;
 UPROPERTY(Transient) TObjectPtr<UMediaSoundComponent> DemoSound;
 TSharedPtr<class SWidget> DemoOverlay;
 TSharedPtr<struct FSlateBrush> DemoBrush;
 FTSTicker::FDelegateHandle DemoTicker;
 void BeginDemoEnding();
 void ResetDemoEnding();
 bool TickDemoEnding(float DeltaTime);
 UFUNCTION() void OnDemoEndReached();

 TWeakObjectPtr<AActor> HallEncounter;
 TWeakObjectPtr<AActor> HallEntranceLight;
 TWeakObjectPtr<APlayerController> ScareController;
 TWeakObjectPtr<USceneComponent> ScareFillLight;
 void UpdateHallScare();
 void UpdateWraith(AActor* Encounter);
 UPROPERTY() TObjectPtr<UStaticMesh> WraithMesh;
 UPROPERTY() TObjectPtr<UMaterialInterface> WraithArmMaterial;
 UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> WraithPose;
 UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Wraith;
 UPROPERTY(Transient) TObjectPtr<class UPointLightComponent> WraithFlash;
 TWeakObjectPtr<UStaticMeshComponent> OriginalWraith;
 FVector WraithStart = FVector::ZeroVector;
 double ImpactTime = -1.0;
 FQuat ScareLookStart = FQuat::Identity;
 FQuat ScareLookTarget = FQuat::Identity;
 double ScareLookStartedAt = 0.0;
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
 bool FourthBedroomSlam = false;
 bool FourthBedroomSlamDone = false;
 FRotator FourthBedroomOpenRotation;
 TMap<TWeakObjectPtr<AActor>,bool> OriginalCollision;
 void ApplyRound(int32 Loop);
};
