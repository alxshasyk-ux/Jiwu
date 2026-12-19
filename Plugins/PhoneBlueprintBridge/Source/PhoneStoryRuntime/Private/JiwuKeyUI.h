#pragma once
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/Font.h"
#include "Styling/CoreStyle.h"

namespace JiwuKeyUI
{
inline FSlateFontInfo Regular(int32 Size)
{
 auto Font=FCoreStyle::GetDefaultFontStyle("Regular",Size);
 if(auto* Face=LoadObject<UFont>(nullptr,TEXT("/Game/Gameplay/UI/Inspect/SimplifiedChinese/SourceHanSansSC-Regular_Font.SourceHanSansSC-Regular_Font")))
 {
  Font.FontObject=Face;
  Font.TypefaceFontName=TEXT("Default");
 }
 return Font;
}
inline const FSlateRoundedBoxBrush& Outline()
{
 static const FSlateRoundedBoxBrush Brush(FLinearColor::Transparent,4.f,FLinearColor::White,2.f);
 return Brush;
}
inline UTextBlock* Add(UWidgetTree* Tree,UHorizontalBox* Row,const TCHAR* Caption,bool Key,int32 Size)
{
 auto* Text=Tree->ConstructWidget<UTextBlock>();
 Text->SetText(FText::FromString(Caption));
 const bool LetterKey = Key && FChar::IsAlpha(Caption[0]) && Caption[0] < 128;
 Text->SetFont(Regular(LetterKey ? Size-1 : Size));
 Text->SetColorAndOpacity(FSlateColor(FLinearColor::White));
 Text->SetJustification(ETextJustify::Center);
 UWidget* Item=Text;
 if(Key)
 {
  auto* Frame=Tree->ConstructWidget<UBorder>();
  Frame->SetBrush(Outline());
  Frame->SetContent(Text);
  Frame->SetPadding(FMargin(0));
  Frame->SetHorizontalAlignment(HAlign_Center);
  Frame->SetVerticalAlignment(VAlign_Center);
  auto* Box=Tree->ConstructWidget<USizeBox>();
  Box->SetContent(Frame);
  Box->SetWidthOverride(Size*(FCString::Strlen(Caption)>1?2.9f:2.f));
  Box->SetHeightOverride(Size*2.f);
  Item=Box;
 }
 auto* Cell=Row->AddChildToHorizontalBox(Item);
 Cell->SetVerticalAlignment(VAlign_Center);
 Cell->SetPadding(FMargin(Size*.15f,0));
 return Text;
}
}
