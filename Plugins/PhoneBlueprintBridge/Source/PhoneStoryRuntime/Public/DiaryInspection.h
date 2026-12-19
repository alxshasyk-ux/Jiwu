#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Actor.h"
#include "DiaryInspection.generated.h"

class UMaterialInterface;
class UTextBlock;
class UButton;
class UFont;
class UFontFace;
class USoundBase;
class UTexture2D;
class UBoxComponent;
class UOverlay;
class UImage;
class UBorder;
class ADiaryInspection;

/** Widgets of one diary sheet. Page A is the resting sheet; page B is the sheet that turns. */
USTRUCT()
struct FDiaryPageWidgets
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<UOverlay> Layer;
	UPROPERTY() TObjectPtr<UTextBlock> Title;
	UPROPERTY() TObjectPtr<UBorder> StampBorder;
	UPROPERTY() TObjectPtr<UTextBlock> Stamp;
	UPROPERTY() TObjectPtr<UTextBlock> Date;
	UPROPERTY() TObjectPtr<UImage> Divider;
	UPROPERTY() TObjectPtr<UTextBlock> Body;
	UPROPERTY() TObjectPtr<UTextBlock> PageNumber;
	UPROPERTY() TObjectPtr<UImage> PageImage;
	UPROPERTY() TObjectPtr<UImage> Shadow;
	UPROPERTY() TObjectPtr<UImage> Edge;
};

UCLASS()
class PHONESTORYRUNTIME_API UDiaryReader : public UUserWidget {
	GENERATED_BODY()
public:
	UPROPERTY() TObjectPtr<ADiaryInspection> Diary;
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event) override;
	virtual FReply NativeOnMouseWheel(const FGeometry& Geometry,const FPointerEvent& Event) override;
	/** Snaps both sheets to the current page and cancels an in-flight turn. */
	void RefreshPage();
	/** Shows ToPage on the resting sheet and turns FromPage over it with a paper-hinge animation. */
	void AnimateToPage(int32 FromPage,int32 ToPage,int32 Direction);
	/** Advances the paper-hinge animation; called from the owning actor's tick. */
	void TickFlip(float DeltaSeconds);
	bool IsFlipping() const { return FlipTime >= 0.f; }
private:
	UPROPERTY() FDiaryPageWidgets PageA;
	UPROPERTY() FDiaryPageWidgets PageB;
	UPROPERTY() TObjectPtr<UButton> Previous;
	UPROPERTY() TObjectPtr<UTextBlock> PreviousLabel;
	UPROPERTY() TObjectPtr<UButton> Next;
	UPROPERTY() TObjectPtr<UTextBlock> NextLabel;
	UPROPERTY() TObjectPtr<UButton> CloseButton;
	UPROPERTY() TObjectPtr<UTextBlock> Counter;
	float FlipTime=-1.f;
	float FlipDuration=0.5f;
	int32 FlipDirection=0;
	UPROPERTY() TObjectPtr<UTextBlock> LanguageLabel;
 UFUNCTION() void ToggleLanguage();
 UFUNCTION() void PreviousClicked();
	UFUNCTION() void NextClicked();
	UFUNCTION() void CloseClicked();
	void ApplyContent(FDiaryPageWidgets& Page,int32 Index);
	void ApplyFlipTransform(float T);
	void FinishFlip();
	void UpdateControls();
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
	UPROPERTY(EditInstanceOnly,BlueprintReadWrite,Category="Diary") TObjectPtr<AActor> LoopManager;
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") FName TaskID=TEXT("L4_DiaryViewed");
	bool IsFourthLoop() const;
	void UpdateAvailability();
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") float InteractionDistance=210.f;
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") TObjectPtr<UFont> HandwritingFont;
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") TObjectPtr<UTexture2D> PaperTexture;
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") TArray<TObjectPtr<USoundBase>> PageSounds;
	/** Optional baked page textures; when six are set the reader draws these instead of the text layout. */
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") TArray<TObjectPtr<UTexture2D>> PageTextures;
	/** Optional realistic book underlay (shadow, leather cover, spine, page stack) drawn behind the pages. */
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") TObjectPtr<UTexture2D> BookBaseTexture;
	/** Optional spiral-ring overlay drawn over the pages. */
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") TObjectPtr<UTexture2D> RingsTexture;
	/** Optional full-screen vignette drawn instead of the flat shade. */
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") TObjectPtr<UTexture2D> BackdropTexture;
	/** When true the player interaction system owns the prompt and the E key; this actor only opens and reads. */
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") bool bUseNativeInteraction=false;
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") TArray<TObjectPtr<UTexture2D>> SimplifiedPages;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") TObjectPtr<UMaterialInterface> PaperMaterial;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Diary") TObjectPtr<UMaterialInterface> InkMaterial;
 UPROPERTY(Transient,BlueprintReadOnly,Category="Diary") bool bSimplified=false;
 UPROPERTY(Transient,BlueprintReadOnly,Category="Diary") int32 CurrentPage=0;
 UFUNCTION(BlueprintPure,Category="Diary") int32 GetCurrentPageIndex() const {return CurrentPage;}
 UFUNCTION(BlueprintCallable,Category="Diary") void ToggleAssistance();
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
	FString GetPageDateAt(int32 Page) const;
	FString GetPageBodyAt(int32 Page) const;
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
