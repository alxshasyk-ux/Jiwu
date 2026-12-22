#include "ThreeLoopPresentation.h"
#include "FourthLoopRadio.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/BoxComponent.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TimelineComponent.h"
#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ChildActorComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MediaPlayer.h"
#include "MediaSoundComponent.h"
#include "MediaTexture.h"
#include "Sound/SoundAttenuation.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UnrealType.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"
namespace {
const FVector GhostFaceCenter(0.0, 19.5, 100.0);
constexpr float BedroomHalfOpenYaw = 25.f;
constexpr float BedroomSlamSeconds = 0.11f;
constexpr float BedroomApproachRadius = 250.f;
bool ReadFlag(AActor* A,const TCHAR* N){auto P=A?FindFProperty<FBoolProperty>(A->GetClass(),N):nullptr;return P&&P->GetPropertyValue_InContainer(A);}
void Flag(AActor* A,const TCHAR* N,bool V){if(A)if(auto P=FindFProperty<FBoolProperty>(A->GetClass(),N))P->SetPropertyValue_InContainer(A,V);}
USceneComponent* FindScene(AActor* A,FName Name){if(!A)return nullptr;TArray<USceneComponent*> Cs;A->GetComponents(Cs);for(auto C:Cs)if(C->GetFName()==Name)return C;return nullptr;}
void HideTree(AActor* A,bool Hide){if(!A)return;A->SetActorHiddenInGame(Hide);TArray<UChildActorComponent*> Cs;A->GetComponents(Cs);for(auto C:Cs)HideTree(C->GetChildActor(),Hide);}
}
AThreeLoopPresentation::AThreeLoopPresentation(){
 static ConstructorHelpers::FObjectFinder<USoundWave> Drop(TEXT("/Game/Gameplay/Broom/S_BroomFall.S_BroomFall"));
 BroomSound = Drop.Object;
 static ConstructorHelpers::FObjectFinder<USoundWave> Kick(TEXT("/Game/Gameplay/Coffin/S_CoffinDoubleKick02.S_CoffinDoubleKick02"));
 CoffinKick = Kick.Object;
 static ConstructorHelpers::FObjectFinder<UStaticMesh> GhostModel(TEXT("/Game/Ghost/Ghost02.Ghost02"));
 WraithMesh = GhostModel.Object;
 static ConstructorHelpers::FObjectFinder<UMaterialInterface> Arms(TEXT("/Game/Ghost/MI_Ghost02_Arms.MI_Ghost02_Arms"));
 WraithArmMaterial = Arms.Object;
 static ConstructorHelpers::FObjectFinder<UMaterialInterface> ScreenMaterial(TEXT("/Game/Gameplay/BedroomTV/M_BedroomTV.M_BedroomTV"));
 TelevisionMaterial = ScreenMaterial.Object;
 static ConstructorHelpers::FObjectFinder<USoundWave> DoorImpact(TEXT("/Game/Gameplay/Doors/Audio/S_BedroomDoor_Slam.S_BedroomDoor_Slam"));
 BedroomSlamSound = DoorImpact.Object;
 static ConstructorHelpers::FObjectFinder<USoundWave> Knock(TEXT("/Game/Gameplay/Doors/Audio/S_BedroomDoor_Knock.S_BedroomDoor_Knock"));
 BedroomKnockSound = Knock.Object;
 static ConstructorHelpers::FObjectFinder<USoundWave> HeadRattle(TEXT("/Game/Gameplay/PaperFigures/Audio/S_PaperHead_Rattle.S_PaperHead_Rattle"));
 HeadTurnSound = HeadRattle.Object;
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
 // Recover the level reference after team map merges replace actor instances.
 if (!IsValid(BedroomDoor))
 {
  double Best = UE_DOUBLE_BIG_NUMBER;
  const FVector Anchor = BedroomPassTrigger->GetComponentLocation();
  for (TActorIterator<AActor> It(GetWorld()); It; ++It)
  {
   if (It->GetClass()->GetFName()!=TEXT("BP_DoorBase_C")) continue;
   const double Distance = FVector::DistSquared(It->GetActorLocation(),Anchor);
   if (Distance<Best) { Best=Distance; BedroomDoor=*It; }
  }
 }

 if (HeadPivot && HeadTurnSound)
 {
  HeadTurnAudio = NewObject<UAudioComponent>(this, TEXT("PaperHeadTurnAudio"));
  HeadTurnAudio->bAutoActivate = false;
  HeadTurnAudio->bAutoDestroy = false;
  HeadTurnAudio->SetupAttachment(HeadPivot);
  HeadTurnAudio->SetSound(HeadTurnSound);
  FSoundAttenuationSettings Attenuation;
  Attenuation.bAttenuate = true;
  Attenuation.bSpatialize = true;
  Attenuation.AttenuationShapeExtents = FVector(150.f);
  Attenuation.FalloffDistance = 1050.f;
  HeadTurnAudio->AdjustAttenuation(Attenuation);
  HeadTurnAudio->RegisterComponent();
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
 ResetDemoEnding();
 if (HeadTurnAudio) HeadTurnAudio->Stop();
 StopTelevision();
 bTelevisionTriggered = false;
 Television.Reset();
 RoomRadio.Reset();
 bTelevisionDucked = false;
 ReleaseHallScare();
 if (Loop == 4)
 {
  for (TActorIterator<AActor> It(GetWorld()); It; ++It)
  {
   if (auto* Radio = Cast<AFourthLoopRadio>(*It); Radio && Radio->LoopManager == LoopManager)
    RoomRadio = Radio;
   if (It->GetClass()->GetFName() == TEXT("BP_TestHallLightTrigger_C")) HallEncounter = *It;
   if (It->ActorHasTag(TEXT("TestHallLight1"))) HallEntranceLight = *It;
   if (auto* Actor = Cast<AStaticMeshActor>(*It))
   {
    auto* Mesh = Actor->GetStaticMeshComponent();
    if (Mesh->GetStaticMesh() && Mesh->GetStaticMesh()->GetFName() == TEXT("SM_TV_3"))
     Television = Mesh;
   }
  }
 }
 BedroomCrackTriggered=false;HeadYaw=HeadPitch=0;
 if(Body)Body->SetRelativeTransform(BodyRest);
 if(HeadPivot)HeadPivot->SetRelativeRotation(FRotator::ZeroRotator);
 for(auto A:FuneralActors)if(A){HideTree(A,Loop!=3);A->SetActorEnableCollision(Loop==3&&OriginalCollision.FindRef(A));}
 if(CrackTimeline)CrackTimeline->Stop();
 SlamProgress = 0.f;
 FourthBedroomSlam = FourthBedroomSlamDone = false;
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
 if (Wraith)
 {
  Wraith->DestroyComponent();
  WraithFlash->DestroyComponent();
  if (OriginalWraith.IsValid()) OriginalWraith->SetVisibility(true);
  OriginalWraith.Reset();
  Wraith = nullptr;
  WraithPose = nullptr;
  WraithFlash = nullptr;
  ImpactTime = -1.0;
 }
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
 ResetDemoEnding();
 StopTelevision();
 ReleaseHallScare();
 if (HeadTurnAudio) HeadTurnAudio->Stop();
 Super::EndPlay(Reason);
}

void AThreeLoopPresentation::UpdateTelevision()
{
 if (bTelevisionTriggered || !Television.IsValid() || !BedroomLeaf || !TelevisionMaterial ||
     !ReadFlag(BedroomDoor, TEXT("bFourthLoopAutoOpenConsumed")) || !ReadFlag(BedroomDoor, TEXT("IsOpen")))
  return;

 const float Angle = FMath::FindDeltaAngleDegrees(BedroomClosedRotation.Yaw, BedroomLeaf->GetRelativeRotation().Yaw);
 if (FMath::Abs(Angle) < 89.f) return;

 bTelevisionTriggered = true;
 auto* Mesh = Television.Get();
 // The curved CRT glass is slot 1. Its atlas coordinates are remapped in M_BedroomTV.
 OriginalScreen = Mesh->GetMaterial(1);
 TelevisionPlayer = NewObject<UMediaPlayer>(this);
 TelevisionPlayer->PlayOnOpen = true;
 TelevisionPlayer->SetLooping(false);
 TelevisionPlayer->OnEndReached.AddDynamic(this, &AThreeLoopPresentation::PlayTelevisionStatic);
 TelevisionTexture = NewObject<UMediaTexture>(this);
 TelevisionTexture->NewStyleOutput = true;
 TelevisionTexture->AutoClear = false;
 TelevisionTexture->SetMediaPlayer(TelevisionPlayer);
 TelevisionTexture->UpdateResource();
 auto* Display = UMaterialInstanceDynamic::Create(TelevisionMaterial, this);
 Display->SetTextureParameterValue(TEXT("Screen"), TelevisionTexture);
 Mesh->SetMaterial(1, Display);

 TelevisionAudio = NewObject<UMediaSoundComponent>(this);
 TelevisionAudio->SetupAttachment(Mesh);
 TelevisionAudio->bOverrideAttenuation = true;
 TelevisionAudio->AttenuationOverrides.AttenuationShapeExtents.X = 200.f;
 TelevisionAudio->AttenuationOverrides.FalloffDistance = 900.f;
 TelevisionAudio->SetMediaPlayer(TelevisionPlayer);
 TelevisionAudio->RegisterComponent();
 TelevisionAudio->Start();
 const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Movies/BedroomTV.mp4"));
 if (!TelevisionPlayer->OpenFile(File)) StopTelevision();
}

void AThreeLoopPresentation::PlayTelevisionStatic()
{
 if (!TelevisionPlayer) return;
 TelevisionPlayer->OnEndReached.RemoveDynamic(this, &AThreeLoopPresentation::PlayTelevisionStatic);
 TelevisionPlayer->SetLooping(true);
 const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Movies/BedroomTVStatic.mp4"));
 if (!TelevisionPlayer->OpenFile(File)) StopTelevision();
}

void AThreeLoopPresentation::StopTelevision()
{
 if (!TelevisionPlayer) return;
 TelevisionPlayer->OnEndReached.RemoveDynamic(this, &AThreeLoopPresentation::PlayTelevisionStatic);
 if (Television.IsValid()) Television->SetMaterial(1, OriginalScreen);
 TelevisionAudio->DestroyComponent();
 TelevisionTexture->SetMediaPlayer(nullptr);
 TelevisionPlayer->Close();
 TelevisionPlayer = nullptr;
 TelevisionTexture = nullptr;
 TelevisionAudio = nullptr;
 OriginalScreen = nullptr;
}

void AThreeLoopPresentation::UpdateWraith(AActor* Encounter)
{
 auto* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
 if (!Camera || !WraithMesh) return;
 if (!Wraith)
 {
  auto* Property = FindFProperty<FObjectPropertyBase>(Encounter->GetClass(), TEXT("EncounterGhost"));
  auto* Ghost = Property ? Cast<AStaticMeshActor>(Property->GetObjectPropertyValue_InContainer(Encounter)) : nullptr;
  if (!Ghost) return;
  // The existing encounter supplies the flight path, camera shake and audio cues.
  OriginalWraith = Ghost->GetStaticMeshComponent();
  WraithStart = Ghost->GetActorLocation();
  OriginalWraith->SetVisibility(false);
  Wraith = NewObject<UStaticMeshComponent>(this);
  Wraith->SetStaticMesh(WraithMesh);
  Wraith->SetForcedLodModel(1);
  if (WraithArmMaterial)
   WraithPose = Wraith->CreateDynamicMaterialInstance(0, WraithArmMaterial);
  Wraith->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Wraith->SetCastShadow(false);
  Wraith->SetVisibility(false);
  Wraith->RegisterComponent();
  Wraith->PrestreamTextures(15.f, true);
  WraithFlash = NewObject<UPointLightComponent>(this);
  WraithFlash->SetCastShadows(false);
  WraithFlash->SetLightColor(FLinearColor(1.f, 0.44f, 0.16f));
  WraithFlash->SetAttenuationRadius(95.f);
  WraithFlash->SetVisibility(false);
  WraithFlash->RegisterComponent();
 }

 auto* Ghost = OriginalWraith.IsValid() ? OriginalWraith->GetOwner() : nullptr;
 const double Now = GetWorld()->GetTimeSeconds();
 if (!Ghost || Ghost->IsHidden() || (ImpactTime >= 0 && Now - ImpactTime >= 0.06))
 {
  WraithFlash->SetVisibility(false);
  Wraith->SetVisibility(false);
  return;
 }
 const FVector Eye = Camera->GetCameraLocation();
 const FQuat View = Camera->GetCameraRotation().Quaternion();
 const bool bImpact = Ghost->GetAttachParentActor() != nullptr;
 if (bImpact && ImpactTime < 0) ImpactTime = Now;
 const double Travel = FMath::Max(1.0, FVector::Dist(WraithStart, Eye));
 const double Alpha = bImpact ? 1.0 : FMath::Clamp(FVector::Dist(WraithStart, Ghost->GetActorLocation()) / Travel, 0.0, 0.98);
 const double Lunge = FMath::Square(Alpha);
 if (Alpha > 0.02 && Wraith->GetMaterial(0) != WraithMesh->GetMaterial(0))
  Wraith->SetMaterial(0, WraithMesh->GetMaterial(0));
 const FQuat Facing = FRotator(0, (Eye - WraithStart).Rotation().Yaw - 90, -2).Quaternion();
 // Lift the bowed head around the center of the face.
 const FQuat CloseRotation = View * FRotator(0, 0, -7).Quaternion() * FRotator(0, 90, -32).Quaternion();
 const FVector& Face = GhostFaceCenter;
 if (WraithPose)
  WraithPose->SetScalarParameterValue(TEXT("ArmSeconds"), FMath::Clamp(Now - ScareLookStartedAt - 2.0, 0.0, 2.6));
 const FVector StartFace = WraithStart + Facing.RotateVector(Face * 1.6);
 const FVector Target = Eye + View.GetForwardVector() * 34.0 + View.GetUpVector() * 10.0;
 const FQuat Rotation = FQuat::Slerp(Facing, CloseRotation, Lunge);
 const double Scale = 1.6 + 0.65 * Lunge;
 // Drift to one side, then snap back onto the camera axis at impact.
 const double Rush = Alpha * (0.75 + 0.25 * Alpha);
 const double SideOffset = 7.0 * FMath::Sin(UE_DOUBLE_PI * Rush);
 const FVector Center = FMath::Lerp(StartFace, Target, Rush) + View.GetRightVector() * SideOffset;
 Wraith->SetWorldTransform(FTransform(Rotation, Center - Rotation.RotateVector(Face * Scale), FVector(Scale)));
 const double RevealTime = Now - ScareLookStartedAt - 2.0;
 const bool Blink = !bImpact && Alpha < 0.02 &&
  ((RevealTime >= 1.47 && RevealTime < 1.64) ||
   (RevealTime >= 2.18 && RevealTime < 2.35));
 Wraith->SetVisibility(!Blink);
 WraithFlash->SetWorldLocation(Center + Rotation.RotateVector(FVector(-14, 22, 6 - 15 * Lunge)));
 WraithFlash->SetIntensity(22.f + 30.f * Lunge);
 WraithFlash->SetVisibility(!Blink);
}

void AThreeLoopPresentation::UpdateHallScare()
{
 // The encounter hides 4.1 on overlap and marks completion when the final fade clears.
 auto* Encounter = HallEncounter.Get();
 if (Encounter && HallEntranceLight.IsValid() && HallEntranceLight->IsHidden() &&
     ReadFlag(Encounter, TEXT("FourthLoopInitialized")))
 {
  // Hiding the horse leaves its looping Sequencer audio running.
  for (TActorIterator<ALevelSequenceActor> It(GetWorld()); It; ++It)
  {
   if (!It->ActorHasTag(TEXT("FourthLoopRockSequence"))) continue;
   if (auto* Player = It->GetSequencePlayer(); Player && Player->IsPlaying())
    Player->Stop();
  }
 }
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
  ScareLookStartedAt = GetWorld()->GetTimeSeconds();
  ScareLookStart = Controller->GetControlRotation().Quaternion();
  ScareLookTarget = ScareLookStart;
  auto* Property = FindFProperty<FObjectPropertyBase>(Encounter->GetClass(), TEXT("EncounterGhost"));
  auto* Ghost = Property ? Cast<AActor>(Property->GetObjectPropertyValue_InContainer(Encounter)) : nullptr;
  if (Ghost)
  {
   FVector Eye;
   FRotator View;
   Pawn->GetActorEyesViewPoint(Eye, View);
   const FVector Face = Ghost->GetActorLocation() + FVector(0, 0, GhostFaceCenter.Z * 1.6);
   const FQuat LookAt = (Face - Eye).Rotation().Quaternion();
   FRotator Framing = LookAt.Rotator();
   Framing.Pitch -= 5.f;
   ScareLookTarget = Framing.Quaternion();
  }
 }
 const double LookProgress = FMath::Clamp((GetWorld()->GetTimeSeconds() - ScareLookStartedAt) / 0.8, 0.0, 1.0);
 if (LookProgress < 1.0)
 {
  const double SmoothProgress = LookProgress * LookProgress * LookProgress *
   (LookProgress * (6.0 * LookProgress - 15.0) + 10.0);
  Controller->SetControlRotation(FQuat::Slerp(ScareLookStart, ScareLookTarget, SmoothProgress).Rotator());
 }
 else Controller->SetControlRotation(ScareLookTarget.Rotator());
 if (auto* Light = ScareFillLight.Get()) Light->SetVisibility(false);
 UpdateWraith(Encounter);
}

void AThreeLoopPresentation::UpdateCoffinKick(int32 Loop, float Dt)
{
 if (Loop != 3 || KickTime >= 1.12f)
 {
  if (CoffinLid.IsValid() && KickTime >= 0.f)
  {
   CoffinLid->SetWorldTransform(LidRest);
   CoffinLid->SetMobility(LidMobility);
  }
  CoffinLid.Reset();
  KickTime = Loop == 3 ? 1.12f : -1.f;
  return;
 }
 if (!CoffinLid.IsValid())
 {
  for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
  {
   auto* Mesh = It->GetStaticMeshComponent();
   if (It->ActorHasTag(TEXT("ThirdLoopFuneral")) && Mesh && Mesh->GetStaticMesh() &&
       Mesh->GetStaticMesh()->GetFName()==TEXT("SM_Coffin_B"))
   {
    CoffinLid = Mesh;
    break;
   }
  }
 }
 auto* Lid = CoffinLid.Get();
 if (!Lid) return;
 if (KickTime < 0.f)
 {
  auto* Player = UGameplayStatics::GetPlayerPawn(this,0);
  if (!Player || Lid->GetOwner()->IsHidden() || !Lid->IsVisible() ||
      Lid->Bounds.GetBox().ComputeSquaredDistanceToPoint(Player->GetActorLocation()) > 180.*180.) return;
  LidRest = Lid->GetComponentTransform();
  LidMobility = Lid->Mobility;
  Lid->SetMobility(EComponentMobility::Movable);
  KickTime = 0.f;
  if (CoffinKick) UGameplayStatics::PlaySoundAtLocation(this,CoffinKick,LidRest.GetLocation(),6.f);
 }
 else KickTime += Dt;
 // The recording has 160 ms of lead-in and a second impact 200 ms later.
 const bool Second = KickTime >= .36f;
 const float T = KickTime - (Second ? .36f : .16f);
 if (T < 0.f) return;
 const float Strength = (Second ? 1.25f : 1.f)*FMath::Exp(-11.f*T);
 const float Lift = Strength*FMath::Abs(FMath::Sin(32.f*T));
 const float Rattle = Strength*FMath::Sin(74.f*T);
 const FQuat Rock(FVector::RightVector, (Second ? -.028f : .028f)*Lift);
 Lid->SetWorldLocationAndRotation(LidRest.GetLocation()+LidRest.TransformVectorNoScale(FVector(1.4f*Rattle,0,5.8f*Lift)),LidRest.GetRotation()*Rock);
}

void AThreeLoopPresentation::UpdateBroom(int32 Loop, float Dt)
{
 if (Loop != 2)
 {
  if (Broom.IsValid() && BroomTime >= 0.f)
  {
   Broom->SetWorldTransform(BroomRest);
   Broom->SetCollisionEnabled(BroomCollision);
   Broom->SetMobility(BroomMobility);
  }
  Broom.Reset();
  BroomTime = -1.f;
  return;
 }
 if (!Broom.IsValid())
 {
  for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
  {
   auto* C = It->GetStaticMeshComponent();
   if (C && C->GetStaticMesh() && C->GetStaticMesh()->GetFName()==TEXT("SM_Cleaning_Kit_NN_01b"))
   {
    Broom = C;
    BroomRest = C->GetComponentTransform();
    BroomCollision = C->GetCollisionEnabled();
    BroomMobility = C->Mobility;
    break;
   }
  }
 }
 if (!Broom.IsValid() || BroomTime >= 1.46f) return;
 if (BroomTime < 0.f)
 {
  auto* Player = UGameplayStatics::GetPlayerPawn(this,0);
  if (!Player) return;
  const FVector Delta = Player->GetActorLocation()-BroomRest.GetLocation();
  if (FMath::Abs(Delta.Z)>155 || Delta.Size2D()>700) return;
  Broom->SetMobility(EComponentMobility::Movable);
  Broom->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  BroomTime = 0.f;
 }
 const float Previous = BroomTime;
 BroomTime += Dt;
 // The two impacts in the recording occur at 0.03 and 0.59 seconds.
 if (Previous < .69f && BroomTime >= .69f && BroomSound)
  UGameplayStatics::PlaySoundAtLocation(this,BroomSound,BroomRest.GetLocation()+FVector(-80,-96,4),2.f,1.f,BroomTime-.69f);
 const float T = FMath::Min(BroomTime/.72f,1.f);
 float Angle = 108.75f*(.15f*T+.85f*T*T);
 const float Bounce = (BroomTime-.72f)/.56f;
 if (Bounce>0 && Bounce<1) Angle -= 12.f*4.f*Bounce*(1.f-Bounce);
 const float Settle = (BroomTime-1.28f)/.18f;
 if (Settle>0 && Settle<1) Angle -= 1.6f*4.f*Settle*(1.f-Settle);
 // Pivot on the outside bristles. Keep their lowest point on the tile.
 const FVector Edge = BroomRest.TransformVector(FVector(-30.2,25.4,.7));
 const FQuat Tilt(BroomRest.GetRotation().RotateVector(FVector(-.64,-.768375,0)).GetSafeNormal(),FMath::DegreesToRadians(Angle));
 FVector Offset = Edge-Tilt.RotateVector(Edge);
 Offset.Z = FMath::Max(0.,-Tilt.RotateVector(Edge).Z);
 Broom->SetWorldLocationAndRotation(BroomRest.GetLocation()+Offset,Tilt*BroomRest.GetRotation());
}

void AThreeLoopPresentation::Tick(float Dt){
 Super::Tick(Dt);
 auto P=LoopManager?FindFProperty<FIntProperty>(LoopManager->GetClass(),TEXT("CurrentLoop")):nullptr;
 if(!P)return;const int32 Loop=P->GetPropertyValue_InContainer(LoopManager);
 if (Loop==2 || LastLoop==2) UpdateBroom(Loop,Dt);
 if(Loop!=LastLoop){
  if (LastLoop == 3 && BedroomLeaf) BedroomLeaf->SetRelativeRotation(BedroomClosedRotation);
  LastLoop=Loop;ApplyRound(Loop);
 }
 if (Loop==3 || KickTime>=0.f || CoffinLid.IsValid()) UpdateCoffinKick(Loop,Dt);
 if (Loop == 4)
 {
  if (DemoPlayer) return;
  if (DemoEndingAt >= 0.0 && GetWorld()->GetTimeSeconds() >= DemoEndingAt)
  {
   BeginDemoEnding();
   return;
  }
  UpdateHallScare();
  UpdateTelevision();
  // News and static share one sound component. Only retarget its fader on a radio state change.
  const bool bRadioPlaying = RoomRadio.IsValid() && RoomRadio->bPlaying;
  if (TelevisionAudio && bRadioPlaying != bTelevisionDucked)
  {
   bTelevisionDucked = bRadioPlaying;
   TelevisionAudio->AdjustVolume(bRadioPlaying ? 0.25f : 0.65f, bRadioPlaying ? TVVolumeDuringRadio : 1.f);
  }
  if (BedroomDoor && BedroomLeaf && !FourthBedroomSlamDone)
  {
   Flag(BedroomDoor,TEXT("bAutoCloseWhenUnseen"),false);
   auto* Pawn = UGameplayStatics::GetPlayerPawn(this,0);
   if (!FourthBedroomSlam && Pawn && ReadFlag(BedroomDoor,TEXT("IsOpen")) &&
       FMath::Abs(FMath::FindDeltaAngleDegrees(BedroomClosedRotation.Yaw,BedroomLeaf->GetRelativeRotation().Yaw)) >= 80.f)
   {
    const FVector Local = BedroomDoor->GetActorTransform().InverseTransformPosition(Pawn->GetActorLocation());
    if (Local.Y < -110.f && Local.Y > -650.f && FMath::Abs(Local.X)<260.f && FMath::Abs(Local.Z)<180.f)
    {
     FourthBedroomSlam = true;
     DemoEndingAt = GetWorld()->GetTimeSeconds() + 60.0;
     UE_LOG(LogTemp, Display, TEXT("[Jiwu401] Room entered at %.3f, closing at %.3f"), GetWorld()->GetTimeSeconds(), DemoEndingAt);
     FourthBedroomOpenRotation = BedroomLeaf->GetRelativeRotation();
     SlamProgress = 0.f;
     TArray<UTimelineComponent*> Timelines;
     BedroomDoor->GetComponents(Timelines);
     for (auto* Timeline : Timelines) Timeline->Stop();
    }
   }
   if (FourthBedroomSlam)
   {
    SlamProgress = FMath::Min(1.f,SlamProgress + Dt / BedroomSlamSeconds);
    BedroomLeaf->SetRelativeRotation(FMath::Lerp(FourthBedroomOpenRotation,BedroomClosedRotation,FMath::Square(SlamProgress)));
    if (SlamProgress >= 1.f)
    {
     FourthBedroomSlamDone = true;
     Flag(BedroomDoor,TEXT("IsOpen"),false);
     if (BedroomSlamSound)
      UGameplayStatics::PlaySoundAtLocation(this,BedroomSlamSound,BedroomLeaf->GetComponentLocation(),3.5f);
    }
   }
  }
 }
 const bool PaperVisible=Loop==2||Loop==3;
 HideTree(PaperMan,!PaperVisible);if(PaperMan)PaperMan->SetActorEnableCollision(PaperVisible);
 if(Body){Body->SetVisibility(PaperVisible,false);Body->SetRelativeTransform(BodyRest);}
 if(Head)Head->SetVisibility(PaperVisible,false);
 // Preserve the existing take-incense interaction: after taking it, hands empty.
 const bool Incense=Loop==2&&!ReadFlag(Basin,TEXT("Having_Incense"))&&!ReadFlag(Basin,TEXT("bIncenseCompleted"));
 for(auto Name:{TEXT("StaticMesh1"),TEXT("StaticMesh2")})if(auto C=FindScene(PaperMan,Name))C->SetVisibility(Incense,false);
 if(auto C=FindScene(PaperMan,TEXT("StaticMesh")))C->SetVisibility(false,false);
 bool bHeadTurning = false;
 if(HeadPivot&&Body){
  const float PreviousYaw = HeadYaw, PreviousPitch = HeadPitch;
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
  // Measure actual angular speed: a held gaze must be silent. A small
  // threshold suppresses the asymptotic interpolation tail and camera jitter.
  const float AngularStep = FMath::Sqrt(FMath::Square(HeadYaw - PreviousYaw) + FMath::Square(HeadPitch - PreviousPitch));
  bHeadTurning = Loop == 3 && Dt > SMALL_NUMBER && AngularStep / Dt > 0.5f;
 }
 if (HeadTurnAudio)
 {
  if (bHeadTurning && !HeadTurnAudio->IsPlaying()) HeadTurnAudio->Play();
  else if (!bHeadTurning && HeadTurnAudio->IsPlaying()) HeadTurnAudio->Stop();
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
