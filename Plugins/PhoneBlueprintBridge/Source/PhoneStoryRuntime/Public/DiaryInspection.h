#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Actor.h"
#include "DiaryInspection.generated.h"

class UTextBlock;
class UButton;
class UFont;
class UFontFace;
class USoundBase;
class UTexture2D;
class UBoxComponent;
class ADiaryInspection;

UCLASS()
class PHONESTORYRUNTIME_API UDiaryReader : public UUserWidget {
 GENERATED_BODY()
public:
 UPROPERTY() TObjectPtr<ADiaryInspection> Diary;
 virtual TSharedRef<SWidget> RebuildWidget() override;
 virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event) override;
 virtual FReply NativeOnMouseWheel(const FGeometry& Geometry,const FPointerEvent& Event) override;
 void RefreshPage();
private:
 UPROPERTY() TObjectPtr<UTextBlock> Title;
 UPROPERTY() TObjectPtr<UTextBlock> Date;
 UPROPERTY() TObjectPtr<UTextBlock> Body;
 UPROPERTY() TObjectPtr<UTextBlock> Counter;
 UPROPERTY() TObjectPtr<UButton> Previous;
 UPROPERTY() TObjectPtr<UButton> Next;
 UFUNCTION() void PreviousClicked();
 UFUNCTION() void NextClicked();
 UFUNCTION() void CloseClicked();
};

/** Owns inspection of the existing desk diary; never depends on the missing-person clue. */
UCLASS()
class PHONESTORYRUNTIME_API ADiaryInspection : public AActor {
 GENERATED_BODY()
public:
 ADiaryInspection();
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 UPROPERTY(EditInstanceOnly,BlueprintReadWrite,Category="Diary") TObjectPtr<AActor> DiaryActor;
 UPROPERTY(EditInstanceOnly,BlueprintReadWrite,Category="Diary") TObjectPtr<AActor> TaskManager;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") FName TaskID=TEXT("L2_DiaryViewed");
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") float InteractionDistance=210.f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") TObjectPtr<UFont> HandwritingFont;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") TObjectPtr<UTexture2D> PaperTexture;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") TArray<TObjectPtr<USoundBase>> PageSounds;
 UPROPERTY(Transient,BlueprintReadOnly,Category="Diary") int32 CurrentPage=0;
 UPROPERTY(Transient,BlueprintReadOnly,Category="Diary") int32 ReadPageMask=0;
 UPROPERTY(Transient,BlueprintReadOnly,Category="Diary") int32 PageFlipCount=0;
 UPROPERTY(Transient,BlueprintReadOnly,Category="Diary") bool ReaderOpen=false;
 UPROPERTY(Transient,BlueprintReadOnly,Category="Diary") bool TaskRecorded=false;
 UFUNCTION(BlueprintCallable,Category="Diary") bool OpenDiary();
 UFUNCTION(BlueprintCallable,Category="Diary") void NextPage();
 UFUNCTION(BlueprintCallable,Category="Diary") void PreviousPage();
 UFUNCTION(BlueprintCallable,Category="Diary") void CloseDiary();
 UFUNCTION(BlueprintPure,Category="Diary") bool IsLookingAtDiary() const;
 UFUNCTION(BlueprintPure,Category="Diary") FString GetPageDate() const;
 UFUNCTION(BlueprintPure,Category="Diary") FString GetPageBody() const;
 UFUNCTION(BlueprintCallable,Category="Diary|Setup") static bool ConfigureHandwritingFont(UFont* Font,UFontFace* Face);
private:
 UPROPERTY() TObjectPtr<UDiaryReader> Reader;
 UPROPERTY() TObjectPtr<UBoxComponent> InteractionBox;
 UPROPERTY() TObjectPtr<APlayerController> Controller;
 TSharedPtr<SWidget> Prompt;
 bool RestoreCursor=false,SuppressedLook=false,SuppressedMove=false;
 float ReopenDelay=0;
 void ChangePage(int32 Page);
 void FinishInspection(bool CanComplete);
 bool TaskFunction(const FName FunctionName) const;
};
