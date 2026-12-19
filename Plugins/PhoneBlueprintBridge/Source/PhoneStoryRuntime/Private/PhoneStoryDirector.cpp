#include "PhoneStoryDirector.h"
#include "PromptLayoutSubsystem.h"
#include "Engine/GameInstance.h"
#include "TimerManager.h"
#include "PhoneMirrorInput.h"
#include "Engine/GameViewportClient.h"
#include "JiwuKeyUI.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

#include "Modules/ModuleManager.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/BoxComponent.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ScrollBox.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformMisc.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
IMPLEMENT_MODULE(FDefaultModuleImpl, PhoneStoryRuntime)

namespace PhoneStory {
template<typename T> T* Property(UObject* Object,const TCHAR* Name) {
 if(!Object)return nullptr;
 if(FProperty* P=Object->GetClass()->FindPropertyByName(Name))return P->ContainerPtrToValuePtr<T>(Object);
 return nullptr;
}
TArray<FString>& Strings(UObject* O,const TCHAR* N) {
 static TArray<FString> Empty;
 if(TArray<FString>* V=Property<TArray<FString>>(O,N))return *V;
 Empty.Reset();return Empty;
}
int32 Integer(UObject* O,const TCHAR* N) {auto P=Property<int32>(O,N);return P?*P:0;}
bool Bool(UObject* O,const TCHAR* N) {
 if(O)if(FBoolProperty* P=FindFProperty<FBoolProperty>(O->GetClass(),N))return P->GetPropertyValue_InContainer(O);
 return false;
}
void SetBool(UObject* O,const TCHAR* N,bool V) {if(O)if(auto P=FindFProperty<FBoolProperty>(O->GetClass(),N))P->SetPropertyValue_InContainer(O,V);}
void SetInt(UObject* O,const TCHAR* N,int32 V) {if(auto P=Property<int32>(O,N))*P=V;}
void SetString(UObject* O,const TCHAR* N,const FString& V) {if(auto P=Property<FString>(O,N))*P=V;}
void Call(UObject* O,const TCHAR* N,const TMap<FName,FString>& Args={}) {
 if(!IsValid(O))return;
 UFunction* F=O->FindFunction(N);if(!F)return;
 FStructOnScope Memory(F);
 for(auto& A:Args) if(FStrProperty* P=FindFProperty<FStrProperty>(F,A.Key))P->SetPropertyValue_InContainer(Memory.GetStructMemory(),A.Value);
 O->ProcessEvent(F,Memory.GetStructMemory());
}
UWidget* Widget(UUserWidget* W,const TCHAR* Name) {return W&&W->WidgetTree?W->WidgetTree->FindWidget(Name):nullptr;}
FString SelectedSender(UObject* Screen) {
 auto& Senders=Strings(Screen,TEXT("ConversationSenders"));int32 Index=Integer(Screen,TEXT("Selected"));
 return Senders.IsValidIndex(Index)?Senders[Index]:FString();
}
bool HasID(UObject* Screen,const FString& ID) {
 for(const FString& S:Strings(Screen,TEXT("InboxIDs")))if(S.TrimStartAndEnd()==ID)return true;
 return false;
}
}
using namespace PhoneStory;

TSharedRef<SWidget> UPhoneStoryHint::RebuildWidget() {
 if(!WidgetTree)WidgetTree=NewObject<UWidgetTree>(this,TEXT("WidgetTree"));
 auto Canvas=WidgetTree->ConstructWidget<UCanvasPanel>();WidgetTree->RootWidget=Canvas;
 auto Border=WidgetTree->ConstructWidget<UBorder>();Border->SetBrushColor(FLinearColor::Transparent);Border->SetPadding(FMargin(20,12));
 auto CanvasSlot=Canvas->AddChildToCanvas(Border);CanvasSlot->SetAnchors(FAnchors(.5f,.82f));CanvasSlot->SetAlignment(FVector2D(.5f,.5f));CanvasSlot->SetAutoSize(true);
 auto* Pickup=WidgetTree->ConstructWidget<UHorizontalBox>();
 Border->SetContent(Pickup);
 JiwuKeyUI::Add(WidgetTree,Pickup,TEXT("E"),true,22);
 Label=JiwuKeyUI::Add(WidgetTree,Pickup,TEXT("拾取手机"),false,22);
 auto* Inbox=WidgetTree->ConstructWidget<UHorizontalBox>();
 PhoneLabel=Inbox;
 JiwuKeyUI::Add(WidgetTree,Inbox,TEXT("F"),true,24);
 JiwuKeyUI::Add(WidgetTree,Inbox,TEXT("查看手机"),false,24);
 auto PhoneSlot=Canvas->AddChildToCanvas(PhoneLabel);
 PhoneSlot->SetAnchors(FAnchors(1.f,1.f));
 PhoneSlot->SetAlignment(FVector2D(1.f,1.f));
 PhoneSlot->SetAutoSize(true);
 PhoneSlot->SetPosition(FVector2D(-72.f,-48.f));
 PhoneLabel->SetVisibility(ESlateVisibility::Collapsed);
 NewMessageLabel=WidgetTree->ConstructWidget<UTextBlock>();
 NewMessageLabel->SetText(FText::FromString(TEXT("收到新消息")));
 NewMessageLabel->SetFont(JiwuKeyUI::Regular(23));
 NewMessageLabel->SetColorAndOpacity(FSlateColor(FLinearColor::White));
 NewMessageLabel->SetVisibility(ESlateVisibility::Collapsed);
 auto* NoticeSlot=Canvas->AddChildToCanvas(NewMessageLabel);
 // Share the radio subtitle's vertical anchor to preserve separation at any height.
 NoticeSlot->SetAnchors(FAnchors(.5f,.9f));
 NoticeSlot->SetAlignment(FVector2D(.5f,1.f));
 NoticeSlot->SetAutoSize(true);
 NoticeSlot->SetPosition(FVector2D(0.f,-56.f));
 SetVisibility(ESlateVisibility::HitTestInvisible);
 return Super::RebuildWidget();
}
void UPhoneStoryHint::SetMessage(const FString& Message) {
 SetPhoneAvailable(false);
 if(Label){Label->GetParent()->SetVisibility(Message.IsEmpty()?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible);Label->SetText(FText::FromString(Message));}
 const bool NoticeVisible=NewMessageLabel && NewMessageLabel->GetVisibility()!=ESlateVisibility::Collapsed;
 SetVisibility(Message.IsEmpty()&&!NoticeVisible?ESlateVisibility::Collapsed:ESlateVisibility::HitTestInvisible);
}
void UPhoneStoryHint::SetPhoneAvailable(bool Available) {
 PhoneAvailable=Available;
 if(!Available) {
  if(PhoneLabel)PhoneLabel->SetVisibility(ESlateVisibility::Collapsed);
  return;
 }
 if(Label)Label->GetParent()->SetVisibility(ESlateVisibility::Collapsed);
 SetVisibility(ESlateVisibility::HitTestInvisible);
}
void UPhoneStoryHint::NativeTick(const FGeometry& Geometry,float Delta) {
 Super::NativeTick(Geometry,Delta);
 if(!PhoneLabel||!PhoneAvailable)return;
 auto* PC=GetOwningPlayer();
 auto* Instance=GetGameInstance();
 auto* Layout=Instance?Instance->GetSubsystem<UPromptLayoutSubsystem>():nullptr;
 const bool Playing=PC && PC->GetPawn() && !PC->bShowMouseCursor && !PC->IsLookInputIgnored()
  && !UGameplayStatics::IsGamePaused(this) && !(Layout && Layout->HasOpenItemScreen());
 PhoneLabel->SetVisibility(Playing?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
}
void UPhoneStoryHint::ShowNewMessage() {
 if(NewMessageLabel && GetWorld()) {
  NewMessageLabel->SetVisibility(ESlateVisibility::HitTestInvisible);
  GetWorld()->GetTimerManager().SetTimer(NewMessageTimer,this,&UPhoneStoryHint::HideNewMessage,1.f,false);
 }
 SetVisibility(ESlateVisibility::HitTestInvisible);
}
void UPhoneStoryHint::HideNewMessage() {
 if(NewMessageLabel)NewMessageLabel->SetVisibility(ESlateVisibility::Collapsed);
 if(!PhoneAvailable && Label && Label->GetText().IsEmpty())
  SetVisibility(ESlateVisibility::Collapsed);
}

TSharedRef<SWidget> UPhoneConversationPanel::RebuildWidget() {
 if(!WidgetTree)WidgetTree=NewObject<UWidgetTree>(this,TEXT("WidgetTree"));
 Messages=WidgetTree->ConstructWidget<UVerticalBox>();WidgetTree->RootWidget=Messages;
 CacheKey.Reset();Entries.Reset();EntryIDs.Reset();
 SetVisibility(ESlateVisibility::SelfHitTestInvisible);
 return Super::RebuildWidget();
}
void UPhoneConversationPanel::Rebuild(const FString& Sender) {
 Messages->ClearChildren();Entries.Reset();EntryIDs.Reset();
 auto& Senders=Strings(PhoneScreen,TEXT("InboxSenders"));auto& Bodies=Strings(PhoneScreen,TEXT("InboxBodies"));auto& IDs=Strings(PhoneScreen,TEXT("InboxIDs"));
 auto Original=Cast<UTextBlock>(Widget(PhoneScreen,TEXT("BodyText")));
 for(int32 I=0;I<Senders.Num();++I)if(Senders[I]==Sender&&Bodies.IsValidIndex(I)&&IDs.IsValidIndex(I)) {
  auto Border=WidgetTree->ConstructWidget<UBorder>();Border->SetBrushColor(FLinearColor(.22f,.27f,.17f,.16f));Border->SetPadding(FMargin(7,6));
  auto Text=WidgetTree->ConstructWidget<UTextBlock>();Text->SetAutoWrapText(true);Text->SetText(FText::FromString(Bodies[I]));
  if(Original){Text->SetFont(Original->GetFont());Text->SetColorAndOpacity(Original->GetColorAndOpacity());}
  Border->SetContent(Text);auto MessageSlot=Messages->AddChildToVerticalBox(Border);MessageSlot->SetPadding(FMargin(0,0,0,10));MessageSlot->SetHorizontalAlignment(HAlign_Fill);
  Entries.Add(Border);EntryIDs.Add(IDs[I]);
 }
}
void UPhoneConversationPanel::NativeTick(const FGeometry& Geometry,float Delta) {
 Super::NativeTick(Geometry,Delta);UpdateConversation();
}
void UPhoneConversationPanel::UpdateConversation() {
 if(!PhoneScreen)return;
 if(!Messages){auto Slate=TakeWidget();}
 auto Reader=Cast<UScrollBox>(Widget(PhoneScreen,TEXT("ReaderScroll")));auto Body=Widget(PhoneScreen,TEXT("BodyText"));
 if(Integer(PhoneScreen,TEXT("Page"))!=3) {SetVisibility(ESlateVisibility::Collapsed);return;}
 SetVisibility(ESlateVisibility::SelfHitTestInvisible);if(Body)Body->SetVisibility(ESlateVisibility::Collapsed);
 const FString Sender=SelectedSender(PhoneScreen);
 const FString Key=Sender+TEXT("|")+FString::Join(Strings(PhoneScreen,TEXT("InboxIDs")),TEXT("|"));
 if(CacheKey!=Key){CacheKey=Key;Rebuild(Sender);return;}
 if(!Reader||!GetOwningPlayer()||!Bool(OwnerPhone,TEXT("PhoneShown")))return;
 // Only messages intersecting the visible scroll rectangle become read.
 const auto& Clip=Reader->GetCachedGeometry();FVector2D CP=Clip.LocalToAbsolute(FVector2D::ZeroVector),CS=Clip.GetAbsoluteSize();
 if(CS.X<=0||CS.Y<=0)return;
 bool Changed=false;auto& Read=Strings(PhoneScreen,TEXT("ReadIDs"));
 for(int32 I=0;I<Entries.Num();++I) {
  const auto& G=Entries[I]->GetCachedGeometry();FVector2D P=G.LocalToAbsolute(FVector2D::ZeroVector),S=G.GetAbsoluteSize();
  if(S.Y>0&&P.Y<CP.Y+CS.Y&&P.Y+S.Y>CP.Y&&P.X<CP.X+CS.X&&P.X+S.X>CP.X&&!Read.Contains(EntryIDs[I])) {
   Read.Add(EntryIDs[I]);SetString(PhoneScreen,TEXT("LastStoryID"),EntryIDs[I]);Changed=true;
  }
 }
 if(Changed)Call(PhoneScreen,TEXT("SavePhone"));
}

APhoneStoryDirector::APhoneStoryDirector() {
 PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.TickGroup=TG_PostUpdateWork;
 auto Root=CreateDefaultSubobject<USceneComponent>(TEXT("DeskPosition"));SetRootComponent(Root);
#if WITH_EDITORONLY_DATA
 DeskPreviewRoot=CreateEditorOnlyDefaultSubobject<USceneComponent>(TEXT("DeskPreviewRoot"));
 if(DeskPreviewRoot) {
  DeskPreviewRoot->SetupAttachment(Root);
  DeskPreviewRoot->SetIsVisualizationComponent(true);
  struct FPreviewPart {const TCHAR* Name;const TCHAR* Mesh;const TCHAR* Material0;const TCHAR* Material1;FTransform Relative;};
  const FPreviewPart Parts[]={
  {TEXT("DeskPreview_HandsetMesh"),TEXT("/Game/Members/P3/RetroPhone/Meshes/SM_Nightline_Handset.SM_Nightline_Handset"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_Handset_PhotoBaked_4K.M_Handset_PhotoBaked_4K"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_LCD_HiddenBacking.M_LCD_HiddenBacking"),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(0.000000,0.000000,0.000000),FVector(1.000000,1.000000,1.000000))},
  {TEXT("DeskPreview_PhotoContourBezel"),TEXT("/Game/Members/P3/RetroPhone/Meshes/SM_PhonePhotoBezel.SM_PhonePhotoBezel"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_PhotoMatchedBezel.M_PhotoMatchedBezel"),TEXT(""),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(0.000000,0.000000,0.000000),FVector(1.000000,1.000000,1.000000))},
  {TEXT("DeskPreview_KeyVisual_1"),TEXT("/Game/Members/P3/RetroPhone/Meshes/Keys/SM_Key_1.SM_Key_1"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_Handset_PhotoBaked_4K.M_Handset_PhotoBaked_4K"),TEXT(""),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(-1.125000,-1.405385,-1.926169),FVector(1.000000,1.000000,1.000000))},
  {TEXT("DeskPreview_KeyVisual_2"),TEXT("/Game/Members/P3/RetroPhone/Meshes/Keys/SM_Key_2.SM_Key_2"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_Handset_PhotoBaked_4K.M_Handset_PhotoBaked_4K"),TEXT(""),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(-1.125000,0.032308,-2.115827),FVector(1.000000,1.000000,1.000000))},
  {TEXT("DeskPreview_KeyVisual_3"),TEXT("/Game/Members/P3/RetroPhone/Meshes/Keys/SM_Key_3.SM_Key_3"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_Handset_PhotoBaked_4K.M_Handset_PhotoBaked_4K"),TEXT(""),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(-1.125000,1.464615,-1.916187),FVector(1.000000,1.000000,1.000000))},
  {TEXT("DeskPreview_KeyVisual_4"),TEXT("/Game/Members/P3/RetroPhone/Meshes/Keys/SM_Key_4.SM_Key_4"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_Handset_PhotoBaked_4K.M_Handset_PhotoBaked_4K"),TEXT(""),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(-1.125000,-1.340769,-2.694784),FVector(1.000000,1.000000,1.000000))},
  {TEXT("DeskPreview_KeyVisual_5"),TEXT("/Game/Members/P3/RetroPhone/Meshes/Keys/SM_Key_5.SM_Key_5"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_Handset_PhotoBaked_4K.M_Handset_PhotoBaked_4K"),TEXT(""),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(-1.125000,0.032308,-2.874460),FVector(1.000000,1.000000,1.000000))},
  {TEXT("DeskPreview_KeyVisual_6"),TEXT("/Game/Members/P3/RetroPhone/Meshes/Keys/SM_Key_6.SM_Key_6"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_Handset_PhotoBaked_4K.M_Handset_PhotoBaked_4K"),TEXT(""),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(-1.125000,1.443077,-2.699775),FVector(1.000000,1.000000,1.000000))},
  {TEXT("DeskPreview_KeyVisual_7"),TEXT("/Game/Members/P3/RetroPhone/Meshes/Keys/SM_Key_7.SM_Key_7"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_Handset_PhotoBaked_4K.M_Handset_PhotoBaked_4K"),TEXT(""),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(-1.125000,-1.270769,-3.493345),FVector(1.000000,1.000000,1.000000))},
  {TEXT("DeskPreview_KeyVisual_8"),TEXT("/Game/Members/P3/RetroPhone/Meshes/Keys/SM_Key_8.SM_Key_8"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_Handset_PhotoBaked_4K.M_Handset_PhotoBaked_4K"),TEXT(""),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(-1.125000,0.043077,-3.648067),FVector(1.000000,1.000000,1.000000))},
  {TEXT("DeskPreview_KeyVisual_9"),TEXT("/Game/Members/P3/RetroPhone/Meshes/Keys/SM_Key_9.SM_Key_9"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_Handset_PhotoBaked_4K.M_Handset_PhotoBaked_4K"),TEXT(""),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(-1.125000,1.410769,-3.488354),FVector(1.000000,1.000000,1.000000))},
  {TEXT("DeskPreview_KeyVisual_Star"),TEXT("/Game/Members/P3/RetroPhone/Meshes/Keys/SM_Key_Star.SM_Key_Star"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_Handset_PhotoBaked_4K.M_Handset_PhotoBaked_4K"),TEXT(""),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(-1.125000,-1.216923,-4.246987),FVector(1.000000,1.000000,1.000000))},
  {TEXT("DeskPreview_KeyVisual_0"),TEXT("/Game/Members/P3/RetroPhone/Meshes/Keys/SM_Key_0.SM_Key_0"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_Handset_PhotoBaked_4K.M_Handset_PhotoBaked_4K"),TEXT(""),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(-1.125000,0.048462,-4.401709),FVector(1.000000,1.000000,1.000000))},
  {TEXT("DeskPreview_KeyVisual_Hash"),TEXT("/Game/Members/P3/RetroPhone/Meshes/Keys/SM_Key_Hash.SM_Key_Hash"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_Handset_PhotoBaked_4K.M_Handset_PhotoBaked_4K"),TEXT(""),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(-1.125000,1.356923,-4.256969),FVector(1.000000,1.000000,1.000000))},
  {TEXT("DeskPreview_KeyVisual_Select"),TEXT("/Game/Members/P3/RetroPhone/Meshes/Keys/SM_Key_Select.SM_Key_Select"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_Handset_PhotoBaked_4K.M_Handset_PhotoBaked_4K"),TEXT(""),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(-1.125000,0.016154,-0.488759),FVector(1.000000,1.000000,1.000000))},
  {TEXT("DeskPreview_KeyVisual_Clear"),TEXT("/Game/Members/P3/RetroPhone/Meshes/Keys/SM_Key_Clear.SM_Key_Clear"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_Handset_PhotoBaked_4K.M_Handset_PhotoBaked_4K"),TEXT(""),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(-1.125000,-1.206154,-0.903013),FVector(1.000000,1.000000,1.000000))},
  {TEXT("DeskPreview_KeyVisual_Up"),TEXT("/Game/Members/P3/RetroPhone/Meshes/Keys/SM_Key_Up.SM_Key_Up"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_Handset_PhotoBaked_4K.M_Handset_PhotoBaked_4K"),TEXT(""),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(-1.125000,1.346154,-0.833138),FVector(1.000000,1.000000,1.000000))},
  {TEXT("DeskPreview_KeyVisual_Down"),TEXT("/Game/Members/P3/RetroPhone/Meshes/Keys/SM_Key_Down.SM_Key_Down"),TEXT("/Game/Members/P3/RetroPhone/Materials/M_Handset_PhotoBaked_4K.M_Handset_PhotoBaked_4K"),TEXT(""),FTransform(FQuat(0.000000,0.000000,0.707107,0.707107).GetNormalized(),FVector(-1.125000,0.662308,-1.197482),FVector(1.000000,1.000000,1.000000))},
  };
  for(const auto& Part:Parts) {
   auto Preview=CreateEditorOnlyDefaultSubobject<UStaticMeshComponent>(Part.Name);
   if(!Preview)continue;
   Preview->SetupAttachment(DeskPreviewRoot);Preview->SetRelativeTransform(Part.Relative);
   Preview->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Part.Mesh));
   if(*Part.Material0)Preview->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,Part.Material0));
   if(*Part.Material1)Preview->SetMaterial(1,LoadObject<UMaterialInterface>(nullptr,Part.Material1));
   Preview->SetIsVisualizationComponent(true);Preview->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Preview->SetHiddenInGame(true);Preview->SetVisibility(true);Preview->SetCastShadow(false);
  }
 }
#endif

}
void APhoneStoryDirector::OnConstruction(const FTransform& Transform) {
 Super::OnConstruction(Transform);
#if WITH_EDITORONLY_DATA
 if(DeskPreviewRoot)DeskPreviewRoot->SetVisibility(false,true);
 if(!DeskPreviewRoot||!GetWorld()||GetWorld()->IsGameWorld())return;
 DeskPreviewRoot->SetRelativeLocation(FVector::ZeroVector);
 FBox WorldBounds(ForceInit);TArray<UStaticMeshComponent*> Components;GetComponents(Components);
 for(auto Component:Components)if(Component->GetName().StartsWith(TEXT("DeskPreview_"))&&Component->GetStaticMesh())
  WorldBounds+=Component->GetStaticMesh()->GetBoundingBox().TransformBy(Component->GetComponentTransform());
 if(WorldBounds.IsValid)DeskPreviewRoot->AddWorldOffset(FVector(0,0,GetActorLocation().Z+.3f-WorldBounds.Min.Z));
#endif
}
void APhoneStoryDirector::BeginPlay() {Super::BeginPlay();}
bool APhoneStoryDirector::InitializePhone() {
 auto PC=UGameplayStatics::GetPlayerController(this,0);if(!PC||!PC->GetPawn())return false;
 auto Camera=PC->GetPawn()->FindComponentByClass<UCameraComponent>();if(!Camera)return false;
 UClass* PhoneClass=LoadClass<AActor>(nullptr,TEXT("/Game/Shared/FirstLoop/Members/P3/RetroPhone/Blueprints/BP_RetroPhone.BP_RetroPhone_C"));if(!PhoneClass)return false;
 for(TActorIterator<AActor> It(GetWorld());It;++It) {
  FString Name=It->GetClass()->GetName();
  if(Name==TEXT("BP_PhoneTestBench_C"))Bench=*It;
  if(Name==TEXT("BP_LockedDoor_C"))TalismanDoor=*It;
  if(Name==TEXT("BP_LoopManager_C"))LoopManager=*It;
 }
 if(LoopManager)if(auto P=FindFProperty<FObjectPropertyBase>(LoopManager->GetClass(),TEXT("TalismanDoorActor")))if(auto Door=Cast<AActor>(P->GetObjectPropertyValue_InContainer(LoopManager)))TalismanDoor=Door;
 if(Bench){Bench->DisableInput(PC);if(auto P=FindFProperty<FObjectPropertyBase>(Bench->GetClass(),TEXT("TestPhone")))Phone=Cast<AActor>(P->GetObjectPropertyValue_InContainer(Bench));}
 if(!Phone){FActorSpawnParameters P;P.Owner=PC->GetPawn();P.Instigator=PC->GetPawn();P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;Phone=GetWorld()->SpawnActor<AActor>(PhoneClass,PC->GetPawn()->GetActorTransform(),P);}
 if(!Phone)return false;
 Phone->AttachToComponent(Camera,FAttachmentTransformRules::SnapToTargetNotIncludingScale);Phone->SetActorRelativeLocation(HeldLocation);Phone->SetActorRelativeRotation(HeldRotation);
 if(Bench)if(auto P=FindFProperty<FObjectPropertyBase>(Bench->GetClass(),TEXT("TestPhone")))P->SetObjectPropertyValue_InContainer(Bench,Phone);
 TArray<UWidgetComponent*> Widgets;Phone->GetComponents(Widgets);UWidgetComponent* ScreenComponent=nullptr;
 for(auto W:Widgets) {W->InitWidget();if(W->GetUserWidgetObject()&&W->GetUserWidgetObject()->FindFunction(TEXT("ReceiveSMS"))){Screen=W->GetUserWidgetObject();ScreenComponent=W;break;}}
 if(!Screen)return false;
 if(FParse::Param(FCommandLine::Get(),TEXT("PhoneStorySelfTest"))){SetString(Screen,TEXT("SaveSlot"),TEXT("Codex_Phone_Runtime_Test"));StorySaveSlot=TEXT("Codex_Phone_Runtime_Story_Test");}
 if(Bool(Phone,TEXT("PhoneShown")))Call(Phone,TEXT("TogglePhone"));
 auto Reader=Cast<UScrollBox>(Widget(Screen,TEXT("ReaderScroll")));if(!Reader)return false;
 Conversation=CreateWidget<UPhoneConversationPanel>(PC,UPhoneConversationPanel::StaticClass());Conversation->PhoneScreen=Screen;Conversation->OwnerPhone=Phone;Reader->AddChild(Conversation);
 Hint=CreateWidget<UPhoneStoryHint>(PC,UPhoneStoryHint::StaticClass());Hint->AddToViewport(100);Hint->SetMessage(TEXT(""));
 if(auto Viewport=GetWorld()->GetGameViewport()){MirrorInput=MakePhoneMirrorInput(Phone,ScreenComponent);Viewport->AddViewportWidgetContent(MirrorInput.ToSharedRef(),101);}
 Initialized=true;
 if(ContinuePhoneSession)ResumePhoneGame();else BeginNewPhoneGame();
 return true;
}
void APhoneStoryDirector::ResetMessages() {
 PhoneObservedLoop=0;PreviousSentMessageCount=0;LastReplyChoice=-1;
 FirstMessageWalkDistance=0;LastWalkPawn.Reset();
 for(const TCHAR* N:{TEXT("InboxSenders"),TEXT("InboxBodies"),TEXT("InboxIDs"),TEXT("ReadIDs"),TEXT("ConversationSenders"),TEXT("CallHistory"),TEXT("SentMessages")})Strings(Screen,N).Reset();
 for(const TCHAR* N:{TEXT("LastStoryID"),TEXT("LastMessageSender"),TEXT("IncomingSender"),TEXT("IncomingBody"),TEXT("IncomingID"),TEXT("CombinedBody")})SetString(Screen,N,TEXT(""));
 SetString(Phone,TEXT("LastDispatchedStoryID"),TEXT(""));SetInt(Screen,TEXT("Page"),0);SetInt(Screen,TEXT("Selected"),0);
 Call(Screen,TEXT("SavePhone"));Call(Screen,TEXT("Refresh"));PreviousMessageCount=0;HintPending=false;OpeningFromHint=false;
}
void APhoneStoryDirector::SavePickup() {auto Save=Cast<UPhoneStorySave>(UGameplayStatics::CreateSaveGameObject(UPhoneStorySave::StaticClass()));Save->PickedUp=PickedUp;UGameplayStatics::SaveGameToSlot(Save,StorySaveSlot,0);}
void APhoneStoryDirector::BeginNewPhoneGame() {
 if(!Initialized){ContinuePhoneSession=false;return;}PickedUp=false;ApproachedDoor=false;PendingDoorSMS=false;DoorDelay=0;
 if(Bool(Phone,TEXT("PhoneShown")))Call(Phone,TEXT("TogglePhone"));ResetMessages();SavePickup();
 if(DeskPhone){DeskPhone->Destroy();DeskPhone=nullptr;PickupBox=nullptr;}PickUpPhone();
}
void APhoneStoryDirector::ResumePhoneGame() {
 if(!Initialized){ContinuePhoneSession=true;return;}Call(Screen,TEXT("LoadPhone"));
 auto Save=Cast<UPhoneStorySave>(UGameplayStatics::LoadGameFromSlot(StorySaveSlot,0));PickedUp=true;
 ApproachedDoor=false;PendingDoorSMS=false;PreviousMessageCount=Strings(Screen,TEXT("InboxIDs")).Num();
 if(!PickedUp&&!DeskPhone)MakeDeskPhone();if(PickedUp&&DeskPhone){DeskPhone->Destroy();DeskPhone=nullptr;}SetHint(TEXT(""));
}
void APhoneStoryDirector::MakeDeskPhone() {
 FActorSpawnParameters P;P.Owner=this;DeskPhone=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),GetActorTransform(),P);
 DeskPhone->Tags.AddUnique(TEXT("JiwuDeskPickup"));
 auto Root=NewObject<USceneComponent>(DeskPhone);DeskPhone->SetRootComponent(Root);Root->RegisterComponent();Root->SetWorldTransform(GetActorTransform());
 TArray<UStaticMeshComponent*> Meshes;Phone->GetComponents(Meshes);
 auto PhoneRoot=Phone->GetRootComponent();
 FBox LocalBounds(ForceInit);
 for(auto Source:Meshes)if(Source->GetStaticMesh()&&!Source->GetName().StartsWith(TEXT("KeyHit"))) {
  auto Mesh=NewObject<UStaticMeshComponent>(DeskPhone);Mesh->SetStaticMesh(Source->GetStaticMesh());
  for(int32 I=0;I<Source->GetNumMaterials();++I)Mesh->SetMaterial(I,Source->GetMaterial(I));
  Mesh->SetupAttachment(Root);Mesh->SetRelativeTransform(Source->GetComponentTransform().GetRelativeTransform(PhoneRoot->GetComponentTransform()));Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->RegisterComponent();
  LocalBounds+=Mesh->GetStaticMesh()->GetBoundingBox().TransformBy(Mesh->GetRelativeTransform());
 }
 if(LocalBounds.IsValid){const FBox WorldBounds=LocalBounds.TransformBy(Root->GetComponentTransform());Root->AddWorldOffset(FVector(0,0,GetActorLocation().Z+.3f-WorldBounds.Min.Z));}
 PickupBox=NewObject<UBoxComponent>(DeskPhone);PickupBox->SetupAttachment(Root);PickupBox->SetBoxExtent(LocalBounds.IsValid?LocalBounds.GetExtent().ComponentMax(FVector(2,2,2)):FVector(5,8,2));if(LocalBounds.IsValid)PickupBox->SetRelativeLocation(LocalBounds.GetCenter());PickupBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);PickupBox->SetCollisionResponseToAllChannels(ECR_Ignore);PickupBox->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);PickupBox->RegisterComponent();
}
bool APhoneStoryDirector::LookingAtDeskPhone() const {
 auto PC=UGameplayStatics::GetPlayerController(this,0);if(!PC||!DeskPhone)return false;
 FVector Start;FRotator Rotation;PC->GetPlayerViewPoint(Start,Rotation);FHitResult Hit;
 FCollisionQueryParams Params;Params.AddIgnoredActor(PC->GetPawn());if(Phone)Params.AddIgnoredActor(Phone);
 return GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+Rotation.Vector()*PickupDistance,ECC_Visibility,Params)&&Hit.GetActor()==DeskPhone;
}
void APhoneStoryDirector::SendStoryMessage(const FString& ID,const FString& Message) {
 if(!PickedUp||HasID(Screen,ID))return;
 Call(Phone,TEXT("ReceiveSMS"),{{TEXT("Sender"),TEXT("陈先生")},{TEXT("Message"),Message},{TEXT("StoryID"),ID}});
 if(HasID(Screen,ID)){HintPending=true;if(Hint)Hint->ShowNewMessage();}
}
void APhoneStoryDirector::PickUpPhone() {
 if(!Initialized||PickedUp)return;PickedUp=true;if(DeskPhone){DeskPhone->Destroy();DeskPhone=nullptr;PickupBox=nullptr;}SavePickup();
 FirstMessageWalkDistance=0;LastWalkPawn.Reset();
}
void APhoneStoryDirector::OpenPhone() {
 if(!PickedUp||!Phone)return;
 const bool WasShown=Bool(Phone,TEXT("PhoneShown"));
 if(HintPending){Call(Screen,TEXT("RebuildConversations"));SetInt(Screen,TEXT("Page"),2);SetInt(Screen,TEXT("Selected"),0);Call(Screen,TEXT("Refresh"));OpeningFromHint=true;if(!WasShown)Call(Phone,TEXT("TogglePhone"));}
 else Call(Phone,TEXT("TogglePhone"));
 if(Bool(Phone,TEXT("PhoneShown"))){HintPending=false;SetHint(TEXT(""));}
}
void APhoneStoryDirector::SetHint(const FString& Message){if(Hint)Hint->SetMessage(Message);}
void APhoneStoryDirector::Tick(float Delta) {
 Super::Tick(Delta);if(!Initialized){InitializePhone();return;}
 auto PC=UGameplayStatics::GetPlayerController(this,0);if(!PC||!PC->GetPawn())return;
 if(Bench)Bench->DisableInput(PC);
 if(FParse::Param(FCommandLine::Get(),TEXT("PhoneStorySelfTest")))RunAcceptanceProbe(Delta);
 if(!PickedUp) {
  const bool Looking=LookingAtDeskPhone();
  SetHint(Looking?TEXT("拾取手机"):TEXT(""));
  if(Looking&&PC->WasInputKeyJustPressed(EKeys::E))PickUpPhone();
  return;
 }

 if(!HasID(Screen,TEXT("L1_Chen_InitialSMS"))) {
  auto Pawn=PC->GetPawn();
  const FVector Location=Pawn->GetActorLocation();
  auto Character=Cast<ACharacter>(Pawn);
  auto Movement=Character?Character->GetCharacterMovement():nullptr;
  const float Distance=LastWalkPawn.Get()==Pawn?FVector::Dist2D(Location,LastWalkLocation):0.f;
  const float MaxTravel=Movement?FMath::Max(100.f,Movement->GetMaxSpeed()*Delta*2.f):0.f;
  // Count controlled ground movement and reject teleport-sized displacement.
  if(Movement&&Movement->IsMovingOnGround()&&!Movement->GetCurrentAcceleration().IsNearlyZero()&&Distance<=MaxTravel)
   FirstMessageWalkDistance+=Distance;
  LastWalkLocation=Location;LastWalkPawn=Pawn;
  if(FirstMessageWalkDistance>=8.f*70.f&&(!LoopManager||Integer(LoopManager,TEXT("CurrentLoop"))==1)) {
 SendStoryMessage(TEXT("L1_Chen_InitialSMS"),TEXT("戴小姐，401的钥匙收好了。之前跟你说过，这间房租给你，是想请你住上一阵子，平时帮我照看着。——陈先生"));
  }
 }

 const int32 PhoneLoop=LoopManager?Integer(LoopManager,TEXT("CurrentLoop")):1;
 auto& Sent=Strings(Screen,TEXT("SentMessages"));
 if(PhoneLoop!=PhoneObservedLoop){
  PhoneObservedLoop=PhoneLoop;PreviousSentMessageCount=Sent.Num();LastReplyChoice=-1;
  if(PhoneLoop==2)SendStoryMessage(TEXT("L2_Chen_CheckIn"),TEXT("戴小姐，到了吗？有什么异常就在这条消息里回复我。——陈先生"));
 }
 if(PhoneLoop==2&&!HasID(Screen,TEXT("L2_Chen_IncenseAdvice"))){
  if(Sent.Num()>PreviousSentMessageCount&&LastReplyChoice==0){
   Sent.Last()=TEXT("发给陈先生：陈先生，这里是不是闹鬼？我开门后又回到了同一条走廊。");
   SetString(Screen,TEXT("Notice"),TEXT("已发送：陈先生，这里是不是闹鬼？"));
   Call(Screen,TEXT("SavePhone"));Call(Screen,TEXT("Refresh"));
   SendStoryMessage(TEXT("L2_Chen_IncenseAdvice"),TEXT("之前住在这里的阿岚留下了一些事情。你先别慌，到走廊拐角的纸人那里取三根香，去电梯间的香炉里上香，应该能让这里安静下来。——陈先生"));
  }
  if(Integer(Screen,TEXT("Page"))==10){
   LastReplyChoice=Integer(Screen,TEXT("ReplySelected"));
   if(auto Text=Cast<UTextBlock>(Widget(Screen,TEXT("RowText0"))))Text->SetText(FText::FromString(TEXT("陈先生，这里是不是闹鬼？")));
  }
 }
 PreviousSentMessageCount=Sent.Num();
 if(PC->WasInputKeyJustPressed(EKeys::F))OpenPhone();
 const int32 Count=Strings(Screen,TEXT("InboxIDs")).Num();if(Count>PreviousMessageCount){HintPending=true;if(Hint)Hint->ShowNewMessage();}PreviousMessageCount=Count;
 if(Bool(Phone,TEXT("PhoneShown"))&&OpeningFromHint){HintPending=false;SetHint(TEXT(""));OpeningFromHint=false;}
 if(Hint)Hint->SetPhoneAvailable(!Bool(Phone,TEXT("PhoneShown")));
 // The existing reader BodyText is shared by other pages. Restore it outside conversations.
 if(Integer(Screen,TEXT("Page"))!=3) {if(auto Body=Widget(Screen,TEXT("BodyText")))Body->SetVisibility(Integer(Screen,TEXT("Page"))==2?ESlateVisibility::Collapsed:ESlateVisibility::Visible);Conversation->SetVisibility(ESlateVisibility::Collapsed);}
 else {Conversation->SetVisibility(ESlateVisibility::SelfHitTestInvisible);if(auto Body=Widget(Screen,TEXT("BodyText")))Body->SetVisibility(ESlateVisibility::Collapsed);Conversation->UpdateConversation();}
 if(Integer(Screen,TEXT("Page"))==2) {
  const auto& Senders=Strings(Screen,TEXT("ConversationSenders"));const auto& Originals=Strings(Screen,TEXT("InboxSenders"));const auto& IDs=Strings(Screen,TEXT("InboxIDs"));const auto& Read=Strings(Screen,TEXT("ReadIDs"));
  const int32 First=(Integer(Screen,TEXT("Selected"))/5)*5;
  for(int32 Row=0;Row<5;++Row)if(Senders.IsValidIndex(First+Row)) {
   bool Unread=false;for(int32 I=0;I<Originals.Num();++I)if(Originals[I]==Senders[First+Row]&&IDs.IsValidIndex(I)&&!Read.Contains(IDs[I]))Unread=true;
   const FString WidgetName=FString::Printf(TEXT("RowText%d"),Row);if(auto Text=Cast<UTextBlock>(Widget(Screen,*WidgetName)))Text->SetText(FText::FromString(FString::Printf(TEXT("%d. %s%s"),First+Row+1,*Senders[First+Row],Unread?TEXT(" *"):TEXT(""))));
  }
 }
 if(HasID(Screen,TEXT("L1_Chen_InitialSMS"))&&LoopManager&&Integer(LoopManager,TEXT("CurrentLoop"))==1&&TalismanDoor&&!HasID(Screen,TEXT("L1_Chen_SealedDoorSMS"))) {
  const bool Near=FVector::DistSquared2D(PC->GetPawn()->GetActorLocation(),TalismanDoor->GetActorLocation())<=FMath::Square(DoorApproachDistance);
  if(Near){ApproachedDoor=true;PendingDoorSMS=false;DoorDelay=0;}
  else if(ApproachedDoor&&!PendingDoorSMS){PendingDoorSMS=true;DoorDelay=2.f;}
  else if(PendingDoorSMS){DoorDelay-=Delta;if(DoorDelay<=0){PendingDoorSMS=false;ApproachedDoor=false;SendStoryMessage(TEXT("L1_Chen_SealedDoorSMS"),TEXT("四楼尾房的水管还没修好，夜里声音会响些。戴小姐，你住401就好，那间房别进去。——陈先生"));}}
 } else {ApproachedDoor=false;PendingDoorSMS=false;}
}
void APhoneStoryDirector::EndPlay(const EEndPlayReason::Type Reason) {
 if(MirrorInput.IsValid()){if(auto Viewport=GetWorld()->GetGameViewport())Viewport->RemoveViewportWidgetContent(MirrorInput.ToSharedRef());MirrorInput.Reset();}
 if(Hint)Hint->RemoveFromParent();if(Conversation)Conversation->RemoveFromParent();if(DeskPhone)DeskPhone->Destroy();Super::EndPlay(Reason);
}
void APhoneStoryDirector::RunAcceptanceProbe(float Delta) {
 auto Check=[&](bool Passed,const TCHAR* Name){if(!Passed)ProbeFailures+=FString(Name)+TEXT("; ");};
 auto PC=UGameplayStatics::GetPlayerController(this,0);
 ProbeWait+=Delta;
 switch(ProbeStep) {
 case 0:
  Check(!PickedUp&&DeskPhone&&Strings(Screen,TEXT("InboxIDs")).IsEmpty(),TEXT("new-game empty desk state"));
  {const float Z=PC->GetPawn()->GetActorLocation().Z;PC->GetPawn()->SetActorLocation(FVector(GetActorLocation().X,GetActorLocation().Y-130,Z),false);}
  if(PickupBox){auto Camera=PC->GetPawn()->FindComponentByClass<UCameraComponent>();const FVector Start=Camera?Camera->GetComponentLocation():PC->GetPawn()->GetActorLocation();PC->SetControlRotation((PickupBox->GetComponentLocation()-Start).Rotation());}
  ProbeStep=1;ProbeWait=0;break;
 case 1:
  if(ProbeWait<.15f)return;
  if(!LookingAtDeskPhone()&&PickupBox&&ProbeWait<1.f) {
   FVector Start;FRotator View;PC->GetPlayerViewPoint(Start,View);
   const FRotator Desired=(PickupBox->GetComponentLocation()-Start).Rotation();
   PC->SetControlRotation(PC->GetControlRotation()+(Desired-View).GetNormalized());return;
  }
  if(!LookingAtDeskPhone()) {
   FVector Start;FRotator R;PC->GetPlayerViewPoint(Start,R);FHitResult Hit;FCollisionQueryParams Params;Params.AddIgnoredActor(PC->GetPawn());Params.AddIgnoredActor(Phone);GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+R.Vector()*PickupDistance,ECC_Visibility,Params);
   ProbeFailures+=FString::Printf(TEXT("desk pickup line trace [camera=%s target=%s rotation=%s hit=%s]; "),*Start.ToString(),PickupBox?*PickupBox->GetComponentLocation().ToString():TEXT("none"),*R.ToString(),Hit.GetActor()?*Hit.GetActor()->GetName():TEXT("none"));
  }
  PickUpPhone();
  Check(PickedUp&&!DeskPhone&&Strings(Screen,TEXT("InboxIDs")).Num()==1,TEXT("pickup sends first message"));
  OpenPhone();Check(Bool(Phone,TEXT("PhoneShown"))&&Integer(Screen,TEXT("Page"))==2&&!HintPending,TEXT("F opens inbox and hides hint"));
  SendStoryMessage(TEXT("L1_Chen_SealedDoorSMS"),TEXT("Second independent message"));SendStoryMessage(TEXT("L1_Chen_SealedDoorSMS"),TEXT("Duplicate"));
  Check(Strings(Screen,TEXT("InboxIDs")).Num()==2,TEXT("story deduplication"));
  Call(Screen,TEXT("RebuildConversations"));Check(Strings(Screen,TEXT("ConversationSenders")).Num()==1,TEXT("same sender grouped"));
  SetInt(Screen,TEXT("Page"),3);Call(Screen,TEXT("Refresh"));ProbeStep=2;ProbeWait=0;break;
 case 2:
  if(ProbeWait<.2f)return;
  Check(Conversation->WidgetTree&&Cast<UVerticalBox>(Conversation->WidgetTree->RootWidget)&&Cast<UVerticalBox>(Conversation->WidgetTree->RootWidget)->GetChildrenCount()==2,TEXT("two separate visible message widgets"));
  BeginNewPhoneGame();Check(!PickedUp&&Strings(Screen,TEXT("InboxIDs")).IsEmpty()&&Strings(Screen,TEXT("ReadIDs")).IsEmpty(),TEXT("new game clears messages and reads"));
  PickUpPhone();SetInt(LoopManager,TEXT("CurrentLoop"),2);ProbeStep=3;ProbeWait=0;break;
 case 3:
  if(ProbeWait<.2f)return;
  Check(Strings(Screen,TEXT("InboxIDs")).Num()==1,TEXT("loop change retains messages"));
  SetInt(LoopManager,TEXT("CurrentLoop"),1);
  if(TalismanDoor)PC->GetPawn()->SetActorLocation(TalismanDoor->GetActorLocation()+FVector(100,0,92),false);
  ProbeStep=4;ProbeWait=0;break;
 case 4:
  if(ProbeWait<.2f)return;
  PC->GetPawn()->SetActorLocation(GetActorLocation()+FVector(0,-180,15),false);ProbeStep=5;ProbeWait=0;break;
 case 5:
  if(ProbeWait<2.5f)return;
  Check(HasID(Screen,TEXT("L1_Chen_SealedDoorSMS"))&&Strings(Screen,TEXT("InboxIDs")).Num()==2,TEXT("leave correct door delayed SMS"));
  Call(Screen,TEXT("SavePhone"));Strings(Screen,TEXT("InboxIDs")).Reset();Strings(Screen,TEXT("InboxBodies")).Reset();Strings(Screen,TEXT("InboxSenders")).Reset();Call(Screen,TEXT("LoadPhone"));
  Check(Strings(Screen,TEXT("InboxIDs")).Num()==2,TEXT("runtime save load"));
  ResumePhoneGame();Check(PickedUp&&!DeskPhone,TEXT("continue restores acquisition"));
  {FString Path;FParse::Value(FCommandLine::Get(),TEXT("PhoneStoryReport="),Path);if(Path.IsEmpty())Path=FPaths::ProjectSavedDir()/TEXT("PhoneStoryAcceptance.txt");FString Report=ProbeFailures.IsEmpty()?TEXT("PASS: new-game reset, desk pickup ray, first SMS, F inbox/hint, deduplication, independent message widgets, cross-loop persistence, delayed door SMS, save/load, resume acquisition."):TEXT("FAIL: ")+ProbeFailures;FFileHelper::SaveStringToFile(Report,*Path);}
  UGameplayStatics::DeleteGameInSlot(TEXT("Codex_Phone_Runtime_Test"),0);UGameplayStatics::DeleteGameInSlot(TEXT("Codex_Phone_Runtime_Story_Test"),0);
  ProbeStep=6;FPlatformMisc::RequestExit(false);break;
 default:break;
 }
}
