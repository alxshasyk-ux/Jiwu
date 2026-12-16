#include "PaperHeadLookComponent.h"

#include "Engine/SkeletalMesh.h"
#include "Components/MeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Actor.h"
#include "UObject/UnrealType.h"
UPaperHeadLookComponent::UPaperHeadLookComponent(){PrimaryComponentTick.bCanEverTick=true;PrimaryComponentTick.TickGroup=TG_PostPhysics;}
void UPaperHeadLookComponent::BeginPlay(){
 Super::BeginPlay();
 if(!PaperMesh||!GetOwner())return;
 TArray<UMeshComponent*> Meshes;GetOwner()->GetComponents(Meshes);
 for(auto Mesh:Meshes)if(Mesh->GetFName()==SourceComponentName){SourceMesh=Mesh;break;}
 if(!SourceMesh)return;
 AnimatedMesh=NewObject<UPoseableMeshComponent>(GetOwner(),TEXT("PaperAnimatedHeadMesh"));
 AnimatedMesh->SetupAttachment(SourceMesh);AnimatedMesh->SetSkinnedAssetAndUpdate(PaperMesh);
 AnimatedMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 AnimatedMesh->SetGenerateOverlapEvents(false);AnimatedMesh->RegisterComponent();
 if(AnimatedMesh->GetBoneIndex(HeadBone)==INDEX_NONE){AnimatedMesh->DestroyComponent();AnimatedMesh=nullptr;return;}
 RestHeadRotation=AnimatedMesh->GetBoneTransformByName(HeadBone,EBoneSpaces::ComponentSpace).GetRotation();
 OriginalMainPass=SourceMesh->bRenderInMainPass;OriginalDepthPass=SourceMesh->bRenderInDepthPass;OriginalShadow=SourceMesh->CastShadow;
 SourceMesh->SetRenderInMainPass(false);SourceMesh->SetRenderInDepthPass(false);SourceMesh->SetCastShadow(false);
}
void UPaperHeadLookComponent::TickComponent(float Dt,ELevelTick Type,FActorComponentTickFunction* Function){
 Super::TickComponent(Dt,Type,Function);
 if(!AnimatedMesh||!SourceMesh)return;
 AnimatedMesh->SetVisibility(SourceMesh->IsVisible());AnimatedMesh->SetHiddenInGame(SourceMesh->bHiddenInGame);
 AnimatedMesh->SetRenderCustomDepth(SourceMesh->bRenderCustomDepth);AnimatedMesh->SetCustomDepthStencilValue(SourceMesh->CustomDepthStencilValue);
 const auto Loop=FindFProperty<FIntProperty>(GetOwner()->GetClass(),TEXT("CurrentLoop"));
 if(!Loop||Loop->GetPropertyValue_InContainer(GetOwner())!=ActiveLoop){
  CurrentYaw=0;CurrentPitch=0;
  AnimatedMesh->SetBoneRotationByName(HeadBone,RestHeadRotation.Rotator(),EBoneSpaces::ComponentSpace);
  return;
 }
 float Yaw=0,Pitch=0;
 if(auto Camera=UGameplayStatics::GetPlayerCameraManager(this,0)){
  const FVector Delta=Camera->GetCameraLocation()-AnimatedMesh->GetBoneLocation(HeadBone);
  if(Delta.SizeSquared()>1&&Delta.SizeSquared()<FMath::Square(TrackingDistance)){
   const FRotator LocalDirection=AnimatedMesh->GetComponentTransform().InverseTransformVectorNoScale(Delta).Rotation();
   Yaw=FMath::Clamp(FMath::FindDeltaAngleDegrees(ForwardAxis.Rotation().Yaw,LocalDirection.Yaw),-MaxYaw,MaxYaw);
   Pitch=FMath::Clamp(LocalDirection.Pitch,-MaxPitch,MaxPitch);
  }
 }
 CurrentYaw=FMath::FInterpTo(CurrentYaw,Yaw,Dt,TurnSpeed);CurrentPitch=FMath::FInterpTo(CurrentPitch,Pitch,Dt,TurnSpeed);
 const FVector Forward=ForwardAxis.GetSafeNormal();
 const FQuat YawRotation(FVector::UpVector,FMath::DegreesToRadians(CurrentYaw));
 const FQuat PitchRotation(FVector::CrossProduct(Forward,FVector::UpVector).GetSafeNormal(),FMath::DegreesToRadians(CurrentPitch));
 AnimatedMesh->SetBoneRotationByName(HeadBone,(YawRotation*PitchRotation*RestHeadRotation).Rotator(),EBoneSpaces::ComponentSpace);
}
void UPaperHeadLookComponent::EndPlay(const EEndPlayReason::Type Reason){
 if(SourceMesh){SourceMesh->SetRenderInMainPass(OriginalMainPass);SourceMesh->SetRenderInDepthPass(OriginalDepthPass);SourceMesh->SetCastShadow(OriginalShadow);}
 if(AnimatedMesh)AnimatedMesh->DestroyComponent();AnimatedMesh=nullptr;
 Super::EndPlay(Reason);
}
