#include "ThreeLoopPresentation.h"

#include "DiaryInspection.h"
#include "FourthLoopRadio.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "MediaPlayer.h"
#include "MediaSoundComponent.h"
#include "MediaTexture.h"
#include "Slate/SGameLayerManager.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void AThreeLoopPresentation::BeginDemoEnding()
{
    UWorld* World = GetWorld();
    UGameViewportClient* Viewport = World->GetGameViewport();
    DemoEndingAt = -1.0;
    if (!Viewport || DemoPlayer) return;

    StopTelevision();
    if (RoomRadio.IsValid()) RoomRadio->Stop();
    for (TActorIterator<ADiaryInspection> It(World); It; ++It)
        if (It->ReaderOpen) It->CloseDiary();

    bDemoInputWasIgnored = Viewport->IgnoreInput();
    if (APlayerController* PC = World->GetFirstPlayerController())
    {
        PC->SetShowMouseCursor(false);
        PC->SetInputMode(FInputModeGameOnly());
    }
    Viewport->SetIgnoreInput(true);
    bDemoPaused = UGameplayStatics::SetGamePaused(this, true);

    DemoPlayer = NewObject<UMediaPlayer>(this);
    DemoPlayer->PlayOnOpen = true;
    DemoPlayer->SetLooping(false);
    DemoPlayer->OnEndReached.AddDynamic(this, &AThreeLoopPresentation::OnDemoEndReached);
    DemoTexture = NewObject<UMediaTexture>(this);
    DemoTexture->NewStyleOutput = true;
    DemoTexture->AutoClear = true;
    DemoTexture->ClearColor = FLinearColor::Black;
    DemoTexture->SetMediaPlayer(DemoPlayer);
    DemoTexture->UpdateResource();

    // Keep only the non-spatial movie soundtrack running while the room is paused.
    DemoSound = NewObject<UMediaSoundComponent>(this);
    DemoSound->bAllowSpatialization = false;
    DemoSound->bIsUISound = true;
    DemoSound->PrimaryComponentTick.bTickEvenWhenPaused = true;
    DemoSound->SetMediaPlayer(DemoPlayer);
    DemoSound->RegisterComponent();
    DemoSound->Start();

    DemoBrush = MakeShared<FSlateBrush>();
    DemoBrush->SetResourceObject(DemoTexture);
    DemoOverlay = SNew(SBorder)
        .Padding(0.f)
        .Cursor(EMouseCursor::None)
        .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor::Black)
        [
            SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
            [
                SNew(SBox).WidthOverride(1920.f).HeightOverride(1080.f)
                [
                    SNew(SOverlay)
                    + SOverlay::Slot()
                    [
                        SNew(SImage).Image(DemoBrush.Get())
                        .Visibility_Lambda([this]() { return bDemoFallback ? EVisibility::Collapsed : EVisibility::Visible; })
                    ]
                    + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
                    [
                        SNew(STextBlock)
                        .Visibility_Lambda([this]() { return bDemoFallback ? EVisibility::Visible : EVisibility::Collapsed; })
                        .Justification(ETextJustify::Center)
                        .Font(FCoreStyle::GetDefaultFontStyle("Regular", 42))
                        .ColorAndOpacity(FLinearColor::White)
                        .Text(FText::FromString(TEXT("本游戏试玩结束\n\n后续敬请期待\n\n过海号敬献")))
                    ]
                ]
            ]
        ];
    Viewport->AddGameLayerWidget(DemoOverlay.ToSharedRef(), static_cast<int32>(SGameLayerManager::EGameLayerOrder::Debug) + 2);

    DemoLastProgressAt = FPlatformTime::Seconds();
    DemoLastPosition = FTimespan::Zero();
    const FString Movie = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Movies/Jiwu_401_End_Direct.mp4"));
    bDemoFallback = !DemoPlayer->OpenFile(Movie);
    UE_LOG(LogTemp, Display, TEXT("[Jiwu401] Closing at %.3f, movie requested=%d"), World->GetTimeSeconds(), !bDemoFallback);
    DemoTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &AThreeLoopPresentation::TickDemoEnding));
}

void AThreeLoopPresentation::OnDemoEndReached()
{
    bDemoFinished = true;
}

bool AThreeLoopPresentation::TickDemoEnding(float)
{
    const double Now = FPlatformTime::Seconds();
    if (!bDemoFinished)
    {
        // A missing file, decoder error or stalled player must not strand the player in a paused room.
        if (!bDemoFallback)
        {
            const FTimespan Position = DemoPlayer->GetTime();
            if (Position > DemoLastPosition)
            {
                DemoLastPosition = Position;
                DemoLastProgressAt = Now;
            }
            if (!DemoPlayer->HasError() && Now - DemoLastProgressAt < 6.0) return true;
            UE_LOG(LogTemp, Warning, TEXT("[Jiwu401] Movie unavailable or stalled, using text credits"));
            DemoPlayer->Close();
            bDemoFallback = true;
            DemoLastProgressAt = Now;
        }
        if (Now - DemoLastProgressAt < 8.0) return true;
    }

    // Use the same absolute travel option as WBP_JiwuMenu's return button.
    // Keep the black layer up until teardown so the room never flashes back.
    DemoTicker.Reset();
    UE_LOG(LogTemp, Display, TEXT("[Jiwu401] Returning to main menu, movie=%.3fs, fallback=%d"), DemoLastPosition.GetTotalSeconds(), bDemoFallback);
    UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)), true, TEXT("JiwuReturned=1"));
    return false;
}

void AThreeLoopPresentation::ResetDemoEnding()
{
    DemoEndingAt = -1.0;
    if (!DemoPlayer) return;
    if (DemoTicker.IsValid()) FTSTicker::GetCoreTicker().RemoveTicker(DemoTicker);
    DemoTicker.Reset();
    if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
    {
        if (DemoOverlay) Viewport->RemoveGameLayerWidget(DemoOverlay.ToSharedRef());
        Viewport->SetIgnoreInput(bDemoInputWasIgnored);
    }
    DemoOverlay.Reset();
    DemoBrush.Reset();
    DemoPlayer->OnEndReached.RemoveDynamic(this, &AThreeLoopPresentation::OnDemoEndReached);
    DemoSound->DestroyComponent();
    DemoTexture->SetMediaPlayer(nullptr);
    DemoPlayer->Close();
    DemoPlayer = nullptr;
    DemoTexture = nullptr;
    DemoSound = nullptr;
    if (bDemoPaused && !GetWorld()->bIsTearingDown) UGameplayStatics::SetGamePaused(this, false);
    bDemoPaused = bDemoFinished = bDemoFallback = false;
}
