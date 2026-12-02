#include "LoopDoorRoute.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UnrealType.h"
namespace {
bool DoorOpen(AActor* A){auto P=A?FindFProperty<FBoolProperty>(A->GetClass(),TEXT("isOpen")):nullptr;return P&&P->GetPropertyValue_InContainer(A);}
UBoxComponent* Box(AActor* A,FName Name){if(!A)return nullptr;TArray<UBoxComponent*> Boxes;A->GetComponents(Boxes);for(auto B:Boxes)if(B->GetFName()==Name)return B;return nullptr;}
void SetDoorFlag(AActor* A,const TCHAR* Function,const TCHAR* Parameter,bool Value){
 auto F=A?A->FindFunction(Function):nullptr;if(!F)return;
 TArray<uint8> Params;Params.SetNumZeroed(F->ParmsSize);
 if(auto P=FindFProperty<FBoolProperty>(F,Parameter))P->SetPropertyValue_InContainer(Params.GetData(),Value);
 A->ProcessEvent(F,Params.GetData());
}
void OpenDoor(AActor* Door,bool Open){if(DoorOpen(Door)!=Open)SetDoorFlag(Door,TEXT("SetDoorOpen"),TEXT("NewOpen"),Open);}
void LockDoor(AActor* Door,bool Locked){SetDoorFlag(Door,TEXT("SetDoorLocked"),TEXT("NewLocked"),Locked);}
FVector PawnExtent(APawn* Pawn){
 if(auto Character=Cast<ACharacter>(Pawn))if(auto Capsule=Character->GetCapsuleComponent())return FVector(Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleRadius(),Capsule->GetScaledCapsuleHalfHeight());
 return FVector(25,25,60);
}
bool Touches(UBoxComponent* Trigger,APawn* Pawn){
 if(!Trigger||!Pawn)return false;
 const FVector Local=Trigger->GetComponentTransform().InverseTransformPosition(Pawn->GetActorLocation());
 const FVector Extent=Trigger->GetUnscaledBoxExtent()+PawnExtent(Pawn)/Trigger->GetComponentScale().GetAbs().ComponentMax(FVector(.001));
 return FMath::Abs(Local.X)<=Extent.X&&FMath::Abs(Local.Y)<=Extent.Y&&FMath::Abs(Local.Z)<=Extent.Z;
}
}
ALoopDoorRoute::ALoopDoorRoute(){PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.bStartWithTickEnabled=true;}
void ALoopDoorRoute::BeginPlay(){
 Super::BeginPlay();
 for(auto Door:{ExitDoor.Get(),ArrivalDoor.Get(),NextDoor.Get()}){
  if(!Door)continue;
  for(auto Name:{TEXT("LoopExitTrigger"),TEXT("DoorCloseTrigger")})if(auto Trigger=Box(Door,Name))Trigger->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
 }
}
void ALoopDoorRoute::StartWalk(APawn* Pawn,const FVector& Forward){
 if(AutoWalking||!EnableWalkSequence)return;
 AutoWalking=true;WalkElapsed=0;WalkDirection=Forward.GetSafeNormal2D();SequenceSpeed=FMath::Max(WalkSpeed,Pawn->GetVelocity().Size2D());
 WalkController=UGameplayStatics::GetPlayerController(this,0);
 if(WalkController&&!WalkController->IsMoveInputIgnored()){WalkController->SetIgnoreMoveInput(true);SuppressedMoveInput=true;}
 WalkCamera=Pawn->FindComponentByClass<UCameraComponent>();
 if(WalkCamera)OriginalCameraLocation=WalkCamera->GetRelativeLocation();
}
void ALoopDoorRoute::StopWalk(){
 if(WalkCamera)WalkCamera->SetRelativeLocation(OriginalCameraLocation);
 if(WalkController&&SuppressedMoveInput)WalkController->SetIgnoreMoveInput(false);
 WalkCamera=nullptr;WalkController=nullptr;SuppressedMoveInput=false;AutoWalking=false;
}
void ALoopDoorRoute::UpdateWalk(APawn* Pawn,float Dt){
 if(!AutoWalking)return;
 WalkElapsed+=Dt;
 if(WalkElapsed>8||(HasTeleported&&FVector::DotProduct(Pawn->GetActorLocation()-ArrivalStart,WalkDirection)>=ArrivalWalkDistance)){StopWalk();return;}
 float InputScale=1;
 if(auto Character=Cast<ACharacter>(Pawn))if(auto Movement=Character->GetCharacterMovement())InputScale=FMath::Clamp(SequenceSpeed/FMath::Max(1.f,Movement->MaxWalkSpeed),.1f,1.f);
 Pawn->AddMovementInput(WalkDirection,InputScale,true);
 if(WalkCamera){const float Fade=FMath::Min(1.f,WalkElapsed/.25f);WalkCamera->SetRelativeLocation(OriginalCameraLocation+FVector(0,0,FMath::Sin(WalkElapsed*11.f)*WalkBobAmplitude*Fade));}
}
void ALoopDoorRoute::Tick(float Dt){
 Super::Tick(Dt);
 if(!ExitDoor||!ArrivalDoor||!NextDoor||!LoopManager){StopWalk();return;}
 auto Loop=FindFProperty<FIntProperty>(LoopManager->GetClass(),TEXT("CurrentLoop"));if(!Loop)return;
 const int32 Current=Loop->GetPropertyValue_InContainer(LoopManager);
 if(Current!=LastLoop){StopWalk();LastLoop=Current;AwaitingNextDoor=false;ExitDoorWasOpened=false;HasTeleported=false;HavePreviousLocation=false;}
 if(Current>=3)return;
 auto Pawn=UGameplayStatics::GetPlayerPawn(this,0);if(!Pawn)return;
 auto Source=Box(ExitDoor,TEXT("LoopExitTrigger"));auto Destination=Box(ArrivalDoor,TEXT("LoopExitTrigger"));
 if(!Source||!Destination)return;
 UpdateWalk(Pawn,Dt);
 if(AwaitingNextDoor){
  if(!ArrivalDoorCleared){
   const FVector Forward=(ArrivalDoor->GetActorLocation()-Destination->GetComponentLocation()).GetSafeNormal2D();
   const float Passed=FVector::DotProduct(Pawn->GetActorLocation()-ArrivalDoor->GetActorLocation(),Forward);
   if(Passed>PawnExtent(Pawn).X+40&&Touches(Box(ArrivalDoor,TEXT("DoorCloseTrigger")),Pawn)){
    OpenDoor(ArrivalDoor,false);LockDoor(ArrivalDoor,true);ArrivalDoorCleared=true;
   }
  }
  if(DoorOpen(NextDoor))WasNextDoorOpen=true;
  if(WasNextDoorOpen&&Touches(Box(NextDoor,TEXT("LoopExitTrigger")),Pawn)){
   StopWalk();AwaitingNextDoor=false;
   if(auto F=LoopManager->FindFunction(TEXT("RequestNextLoop")))LoopManager->ProcessEvent(F,nullptr);
  }
  return;
 }
 if(DoorOpen(ExitDoor))ExitDoorWasOpened=true;
 const FVector SourceForward=(Source->GetComponentLocation()-ExitDoor->GetActorLocation()).GetSafeNormal2D();
 const FVector DoorOffset=Pawn->GetActorLocation()-ExitDoor->GetActorLocation();
 const float Along=FVector::DotProduct(DoorOffset,SourceForward);
 const float Across=FVector::DotProduct(DoorOffset,FVector::CrossProduct(SourceForward,FVector::UpVector));
 if(ExitDoorWasOpened&&Along>60&&Along<350&&FMath::Abs(Across)<75)StartWalk(Pawn,SourceForward);
 bool Crossing=Touches(Source,Pawn);
 if(!Crossing&&HavePreviousLocation&&(Pawn->GetActorLocation()-PreviousPawnLocation).SizeSquared()<FMath::Square(300.f)){
  const auto Transform=Source->GetComponentTransform();const FVector Start=Transform.InverseTransformPosition(PreviousPawnLocation);const FVector End=Transform.InverseTransformPosition(Pawn->GetActorLocation());
  const FVector Extent=Source->GetUnscaledBoxExtent()+PawnExtent(Pawn);
  Crossing=FMath::LineBoxIntersection(FBox(-Extent,Extent),Start,End,End-Start);
 }
 PreviousPawnLocation=Pawn->GetActorLocation();HavePreviousLocation=true;
 if(!ExitDoorWasOpened||!Crossing)return;
 const FRotator HalfTurn(0,180,0);
 const FVector LocalOffset=Source->GetComponentTransform().InverseTransformPosition(Pawn->GetActorLocation());
 const FVector Location=Destination->GetComponentTransform().TransformPosition(HalfTurn.RotateVector(LocalOffset));
 const float YawDelta=FMath::FindDeltaAngleDegrees(Source->GetComponentRotation().Yaw,Destination->GetComponentRotation().Yaw+180.f);
 const FRotator FrameRotation(0,YawDelta,0);FRotator Rotation=Pawn->GetActorRotation();Rotation.Yaw+=YawDelta;
 auto Movement=Pawn->GetMovementComponent();const FVector Velocity=Movement?Movement->Velocity:FVector::ZeroVector;
 if(!Pawn->TeleportTo(Location,Rotation,false,true))return;
 if(Movement)Movement->Velocity=FrameRotation.RotateVector(Velocity);
 if(auto PC=UGameplayStatics::GetPlayerController(this,0)){
  FRotator View=PC->GetControlRotation();View.Yaw+=YawDelta;PC->SetControlRotation(View);
  if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
 }
 HasTeleported=true;ArrivalStart=Location;ArrivalDoorCleared=false;
 WalkDirection=FrameRotation.RotateVector(SourceForward).GetSafeNormal2D();
 LockDoor(ArrivalDoor,false);OpenDoor(ArrivalDoor,true);
 LockDoor(NextDoor,false);OpenDoor(NextDoor,false);
 WasNextDoorOpen=false;AwaitingNextDoor=true;ExitDoorWasOpened=false;
}
void ALoopDoorRoute::EndPlay(const EEndPlayReason::Type Reason){StopWalk();Super::EndPlay(Reason);}
