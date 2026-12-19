#include "MenuMovieSubsystem.h"
#include "Blueprint/GameViewportSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Components/Image.h"
#include "Components/WidgetSwitcher.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "Misc/Paths.h"

void UMenuMovieSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
 Super::Initialize(Collection);
 if (auto* Viewport = UGameViewportSubsystem::Get())
 {
  Viewport->OnWidgetAdded.AddUObject(this, &UMenuMovieSubsystem::Added);
  Viewport->OnWidgetRemoved.AddUObject(this, &UMenuMovieSubsystem::Removed);
 }
}

void UMenuMovieSubsystem::Deinitialize()
{
 if (auto* Viewport = UGameViewportSubsystem::Get())
 {
  Viewport->OnWidgetAdded.RemoveAll(this);
  Viewport->OnWidgetRemoved.RemoveAll(this);
 }
 FTSTicker::GetCoreTicker().RemoveTicker(Ticker);
 Stop();
 Super::Deinitialize();
}

void UMenuMovieSubsystem::Added(UWidget* Widget, ULocalPlayer*)
{
 auto* W = Cast<UUserWidget>(Widget);
 if (!W || W->GetWorld()!=GetWorld()) return;
 const auto Type = W->GetClass()->GetFName();
 if (Type!=TEXT("WBP_JiwuMenu_C") && Type!=TEXT("WBP_MainMenu110_C")) return;
 FTSTicker::GetCoreTicker().RemoveTicker(Ticker);
 Stop();
 Menu = W;
 // Menus may pause the game world. Follow the active page on the real-time ticker.
 Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UMenuMovieSubsystem::Update));
}

void UMenuMovieSubsystem::Removed(UWidget* Widget)
{
 if (Widget!=Menu.Get()) return;
 FTSTicker::GetCoreTicker().RemoveTicker(Ticker);
 Menu.Reset();
 Stop();
}

bool UMenuMovieSubsystem::Update(float)
{
 auto* Root = Menu.Get();
 UUserWidget* Main = Root;
 if (Root && Root->GetClass()->GetFName()==TEXT("WBP_JiwuMenu_C"))
 {
  auto* Pages = Cast<UWidgetSwitcher>(Root->GetWidgetFromName(TEXT("Pages")));
  Main = Pages && Pages->GetActiveWidget()==Root->GetWidgetFromName(TEXT("Main"))
   ? Cast<UUserWidget>(Root->GetWidgetFromName(TEXT("UploadedMainMenu"))) : nullptr;
 }
 if (!Main || !Root->IsVisible() || !Main->IsVisible())
 {
  Stop();
  return Root!=nullptr;
 }
 if (!Player)
 {
  auto* Image = Cast<UImage>(Main->GetWidgetFromName(TEXT("Image_27")));
  if (!Image) return true;
  Background = Image;
  Poster = Image->GetBrush().GetResourceObject();
  Player = NewObject<UMediaPlayer>(this);
  Player->PlayOnOpen = true;
  Player->SetLooping(true);
  Video = NewObject<UMediaTexture>(this);
  Video->NewStyleOutput = true;
  Video->AutoClear = false;
  Video->SetMediaPlayer(Player);
  Video->UpdateResource();
  const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Movies/JiwuMainMenu.mp4"));
  if (!Player->OpenFile(File)) UE_LOG(LogTemp, Warning, TEXT("Cannot open menu movie: %s"), *File);
 }
 if (Background.IsValid() && Player->IsPlaying() && Video->GetWidth()>2 &&
     Background->GetBrush().GetResourceObject()!=Video.Get())
 {
  Player->SetLooping(true);
  Background->SetBrushResourceObject(Video);
 }
 return true;
}

void UMenuMovieSubsystem::Stop()
{
 if (!Player) return;
 if (Background.IsValid()) Background->SetBrushResourceObject(Poster);
 Player->Close();
 Video->SetMediaPlayer(nullptr);
 Player = nullptr;
 Video = nullptr;
 Poster = nullptr;
 Background.Reset();
}
