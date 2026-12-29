#include "InteractionMarkers.h"
#include "DiaryInspection.h"
#include "FourthLoopRadio.h"
#include "EngineUtils.h"
#include "Blueprint/GameViewportSubsystem.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/MeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

#include "UObject/UnrealType.h"

bool UJiwuPromptRules::ShouldShowInteractPrompt(AActor* Target)
{
 if (!IsValid(Target) || Target->IsHidden() || !Target->GetActorEnableCollision() ||
     !Target->ActorHasTag(TEXT("ShowInteractPrompt"))) return false;
 if (auto* Box = Target->FindComponentByTag<UPrimitiveComponent>(TEXT("JiwuDiaryPickup")))
 {
  if (!Box->IsQueryCollisionEnabled()) return false;
  for(TActorIterator<ADiaryInspection> It(Target->GetWorld());It;++It)
   if(It->DiaryActor==Target)return !It->ReaderOpen && It->IsWithinInteractionRange();
  return false;
 }

 const UClass* Type = Target->GetClass();
 const FName Name = Type->GetFName();
 auto Flag = [Target, Type](FName Key)
 {
  const auto* Prop = FindFProperty<FBoolProperty>(Type, Key);
  return Prop && Prop->GetPropertyValue_InContainer(Target);
 };
 if (Name == TEXT("BP_Switch_C")) return Flag(TEXT("flag"));
 if (Name == TEXT("Door_C")) return !Flag(TEXT("isOpen")) && !Flag(TEXT("bLocked"));
 if (Name == TEXT("BP_PaperMan_C") || Name == TEXT("BP_Basin_C"))
 {
  const auto* Loop = FindFProperty<FIntProperty>(Type, TEXT("CurrentLoop"));
  return Loop && Loop->GetPropertyValue_InContainer(Target) == 2 &&
         !Target->ActorHasTag(TEXT("ThirdLoopFuneral")) && !Flag(TEXT("bIncenseCompleted"));
 }
 return true;
}

namespace
{
 constexpr double MarkerRange = 150.0; // Unreal centimetres
 constexpr float MarkerSize = 40.f;

 // Inspection and broadcast targets already have their own keyboard prompts.
 bool ShouldShowHand(AActor* Actor)
 {
  if (!IsValid(Actor) || Actor->IsHidden() || !Actor->GetActorEnableCollision()) return false;
  const FName Type = Actor->GetClass()->GetFName();
  if (Type == TEXT("BP_shuzi_C") || Type == TEXT("BP_Radio_C")) return true;
  if (Type == TEXT("BP_Ridio_Loop4_C"))
  {
   for (TActorIterator<AFourthLoopRadio> It(Actor->GetWorld()); It; ++It)
   {
    if (It->RadioActor != Actor || !IsValid(It->LoopManager)) continue;
    const auto* Loop = FindFProperty<FIntProperty>(It->LoopManager->GetClass(), TEXT("CurrentLoop"));
    return Loop && Loop->GetPropertyValue_InContainer(It->LoopManager.Get()) == 4 &&
           It->Broadcast && !It->bConsumed;
   }
   return false;
  }
  return UJiwuPromptRules::ShouldShowInteractPrompt(Actor);
 }

 // Choose by local geometry, so turning a mesh cannot change its priority.
 // The door frame and the leaf can belong to the same actor.
 bool MarkerGeometry(AActor* Actor, FBox& Bounds, FVector& Target)
 {
  UMeshComponent* Anchor = nullptr;
  FVector LocalCenter = FVector::ZeroVector;
  double Largest = -1.;
  // Door_C calls its stationary frame StaticMesh and its moving leaf Interaction.
  const bool FramedDoor = Actor->GetClass()->GetFName() == TEXT("Door_C");
  TInlineComponentArray<UMeshComponent*> Meshes(Actor);
  for (auto* Mesh : Meshes)
  {
   if (!Mesh->IsRegistered() || !Mesh->IsVisible() || Mesh->bHiddenInGame) continue;
   if (FramedDoor && Mesh->GetFName() != TEXT("Interaction")) continue;
   Bounds += Mesh->Bounds.GetBox();
   const auto Local = Mesh->CalcBounds(FTransform::Identity);
   const double Size = (Local.BoxExtent * Mesh->GetComponentScale()).SizeSquared();
   if (Size <= UE_SMALL_NUMBER) continue;
   const bool IsLeaf = Mesh->GetFName() == TEXT("DoorMesh") || FramedDoor;
   if (IsLeaf || Size > Largest)
   {
    Anchor = Mesh;
    LocalCenter = Local.Origin;
    Largest = IsLeaf ? UE_DOUBLE_BIG_NUMBER : Size;
   }
  }
  if (FramedDoor && !Anchor) return false;
  if (!Bounds.IsValid) Bounds = Actor->GetComponentsBoundingBox(false);
  if (!Bounds.IsValid) return false;
  Target = Anchor ? Anchor->GetComponentTransform().TransformPosition(LocalCenter) : Bounds.GetCenter();
  return true;
 }
}

UInteractionMarkers::UInteractionMarkers()
{
 static ConstructorHelpers::FObjectFinder<UTexture2D> Hand(TEXT("/Game/Gameplay/Interaction/T_InteractionHand.T_InteractionHand"));
 Icon = Hand.Object;
}

bool UInteractionMarkers::DoesSupportWorldType(EWorldType::Type Type) const
{
 return Type == EWorldType::Game || Type == EWorldType::PIE;
}

TStatId UInteractionMarkers::GetStatId() const
{
 RETURN_QUICK_DECLARE_CYCLE_STAT(UInteractionMarkers, STATGROUP_Tickables);
}

void UInteractionMarkers::Scan(APawn* Pawn)
{
 Nearby.Reset();
 TArray<FOverlapResult> Hits;
 FCollisionQueryParams Params(SCENE_QUERY_STAT(InteractionMarkers), false, Pawn);
 // Small broad-phase margin for motion between scans. The exact range is checked every frame.
 GetWorld()->OverlapMultiByObjectType(Hits, Pawn->GetActorLocation(), FQuat::Identity,
  FCollisionObjectQueryParams::AllObjects, FCollisionShape::MakeSphere(MarkerRange + 50.f), Params);
 for (const FOverlapResult& Hit : Hits)
 {
  AActor* Actor = Hit.GetActor();
  if (ShouldShowHand(Actor)) Nearby.AddUnique(Actor);
 }
}

void UInteractionMarkers::Tick(float DeltaTime)
{
 auto* World = GetWorld();
 auto* PC = World->GetFirstPlayerController();
 APawn* Pawn = PC ? PC->GetPawn() : nullptr;
 if (!Icon || !Pawn || !PC->IsLocalController() || PC->IsLookInputIgnored() ||
     PC->bShowMouseCursor || UGameplayStatics::IsGamePaused(World))
 {
  if (Layer) Layer->SetVisibility(ESlateVisibility::Collapsed);
  UntilScan = 0.f;
  return;
 }
 auto* Viewport = UGameViewportSubsystem::Get();
 if (!Viewport || !World->GetGameViewport()) return;
 if (!Layer) Layer = NewObject<UCanvasPanel>(PC);
 if (!Viewport->IsWidgetAdded(Layer))
 {
  FGameViewportWidgetSlot Slot;
  Slot.ZOrder = -10;
  if (!Viewport->AddWidget(Layer, Slot)) return;
 }
 Layer->SetVisibility(ESlateVisibility::HitTestInvisible);
 UntilScan -= DeltaTime;
 if (UntilScan <= 0.f)
 {
  Scan(Pawn);
  UntilScan = .08f;
 }

 FVector Eye;
 FRotator Rotation;
 PC->GetPlayerViewPoint(Eye, Rotation);
 FCollisionQueryParams Params(SCENE_QUERY_STAT(InteractionMarkerSight), false, Pawn);
 int32 Used = 0;
 for (const auto& Entry : Nearby)
 {
  AActor* Actor = Entry.Get();
  if (!ShouldShowHand(Actor)) continue;
  FBox Bounds(ForceInit);
  FVector Target;
  if (!MarkerGeometry(Actor, Bounds, Target) ||
      Bounds.ComputeSquaredDistanceToPoint(Pawn->GetActorLocation()) > FMath::Square(MarkerRange)) continue;
  FVector2D Screen;
  if (!UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC, Target, Screen, false)) continue;
  FHitResult Hit;
  if (World->LineTraceSingleByChannel(Hit, Eye, Target, ECC_Visibility, Params) && Hit.GetActor() != Actor) continue;

  UImage* Image = nullptr;
  if (Used == Layer->GetChildrenCount())
  {
   Image = NewObject<UImage>(Layer);
   Image->SetBrushFromTexture(Icon);
   auto* Slot = Layer->AddChildToCanvas(Image);
   Slot->SetAlignment(FVector2D(.5,.5));
   Slot->SetSize(FVector2D(MarkerSize,MarkerSize));
  }
  else Image = CastChecked<UImage>(Layer->GetChildAt(Used));
  Image->SetVisibility(ESlateVisibility::HitTestInvisible);
  CastChecked<UCanvasPanelSlot>(Image->Slot)->SetPosition(Screen);
  ++Used;
 }
 for (int32 Index = Used; Index < Layer->GetChildrenCount(); ++Index)
  Layer->GetChildAt(Index)->SetVisibility(ESlateVisibility::Collapsed);
}

void UInteractionMarkers::Deinitialize()
{
 if (Layer)
  if (auto* Viewport = UGameViewportSubsystem::Get()) Viewport->RemoveWidget(Layer);
 Layer = nullptr;
 Nearby.Reset();
 Super::Deinitialize();
}
