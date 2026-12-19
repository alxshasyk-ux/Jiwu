#include "ThreeLoopPresentation.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TimelineComponent.h"
#include "Components/LightComponent.h"
#include "Components/ChildActorComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UnrealType.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"
namespace {
constexpr float BedroomHalfOpenYaw = 25.f;
constexpr float BedroomSlamSeconds = 0.11f;
constexpr float BedroomApproachRadius = 250.f;
bool ReadFlag(AActor* A,const TCHAR* N){auto P=A?FindFProperty<FBoolProperty>(A->GetClass(),N):nullptr;return P&&P->GetPropertyValue_InContainer(A);}
void Flag(AActor* A,const TCHAR* N,bool V){if(A)if(auto P=FindFProperty<FBoolProperty>(A->GetClass(),N))P->SetPropertyValue_InContainer(A,V);}
USceneComponent* FindScene(AActor* A,FName Name){if(!A)return nullptr;TArray<USceneComponent*> Cs;A->GetComponents(Cs);for(auto C:Cs)if(C->GetFName()==Name)return C;return nullptr;}
void HideTree(AActor* A,bool Hide){if(!A)return;A->SetActorHiddenInGame(Hide);TArray<UChildActorComponent*> Cs;A->GetComponents(Cs);for(auto C:Cs)HideTree(C->GetChildActor(),Hide);}
}
AThreeLoopPresentation::AThreeLoopPresentation(){
 static ConstructorHelpers::FObjectFinder<USoundWave> DoorImpact(TEXT("/Game/Gameplay/Doors/Audio/S_BedroomDoor_Slam.S_BedroomDoor_Slam"));
 BedroomSlamSound = DoorImpact.Object;
 static ConstructorHelpers::FObjectFinder<USoundWave> Knock(TEXT("/Game/Gameplay/Doors/Audio/S_BedroomDoor_Knock.S_BedroomDoor_Knock"));
 BedroomKnockSound = Knock.Object;
 PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.TickGroup=TG_PostPhysics;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
 BedroomPassTrigger=CreateDefaultSubobject<UBoxComponent>(TEXT("BedroomPassTrigger"));
 BedroomPassTrigger->SetupAttachment(RootComponent);BedroomPassTrigger->SetBoxExtent(FVector(180,160,130));
 BedroomPassTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
void AThreeLoopPresentation::BeginPlay(){
 Super::BeginPlay();
 Body=FindScene(PaperMan,TEXT("Interaction"));Head=Cast<UStaticMeshComponent>(FindScene(PaperMan,TEXT("head")));
 if(Body)BodyRest=Body->GetRelativeTransform();
 if(Head&&Body&&Head->GetStaticMesh()){
  // Blueprint loop initialization resets the body rotation before BeginPlay.
  // Reapply the authored head-to-body offset rather than retaining a world pose.
  Head->SetWorldTransform(HeadBodyOffset*Body->GetComponentTransform());
  const FBox Box=Head->GetStaticMesh()->GetBoundingBox();
  const FVector Neck=Head->GetComponentTransform().TransformPosition(FVector(Box.GetCenter().X,Box.GetCenter().Y,Box.Min.Z));
  HeadPivot=NewObject<USceneComponent>(PaperMan,TEXT("PaperNeckPivot"));
  HeadPivot->SetupAttachment(Body);HeadPivot->RegisterComponent();
  HeadPivot->SetWorldLocationAndRotation(Neck,Body->GetComponentQuat());
  Head->AttachToComponent(HeadPivot,FAttachmentTransformRules::KeepWorldTransform);
 }
 // The single-map layout can lose the actor reference when the door is replaced.
 if (!BedroomDoor && BedroomPassTrigger)
 {
  const FBox TriggerBounds = BedroomPassTrigger->Bounds.GetBox();
  for (TActorIterator<AActor> It(GetWorld()); It; ++It)
  {
   if (It->GetClass()->GetFName() == TEXT("BP_DoorBase_C") &&
       TriggerBounds.IsInsideOrOn(It->GetActorLocation()) && FindScene(*It, TEXT("DoorMesh")))
   {
    BedroomDoor = *It;
    break;
   }
  }
 }
 if(BedroomDoor){
  BedroomLeaf = FindScene(BedroomDoor, TEXT("DoorMesh"));
  if (BedroomLeaf) BedroomClosedRotation = BedroomLeaf->GetRelativeRotation();
  TArray<UTimelineComponent*> Ts;BedroomDoor->GetComponents(Ts);
  for(auto T:Ts)if(T->GetFName()==CrackTimelineName)CrackTimeline=T;
 }
 for(auto A:FuneralActors)if(A)OriginalCollision.Add(A,A->GetActorEnableCollision());
 // Hide before the first rendered frame; Blueprint initialization may run later.
 HideTree(PaperMan,true);if(PaperMan)PaperMan->SetActorEnableCollision(false);
 for(auto A:FuneralActors)if(A){HideTree(A,true);A->SetActorEnableCollision(false);}
}
void AThreeLoopPresentation::ApplyRound(int32 Loop){
 ReleaseHallScare();
 if (Loop == 4)
 {
  for (TActorIterator<AActor> It(GetWorld()); It; ++It)
  {
   if (It->GetClass()->GetFName() == TEXT("BP_TestHallLightTrigger_C")) HallEncounter = *It;
   if (It->ActorHasTag(TEXT("TestHallLight1"))) HallEntranceLight = *It;
  }
 }
 BedroomCrackTriggered=false;HeadYaw=HeadPitch=0;
 if(Body)Body->SetRelativeTransform(BodyRest);
 if(HeadPivot)HeadPivot->SetRelativeRotation(FRotator::ZeroRotator);
 for(auto A:FuneralActors)if(A){HideTree(A,Loop!=3);A->SetActorEnableCollision(Loop==3&&OriginalCollision.FindRef(A));}
 if(CrackTimeline)CrackTimeline->Stop();
 SlamProgress = 0.f;
 BedroomPassDirection = FVector::ZeroVector;
 bBedroomKnockPlayed = false;
 if (BedroomLeaf && Loop == 3)
 {
  FRotator HalfOpen = BedroomClosedRotation;
  HalfOpen.Yaw += BedroomHalfOpenYaw;
  BedroomLeaf->SetRelativeRotation(HalfOpen);
 }
 if(Loop==3){Flag(BedroomDoor,TEXT("bLocked"),true);Flag(BedroomDoor,TEXT("bAutoCloseWhenUnseen"),false);}
}
void AThreeLoopPresentation::ReleaseHallScare()
{
 if (auto* Controller = ScareController.Get())
 {
  Controller->SetIgnoreMoveInput(false);
  Controller->SetIgnoreLookInput(false);
 }
 if (auto* Light = ScareFillLight.Get()) Light->SetVisibility(true);
 ScareController.Reset();
 ScareFillLight.Reset();
}

void AThreeLoopPresentation::EndPlay(const EEndPlayReason::Type Reason)
{
 ReleaseHallScare();
 Super::EndPlay(Reason);
}

void AThreeLoopPresentation::UpdateHallScare()
{
 // The encounter hides 4.1 on overlap and marks completion when the final fade clears.
 auto* Encounter = HallEncounter.Get();
 if (!Encounter || !HallEntranceLight.IsValid() || !HallEntranceLight->IsHidden() ||
     !ReadFlag(Encounter, TEXT("FourthLoopInitialized")) || ReadFlag(Encounter, TEXT("ScareCompleted")))
 {
  ReleaseHallScare();
  return;
 }
 auto* Controller = UGameplayStatics::GetPlayerController(this, 0);
 if (!Controller || !Controller->GetPawn())
 {
  ReleaseHallScare();
  return;
 }
 if (ScareController.Get() != Controller)
 {
  ReleaseHallScare();
  ScareController = Controller;
  Controller->SetIgnoreMoveInput(true);
  Controller->SetIgnoreLookInput(true);
  APawn* Pawn = Controller->GetPawn();
  if (auto* Movement = Pawn->GetMovementComponent()) Movement->StopMovementImmediately();
  Pawn->ConsumeMovementInputVector();
  if (auto* Light = FindScene(Pawn, TEXT("ChestFillLight")); Light && Light->IsVisible())
   ScareFillLight = Light;
 }
 if (auto* Light = ScareFillLight.Get()) Light->SetVisibility(false);
}

void AThreeLoopPresentation::Tick(float Dt){
 Super::Tick(Dt);
 auto P=LoopManager?FindFProperty<FIntProperty>(LoopManager->GetClass(),TEXT("CurrentLoop")):nullptr;
 if(!P)return;const int32 Loop=P->GetPropertyValue_InContainer(LoopManager);
 if(Loop!=LastLoop){
  if (LastLoop == 3 && BedroomLeaf) BedroomLeaf->SetRelativeRotation(BedroomClosedRotation);
  LastLoop=Loop;ApplyRound(Loop);
 }
 if (Loop == 4) UpdateHallScare();
 const bool PaperVisible=Loop==2||Loop==3;
 HideTree(PaperMan,!PaperVisible);if(PaperMan)PaperMan->SetActorEnableCollision(PaperVisible);
 if(Body){Body->SetVisibility(PaperVisible,false);Body->SetRelativeTransform(BodyRest);}
 if(Head)Head->SetVisibility(PaperVisible,false);
 // Preserve the existing take-incense interaction: after taking it, hands empty.
 const bool Incense=Loop==2&&!ReadFlag(Basin,TEXT("Having_Incense"))&&!ReadFlag(Basin,TEXT("bIncenseCompleted"));
 for(auto Name:{TEXT("StaticMesh1"),TEXT("StaticMesh2")})if(auto C=FindScene(PaperMan,Name))C->SetVisibility(Incense,false);
 if(auto C=FindScene(PaperMan,TEXT("StaticMesh")))C->SetVisibility(false,false);
 if(HeadPivot&&Body){
  float Yaw=0,Pitch=0;
  if(Loop==3)if(auto Cam=UGameplayStatics::GetPlayerCameraManager(this,0)){
   const FVector Delta=Cam->GetCameraLocation()-HeadPivot->GetComponentLocation();
   if(Delta.SizeSquared()<FMath::Square(1200.f)){
    const auto Local=Body->GetComponentTransform().InverseTransformVectorNoScale(Delta).Rotation();
    Yaw=FMath::Clamp(FMath::FindDeltaAngleDegrees(HeadForwardAxis.Rotation().Yaw,Local.Yaw),-MaxHeadYaw,MaxHeadYaw);
    Pitch=FMath::Clamp(Local.Pitch,-25.f,25.f);
   }
  }
  HeadYaw=FMath::FInterpTo(HeadYaw,Yaw,Dt,HeadTurnSpeed);HeadPitch=FMath::FInterpTo(HeadPitch,Pitch,Dt,HeadTurnSpeed);
  const FQuat Y(FVector::UpVector,FMath::DegreesToRadians(HeadYaw));
  const FQuat X(FVector::CrossProduct(HeadForwardAxis,FVector::UpVector).GetSafeNormal(),FMath::DegreesToRadians(HeadPitch));
  HeadPivot->SetRelativeRotation(Y*X);
 }
 if(Loop==3&&BedroomDoor){
  Flag(BedroomDoor,TEXT("bLocked"),true);Flag(BedroomDoor,TEXT("bAutoCloseWhenUnseen"),false);
  if(!bBedroomKnockPlayed)if(auto Pawn=UGameplayStatics::GetPlayerPawn(this,0)){
   const FVector DoorLocation = BedroomDoor->GetActorLocation();
   const FVector Delta = Pawn->GetActorLocation() - DoorLocation;
   const bool bOnDoorFloor = FMath::Abs(Pawn->GetActorLocation().Z - BedroomPassTrigger->GetComponentLocation().Z) <= 200.f;
   if (!BedroomCrackTriggered && BedroomLeaf && bOnDoorFloor && Delta.SizeSquared2D() <= FMath::Square(BedroomApproachRadius)){
    BedroomCrackTriggered=true;
    BedroomPassDirection = Pawn->GetVelocity().GetSafeNormal2D();
    if (BedroomPassDirection.IsNearlyZero() || FVector::DotProduct(Delta, BedroomPassDirection) > 0.f)
     BedroomPassDirection = (-Delta).GetSafeNormal2D();
    if (BedroomPassDirection.IsNearlyZero()) BedroomPassDirection = Pawn->GetActorForwardVector().GetSafeNormal2D();
   }
   if (SlamProgress >= 1.f && bOnDoorFloor && FVector::DotProduct(Delta, BedroomPassDirection) >= 300.f && BedroomKnockSound){
    bBedroomKnockPlayed = true;
    UGameplayStatics::PlaySoundAtLocation(this, BedroomKnockSound, BedroomLeaf->GetComponentLocation(), 1.5f);
   }
  }
  if (BedroomCrackTriggered && BedroomLeaf && SlamProgress < 1.f)
  {
   SlamProgress = FMath::Min(1.f, SlamProgress + Dt / BedroomSlamSeconds);
   FRotator Rotation = BedroomClosedRotation;
   Rotation.Yaw += BedroomHalfOpenYaw * (1.f - FMath::Square(SlamProgress));
   BedroomLeaf->SetRelativeRotation(Rotation);
   if (SlamProgress == 1.f && BedroomSlamSound)
   {
    UGameplayStatics::PlaySoundAtLocation(this, BedroomSlamSound, BedroomLeaf->GetComponentLocation(), 3.5f);
   }
  }
 }
}
