#include "ThreeLoopPresentation.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TimelineComponent.h"
#include "Components/LightComponent.h"
#include "Components/ChildActorComponent.h"
#include "Engine/StaticMesh.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UnrealType.h"
namespace {
bool ReadFlag(AActor* A,const TCHAR* N){auto P=A?FindFProperty<FBoolProperty>(A->GetClass(),N):nullptr;return P&&P->GetPropertyValue_InContainer(A);}
void Flag(AActor* A,const TCHAR* N,bool V){if(A)if(auto P=FindFProperty<FBoolProperty>(A->GetClass(),N))P->SetPropertyValue_InContainer(A,V);}
USceneComponent* FindScene(AActor* A,FName Name){if(!A)return nullptr;TArray<USceneComponent*> Cs;A->GetComponents(Cs);for(auto C:Cs)if(C->GetFName()==Name)return C;return nullptr;}
void HideTree(AActor* A,bool Hide){if(!A)return;A->SetActorHiddenInGame(Hide);TArray<UChildActorComponent*> Cs;A->GetComponents(Cs);for(auto C:Cs)HideTree(C->GetChildActor(),Hide);}
}
AThreeLoopPresentation::AThreeLoopPresentation(){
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
 if(BedroomDoor){
  TArray<UTimelineComponent*> Ts;BedroomDoor->GetComponents(Ts);
  for(auto T:Ts)if(T->GetFName()==CrackTimelineName)CrackTimeline=T;
 }
 for(auto A:FuneralActors)if(A)OriginalCollision.Add(A,A->GetActorEnableCollision());
 // Hide before the first rendered frame; Blueprint initialization may run later.
 HideTree(PaperMan,true);if(PaperMan)PaperMan->SetActorEnableCollision(false);
 for(auto A:FuneralActors)if(A){HideTree(A,true);A->SetActorEnableCollision(false);}
}
void AThreeLoopPresentation::ApplyRound(int32 Loop){
 BedroomCrackTriggered=false;HeadYaw=HeadPitch=0;
 if(Body)Body->SetRelativeTransform(BodyRest);
 if(HeadPivot)HeadPivot->SetRelativeRotation(FRotator::ZeroRotator);
 for(auto A:FuneralActors)if(A){HideTree(A,Loop!=3);A->SetActorEnableCollision(Loop==3&&OriginalCollision.FindRef(A));}
 if(CrackTimeline)CrackTimeline->Stop();
 // Never unlock the bedroom: only its existing third-round crack animation runs.
 if(Loop==3){Flag(BedroomDoor,TEXT("bLocked"),true);Flag(BedroomDoor,TEXT("bAutoCloseWhenUnseen"),false);}
}
void AThreeLoopPresentation::Tick(float Dt){
 Super::Tick(Dt);
 auto P=LoopManager?FindFProperty<FIntProperty>(LoopManager->GetClass(),TEXT("CurrentLoop")):nullptr;
 if(!P)return;const int32 Loop=P->GetPropertyValue_InContainer(LoopManager);
 if(Loop!=LastLoop){LastLoop=Loop;ApplyRound(Loop);}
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
  if(!BedroomCrackTriggered)if(auto Pawn=UGameplayStatics::GetPlayerPawn(this,0)){
   const FVector Local=BedroomPassTrigger->GetComponentTransform().InverseTransformPosition(Pawn->GetActorLocation());
   const FVector E=BedroomPassTrigger->GetUnscaledBoxExtent();
   if(FMath::Abs(Local.X)<=E.X&&FMath::Abs(Local.Y)<=E.Y&&FMath::Abs(Local.Z)<=E.Z&&CrackTimeline){
    BedroomCrackTriggered=true;CrackTimeline->PlayFromStart();
   }
  }
 }
}
