#include "PhoneMirrorInput.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/ScrollBox.h"
#include "Components/WidgetComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Layout/ArrangedWidget.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Actor.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "UObject/UnrealType.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/SCompoundWidget.h"

namespace {
bool VisibleInTree(UWidget* Widget) {
 for(auto Parent=Widget;Parent;Parent=Parent->GetParent())if(!Parent->IsVisible())return false;
 return Widget&&Widget->GetIsEnabled();
}

class SPhoneMirrorInput : public SCompoundWidget {
public:
 SLATE_BEGIN_ARGS(SPhoneMirrorInput) {} SLATE_END_ARGS()

 void Construct(const FArguments&,AActor* InPhone,UWidgetComponent* InScreen) {
  Phone=InPhone; Screen=InScreen;
  SetVisibility(EVisibility::SelfHitTestInvisible);
  ChildSlot [SNew(SConstraintCanvas).Visibility(EVisibility::SelfHitTestInvisible)
   + SConstraintCanvas::Slot().Alignment(FVector2D::ZeroVector).Offset_Lambda([this](){return Rectangle;})
   [SAssignNew(HitArea,SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBrush"))
    .Padding(0).Visibility(EVisibility::Collapsed)]];
 }

 virtual ~SPhoneMirrorInput() override {ReleaseButton(false);SetHoveredButton(nullptr);}

 virtual void Tick(const FGeometry& Geometry,double CurrentTime,float Delta) override {
  SCompoundWidget::Tick(Geometry,CurrentTime,Delta);
  UUserWidget* Mirror=nullptr;
  if(Phone.IsValid())if(auto P=FindFProperty<FObjectPropertyBase>(Phone->GetClass(),TEXT("PhoneMIrror")))
   Mirror=Cast<UUserWidget>(P->GetObjectPropertyValue_InContainer(Phone.Get()));
  // Designer-generated image names can change; the mirror has one display image.
  UImage* Image=nullptr;
  if(Mirror&&Mirror->WidgetTree)Mirror->WidgetTree->ForEachWidget([&](UWidget* W){if(!Image)Image=Cast<UImage>(W);});
  auto Shown=Phone.IsValid()?FindFProperty<FBoolProperty>(Phone->GetClass(),TEXT("PhoneShown")):nullptr;
  const bool Visible=Shown&&Shown->GetPropertyValue_InContainer(Phone.Get())&&Mirror&&Mirror->IsVisible()&&Image&&Image->GetCachedGeometry().GetLocalSize().GetMin()>0;
  MirrorImage=Visible?Image:nullptr;
  HitArea->SetVisibility(Visible?EVisibility::Visible:EVisibility::Collapsed);
  if(Visible) {
   const auto& G=Image->GetCachedGeometry();
   const FVector2D Position=Geometry.AbsoluteToLocal(G.LocalToAbsolute(FVector2D::ZeroVector));
   const FVector2D End=Geometry.AbsoluteToLocal(G.LocalToAbsolute(G.GetLocalSize()));
   Rectangle=FMargin(Position.X,Position.Y,End.X-Position.X,End.Y-Position.Y);
  } else ReleaseButton(false);
  if(auto Source=Screen.IsValid()?Screen->GetUserWidgetObject():nullptr)
   if(auto Page=FindFProperty<FIntProperty>(Source->GetClass(),TEXT("Page")))
    if(Page->GetPropertyValue_InContainer(Source)==1&&Source->WidgetTree)
     for(int32 I=0;I<5;++I)if(auto Button=Cast<UButton>(Source->WidgetTree->FindWidget(*FString::Printf(TEXT("Row%d"),I))))Button->SetIsEnabled(true);
  SetHoveredButton(FindButton(FSlateApplication::Get().GetCursorPos()));
  if(FParse::Param(FCommandLine::Get(),TEXT("PhoneMirrorDebug"))&&CurrentTime-LastDebugTime>1.0) {
   LastDebugTime=CurrentTime;
   FString Report=FString::Printf(TEXT("cursor=%s rectangle=%f,%f,%f,%f\n"),*FSlateApplication::Get().GetCursorPos().ToString(),Rectangle.Left,Rectangle.Top,Rectangle.Right,Rectangle.Bottom);
   auto Describe=[&](const TCHAR* Name,const FGeometry& G){Report+=FString::Printf(TEXT("%s pos=%s size=%s\n"),Name,*G.LocalToAbsolute(FVector2D::ZeroVector).ToString(),*G.GetLocalSize().ToString());};
   Describe(TEXT("overlay"),HitArea->GetCachedGeometry());
   if(Image)Describe(TEXT("mirror image"),Image->GetCachedGeometry());
   if(auto Source=Screen.IsValid()?Screen->GetUserWidgetObject():nullptr)if(Source->WidgetTree) {
    Describe(TEXT("screen"),Source->GetCachedGeometry());
    Source->WidgetTree->ForEachWidget([&](UWidget* W){if(W->IsA<UButton>()||W->GetName().Contains(TEXT("Text"))) {
     Report+=FString::Printf(TEXT("%s visible=%d enabled=%d "),*W->GetName(),VisibleInTree(W),W->GetIsEnabled());Describe(TEXT("geometry"),W->GetCachedGeometry());
    }});
   }
   if(auto B=FindButton(FSlateApplication::Get().GetCursorPos()))Report+=TEXT("hit=")+B->GetName();
   FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("Validation/phone-mirror-geometry.txt")));
  }
 }

 virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& Event) override {
  if(Event.GetEffectingButton()!=EKeys::LeftMouseButton||!Inside(Event.GetScreenSpacePosition()))return FReply::Unhandled();
  ReleaseButton(false);Pressed=true;DownButton=FindButton(Event.GetScreenSpacePosition());
  if(DownButton.IsValid()) {
   OriginalStyle=DownButton->GetStyle();auto Style=OriginalStyle;
   Style.Normal=Style.Pressed;Style.Hovered=Style.Pressed;DownButton->SetStyle(Style);
   DownButton->OnPressed.Broadcast();
  }
  return FReply::Handled().CaptureMouse(SharedThis(this));
 }

 virtual FReply OnMouseButtonDoubleClick(const FGeometry& Geometry,const FPointerEvent& Event) override {
  return OnMouseButtonDown(Geometry,Event);
 }

 virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent& Event) override {
  if(Event.GetEffectingButton()!=EKeys::LeftMouseButton||!Pressed)return FReply::Unhandled();
  const bool Click=DownButton.IsValid()&&DownButton.Get()==FindButton(Event.GetScreenSpacePosition());
  ReleaseButton(Click);return FReply::Handled().ReleaseMouseCapture();
 }

 virtual FReply OnMouseMove(const FGeometry&,const FPointerEvent& Event) override {
  SetHoveredButton(FindButton(Event.GetScreenSpacePosition()));
  return Inside(Event.GetScreenSpacePosition())||Pressed?FReply::Handled():FReply::Unhandled();
 }

 virtual FReply OnMouseWheel(const FGeometry&,const FPointerEvent& Event) override {
  auto Source=Screen.IsValid()?Screen->GetUserWidgetObject():nullptr;
  if(!Inside(Event.GetScreenSpacePosition())||!Source||!Source->WidgetTree)return FReply::Unhandled();
  auto Reader=Cast<UScrollBox>(Source->WidgetTree->FindWidget(TEXT("ReaderScroll")));
  auto Page=FindFProperty<FIntProperty>(Source->GetClass(),TEXT("Page"));
  if(Page&&Page->GetPropertyValue_InContainer(Source)==3&&VisibleInTree(Reader)) {
   Reader->SetScrollOffset(FMath::Clamp(Reader->GetScrollOffset()-Event.GetWheelDelta()*48.f,0.f,FMath::Max(0.f,Reader->GetScrollOffsetOfEnd())));
  } else if(auto Function=Source->FindFunction(Event.GetWheelDelta()>0?TEXT("NavUp"):TEXT("NavDown")))Source->ProcessEvent(Function,nullptr);
  return FReply::Handled();
 }

 virtual void OnMouseCaptureLost(const FCaptureLostEvent& Event) override {
  ReleaseButton(false);SCompoundWidget::OnMouseCaptureLost(Event);
 }

private:
 bool Inside(const FVector2D& Cursor) const {
  return MirrorImage.IsValid()&&MirrorImage->GetCachedGeometry().IsUnderLocation(Cursor);
 }

 UButton* FindButton(const FVector2D& Cursor) const {
  auto Source=Screen.IsValid()?Screen->GetUserWidgetObject():nullptr;
  if(!Inside(Cursor)||!Source||!Source->WidgetTree)return nullptr;
  const auto& ImageGeometry=MirrorImage->GetCachedGeometry();
  const FVector2D UV=ImageGeometry.AbsoluteToLocal(Cursor)/ImageGeometry.GetLocalSize();
  auto Target=Screen->GetRenderTarget();
  if(!Target)return nullptr;
  const FVector2D Point=UV*FVector2D(Target->SizeX,Target->SizeY);
  auto HitLabel=[&](const TCHAR* LabelName,const TCHAR* ButtonName)->UButton* {
   auto Label=Source->WidgetTree->FindWidget(LabelName);
   auto Button=Cast<UButton>(Source->WidgetTree->FindWidget(ButtonName));
   if(!Label||!Button||!VisibleInTree(Label))return nullptr;
   const auto& G=Label->GetCachedGeometry();
   const FVector2D Top=G.LocalToAbsolute(FVector2D::ZeroVector),Bottom=G.LocalToAbsolute(G.GetLocalSize());
   const float Padding=FMath::Abs(Bottom.Y-Top.Y)*.25f;
   return Point.X>=Top.X-Padding&&Point.X<=Bottom.X+Padding&&Point.Y>=Top.Y-Padding&&Point.Y<=Bottom.Y+Padding?Button:nullptr;
  };
  if(auto Button=HitLabel(TEXT("SoftLeftText"),TEXT("SoftLeft")))return Button;
  if(auto Button=HitLabel(TEXT("SoftRightText"),TEXT("SoftRight")))return Button;
  if(auto Button=HitLabel(TEXT("ScreenUpText"),TEXT("ScreenUp")))return Button;
  if(auto Button=HitLabel(TEXT("ScreenDownText"),TEXT("ScreenDown")))return Button;
  auto Page=FindFProperty<FIntProperty>(Source->GetClass(),TEXT("Page"));
  if(Page&&Page->GetPropertyValue_InContainer(Source)==1) {
   for(int32 I=0;I<5;++I) {
    auto Label=Source->WidgetTree->FindWidget(*FString::Printf(TEXT("RowText%d"),I));
    auto Button=Cast<UButton>(Source->WidgetTree->FindWidget(*FString::Printf(TEXT("Row%d"),I)));
    if(!Label||!Button||!VisibleInTree(Label))continue;
    const auto& G=Label->GetCachedGeometry();
    const FVector2D Top=G.LocalToAbsolute(FVector2D::ZeroVector),Bottom=G.LocalToAbsolute(G.GetLocalSize());
    const float Padding=FMath::Abs(Bottom.Y-Top.Y)*.25f;
    if(Point.X>=Top.X-Padding&&Point.X<=Bottom.X+Padding&&Point.Y>=Top.Y-Padding&&Point.Y<=Bottom.Y+Padding)return Button;
   }
  }
  // The mirror displays the entire render target, not the user widget's desired
  // geometry. Use the painted hit grid so layout scale, clipping and overlapping
  // rows select the same button as the physical LCD.
  const auto Path=Screen->GetHitWidgetPath(Point,false);
  TArray<UWidget*> Widgets;Source->WidgetTree->GetAllWidgets(Widgets);
  for(int32 I=Path.Num()-1;I>=0;--I)
   for(auto Widget:Widgets)if(auto Button=Cast<UButton>(Widget))
    if(Button->GetCachedWidget()==Path[I].Widget&&VisibleInTree(Button))return Button;
  // Some legacy reader layers retain a hit-test rectangle over the lower menu
  // rows and soft keys. Their visible UMG button rectangles remain authoritative.
  for(int32 I=Widgets.Num()-1;I>=0;--I)if(auto Button=Cast<UButton>(Widgets[I]))
   if(VisibleInTree(Button)&&Button->GetCachedGeometry().IsUnderLocation(Point))return Button;
  return nullptr;
 }

 void SetHoveredButton(UButton* Button) {
  if(HoveredButton.Get()!=Button) {
   if(HoveredButton.IsValid())if(auto Slate=HoveredButton->GetCachedWidget())Slate->OnMouseLeave(FPointerEvent());
   HoveredButton=Button;
  }
  if(Button)if(auto Slate=Button->GetCachedWidget())
   if(!Slate->IsHovered())Slate->OnMouseEnter(Button->GetCachedGeometry(),FPointerEvent());
 }

 void ReleaseButton(bool Click) {
  auto Button=DownButton.Get();DownButton.Reset();Pressed=false;
  if(Button) {
   Button->SetStyle(OriginalStyle);Button->OnReleased.Broadcast();
   // Invoke the original UMG binding exactly once. The render-target image itself
   // has no Slate button path, so forwarding a virtual 3D click is insufficient.
   if(Click) {
    auto Source=Screen.IsValid()?Screen->GetUserWidgetObject():nullptr;
    auto Page=Source?FindFProperty<FIntProperty>(Source->GetClass(),TEXT("Page")):nullptr;
    const int32 Before=Page?Page->GetPropertyValue_InContainer(Source):INDEX_NONE;
    const FString Name=Button->GetName();
    const int32 MenuIndex=Name.Len()==4&&Name.StartsWith(TEXT("Row"))?Name[3]-TEXT('0'):INDEX_NONE;
    auto Selected=Source?FindFProperty<FIntProperty>(Source->GetClass(),TEXT("Selected")):nullptr;
    auto Select=Source?Source->FindFunction(TEXT("HitSoftLeft")):nullptr;
    if(Before==1&&MenuIndex>=0&&MenuIndex<5&&Selected&&Select) {
     // Every menu row must first select its own item, then invoke the same
     // action as the phone's select soft key, including the final three rows.
     Selected->SetPropertyValue_InContainer(Source,MenuIndex);Source->ProcessEvent(Select,nullptr);
    } else {
     const TCHAR* Action=Name==TEXT("SoftLeft")?TEXT("HitSoftLeft"):Name==TEXT("SoftRight")?TEXT("HitSoftRight"):Name==TEXT("ScreenUp")?TEXT("NavUp"):Name==TEXT("ScreenDown")?TEXT("NavDown"):nullptr;
     if(auto Function=Source&&Action?Source->FindFunction(Action):nullptr)Source->ProcessEvent(Function,nullptr);
     else Button->OnClicked.Broadcast();
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("PhoneMirrorDebug"))) {
     const FString Record=FString::Printf(TEXT("%s\t%d\t%d\n"),*Button->GetName(),Before,Page?Page->GetPropertyValue_InContainer(Source):INDEX_NONE);
     FFileHelper::SaveStringToFile(Record,*(FPaths::ProjectSavedDir()/TEXT("Validation/phone-mirror-clicks.tsv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
    }
   }
  }
 }

 TWeakObjectPtr<AActor> Phone;
 TWeakObjectPtr<UWidgetComponent> Screen;
 TWeakObjectPtr<UImage> MirrorImage;
 TWeakObjectPtr<UButton> HoveredButton,DownButton;
 TSharedPtr<SBorder> HitArea;
 FButtonStyle OriginalStyle;
 FMargin Rectangle;
 bool Pressed=false;
 double LastDebugTime=0;
};
}

TSharedRef<SWidget> MakePhoneMirrorInput(AActor* Phone,UWidgetComponent* Screen) {
 return SNew(SPhoneMirrorInput,Phone,Screen);
}
