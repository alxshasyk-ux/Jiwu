#include "JiwuBlinkSubsystem.h"

#include "SJiwuEyelids.h"
#include "Blueprint/UserWidget.h"
#include "Components/Image.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "Slate/SGameLayerManager.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/SOverlay.h"

namespace JiwuBlink
{
    constexpr float MenuMotion = 1.25f;
    constexpr float Motion = 1.f;
    constexpr float IntroBlack = .5f;
    constexpr float OutroBlack = 1.f;
    constexpr float BeforeQuick = .25f;
    constexpr float QuickDuration = .30f;
}

UJiwuBlinkSubsystem* UJiwuBlinkSubsystem::ForWidget(UUserWidget* Widget)
{
    UWorld* World = IsValid(Widget) ? Widget->GetWorld() : nullptr;
    UGameInstance* Game = World ? World->GetGameInstance() : nullptr;
    return Game && Game->GetGameViewportClient() ? Game->GetSubsystem<UJiwuBlinkSubsystem>() : nullptr;
}

void UJiwuBlinkSubsystem::StartGameWithBlink(UUserWidget* Menu, FTimerDynamicDelegate OnClosed, float BlackSeconds)
{
    if (auto* Blink = ForWidget(Menu))
    {
        if (Blink->Phase != EPhase::Idle) return;
        Blink->MenuBlackSeconds = FMath::Max(0.f, BlackSeconds);
        if (APlayerController* PC = Menu->GetOwningPlayer())
        {
            PC->SetShowMouseCursor(false);
            PC->SetInputMode(FInputModeGameOnly());
        }
        Blink->Begin(Menu, EPhase::Menu, OnClosed);
        return;
    }
    OnClosed.ExecuteIfBound();
}

void UJiwuBlinkSubsystem::BeginIncenseBlink(UUserWidget* Playback, UMediaPlayer* Movie, FTimerDynamicDelegate OnClosed)
{
    if (auto* Blink = ForWidget(Playback))
    {
        Blink->Begin(Playback, EPhase::Enter, OnClosed);
        Blink->Media = Movie;
        Playback->SetRenderOpacity(0.f);
        // The cooked UI material alone does not keep its external texture loaded.
        // Register the sample sink before BP_LoopManager calls OpenSource.
        UImage* Image = Cast<UImage>(Playback->GetWidgetFromName(TEXT("VideoImage")));
        if (IsValid(Movie) && Image)
        {
            auto* Texture = NewObject<UMediaTexture>(Blink);
            Blink->FilmTexture = Texture;
            Texture->NewStyleOutput = true;
            Texture->AutoClear = true;
            Texture->ClearColor = FLinearColor::Black;
            Texture->SetMediaPlayer(Movie);
            Texture->UpdateResource();
            Image->SetBrushResourceObject(Texture);
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("Jiwu: missing VideoImage or media player for incense playback"));
        }
        return;
    }
    OnClosed.ExecuteIfBound();
}

void UJiwuBlinkSubsystem::EndIncenseBlink(UUserWidget* Playback, FTimerDynamicDelegate OnCovered)
{
    if (auto* Blink = ForWidget(Playback))
    {
        // Also covers open failures and early ends, which can arrive before the first movie frame.
        if (Blink->Source != Playback || !Blink->Overlay)
        {
            Blink->Begin(Playback, EPhase::Return, OnCovered);
        }
        Blink->Phase = EPhase::Return;
        Blink->Elapsed = 0.f;
        Blink->Draw(0.f);
        Blink->Media.Reset();
        Blink->Pending.Unbind();
    }
    // AlignLoop2EndView has already run. Release the movie widget and trigger red lighting
    // now, under our single hold, so the gameplay view can settle before it is revealed.
    OnCovered.ExecuteIfBound();
}

void UJiwuBlinkSubsystem::Begin(UUserWidget* Widget, EPhase NewPhase, FTimerDynamicDelegate Callback)
{
    Reset();
    ActiveWorld = Widget->GetWorld();
    Source = Widget;
    Phase = NewPhase;
    Pending = Callback;
    Viewport = GetGameInstance()->GetGameViewportClient();
    bOwnsInputLock = !Viewport->IgnoreInput();
    if (bOwnsInputLock) Viewport->SetIgnoreInput(true);

    SAssignNew(Overlay, SOverlay)
        + SOverlay::Slot()[ SAssignNew(FocusBlur, SBackgroundBlur).BlurStrength(0.f) ]
        + SOverlay::Slot()[ SAssignNew(Lids, SJiwuEyelids) ];
    // Keep shader preparation text behind the lids without changing global screen messages.
    constexpr int32 BlinkLayer = static_cast<int32>(SGameLayerManager::EGameLayerOrder::Debug) + 1;
    Viewport->AddGameLayerWidget(Overlay.ToSharedRef(), BlinkLayer);
    FWorldDelegates::OnWorldCleanup.AddUObject(this, &UJiwuBlinkSubsystem::WorldCleanup);
    Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UJiwuBlinkSubsystem::Tick));
}

void UJiwuBlinkSubsystem::Draw(float Aperture, float Blur)
{
    Lids->SetAperture(Aperture);
    FocusBlur->SetBlurStrength(Blur);
}

void UJiwuBlinkSubsystem::Notify()
{
    FTimerDynamicDelegate Callback = Pending;
    Pending.Unbind();
    Callback.ExecuteIfBound();
}

bool UJiwuBlinkSubsystem::Tick(float DeltaSeconds)
{
    using namespace JiwuBlink;
    // The movie widget is removed deliberately on return. In earlier phases removal means cancel.
    if (!ActiveWorld.IsValid() || !Viewport.IsValid() || ActiveWorld.Get() != GetGameInstance()->GetWorld()
        || (Phase != EPhase::Return && (!Source.IsValid() || !Source->IsInViewport())))
    {
        Reset();
        return false;
    }

    Elapsed += DeltaSeconds;
    auto CloseView = [this](float T)
    {
        Draw(Close(T), 7.5f * FMath::SmoothStep(.60f, 1.f, T));
    };
    auto OpenView = [this](float T)
    {
        Draw(Open(T), 10.8f * (1.f - FMath::SmoothStep(0.f, .30f, T)));
    };
    switch (Phase)
    {
    case EPhase::Menu:
        if (Elapsed < MenuMotion)
        {
            CloseView(Elapsed / MenuMotion);
        }
        else
        {
            if (Pending.IsBound())
            {
                Draw(0.f);
                Elapsed = MenuMotion;
                Notify(); // ResumeGame unpauses the world while the viewport remains covered.
                // Blueprint's SetInputMode_GameOnly clears the viewport input lock.
                if (bOwnsInputLock && Viewport.IsValid()) Viewport->SetIgnoreInput(true);
            }
            const float T = (Elapsed - MenuMotion - MenuBlackSeconds) / MenuMotion;
            if (T >= 1.f) break;
            if (T > 0.f) OpenView(T);
        }
        return true;
    case EPhase::Enter:
        if (Elapsed < Motion)
        {
            CloseView(Elapsed / Motion);
        }
        else if (Elapsed < Motion + IntroBlack)
        {
            Draw(0.f);
        }
        else
        {
            Phase = EPhase::WaitingForFilm;
            Draw(0.f);
            Source->SetRenderOpacity(1.f);
            Notify(); // Loop2PreBlackFinished still gates Play on OnMediaOpened.
        }
        return true;
    case EPhase::WaitingForFilm:
        if (!Media.IsValid()) break;
        if (!Media->IsPlaying()) return true;
        Phase = EPhase::Film;
        [[fallthrough]];
    case EPhase::Film:
        if (!Media.IsValid()) break;
        {
            // Use the media clock, so decoding delays cannot move the cut relative to the last frame.
            const float Position = Media->GetTime().GetTotalSeconds();
            const float Duration = Media->GetDuration().GetTotalSeconds();
            if (Duration > 0.f && Duration - Position <= Motion)
                CloseView(1.f - (Duration - Position) / Motion);
            else if (Position < Motion)
                OpenView(Position / Motion);
            else
                Draw(1.f);
        }
        return true;
    case EPhase::Return:
        if (Elapsed < OutroBlack) return true;
        if (Elapsed < OutroBlack + Motion)
        {
            OpenView((Elapsed - OutroBlack) / Motion);
            return true;
        }
        if (const float T = Elapsed - OutroBlack - Motion - BeforeQuick; T < QuickDuration)
        {
            Draw(Quick(T));
            return true;
        }
        break;
    default:
        break;
    }
    Reset();
    return false;
}

void UJiwuBlinkSubsystem::Reset()
{
    if (Phase == EPhase::Idle) return;
    FTSTicker::GetCoreTicker().RemoveTicker(Ticker);
    Ticker.Reset();
    FWorldDelegates::OnWorldCleanup.RemoveAll(this);
    if (Phase == EPhase::Enter && Source.IsValid()) Source->SetRenderOpacity(1.f);
    if (Viewport.IsValid())
    {
        if (Overlay) Viewport->RemoveGameLayerWidget(Overlay.ToSharedRef());
        if (bOwnsInputLock) Viewport->SetIgnoreInput(false);
    }
    bOwnsInputLock = false;
    Overlay.Reset();
    FocusBlur.Reset();
    Lids.Reset();
    if (FilmTexture)
    {
        FilmTexture->SetMediaPlayer(nullptr);
        FilmTexture = nullptr;
    }
    Source.Reset();
    ActiveWorld.Reset();
    Media.Reset();
    Viewport.Reset();
    Pending.Unbind();
    Phase = EPhase::Idle;
    Elapsed = 0.f;
}

void UJiwuBlinkSubsystem::WorldCleanup(UWorld* World, bool, bool)
{
    if (World == ActiveWorld.Get()) Reset();
}

void UJiwuBlinkSubsystem::Deinitialize()
{
    Reset();
    Super::Deinitialize();
}
