#include "DiaryInspection.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "UObject/ConstructorHelpers.h"
#include "JiwuKeyUI.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture2D.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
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
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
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
 TEXT("搬來這裡已經有一段時間了。\n\n雖然大廈有點舊，房間也不算大，但總算有了一個屬於自己的地方。\n\n隔壁的婆婆今天送了我一碗糖水，說我一個人在外面住，要記得照顧好自己。\n\n這裡的街坊比想像中親切，希望以後能一直住在這裡。"),
 TEXT("今天下班的時候遇到婆婆，她的腿又不舒服了，就順便幫她買了些菜。\n\n隔壁的小朋友也跑來找我，拿著功課問了我半天。\n\n本來想早點回房間休息，結果又在他們家吃了一頓飯。\n\n雖然有點累，但今天還是很開心。"),
 TEXT("終於買到一直想要的收音機了！\n\n以後晚上回來就可以一邊聽歌，一邊做自己的事情。\n\n今天還買了幾張新的海報，等有空就把房間重新佈置一下。\n\n生活好像正在慢慢變好。"),
 TEXT("最近大廈的水管好像出了問題，晚上總能聽見奇怪的滴水聲。\n\n街坊們說這棟樓以前就有不少怪事，房東還特意找了一位姓陳的風水先生過來。\n\n陳先生說只是大廈的風水出了問題，不用太擔心。\n\n希望真的沒甚麼事吧。"),
 TEXT("今天陳先生又來了。\n\n他問了我的出生年月，還說我的房間有些特別。\n\n他說明天會再過來一趟，讓我早點回家等他。\n\n總覺得他說話有些奇怪，不過可能是我想多了。\n\n對了，答應了婆婆星期日陪她去買菜，千萬不要忘記。")};
constexpr int32 WrittenPages=5,TotalPages=6,AllRead=(1<<WrittenPages)-1;

const FLinearColor PaperFallback(0.86f,0.79f,0.64f,1.f);
const FLinearColor Ink(0.105f,0.068f,0.040f,0.98f);
const FLinearColor FaintInk(0.30f,0.21f,0.13f,0.62f);
const FLinearColor Cream(0.90f,0.84f,0.70f,0.96f);
const FLinearColor SealRed(0.58f,0.095f,0.075f,0.92f);

FButtonStyle MakeButtonStyle() {
 FButtonStyle S;
 S.SetNormal(FSlateColorBrush(FLinearColor(0.19f,0.11f,0.075f,0.86f)));
 S.SetHovered(FSlateColorBrush(FLinearColor(0.31f,0.18f,0.11f,0.96f)));
 S.SetPressed(FSlateColorBrush(FLinearColor(0.11f,0.06f,0.04f,0.98f)));
 S.SetDisabled(FSlateColorBrush(FLinearColor(0.12f,0.075f,0.05f,0.42f)));
 S.SetNormalPadding(FMargin(20,8,20,8));
 S.SetPressedPadding(FMargin(20,9,20,7));
 return S;
}
}

// Only registered while a diary reader is on screen. This also consumes Escape
// before the editor's PIE stop command and wheel events outside the page artwork.
class FDiaryReaderInput final : public IInputProcessor {
 TWeakObjectPtr<UDiaryReader> Reader;
public:
 explicit FDiaryReaderInput(UDiaryReader* InReader):Reader(InReader){}
 virtual void Tick(float, FSlateApplication&, TSharedRef<ICursor>) override {}
 virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& Event) override {
  return Reader.IsValid() && Reader->Diary && Reader->Diary->ReaderOpen && Reader->HandleDiaryKey(Event);
 }
 virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication&, const FPointerEvent& Event, const FPointerEvent*) override {
  if(!Reader.IsValid() || !Reader->Diary || !Reader->Diary->ReaderOpen || FMath::IsNearlyZero(Event.GetWheelDelta()))return false;
  if(Event.GetWheelDelta()<0)Reader->Diary->NextPage();else Reader->Diary->PreviousPage();
  return true;
 }
};
void UDiaryReader::NativeConstruct(){
 Super::NativeConstruct();
 if(!DiaryInput && FSlateApplication::IsInitialized()){
  DiaryInput=MakeShared<FDiaryReaderInput>(this);
  FSlateApplication::Get().RegisterInputPreProcessor(DiaryInput,0);
 }
}
void UDiaryReader::NativeDestruct(){
 if(DiaryInput && FSlateApplication::IsInitialized())FSlateApplication::Get().UnregisterInputPreProcessor(DiaryInput);
 DiaryInput.Reset();
 Super::NativeDestruct();
}
void UDiaryReader::ToggleScript(){bSimplified=!bSimplified;RefreshPage();}
bool UDiaryReader::HandleDiaryKey(const FKeyEvent& Event){
 const FKey Key=Event.GetKey();
 if(Key==EKeys::Escape||Key==EKeys::E){if(!Event.IsRepeat())CloseClicked();return true;}
 if(Key==EKeys::T){if(!Event.IsRepeat())ToggleScript();return true;}
 if(Key==EKeys::Right||Key==EKeys::D||Key==EKeys::PageDown||Key==EKeys::SpaceBar){if(!Event.IsRepeat())NextClicked();return true;}
 if(Key==EKeys::Left||Key==EKeys::A||Key==EKeys::PageUp){if(!Event.IsRepeat())PreviousClicked();return true;}
 return Key==EKeys::F;
}

TSharedRef<SWidget> UDiaryReader::RebuildWidget() {
 SetIsFocusable(true);
 if(!WidgetTree)WidgetTree=NewObject<UWidgetTree>(this,TEXT("WidgetTree"));
 UCanvasPanel* Canvas=WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),TEXT("DiaryReaderRoot"));
 WidgetTree->RootWidget=Canvas;

 UImage* Shade=WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("DiaryBackdrop"));
 if(Diary&&Diary->BackdropTexture)Shade->SetBrushFromTexture(Diary->BackdropTexture);
 else Shade->SetColorAndOpacity(FLinearColor(0.016f,0.013f,0.010f,0.78f));
 Shade->SetVisibility(ESlateVisibility::HitTestInvisible);
 UCanvasPanelSlot* ShadeSlot=Canvas->AddChildToCanvas(Shade);
 ShadeSlot->SetAnchors(FAnchors(0,0,1,1));ShadeSlot->SetOffsets(FMargin(0));

 UScaleBox* Scale=WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(),TEXT("DiaryScale"));
 Scale->SetStretch(EStretch::ScaleToFit);
 UCanvasPanelSlot* ScaleSlot=Canvas->AddChildToCanvas(Scale);
 ScaleSlot->SetAnchors(FAnchors(0.035f,0.028f,0.965f,0.972f));ScaleSlot->SetOffsets(FMargin(0));

 USizeBox* Stage=WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("DiaryStage"));
 Stage->SetWidthOverride(800.f);Stage->SetHeightOverride(1070.f);
 Scale->SetContent(Stage);
 UVerticalBox* Column=WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("DiaryColumn"));
 Stage->SetContent(Column);

 auto MakeText=[this](const FString& Name,float Size,const FLinearColor& Color,bool bHandwriting) {
  UTextBlock* Label=WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),FName(*Name));
  FSlateFontInfo Font=Label->GetFont();
  if(bHandwriting&&Diary&&Diary->HandwritingFont){Font.FontObject=Diary->HandwritingFont;Font.TypefaceFontName=TEXT("Regular");}
  Font.Size=Size;Label->SetFont(Font);Label->SetColorAndOpacity(FSlateColor(Color));
  Label->SetVisibility(ESlateVisibility::HitTestInvisible);
  return Label;
  };
 auto MakeRounded=[this](const FString& Name,const FLinearColor& Fill,float Radius,const FLinearColor& Outline,float OutlineWidth) {
  UBorder* Box=WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(),FName(*Name));
  Box->SetBrush(FSlateRoundedBoxBrush(Fill,Radius,Outline,OutlineWidth));
  Box->SetPadding(FMargin(0));
  Box->SetVisibility(ESlateVisibility::HitTestInvisible);
  return Box;
  };

 // ---------- spiral notebook, open on one page only (portrait, like the desk model) ----------
 USizeBox* NotebookBox=WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),TEXT("DiaryNotebookBox"));
 NotebookBox->SetWidthOverride(800.f);NotebookBox->SetHeightOverride(980.f);
 Column->AddChildToVerticalBox(NotebookBox)->SetHorizontalAlignment(HAlign_Center);
 UCanvasPanel* Notebook=WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),TEXT("DiaryNotebook"));
 Notebook->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
 NotebookBox->SetContent(Notebook);
 FWidgetTransform Tilt;Tilt.Angle=-0.9f;Tilt.Translation=FVector2D(0.f,-2.f);
 Notebook->SetRenderTransform(Tilt);Notebook->SetRenderTransformPivot(FVector2D(0.5f,0.5f));

 auto Place=[&Notebook](UWidget* Widget,float X,float Y,float Width,float Height) {
  UCanvasPanelSlot* Slot=Notebook->AddChildToCanvas(Widget);
  Slot->SetPosition(FVector2D(X,Y));Slot->SetSize(FVector2D(Width,Height));
  return Slot;
  };

 // Baked, photo-like book underlay, or the vector fallback for actors without one.
 if(Diary&&Diary->BookBaseTexture){
  UImage* Base=WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("DiaryBookBase"));
  Base->SetBrushFromTexture(Diary->BookBaseTexture);
  Base->SetVisibility(ESlateVisibility::HitTestInvisible);
  Place(Base,0.f,0.f,800.f,980.f);
 } else {
  Place(MakeRounded(TEXT("DiaryShadowFar"),FLinearColor(0,0,0,0.10f),28.f,FLinearColor::Transparent,0.f),30.f,36.f,760.f,940.f);
  Place(MakeRounded(TEXT("DiaryShadowNear"),FLinearColor(0,0,0,0.22f),22.f,FLinearColor::Transparent,0.f),25.f,28.f,760.f,940.f);
  Place(MakeRounded(TEXT("DiaryLeatherCover"),FLinearColor(0.150f,0.080f,0.052f,1.f),20.f,FLinearColor(0.030f,0.018f,0.010f,0.9f),2.f),20.f,20.f,760.f,940.f);
  Place(MakeRounded(TEXT("DiarySpine"),FLinearColor(0.082f,0.044f,0.029f,1.f),18.f,FLinearColor(0.030f,0.018f,0.010f,0.75f),1.5f),20.f,20.f,62.f,940.f);
  Place(MakeRounded(TEXT("DiaryStackBack"),FLinearColor(0.70f,0.66f,0.55f,1.f),7.f,FLinearColor(0.36f,0.30f,0.22f,0.5f),1.f),88.f,48.f,668.f,896.f);
  Place(MakeRounded(TEXT("DiaryStackMid"),FLinearColor(0.82f,0.78f,0.66f,1.f),7.f,FLinearColor(0.40f,0.33f,0.24f,0.45f),1.f),84.f,43.f,668.f,896.f);
  Place(MakeRounded(TEXT("DiaryStackFront"),FLinearColor(0.90f,0.86f,0.74f,1.f),7.f,FLinearColor(0.42f,0.35f,0.25f,0.4f),1.f),82.f,40.f,668.f,896.f);
 }

 UOverlay* PageHolder=WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(),TEXT("DiaryPageArea"));
 PageHolder->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
 Place(PageHolder,80.f,38.f,668.f,896.f);

 auto BuildPage=[this,&MakeText,&MakeRounded](FDiaryPageWidgets& P,const FString& Tag) {
  UOverlay* Layer=WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(),FName(*(TEXT("DiaryPage")+Tag)));
  P.Layer=Layer;Layer->SetVisibility(ESlateVisibility::HitTestInvisible);
  UImage* Paper=WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(),FName(*(TEXT("DiaryPaper")+Tag)));
  if(Diary&&Diary->PaperTexture)Paper->SetBrushFromTexture(Diary->PaperTexture);
  else Paper->SetColorAndOpacity(PaperFallback);
  Paper->SetVisibility(ESlateVisibility::HitTestInvisible);
  UOverlaySlot* PaperSlot=Layer->AddChildToOverlay(Paper);
  PaperSlot->SetHorizontalAlignment(HAlign_Fill);PaperSlot->SetVerticalAlignment(VAlign_Fill);

  // binding shadow along the spiral edge of the sheet
  for(int32 Strip=0;Strip<2;++Strip){
   USizeBox* BindSize=WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),FName(*FString::Printf(TEXT("DiaryBindSize%s%d"),*Tag,Strip)));
   BindSize->SetWidthOverride(Strip==0?26.f:8.f);
   UImage* Bind=WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(),FName(*FString::Printf(TEXT("DiaryBind%s%d"),*Tag,Strip)));
   Bind->SetColorAndOpacity(Strip==0?FLinearColor(0,0,0,0.050f):FLinearColor(0,0,0,0.11f));
   Bind->SetVisibility(ESlateVisibility::HitTestInvisible);
   BindSize->SetContent(Bind);
   UOverlaySlot* BindSlot=Layer->AddChildToOverlay(BindSize);
   BindSlot->SetHorizontalAlignment(HAlign_Left);BindSlot->SetVerticalAlignment(VAlign_Fill);
   BindSlot->SetPadding(FMargin(Strip==0?0.f:18.f,0,0,0));
  }

  // ruled paper, punched holes and a faint margin line
  UCanvasPanel* Decor=WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),FName(*(TEXT("DiaryDecor")+Tag)));
  Decor->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
  UOverlaySlot* DecorSlot=Layer->AddChildToOverlay(Decor);
  DecorSlot->SetHorizontalAlignment(HAlign_Fill);DecorSlot->SetVerticalAlignment(VAlign_Fill);
  for(int32 Line=0;Line<19;++Line){
   UImage* Rule=WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(),FName(*FString::Printf(TEXT("DiaryRule%s%d"),*Tag,Line)));
   Rule->SetColorAndOpacity(FLinearColor(0.32f,0.24f,0.15f,0.075f));Rule->SetVisibility(ESlateVisibility::HitTestInvisible);
   UCanvasPanelSlot* RuleSlot=Decor->AddChildToCanvas(Rule);
   RuleSlot->SetPosition(FVector2D(22.f,198.f+Line*36.f));RuleSlot->SetSize(FVector2D(624.f,1.2f));
  }
  UImage* Margin=WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(),FName(*(TEXT("DiaryMargin")+Tag)));
  Margin->SetColorAndOpacity(FLinearColor(0.46f,0.22f,0.16f,0.10f));Margin->SetVisibility(ESlateVisibility::HitTestInvisible);
  UCanvasPanelSlot* MarginSlot=Decor->AddChildToCanvas(Margin);
  MarginSlot->SetPosition(FVector2D(50.f,150.f));MarginSlot->SetSize(FVector2D(1.2f,716.f));
  for(int32 HoleIndex=0;HoleIndex<13;++HoleIndex){
   UBorder* Hole=MakeRounded(FString::Printf(TEXT("DiaryHole%s%d"),*Tag,HoleIndex),FLinearColor(0.10f,0.07f,0.045f,0.62f),5.f,FLinearColor::Transparent,0.f);
   UCanvasPanelSlot* HoleSlot=Decor->AddChildToCanvas(Hole);
   HoleSlot->SetPosition(FVector2D(3.f,44.5f+HoleIndex*66.f));HoleSlot->SetSize(FVector2D(11.f,15.f));
  }

  UBorder* Content=WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(),FName(*(TEXT("DiaryContent")+Tag)));
  Content->SetBrushColor(FLinearColor::Transparent);Content->SetPadding(FMargin(64,38,52,28));
  Content->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
  UOverlaySlot* ContentSlot=Layer->AddChildToOverlay(Content);
  ContentSlot->SetHorizontalAlignment(HAlign_Fill);ContentSlot->SetVerticalAlignment(VAlign_Fill);
  UVerticalBox* Lines=WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),FName(*(TEXT("DiaryLines")+Tag)));
  Content->SetContent(Lines);

  UHorizontalBox* Header=WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),FName(*(TEXT("DiaryHeader")+Tag)));
  Lines->AddChildToVerticalBox(Header)->SetPadding(FMargin(0,0,0,2));
  P.Title=MakeText(FString(TEXT("DiaryTitle"))+Tag,30.f,Ink,true);P.Title->SetText(FText::FromString(TEXT("日記")));
  Header->AddChildToHorizontalBox(P.Title)->SetVerticalAlignment(VAlign_Bottom);
  USpacer* HeaderSpacer=WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass(),FName(*(TEXT("DiaryHeadSpacer")+Tag)));
  HeaderSpacer->SetSize(FVector2D(0,0));
  Header->AddChildToHorizontalBox(HeaderSpacer)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
  P.StampBorder=WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(),FName(*(TEXT("DiarySeal")+Tag)));
  P.StampBorder->SetBrush(FSlateRoundedBoxBrush(SealRed,3.f));
  P.StampBorder->SetPadding(FMargin(9,3,9,3));P.StampBorder->SetVisibility(ESlateVisibility::HitTestInvisible);
  P.Stamp=MakeText(FString(TEXT("DiarySealText"))+Tag,13.f,FLinearColor(0.96f,0.91f,0.79f,1.f),true);
  P.Stamp->SetText(FText::FromString(TEXT("一九九七")));
  P.StampBorder->SetContent(P.Stamp);
  Header->AddChildToHorizontalBox(P.StampBorder)->SetVerticalAlignment(VAlign_Center);

  P.Date=MakeText(FString(TEXT("DiaryDate"))+Tag,24.f,Ink,true);
  Lines->AddChildToVerticalBox(P.Date);
  USizeBox* DividerSize=WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),FName(*(TEXT("DiaryDividerSize")+Tag)));
  DividerSize->SetHeightOverride(2.f);
  P.Divider=WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(),FName(*(TEXT("DiaryDivider")+Tag)));
  P.Divider->SetColorAndOpacity(FLinearColor(0.26f,0.17f,0.10f,0.30f));
  DividerSize->SetContent(P.Divider);
  Lines->AddChildToVerticalBox(DividerSize)->SetPadding(FMargin(0,8,0,0));

  P.Body=MakeText(FString(TEXT("DiaryBody"))+Tag,21.f,Ink,true);
  P.Body->SetAutoWrapText(true);P.Body->SetLineHeightPercentage(1.30f);
  UVerticalBoxSlot* BodySlot=Lines->AddChildToVerticalBox(P.Body);
  BodySlot->SetPadding(FMargin(0,10,0,0));BodySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));BodySlot->SetVerticalAlignment(VAlign_Top);
  P.PageNumber=MakeText(FString(TEXT("DiaryPageNumber"))+Tag,16.f,FaintInk,true);
  Lines->AddChildToVerticalBox(P.PageNumber)->SetPadding(FMargin(0,6,0,0));

  // Baked page art sits above the fallback text tree and hides it when assigned.
  P.PageImage=WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(),FName(*(TEXT("DiaryPageImage")+Tag)));
  P.PageImage->SetVisibility(ESlateVisibility::Collapsed);
  UOverlaySlot* PageImageSlot=Layer->AddChildToOverlay(P.PageImage);
  PageImageSlot->SetHorizontalAlignment(HAlign_Fill);PageImageSlot->SetVerticalAlignment(VAlign_Fill);

  // wet-paper shading layer used while this sheet turns
  P.Shadow=WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(),FName(*(TEXT("DiaryShadow")+Tag)));
  P.Shadow->SetColorAndOpacity(FLinearColor(0,0,0,0.f));P.Shadow->SetVisibility(ESlateVisibility::Collapsed);
  UOverlaySlot* ShadowSlot=Layer->AddChildToOverlay(P.Shadow);
  ShadowSlot->SetHorizontalAlignment(HAlign_Fill);ShadowSlot->SetVerticalAlignment(VAlign_Fill);
  USizeBox* EdgeSize=WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),FName(*(TEXT("DiaryEdgeSize")+Tag)));
  EdgeSize->SetWidthOverride(7.f);
  P.Edge=WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(),FName(*(TEXT("DiaryEdge")+Tag)));
  P.Edge->SetColorAndOpacity(FLinearColor(1.f,0.94f,0.80f,0.5f));P.Edge->SetVisibility(ESlateVisibility::Collapsed);
  EdgeSize->SetContent(P.Edge);
  UOverlaySlot* EdgeSlot=Layer->AddChildToOverlay(EdgeSize);
  EdgeSlot->SetHorizontalAlignment(HAlign_Right);EdgeSlot->SetVerticalAlignment(VAlign_Fill);
  Layer->SetRenderTransformPivot(FVector2D(0.f,0.5f));
 };

 BuildPage(PageA,TEXT("A"));
 BuildPage(PageB,TEXT("B"));
 if(PageA.Layer){UOverlaySlot* S=PageHolder->AddChildToOverlay(PageA.Layer);S->SetHorizontalAlignment(HAlign_Fill);S->SetVerticalAlignment(VAlign_Fill);}
 if(PageB.Layer){UOverlaySlot* S=PageHolder->AddChildToOverlay(PageB.Layer);S->SetHorizontalAlignment(HAlign_Fill);S->SetVerticalAlignment(VAlign_Fill);PageB.Layer->SetVisibility(ESlateVisibility::Collapsed);}

 // metal spiral rings straddle the spine and the punched holes of the page
 if(Diary&&Diary->RingsTexture){
  UImage* Rings=WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("DiaryRingsOverlay"));
  Rings->SetBrushFromTexture(Diary->RingsTexture);
  Rings->SetVisibility(ESlateVisibility::HitTestInvisible);
  Place(Rings,0.f,0.f,800.f,980.f);
 } else {
  for(int32 RingIndex=0;RingIndex<13;++RingIndex){
   const float RingY=82.f+RingIndex*66.f;
   Place(MakeRounded(FString::Printf(TEXT("DiaryRingShadow%d"),RingIndex),FLinearColor(0,0,0,0.22f),8.f,FLinearColor::Transparent,0.f),65.f,RingY+3.f,36.f,16.f);
   Place(MakeRounded(FString::Printf(TEXT("DiaryRing%d"),RingIndex),FLinearColor(0.f,0.f,0.f,0.f),8.f,FLinearColor(0.80f,0.77f,0.70f,0.92f),2.f),64.f,RingY,36.f,16.f);
   Place(MakeRounded(FString::Printf(TEXT("DiaryRingHi%d"),RingIndex),FLinearColor(0.f,0.f,0.f,0.f),6.f,FLinearColor(1.f,0.97f,0.90f,0.28f),1.f),67.f,RingY+2.f,30.f,12.f);
  }
 }

 // ---------- controls under the notebook ----------
 auto CreateButton=[this,&MakeText](const FString& Name,const FString& Caption,TObjectPtr<UTextBlock>& OutLabel) {
  UButton* Button=WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(),FName(*Name));
  Button->SetStyle(MakeButtonStyle());
  OutLabel=MakeText(Name+TEXT("Label"),21.f,Cream,false);
  OutLabel->SetText(FText::FromString(Caption));
  Button->AddChild(OutLabel);
  return Button;
  };
 UHorizontalBox* Controls=WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(),TEXT("DiaryControls"));
 Column->AddChildToVerticalBox(Controls)->SetPadding(FMargin(0,12,0,0));
 Previous=CreateButton(TEXT("DiaryPrevious"),TEXT("‹ 上一頁"),PreviousLabel);
 Previous->OnClicked.AddDynamic(this,&UDiaryReader::PreviousClicked);
 UHorizontalBoxSlot* PrevSlot=Controls->AddChildToHorizontalBox(Previous);
 PrevSlot->SetPadding(FMargin(8,0,0,0));PrevSlot->SetVerticalAlignment(VAlign_Center);
 USpacer* LeftSpacer=WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass(),TEXT("DiarySpaceLeft"));
 LeftSpacer->SetSize(FVector2D(0,0));Controls->AddChildToHorizontalBox(LeftSpacer)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
 Counter=MakeText(TEXT("DiaryCounter"),22.f,Cream,false);Counter->SetJustification(ETextJustify::Center);
 UHorizontalBoxSlot* CounterSlot=Controls->AddChildToHorizontalBox(Counter);
 CounterSlot->SetVerticalAlignment(VAlign_Center);CounterSlot->SetHorizontalAlignment(HAlign_Center);
 USpacer* RightSpacer=WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass(),TEXT("DiarySpaceRight"));
 RightSpacer->SetSize(FVector2D(0,0));Controls->AddChildToHorizontalBox(RightSpacer)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
 Next=CreateButton(TEXT("DiaryNext"),TEXT("下一頁 ›"),NextLabel);
 Next->OnClicked.AddDynamic(this,&UDiaryReader::NextClicked);
 UHorizontalBoxSlot* NextSlot=Controls->AddChildToHorizontalBox(Next);
 NextSlot->SetPadding(FMargin(0,0,12,0));NextSlot->SetVerticalAlignment(VAlign_Center);
 TObjectPtr<UTextBlock> CloseLabel=nullptr;
 CloseButton=CreateButton(TEXT("DiaryClose"),TEXT("合上日記"),CloseLabel);
 CloseButton->OnClicked.AddDynamic(this,&UDiaryReader::CloseClicked);
 UHorizontalBoxSlot* CloseSlot=Controls->AddChildToHorizontalBox(CloseButton);
 CloseSlot->SetPadding(FMargin(0,0,8,0));CloseSlot->SetVerticalAlignment(VAlign_Center);

 auto* HintRow=WidgetTree->ConstructWidget<UHorizontalBox>();
 for(const TCHAR* Token : {TEXT("←"),TEXT("→"),TEXT("翻頁　·　滑鼠滾輪　·"),TEXT("T"),TEXT("切換繁簡　·"),TEXT("E"),TEXT("/"),TEXT("ESC"),TEXT("合上日記")})
 {
  const bool Key=(FCString::Strlen(Token)==1 && *Token!='/') || FCString::Strcmp(Token,TEXT("ESC"))==0;
  JiwuKeyUI::Add(WidgetTree,HintRow,Token,Key,15);
 }
 auto* HintSlot=Column->AddChildToVerticalBox(HintRow);
 HintSlot->SetHorizontalAlignment(HAlign_Center);
 HintSlot->SetPadding(FMargin(0,8,0,0));

 FinishFlip();
 ApplyContent(PageA,Diary?Diary->CurrentPage:0);
 UpdateControls();
 return Super::RebuildWidget();
}

void UDiaryReader::ApplyContent(FDiaryPageWidgets& P,int32 Index) {
 if(!Diary)return;
 const bool bWritten=Index>=0&&Index<WrittenPages;
 UTexture2D* PageTex=Diary->PageTextures.IsValidIndex(Index)?Diary->PageTextures[Index]:nullptr;
 if(bSimplified && Diary->SimplifiedPageTextures.IsValidIndex(Index) && Diary->SimplifiedPageTextures[Index])PageTex=Diary->SimplifiedPageTextures[Index];
 const bool bBaked=P.PageImage&&PageTex;
 if(P.PageImage){
  if(bBaked){P.PageImage->SetBrushFromTexture(PageTex);P.PageImage->SetVisibility(ESlateVisibility::HitTestInvisible);}
  else P.PageImage->SetVisibility(ESlateVisibility::Collapsed);
 }
 const ESlateVisibility Written=bBaked?ESlateVisibility::Collapsed:(bWritten?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
 if(P.Title)P.Title->SetVisibility(Written);
 if(P.StampBorder)P.StampBorder->SetVisibility(Written);
 if(P.Date){P.Date->SetText(FText::FromString(bWritten?Diary->GetPageDateAt(Index):FString()));P.Date->SetVisibility(Written);}
 if(P.Divider)P.Divider->SetVisibility(Written);
 if(P.Body){P.Body->SetText(FText::FromString(bWritten?Diary->GetPageBodyAt(Index):FString()));P.Body->SetVisibility(Written);}
 if(P.PageNumber){
  P.PageNumber->SetText(FText::FromString(bWritten?FString::Printf(TEXT("— %d —"),Index+1):FString()));
  P.PageNumber->SetVisibility(Written);
 }
}
void UDiaryReader::UpdateControls() {
 if(!Diary)return;
 const bool bPrev=Diary->CurrentPage>0;
 const bool bNext=Diary->CurrentPage<TotalPages-1;
 if(Counter)Counter->SetText(FText::FromString(FString::Printf(TEXT("第 %d 頁 · 共 %d 頁"),Diary->CurrentPage+1,TotalPages)));
 if(Previous)Previous->SetIsEnabled(bPrev);
 if(Next)Next->SetIsEnabled(bNext);
 if(PreviousLabel)PreviousLabel->SetColorAndOpacity(FSlateColor(FLinearColor(Cream.R,Cream.G,Cream.B,bPrev?Cream.A:0.28f)));
 if(NextLabel)NextLabel->SetColorAndOpacity(FSlateColor(FLinearColor(Cream.R,Cream.G,Cream.B,bNext?Cream.A:0.28f)));
}
void UDiaryReader::FinishFlip() {
 FlipTime=-1.f;FlipDirection=0;
 if(PageB.Layer){PageB.Layer->SetRenderTransform(FWidgetTransform());PageB.Layer->SetVisibility(ESlateVisibility::Collapsed);}
 if(PageB.Shadow){PageB.Shadow->SetColorAndOpacity(FLinearColor(0,0,0,0));PageB.Shadow->SetVisibility(ESlateVisibility::Collapsed);}
 if(PageB.Edge){PageB.Edge->SetVisibility(ESlateVisibility::Collapsed);}
}
void UDiaryReader::ApplyFlipTransform(float T) {
 if(!PageB.Layer)return;
 const float Smooth=T*T*(3.f-2.f*T);
 const float Lift=FMath::Sin(PI*T);
 const float ScaleX=FlipDirection>=0?FMath::Lerp(1.f,0.002f,Smooth):FMath::Lerp(0.002f,1.f,Smooth);
 FWidgetTransform Transform;
 Transform.Scale=FVector2D(ScaleX,1.f+0.012f*Lift);
 Transform.Angle=FlipDirection>=0?(-2.0f*Smooth):(-2.0f*(1.f-Smooth));
 Transform.Translation=FVector2D(0.f,-6.f*Lift);
 PageB.Layer->SetRenderTransform(Transform);
 if(PageB.Shadow){PageB.Shadow->SetVisibility(ESlateVisibility::HitTestInvisible);PageB.Shadow->SetColorAndOpacity(FLinearColor(0,0,0,0.42f*Lift));}
 if(PageB.Edge){PageB.Edge->SetVisibility(ESlateVisibility::HitTestInvisible);PageB.Edge->SetColorAndOpacity(FLinearColor(1.f,0.94f,0.80f,0.12f+0.55f*Lift));}
}
void UDiaryReader::RefreshPage() {
 if(!Diary)return;
 FinishFlip();
 ApplyContent(PageA,Diary->CurrentPage);
 UpdateControls();
}
void UDiaryReader::AnimateToPage(int32 FromPage,int32 ToPage,int32 Direction) {
 if(!Diary)return;
 FinishFlip();
 ApplyContent(PageA,ToPage);
 ApplyContent(PageB,Direction>0?FromPage:ToPage);
 UpdateControls();
 FlipDirection=Direction>0?1:-1;
 FlipTime=0.f;
 if(PageB.Layer)PageB.Layer->SetVisibility(ESlateVisibility::HitTestInvisible);
 ApplyFlipTransform(0.f);
}
void UDiaryReader::TickFlip(float DeltaSeconds) {
 if(FlipTime<0.f||!PageB.Layer)return;
 FlipTime+=DeltaSeconds;
 const float T=FMath::Clamp(FlipTime/FlipDuration,0.f,1.f);
 ApplyFlipTransform(T);
 if(FlipTime>=FlipDuration)FinishFlip();
}
void UDiaryReader::PreviousClicked(){if(Diary)Diary->PreviousPage();SetKeyboardFocus();}
void UDiaryReader::NextClicked(){if(Diary)Diary->NextPage();SetKeyboardFocus();}
void UDiaryReader::CloseClicked(){if(Diary)Diary->CloseDiary();}
FReply UDiaryReader::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event) {
 if(HandleDiaryKey(Event))return FReply::Handled();
 return Super::NativeOnPreviewKeyDown(Geometry,Event);
}
FReply UDiaryReader::NativeOnMouseWheel(const FGeometry&,const FPointerEvent& Event) {
 if(Event.GetWheelDelta()<0)NextClicked();else if(Event.GetWheelDelta()>0)PreviousClicked();return FReply::Handled();
}

ADiaryInspection::ADiaryInspection(){
 for(int32 Page=1;Page<=5;++Page){
  ConstructorHelpers::FObjectFinder<UTexture2D> Simple(*FString::Printf(TEXT("/Game/Gameplay/Diary/Style08/T_DiarySimple_%d.T_DiarySimple_%d"),Page,Page));
  SimplifiedPageTextures.Add(Simple.Object);
 }
 PrimaryActorTick.bCanEverTick=true;SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("DiaryPosition")));}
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
 InteractionBox->ComponentTags.AddUnique(TEXT("JiwuDiaryPickup"));
 TaskRecorded=TaskFunction(TEXT("WasCompleted"));
 if(!bUseNativeInteraction)
  if(auto Viewport=GetWorld()->GetGameViewport()) {
   Prompt=SNew(SVerticalBox).Visibility(EVisibility::Collapsed)
    +SVerticalBox::Slot().FillHeight(1)[SNew(SSpacer)]
    +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,64)
    [SNew(SHorizontalBox)
     +SHorizontalBox::Slot().AutoWidth()
     [SNew(SBox).WidthOverride(44).HeightOverride(44)
      [SNew(SBorder).BorderImage(&JiwuKeyUI::Outline()).Padding(0).HAlign(HAlign_Center).VAlign(VAlign_Center)
       [SNew(STextBlock).Text(FText::FromString(TEXT("E"))).Font(JiwuKeyUI::Regular(21)).ColorAndOpacity(FLinearColor::White)]]]
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10,0,0,0)
     [SNew(STextBlock).Text(FText::FromString(TEXT("翻閱日記"))).Font(JiwuKeyUI::Regular(22)).ColorAndOpacity(FLinearColor::White)]];
   Viewport->AddViewportWidgetContent(Prompt.ToSharedRef(),80);
  }
}
bool ADiaryInspection::IsWithinInteractionRange() const {
 if(!Controller || !Controller->GetPawn() || !DiaryActor)return false;
 const FVector Target=InteractionBox?InteractionBox->GetComponentLocation():DiaryActor->GetActorLocation();
 const FVector Delta=Controller->GetPawn()->GetActorLocation()-Target;
 return Delta.SizeSquared2D()<=FMath::Square(FMath::Min(InteractionDistance,150.f)) && FMath::Abs(Delta.Z)<=150.f;
}
bool ADiaryInspection::IsLookingAtDiary() const {
 if(!IsWithinInteractionRange())return false;
 FVector Start;FRotator Rotation;Controller->GetPlayerViewPoint(Start,Rotation);
 FCollisionQueryParams Params;Params.AddIgnoredActor(Controller->GetPawn());Params.AddIgnoredActor(this);
 FHitResult Hit;
 return GetWorld()->LineTraceSingleByChannel(Hit,Start,Start+Rotation.Vector()*InteractionDistance,ECC_Visibility,Params)&&Hit.GetActor()==DiaryActor;
}
void ADiaryInspection::Tick(float DeltaSeconds) {
 Super::Tick(DeltaSeconds);
 ReopenDelay=FMath::Max(0.f,ReopenDelay-DeltaSeconds);
 if(!Controller)Controller=UGameplayStatics::GetPlayerController(this,0);
 if(ReaderOpen&&Reader)Reader->TickFlip(DeltaSeconds);
 if(bUseNativeInteraction)return;
 const bool Looking=!ReaderOpen&&Controller&&!Controller->IsLookInputIgnored()&&IsLookingAtDiary();
 if(Prompt)Prompt->SetVisibility(Looking?EVisibility::HitTestInvisible:EVisibility::Collapsed);
 if(Looking&&ReopenDelay<=0&&Controller->WasInputKeyJustPressed(EKeys::E))OpenDiary();
}
bool ADiaryInspection::OpenDiary() {
 if(ReaderOpen||!Controller||!DiaryActor||!IsWithinInteractionRange()||Controller->IsLookInputIgnored()||ReopenDelay>0)return false;
 CurrentPage=0;ReadPageMask|=1;ReaderOpen=true;
 RestoreCursor=Controller->bShowMouseCursor;
 SuppressedLook=!Controller->IsLookInputIgnored();SuppressedMove=!Controller->IsMoveInputIgnored();
 if(SuppressedLook)Controller->SetIgnoreLookInput(true);if(SuppressedMove)Controller->SetIgnoreMoveInput(true);
 Reader=CreateWidget<UDiaryReader>(Controller,UDiaryReader::StaticClass());Reader->Diary=this;Reader->AddToViewport(300);
 FInputModeGameAndUI Mode;Mode.SetWidgetToFocus(Reader->TakeWidget()).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetHideCursorDuringCapture(false);
 Controller->SetInputMode(Mode);Controller->bShowMouseCursor=true;Reader->SetKeyboardFocus();
 return true;
}
FString ADiaryInspection::GetPageDate() const{return GetPageDateAt(CurrentPage);}
FString ADiaryInspection::GetPageBody() const{return GetPageBodyAt(CurrentPage);}
FString ADiaryInspection::GetPageDateAt(int32 Page) const{return Page>=0&&Page<WrittenPages?Dates[Page]:FString();}
FString ADiaryInspection::GetPageBodyAt(int32 Page) const{return Page>=0&&Page<WrittenPages?Entries[Page]:FString();}
void ADiaryInspection::ChangePage(int32 Page) {
 if(!ReaderOpen||Page<0||Page>=TotalPages||Page==CurrentPage)return;
 const int32 OldPage=CurrentPage;
 CurrentPage=Page;if(Page<WrittenPages)ReadPageMask|=1<<Page;
 if(!PageSounds.IsEmpty())if(auto Sound=PageSounds[PageFlipCount%PageSounds.Num()])UGameplayStatics::PlaySound2D(this,Sound,.56f,.96f+.04f*(PageFlipCount%3));
 ++PageFlipCount;if(Reader)Reader->AnimateToPage(OldPage,CurrentPage,CurrentPage>OldPage?1:-1);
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
