#include "FourthLoopRadio.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UnrealType.h"
#include "InputCoreTypes.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
AFourthLoopRadio::AFourthLoopRadio(){PrimaryActorTick.bCanEverTick=true;}
int32 AFourthLoopRadio::Loop() const {
 if(!IsValid(LoopManager))return -1;
 auto P=FindFProperty<FIntProperty>(LoopManager->GetClass(),TEXT("CurrentLoop"));
 return P?P->GetPropertyValue_InContainer(LoopManager): -1;
}
void AFourthLoopRadio::BeginPlay(){
 Super::BeginPlay();
 if(!RadioActor)return;
 auto Box=NewObject<UBoxComponent>(RadioActor,TEXT("Loop4RadioInteraction"));
 RadioActor->AddInstanceComponent(Box);Box->SetupAttachment(RadioActor->GetRootComponent());
 FBox Bounds=RadioActor->CalculateComponentsBoundingBoxInLocalSpace(true);
 Box->SetRelativeLocation(Bounds.GetCenter());Box->SetBoxExtent(Bounds.GetExtent()+FVector(1));
 Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Box->SetCollisionResponseToAllChannels(ECR_Ignore);
 Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);Box->RegisterComponent();
 auto PC=UGameplayStatics::GetPlayerController(this,0);
 if(!PC)return;
 Caption=CreateWidget<UUserWidget>(PC,UFourthRadioCaption::StaticClass());
 if(!Caption||!Caption->WidgetTree)return;
 auto Root=Caption->WidgetTree->ConstructWidget<UCanvasPanel>();
 Caption->WidgetTree->RootWidget=Root;
 Text=Caption->WidgetTree->ConstructWidget<UTextBlock>();
 Text->SetFont(FCoreStyle::GetDefaultFontStyle("Regular",23));Text->SetJustification(ETextJustify::Center);
 Text->SetColorAndOpacity(FLinearColor(.92,.88,.77,1));Text->SetShadowOffset(FVector2D(1,2));
 Text->SetShadowColorAndOpacity(FLinearColor::Black);Text->SetAutoWrapText(true);
 auto Slot=Root->AddChildToCanvas(Text);Slot->SetAnchors(FAnchors(.15,.82,.85,.97));Slot->SetOffsets(FMargin(0));
 Caption->SetVisibility(ESlateVisibility::HitTestInvisible);Caption->AddToViewport(190);
}
bool AFourthLoopRadio::Looking() const {
 auto PC=UGameplayStatics::GetPlayerController(this,0);
 if(!PC||!PC->GetPawn()||PC->IsLookInputIgnored()||!RadioActor)return false;
 FVector V;FRotator R;PC->GetPlayerViewPoint(V,R);
 FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(PC->GetPawn());Q.AddIgnoredActor(this);
 return GetWorld()->LineTraceSingleByChannel(Hit,V,V+R.Vector()*210,ECC_Visibility,Q)&&Hit.GetActor()==RadioActor;
}
void AFourthLoopRadio::DuckTV(bool Duck){
 if(!Duck){
  for(auto& Pair:TVVolumes)if(auto O=Pair.Key.Get())if(auto P=FindFProperty<FFloatProperty>(O->GetClass(),TEXT("VolumeMultiplier")))P->SetPropertyValue_InContainer(O,Pair.Value);
  TVVolumes.Empty();return;
 }
 TArray<AActor*> Actors;UGameplayStatics::GetAllActorsOfClass(this,AActor::StaticClass(),Actors);
 for(auto A:Actors){TInlineComponentArray<UActorComponent*> Comps(A);
  for(auto C:Comps)if(C->GetClass()->GetName().Contains(TEXT("MediaSound")))
   if(auto P=FindFProperty<FFloatProperty>(C->GetClass(),TEXT("VolumeMultiplier"))){
    TVVolumes.Add(C,P->GetPropertyValue_InContainer(C));P->SetPropertyValue_InContainer(C,TVVolumes[C]*.25f);
   }
 }
}
bool AFourthLoopRadio::StartRadio(){
 if(Loop()!=4||bConsumed||!Broadcast||!RadioActor)return false;
 bConsumed=true;bPlaying=true;bCompleted=false;Elapsed=0;
 FSoundAttenuationSettings Settings;Settings.bAttenuate=true;Settings.bSpatialize=true;Settings.AttenuationShapeExtents=FVector(140);Settings.FalloffDistance=650;
 Audio=UGameplayStatics::SpawnSoundAttached(Broadcast,RadioActor->GetRootComponent(),NAME_None,FVector::ZeroVector,EAttachLocation::KeepRelativeOffset,true,1,1,0,nullptr,nullptr,false);
 if(!Audio){bPlaying=false;return false;}
 Audio->AdjustAttenuation(Settings);DuckTV(true);return true;
}
void AFourthLoopRadio::Stop(){
 if(Audio){Audio->Stop();Audio->DestroyComponent();Audio=nullptr;}
 bPlaying=false;DuckTV(false);if(Text)Text->SetText(FText::GetEmpty());
}
void AFourthLoopRadio::Tick(float Delta){
 Super::Tick(Delta);
 int32 L=Loop();if(L!=PreviousLoop){Stop();if(L==4){bConsumed=false;bCompleted=false;Elapsed=0;}PreviousLoop=L;}
 if(L!=4)return;
 if(bPlaying){
  Elapsed+=Delta;
  FString Line;
  for(int32 I=0;I<SubtitleTimes.Num()&&I<SubtitleLines.Num();++I)if(Elapsed>=SubtitleTimes[I])Line=SubtitleLines[I];
  if(Text)Text->SetText(FText::FromString(Line));
  if(Elapsed>=Broadcast->GetDuration()||(Elapsed>1&&Audio&&!Audio->IsPlaying())){bCompleted=true;Stop();}
 }else if(Text){
  bool Can=Looking()&&!bConsumed;Text->SetText(Can?FText::FromString(TEXT("按 E 开启收音机")):FText::GetEmpty());
  auto PC=UGameplayStatics::GetPlayerController(this,0);if(Can&&PC&&PC->WasInputKeyJustPressed(EKeys::E))StartRadio();
 }
}
void AFourthLoopRadio::EndPlay(const EEndPlayReason::Type Reason){Stop();if(Caption)Caption->RemoveFromParent();Super::EndPlay(Reason);}

