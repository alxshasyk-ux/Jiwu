#include "DiaryInspection.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/BoxComponent.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace {
const TCHAR* Dates[]={
 TEXT("1997年6月18日　星期三"),TEXT("1997年6月25日　星期三"),
 TEXT("1997年7月7日　星期一"),TEXT("1997年7月10日　星期四"),TEXT("1997年7月11日　星期五")};
const TCHAR* Entries[]={
 TEXT("搬來這裡已經有一段時間了。\n雖然大廈有點舊，房間也不算大，但總算有了一個屬於自己的地方。\n隔壁的婆婆今天送了我一碗糖水，說我一個人在外面住，要記得照顧好自己。\n這裡的街坊比想像中親切，希望以後能一直住在這裡。"),
 TEXT("今天下班的時候遇到婆婆，她的腿又不舒服了，就順便幫她買了些菜。\n隔壁的小朋友也跑來找我，拿著功課問了我半天。\n本來想早點回房間休息，結果又在他們家吃了一頓飯。\n雖然有點累，但今天還是很開心。"),
 TEXT("終於買到一直想要的收音機了！\n以後晚上回來就可以一邊聽歌，一邊做自己的事情。\n今天還買了幾張新的海報，等有空就把房間重新佈置一下。\n生活好像正在慢慢變好。"),
 TEXT("最近大廈的水管好像出了問題，晚上總能聽見奇怪的滴水聲。\n街坊們說這棟樓以前就有不少怪事，房東還特意找了一位姓陳的風水先生過來。\n陳先生說只是大廈的風水出了問題，不用太擔心。\n希望真的沒甚麼事吧。"),
 TEXT("今天陳先生又來了。\n他問了我的出生年月，還說我的房間有些特別。\n他說明天會再過來一趟，讓我早點回家等他。\n總覺得他說話有些奇怪，不過可能是我想多了。\n對了，答應了婆婆星期日陪她去買菜，千萬不要忘記。")};
constexpr int32 WrittenPages=5,TotalPages=6,AllRead=(1<<WrittenPages)-1;
}

TSharedRef<SWidget> UDiaryReader::RebuildWidget() {
 SetIsFocusable(true);
 if(!WidgetTree)WidgetTree=NewObject<UWidgetTree>(this,TEXT("WidgetTree"));
 auto Canvas=WidgetTree->ConstructWidget<UCanvasPanel>();WidgetTree->RootWidget=Canvas;
 auto Shade=WidgetTree->ConstructWidget<UBorder>();Shade->SetBrushColor(FLinearColor(0,0,0,.76f));
 auto ShadeSlot=Canvas->AddChildToCanvas(Shade);ShadeSlot->SetAnchors(FAnchors(0,0,1,1));ShadeSlot->SetOffsets(FMargin(0));
 auto Scale=WidgetTree->ConstructWidget<UScaleBox>();Scale->SetStretch(EStretch::ScaleToFit);
 auto ScaleSlot=Canvas->AddChildToCanvas(Scale);ScaleSlot->SetAnchors(FAnchors(.06f,.06f,.94f,.94f));ScaleSlot->SetOffsets(FMargin(0));
 auto Size=WidgetTree->ConstructWidget<USizeBox>();Size->SetWidthOverride(1040);Size->SetHeightOverride(780);Scale->SetContent(Size);
 auto Paper=WidgetTree->ConstructWidget<UOverlay>();Size->SetContent(Paper);
 auto Background=WidgetTree->ConstructWidget<UImage>();
 if(Diary&&Diary->PaperTexture)Background->SetBrushFromTexture(Diary->PaperTexture);
 else Background->SetColorAndOpacity(FLinearColor(.89f,.83f,.67f,1));
 auto PaperSlot=Paper->AddChildToOverlay(Background);PaperSlot->SetHorizontalAlignment(HAlign_Fill);PaperSlot->SetVerticalAlignment(VAlign_Fill);
 auto Content=WidgetTree->ConstructWidget<UBorder>();Content->SetBrushColor(FLinearColor::Transparent);Content->SetPadding(FMargin(76,48,64,36));
 auto ContentSlot=Paper->AddChildToOverlay(Content);ContentSlot->SetHorizontalAlignment(HAlign_Fill);ContentSlot->SetVerticalAlignment(VAlign_Fill);
 auto Lines=WidgetTree->ConstructWidget<UVerticalBox>();Content->SetContent(Lines);
 auto Text=[&](const TCHAR* Name,int32 FontSize) {
  auto Label=WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);
  FSlateFontInfo Font=Label->GetFont();if(Diary&&Diary->HandwritingFont){Font.FontObject=Diary->HandwritingFont;Font.TypefaceFontName=TEXT("Regular");}Font.Size=FontSize;
  Label->SetFont(Font);Label->SetColorAndOpacity(FSlateColor(FLinearColor(.11f,.085f,.055f)));return Label;
 };
 Title=Text(TEXT("DiaryTitle"),34);Title->SetText(FText::FromString(TEXT("日記")));Lines->AddChildToVerticalBox(Title)->SetPadding(FMargin(0,0,0,20));
 Date=Text(TEXT("DiaryDate"),28);Lines->AddChildToVerticalBox(Date)->SetPadding(FMargin(0,0,0,25));
 Body=Text(TEXT("DiaryBody"),26);Body->SetAutoWrapText(true);Body->SetLineHeightPercentage(1.35f);
 auto BodySlot=Lines->AddChildToVerticalBox(Body);BodySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
 auto Footer=WidgetTree->ConstructWidget<UHorizontalBox>();Lines->AddChildToVerticalBox(Footer)->SetPadding(FMargin(0,22,0,0));
 auto Button=[&](const TCHAR* Name,const TCHAR* Caption) {
  auto Result=WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(),Name);
  Result->SetBackgroundColor(FLinearColor(.32f,.23f,.12f,.18f));
  auto Label=Text(Caption,21);Label->SetText(FText::FromString(Caption));Result->AddChild(Label);
  auto Slot=Footer->AddChildToHorizontalBox(Result);Slot->SetPadding(FMargin(6,0));Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
  return Result;
 };
 Previous=Button(TEXT("PreviousPage"),TEXT("上一頁"));Previous->OnClicked.AddDynamic(this,&UDiaryReader::PreviousClicked);
 Counter=Text(TEXT("DiaryPageCounter"),20);Counter->SetJustification(ETextJustify::Center);
 auto CounterSlot=Footer->AddChildToHorizontalBox(Counter);CounterSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));CounterSlot->SetVerticalAlignment(VAlign_Center);
 Next=Button(TEXT("NextPage"),TEXT("下一頁"));Next->OnClicked.AddDynamic(this,&UDiaryReader::NextClicked);
 auto Close=Button(TEXT("CloseDiary"),TEXT("合上日記"));Close->OnClicked.AddDynamic(this,&UDiaryReader::CloseClicked);
 RefreshPage();return Super::RebuildWidget();
}
void UDiaryReader::RefreshPage() {
 if(!Diary||!Date||!Body)return;
 Title->SetVisibility(Diary->CurrentPage<WrittenPages?ESlateVisibility::Visible:ESlateVisibility::Hidden);
 Date->SetText(FText::FromString(Diary->GetPageDate()));Body->SetText(FText::FromString(Diary->GetPageBody()));
 Counter->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"),Diary->CurrentPage+1,TotalPages)));
 Previous->SetIsEnabled(Diary->CurrentPage>0);Next->SetIsEnabled(Diary->CurrentPage<TotalPages-1);
}
void UDiaryReader::PreviousClicked(){if(Diary)Diary->PreviousPage();}
void UDiaryReader::NextClicked(){if(Diary)Diary->NextPage();}
void UDiaryReader::CloseClicked(){if(Diary)Diary->CloseDiary();}
FReply UDiaryReader::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event) {
 const FKey Key=Event.GetKey();
 if(Key==EKeys::Escape||Key==EKeys::E){CloseClicked();return FReply::Handled();}
 if(Key==EKeys::Right||Key==EKeys::D||Key==EKeys::PageDown){if(!Event.IsRepeat())NextClicked();return FReply::Handled();}
 if(Key==EKeys::Left||Key==EKeys::A||Key==EKeys::PageUp){if(!Event.IsRepeat())PreviousClicked();return FReply::Handled();}
 if(Key==EKeys::F)return FReply::Handled();
 return Super::NativeOnPreviewKeyDown(Geometry,Event);
}
FReply UDiaryReader::NativeOnMouseWheel(const FGeometry&,const FPointerEvent& Event) {
 if(Event.GetWheelDelta()<0)NextClicked();else if(Event.GetWheelDelta()>0)PreviousClicked();return FReply::Handled();
}

ADiaryInspection::ADiaryInspection(){PrimaryActorTick.bCanEverTick=true;SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("DiaryPosition")));}
bool ADiaryInspection::ConfigureHandwritingFont(UFont* Font,UFontFace* Face) {
 if(!Font||!Face)return false;
 Font->Modify();Font->FontCacheType=EFontCacheType::Runtime;Font->RuntimeFontSource=ERuntimeFontSource::Asset;
 auto& Composite=Font->GetMutableInternalCompositeFont();Composite.DefaultTypeface.Fonts.Reset();
 auto& Typeface=Composite.DefaultTypeface.Fonts.AddDefaulted_GetRef();Typeface.Name=TEXT("Regular");Typeface.Font=FFontData(Face);
 Font->LegacyFontName=TEXT("Regular");Font->LegacyFontSize=28;Font->MarkPackageDirty();
#if WITH_EDITOR
 Font->PostEditChange();
#endif
 return true;
}
void ADiaryInspection::BeginPlay() {
 Super::BeginPlay();Controller=UGameplayStatics::GetPlayerController(this,0);
 if(!DiaryActor)return;
 const FBox Bounds=DiaryActor->CalculateComponentsBoundingBoxInLocalSpace(true);
 InteractionBox=NewObject<UBoxComponent>(DiaryActor,TEXT("DiaryInteraction"));DiaryActor->AddInstanceComponent(InteractionBox);
 InteractionBox->SetupAttachment(DiaryActor->GetRootComponent());InteractionBox->SetRelativeLocation(Bounds.GetCenter());
 InteractionBox->SetBoxExtent(Bounds.GetExtent()+FVector(.5f));InteractionBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 InteractionBox->SetCollisionResponseToAllChannels(ECR_Ignore);InteractionBox->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);InteractionBox->SetGenerateOverlapEvents(false);InteractionBox->RegisterComponent();
 TaskRecorded=TaskFunction(TEXT("WasCompleted"));
 if(auto Viewport=GetWorld()->GetGameViewport()) {
  Prompt=SNew(SVerticalBox).Visibility(EVisibility::Collapsed)
   +SVerticalBox::Slot().FillHeight(1)[SNew(SSpacer)]
   +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,64)
   [SNew(STextBlock).Text(FText::FromString(TEXT("按 E 翻閱日記"))).Font(FCoreStyle::GetDefaultFontStyle("Regular",22)).ColorAndOpacity(FLinearColor::White)];
  Viewport->AddViewportWidgetContent(Prompt.ToSharedRef(),80);
 }
}
bool ADiaryInspection::IsLookingAtDiary() const {
 if(!Controller||!Controller->GetPawn()||!DiaryActor)return false;
 FVector Start;FRotator Rotation;Controller->GetPlayerViewPoint(Start,Rotation);
 FCollisionQueryParams Params;Params.AddIgnoredActor(Controller->GetPawn());Params.AddIgnoredActor(this);
 FHitResult Hit;
 return GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+Rotation.Vector()*InteractionDistance,ECC_Visibility,Params)&&Hit.GetActor()==DiaryActor;
}
void ADiaryInspection::Tick(float DeltaSeconds) {
 Super::Tick(DeltaSeconds);
 ReopenDelay=FMath::Max(0.f,ReopenDelay-DeltaSeconds);
 if(!Controller)Controller=UGameplayStatics::GetPlayerController(this,0);
 const bool Looking=!ReaderOpen&&Controller&&!Controller->IsLookInputIgnored()&&IsLookingAtDiary();
 if(Prompt)Prompt->SetVisibility(Looking?EVisibility::HitTestInvisible:EVisibility::Collapsed);
 if(Looking&&ReopenDelay<=0&&Controller->WasInputKeyJustPressed(EKeys::E))OpenDiary();
}
bool ADiaryInspection::OpenDiary() {
 if(ReaderOpen||!Controller||!DiaryActor||Controller->IsLookInputIgnored())return false;
 CurrentPage=0;ReadPageMask|=1;ReaderOpen=true;
 RestoreCursor=Controller->bShowMouseCursor;
 SuppressedLook=!Controller->IsLookInputIgnored();SuppressedMove=!Controller->IsMoveInputIgnored();
 if(SuppressedLook)Controller->SetIgnoreLookInput(true);if(SuppressedMove)Controller->SetIgnoreMoveInput(true);
 Reader=CreateWidget<UDiaryReader>(Controller,UDiaryReader::StaticClass());Reader->Diary=this;Reader->AddToViewport(300);
 FInputModeGameAndUI Mode;Mode.SetWidgetToFocus(Reader->TakeWidget()).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetHideCursorDuringCapture(false);
 Controller->SetInputMode(Mode);Controller->bShowMouseCursor=true;Reader->SetKeyboardFocus();
 return true;
}
FString ADiaryInspection::GetPageDate() const{return CurrentPage<WrittenPages?Dates[CurrentPage]:TEXT("");}
FString ADiaryInspection::GetPageBody() const{return CurrentPage<WrittenPages?Entries[CurrentPage]:TEXT("");}
void ADiaryInspection::ChangePage(int32 Page) {
 if(!ReaderOpen||Page<0||Page>=TotalPages||Page==CurrentPage)return;
 CurrentPage=Page;if(Page<WrittenPages)ReadPageMask|=1<<Page;
 if(!PageSounds.IsEmpty())if(auto Sound=PageSounds[PageFlipCount%PageSounds.Num()])UGameplayStatics::PlaySound2D(this,Sound,.48f);
 ++PageFlipCount;if(Reader)Reader->RefreshPage();
}
void ADiaryInspection::NextPage(){ChangePage(CurrentPage+1);}
void ADiaryInspection::PreviousPage(){ChangePage(CurrentPage-1);}
bool ADiaryInspection::TaskFunction(const FName FunctionName) const {
 if(!TaskManager)return false;auto Function=TaskManager->FindFunction(FunctionName);if(!Function)return false;
 FStructOnScope Params(Function);
 if(auto ID=FindFProperty<FNameProperty>(Function,TEXT("TaskID")))ID->SetPropertyValue_InContainer(Params.GetStructMemory(),TaskID);
 TaskManager->ProcessEvent(Function,Params.GetStructMemory());
 for(TFieldIterator<FBoolProperty> It(Function);It;++It)if(It->HasAnyPropertyFlags(CPF_OutParm|CPF_ReturnParm))return It->GetPropertyValue_InContainer(Params.GetStructMemory());
 return false;
}
void ADiaryInspection::FinishInspection(bool CanComplete) {
 if(!ReaderOpen)return;ReaderOpen=false;ReopenDelay=.25f;
 if(Reader){Reader->RemoveFromParent();Reader=nullptr;}
 if(Controller) {
  if(SuppressedLook)Controller->SetIgnoreLookInput(false);if(SuppressedMove)Controller->SetIgnoreMoveInput(false);
  Controller->bShowMouseCursor=RestoreCursor;Controller->SetInputMode(FInputModeGameOnly());
 }
 SuppressedLook=false;SuppressedMove=false;
 if(CanComplete&&ReadPageMask==AllRead&&!TaskRecorded){TaskFunction(TEXT("RecordCompleted"));TaskRecorded=TaskFunction(TEXT("WasCompleted"));}
}
void ADiaryInspection::CloseDiary(){FinishInspection(true);}
void ADiaryInspection::EndPlay(const EEndPlayReason::Type Reason) {
 FinishInspection(false);
 if(Prompt){if(auto Viewport=GetWorld()->GetGameViewport())Viewport->RemoveViewportWidgetContent(Prompt.ToSharedRef());Prompt.Reset();}
 if(InteractionBox)InteractionBox->DestroyComponent();Super::EndPlay(Reason);
}
