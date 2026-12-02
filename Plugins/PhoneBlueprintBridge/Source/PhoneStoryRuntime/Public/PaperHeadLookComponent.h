#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PaperHeadLookComponent.generated.h"
class USkeletalMesh;
class UMeshComponent;
class UPoseableMeshComponent;
UCLASS(Blueprintable,ClassGroup=(Animation),meta=(BlueprintSpawnableComponent))
class PHONESTORYRUNTIME_API UPaperHeadLookComponent : public UActorComponent {
 GENERATED_BODY()
public:
 UPaperHeadLookComponent();
 virtual void BeginPlay() override;
 virtual void TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction) override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Head Look") TObjectPtr<USkeletalMesh> PaperMesh;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Head Look") FName SourceComponentName=TEXT("Interaction");
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Head Look") FName HeadBone=TEXT("Head");
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Head Look",meta=(ClampMin="1")) int32 ActiveLoop=3;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Head Look") FVector ForwardAxis=FVector(0,-1,0);
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Head Look",meta=(ClampMin="0",ClampMax="180")) float MaxYaw=80;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Head Look",meta=(ClampMin="0",ClampMax="80")) float MaxPitch=25;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Head Look",meta=(ClampMin="0.1")) float TurnSpeed=2.5;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Head Look",meta=(ClampMin="0")) float TrackingDistance=1200;
 UPROPERTY(BlueprintReadOnly,Category="Head Look") float CurrentYaw=0;
 UPROPERTY(BlueprintReadOnly,Category="Head Look") float CurrentPitch=0;
 UPROPERTY(BlueprintReadOnly,Category="Head Look") TObjectPtr<UPoseableMeshComponent> AnimatedMesh;
private:
 UPROPERTY() TObjectPtr<UMeshComponent> SourceMesh;
 FQuat RestHeadRotation=FQuat::Identity;
 bool OriginalMainPass=true,OriginalDepthPass=true,OriginalShadow=true;
};
