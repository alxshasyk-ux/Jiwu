#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Engine/TimerHandle.h"
#include "ChenMessages.generated.h"

class UTextBlock;
class UUserWidget;

/** Shares the retro phone's inbox, read flags and conversation history across the apartment loops. */
UCLASS()
class UChenMessages : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void Deinitialize() override;

    /** Called only by the locked interaction on BP_DoorBase. */
    UFUNCTION(BlueprintCallable, Category="Jiwu|Phone", meta=(DefaultToSelf="Door"))
    static void NotifyLockedApartment(AActor* Door);

    /** True consumes a failed transmission or retry. Successful replies use the phone's usual path. */
    UFUNCTION(BlueprintCallable, Category="Jiwu|Phone", meta=(DefaultToSelf="Screen"))
    static bool HandleChenSelection(UUserWidget* Screen);

    UFUNCTION(BlueprintCallable, Category="Jiwu|Phone", meta=(DefaultToSelf="Screen"))
    static void UpdateChenThread(UUserWidget* Screen, bool bRebuilt);

    /** Limit the smaller type to Chen's two-option screen. The phone reuses these labels on other pages. */
    UFUNCTION(BlueprintCallable, Category="Jiwu|Phone", meta=(DefaultToSelf="Screen"))
    static void FormatChenReplies(UUserWidget* Screen, bool bShowingChoices);

private:
    float PreviousSizes[2] = {};
    UUserWidget* GetScreen() const;
    void CheckElevatorExit();
    void DeliverDoorMessage();
    void AnswerQuestion();
    void StartAttempt();
    void FailAttempt();

    TWeakObjectPtr<AActor> Manager;
    TWeakObjectPtr<AActor> Phone;
    TWeakObjectPtr<UTextBlock> Status;
    FTimerHandle Corridor, LockedDoor, Answer, Transmission;
    TOptional<FVector> PreviousPosition;
    bool bCrossedExit = false;
    bool bSending = false;
};
