#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SaveGame.h"
#include "PhoneStoryDirector.generated.h"
class UTextBlock;
class UVerticalBox;
class UBorder;
class UScrollBox;
class UBoxComponent;

UCLASS()
class PHONESTORYRUNTIME_API UPhoneStoryHint : public UUserWidget {
 GENERATED_BODY()
public:
 virtual TSharedRef<SWidget> RebuildWidget() override;
 void SetMessage(const FString& Message);
 void ShowNewMessage();
 void SetPhoneAvailable(bool Available);
 virtual void NativeTick(const FGeometry& Geometry, float Delta) override;
private:
 bool PhoneAvailable=false;
 UPROPERTY() TObjectPtr<UTextBlock> Label;
 UPROPERTY() TObjectPtr<UWidget> PhoneLabel;
 UPROPERTY() TObjectPtr<UTextBlock> NewMessageLabel;
 FTimerHandle NewMessageTimer;
 void HideNewMessage();
};

UCLASS()
class PHONESTORYRUNTIME_API UPhoneConversationPanel : public UUserWidget {
 GENERATED_BODY()
public:
 UPROPERTY() TObjectPtr<UUserWidget> PhoneScreen;
 UPROPERTY() TObjectPtr<AActor> OwnerPhone;
 virtual TSharedRef<SWidget> RebuildWidget() override;
 virtual void NativeTick(const FGeometry& Geometry, float Delta) override;
 void UpdateConversation();
private:
 UPROPERTY() TObjectPtr<UVerticalBox> Messages;
 UPROPERTY() TArray<TObjectPtr<UBorder>> Entries;
 TArray<FString> EntryIDs;
 FString CacheKey;
 void Rebuild(const FString& Sender);
};

UCLASS()
class PHONESTORYRUNTIME_API UPhoneStorySave : public USaveGame {
 GENERATED_BODY()
public:
 UPROPERTY(SaveGame) bool PickedUp=false;
};

/** Place this actor on the 401 desk. One instance owns phone acquisition and new-game reset. */
UCLASS()
class PHONESTORYRUNTIME_API APhoneStoryDirector : public AActor {
 GENERATED_BODY()
public:
 APhoneStoryDirector();
 virtual void OnConstruction(const FTransform& Transform) override;
 virtual void BeginPlay() override;
 virtual void Tick(float Delta) override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone Story") bool ContinuePhoneSession=false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone Story") float PickupDistance=200.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone Story") float DoorApproachDistance=180.f;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone Story") FVector HeldLocation=FVector(18,4,-.2);
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone Story") FRotator HeldRotation=FRotator(0,0,-3);
 UFUNCTION(BlueprintCallable, Category="Phone Story") void BeginNewPhoneGame();
 UFUNCTION(BlueprintCallable, Category="Phone Story") void ResumePhoneGame();
 UFUNCTION(BlueprintCallable, Category="Phone Story") void PickUpPhone();
 UFUNCTION(BlueprintCallable, Category="Phone Story") void OpenPhone();
 UFUNCTION(BlueprintPure, Category="Phone Story") bool HasPhone() const {return PickedUp;}
private:
#if WITH_EDITORONLY_DATA
 UPROPERTY(VisibleAnywhere, Category="Phone Story|Editor Preview") TObjectPtr<USceneComponent> DeskPreviewRoot;
#endif
 bool Initialized=false, PickedUp=false, ApproachedDoor=false, PendingDoorSMS=false, HintPending=false, OpeningFromHint=false;
 float FirstMessageWalkDistance=0;
 FVector LastWalkLocation=FVector::ZeroVector;
 TWeakObjectPtr<APawn> LastWalkPawn;
 float DoorDelay=0;
 int32 PhoneObservedLoop=0,PreviousSentMessageCount=0,LastReplyChoice=-1;
 int32 PreviousMessageCount=0;
 int32 ProbeStep=0;
 float ProbeWait=0;
 FString ProbeFailures;
 FString StorySaveSlot=TEXT("TeamGame_PhoneStory");
 UPROPERTY() TObjectPtr<AActor> Phone;
 UPROPERTY() TObjectPtr<AActor> Bench;
 UPROPERTY() TObjectPtr<AActor> TalismanDoor;
 UPROPERTY() TObjectPtr<AActor> LoopManager;
 UPROPERTY() TObjectPtr<AActor> DeskPhone;
 UPROPERTY() TObjectPtr<UBoxComponent> PickupBox;
 UPROPERTY() TObjectPtr<UUserWidget> Screen;
 UPROPERTY() TObjectPtr<UPhoneConversationPanel> Conversation;
 UPROPERTY() TObjectPtr<UPhoneStoryHint> Hint;
 TSharedPtr<SWidget> MirrorInput;
 bool InitializePhone();
 void MakeDeskPhone();
 void ResetMessages();
 void SavePickup();
 void SendStoryMessage(const FString& StoryID,const FString& Message);
 void SetHint(const FString& Message);
 bool LookingAtDeskPhone() const;
 void RunAcceptanceProbe(float Delta);
};
