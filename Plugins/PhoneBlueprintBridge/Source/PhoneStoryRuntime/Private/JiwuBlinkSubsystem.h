#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "JiwuBlinkSubsystem.generated.h"

class SBackgroundBlur;
class SJiwuEyelids;
class SWidget;
class UGameViewportClient;
class UMediaPlayer;
class UMediaTexture;
class UUserWidget;

/** One full-screen transition per game instance, including while the main menu pauses its world. */
UCLASS()
class UJiwuBlinkSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    /** Resume gameplay once the lids meet. BlackSeconds is the time reserved for warm-up after that. */
    UFUNCTION(BlueprintCallable, Category="Jiwu|Blink", meta=(DefaultToSelf="Menu", DisplayName="Start Game With Blink"))
    static void StartGameWithBlink(UUserWidget* Menu, FTimerDynamicDelegate OnClosed,
                                   UPARAM(meta=(ClampMin="0.0", Units="s")) float BlackSeconds = 3.f);

    /** Hide the black movie backing until the view is covered, then signal the existing media-ready gate. */
    UFUNCTION(BlueprintCallable, Category="Jiwu|Blink", meta=(DisplayName="Begin Incense Blink"))
    static void BeginIncenseBlink(UUserWidget* Playback, UMediaPlayer* Movie, FTimerDynamicDelegate OnClosed);

    /** Swap the film for the aligned view under black and let the lights settle before opening. */
    UFUNCTION(BlueprintCallable, Category="Jiwu|Blink", meta=(DisplayName="End Incense Blink"))
    static void EndIncenseBlink(UUserWidget* Playback, FTimerDynamicDelegate OnCovered);

    virtual void Deinitialize() override;

private:
    enum class EPhase : uint8 { Idle, Menu, Enter, WaitingForFilm, Film, Return };
    static UJiwuBlinkSubsystem* ForWidget(UUserWidget* Widget);
    void Begin(UUserWidget* Widget, EPhase NewPhase, FTimerDynamicDelegate Callback);
    bool Tick(float DeltaSeconds);
    void Draw(float Aperture, float Blur = 0.f);
    void Notify();
    void Reset();
    void WorldCleanup(UWorld* World, bool, bool);

    EPhase Phase = EPhase::Idle;
    float Elapsed = 0.f;
    float MenuBlackSeconds = 3.f;
    bool bOwnsInputLock = false;
    FTSTicker::FDelegateHandle Ticker;
    FTimerDynamicDelegate Pending;
    TWeakObjectPtr<UWorld> ActiveWorld;
    TWeakObjectPtr<UUserWidget> Source;
    TWeakObjectPtr<UMediaPlayer> Media;
    UPROPERTY(Transient)
    TObjectPtr<UMediaTexture> FilmTexture;
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TSharedPtr<SWidget> Overlay;
    TSharedPtr<SJiwuEyelids> Lids;
    TSharedPtr<SBackgroundBlur> FocusBlur;
};
