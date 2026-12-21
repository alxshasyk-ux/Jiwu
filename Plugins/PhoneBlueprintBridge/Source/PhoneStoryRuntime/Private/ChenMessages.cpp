#include "ChenMessages.h"

#include "Blueprint/UserWidget.h"
#include "Components/Border.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace JiwuRent
{
constexpr auto Contact = TEXT("陳先生");
constexpr auto Arrival = TEXT("Jiwu.Rent.Arrival");
constexpr auto Door = TEXT("Jiwu.Rent.Locked");
constexpr auto Answer = TEXT("Jiwu.Rent.Month");
constexpr auto Draft = TEXT("Jiwu.Rent.Unsent");
constexpr auto ArrivalBody = TEXT("戴小姐，到樓上了嗎？\n\n四樓走廊走到底，401 就是妳租的那間，今晚就住進去吧。\n\n那間房我替妳看過了，合妳的命格。\n\n妳安心住，滿一個月我再來找妳。\n\n——陳先生");
constexpr auto DoorBody = TEXT("戴小姐，別推了。\n\n上個房客阿嵐走了以後，這屋子就沒安寧過。\n\n走廊轉角有個紙人，妳把它手裡那三支香拿下來，插到電梯間的香爐裡。\n\n等水聲停了再回來。\n\n——陳先生");
constexpr auto MonthBody = TEXT("到時候妳就知道了。");
const TCHAR* const ArrivalChoices[] = {TEXT("好的，麻煩陳先生了。"), TEXT("為什麼一定要住滿一個月？")};
const TCHAR* const DoorChoices[] = {TEXT("你怎麼知道我在門口？"), TEXT("阿嵐是誰？")};

UObject* Object(UObject* Owner, FName Name)
{
    auto* P = Owner ? FindFProperty<FObjectPropertyBase>(Owner->GetClass(), Name) : nullptr;
    return P ? P->GetObjectPropertyValue_InContainer(Owner) : nullptr;
}

int32 Number(UObject* Owner, FName Name)
{
    auto* P = Owner ? FindFProperty<FIntProperty>(Owner->GetClass(), Name) : nullptr;
    return P ? P->GetPropertyValue_InContainer(Owner) : INDEX_NONE;
}

void OpenThread(UUserWidget* Screen)
{
    for (const FName Name : {FName(TEXT("Page")), FName(TEXT("Selected")), FName(TEXT("HuiFuMuBiao"))})
        if (auto* P = FindFProperty<FIntProperty>(Screen->GetClass(), Name))
            P->SetPropertyValue_InContainer(Screen, Name == TEXT("Page") ? 3 : Name == TEXT("Selected") ? 0 : INDEX_NONE);
}

bool IsChen(UUserWidget* Screen)
{
    auto* P = Screen ? FindFProperty<FStrProperty>(Screen->GetClass(), TEXT("DangQianHaoMa")) : nullptr;
    return P && P->GetPropertyValue_InContainer(Screen) == Contact;
}

// Blueprint-defined phone structs append a unique suffix to each field's authored name.
struct FRecord
{
    UStruct* Type = nullptr;
    void* Data = nullptr;

    template<class T>
    T* Field(const TCHAR* Name) const
    {
        if (!Type || !Data) return nullptr;
        if (auto* P = FindFProperty<T>(Type, Name)) return P;
        const FString Prefix = FString(Name) + TEXT("_");
        for (TFieldIterator<T> It(Type); It; ++It)
            if (It->GetName().StartsWith(Prefix)) return *It;
        return nullptr;
    }

    bool Put(const TCHAR* Key, const FString& Value) const
    {
        auto* P = Field<FStrProperty>(Key);
        if (P) P->SetPropertyValue_InContainer(Data, Value);
        return P != nullptr;
    }

    bool Message(const TCHAR* Id, const FString& Body) const
    {
        return Put(TEXT("FaJianRen"), Contact) && Put(TEXT("ShouJiHaoMa"), Contact)
            && Put(TEXT("WenBen"), Body) && Put(TEXT("ShiJianBianHao"), Id);
    }

    bool Matches(const TCHAR* Id) const
    {
        auto* P = Field<FStrProperty>(TEXT("ShiJianBianHao"));
        return P && P->GetPropertyValue_InContainer(Data) == Id;
    }

    void CloseChoices() const
    {
        if (auto* P = Field<FArrayProperty>(TEXT("HuiFuXuanXiang")))
            FScriptArrayHelper(P, P->ContainerPtrToValuePtr<void>(Data)).EmptyValues();
    }
};

struct FHistory
{
    FArrayProperty* List;
    FStructProperty* Item;
    void* Data;

    explicit FHistory(UUserWidget* S)
        : List(S ? FindFProperty<FArrayProperty>(S->GetClass(), TEXT("LiShiJiLu")) : nullptr),
          Item(List ? CastField<FStructProperty>(List->Inner) : nullptr),
          Data(Item ? List->ContainerPtrToValuePtr<void>(S) : nullptr) {}

    FRecord At(int32 Index) const
    {
        if (!Data) return {};
        FScriptArrayHelper Rows(List, Data);
        if (!Rows.IsValidIndex(Index)) return {};
        return {Item->Struct, Rows.GetRawPtr(Index)};
    }

    int32 Find(const TCHAR* Id) const
    {
        if (Data)
            for (int32 I = FScriptArrayHelper(List, Data).Num() - 1; I >= 0; --I)
                if (At(I).Matches(Id)) return I;
        return INDEX_NONE;
    }

    // Store the bubble in the saved conversation without creating a sent item or firing a reply event.
    bool AddDraft(UUserWidget* S, const FString& Text) const
    {
        auto* Read = FindFProperty<FArrayProperty>(S->GetClass(), TEXT("YiDuSuoYin"));
        if (!Data || !Read || !CastField<FIntProperty>(Read->Inner)) return false;
        FScriptArrayHelper Rows(List, Data);
        const int32 Index = Rows.AddValue();
        if (!At(Index).Message(Draft, FString(TEXT("我：")) + Text))
        {
            Rows.RemoveValues(Index);
            return false;
        }
        FScriptArrayHelper ReadIds(Read, Read->ContainerPtrToValuePtr<void>(S));
        *reinterpret_cast<int32*>(ReadIds.GetRawPtr(ReadIds.AddValue())) = Index;
        return true;
    }
};

bool Receive(UUserWidget* Screen, const TCHAR* Id, const TCHAR* Body, const TCHAR* const* Choices = nullptr)
{
    auto* Event = Screen ? Screen->FindFunction(TEXT("FaSongKeHuiFuDuanXin")) : nullptr;
    if (!Event) return false;
    FStructOnScope Params(Event);
    FRecord Message{Event, Params.GetStructMemory()};
    if (!Message.Message(Id, Body)) return false;
    if (Choices)
    {
        auto* Options = Message.Field<FArrayProperty>(TEXT("HuiFuXuanXiang"));
        auto* Item = Options ? CastField<FStructProperty>(Options->Inner) : nullptr;
        if (!Item) return false;
        FScriptArrayHelper Values(Options, Options->ContainerPtrToValuePtr<void>(Message.Data));
        for (int32 I = 0; I < 2; ++I)
        {
            FRecord Choice{Item->Struct, Values.GetRawPtr(Values.AddValue())};
            if (!Choice.Put(TEXT("WenBen"), Choices[I]) ||
                !Choice.Put(TEXT("ShiJianBianHao"), FString::Printf(TEXT("%s.%d"), Id, I))) return false;
        }
    }
    Screen->ProcessEvent(Event, Message.Data);
    return true;
}
}

void UChenMessages::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if (!World.IsGameWorld()) return;
    for (TActorIterator<AActor> It(&World); It; ++It)
    {
        const FName ClassName = It->GetClass()->GetFName();
        if (ClassName == TEXT("BP_LoopManager_C")) Manager = *It;
        if (ClassName == TEXT("BP_RetroPhone_C")) Phone = *It;
        if (Manager.IsValid() && Phone.IsValid()) break;
    }
    if (Manager.IsValid() && Phone.IsValid())
        World.GetTimerManager().SetTimer(Corridor, this, &UChenMessages::CheckElevatorExit, .05f, true);
}

void UChenMessages::Deinitialize()
{
    if (UWorld* World = GetWorld()) World->GetTimerManager().ClearAllTimersForObject(this);
    Super::Deinitialize();
}

UUserWidget* UChenMessages::GetScreen() const
{
    return Cast<UUserWidget>(JiwuRent::Object(Phone.Get(), TEXT("ShouJiPingMu")));
}

void UChenMessages::CheckElevatorExit()
{
    const int32 Loop = JiwuRent::Number(Manager.Get(), TEXT("CurrentLoop"));
    if (Loop > 1 || !Manager.IsValid() || !Phone.IsValid())
    {
        GetWorld()->GetTimerManager().ClearTimer(Corridor);
        return;
    }
    auto* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
    if (Loop != 1 || !Pawn) return;

    // hzl: the far edge of the elevator recess is Y=44. Only a forward crossing toward 401 counts.
    const FVector Here = Pawn->GetActorLocation();
    constexpr double ExitY = 65.;
    if (PreviousPosition.IsSet() && PreviousPosition->Y < ExitY && Here.Y >= ExitY)
    {
        const FVector AtExit = FMath::Lerp(*PreviousPosition, Here, (ExitY - PreviousPosition->Y) / (Here.Y - PreviousPosition->Y));
        bCrossedExit |= FMath::IsWithinInclusive(AtExit.X, -2690., -2410.) && FMath::Abs(AtExit.Z - 252.) < 115.;
    }
    PreviousPosition = Here;
    if (!bCrossedExit) return;
    auto* Screen = GetScreen();
    if (JiwuRent::FHistory(Screen).Find(JiwuRent::Arrival) != INDEX_NONE ||
        JiwuRent::Receive(Screen, JiwuRent::Arrival, JiwuRent::ArrivalBody, JiwuRent::ArrivalChoices))
        GetWorld()->GetTimerManager().ClearTimer(Corridor);
}

void UChenMessages::NotifyLockedApartment(AActor* Door)
{
    auto* World = Door ? Door->GetWorld() : nullptr;
    auto* State = World ? World->GetSubsystem<UChenMessages>() : nullptr;
    if (!State || JiwuRent::Number(State->Manager.Get(), TEXT("CurrentLoop")) != 2 ||
        JiwuRent::Object(State->Manager.Get(), TEXT("StartDoorActor")) != Door ||
        World->GetTimerManager().TimerExists(State->LockedDoor) ||
        JiwuRent::FHistory(State->GetScreen()).Find(JiwuRent::Door) != INDEX_NONE) return;
    World->GetTimerManager().SetTimer(State->LockedDoor, State, &UChenMessages::DeliverDoorMessage, 1.f);
}

void UChenMessages::DeliverDoorMessage()
{
    UUserWidget* Screen = GetScreen();
    const JiwuRent::FHistory History(Screen);
    if (!Screen || JiwuRent::Number(Manager.Get(), TEXT("CurrentLoop")) != 2 ||
        History.Find(JiwuRent::Door) != INDEX_NONE) return;

    // Retire the unanswered invitation only when the second message actually arrives.
    History.At(History.Find(JiwuRent::Arrival)).CloseChoices();
    if (JiwuRent::IsChen(Screen) && JiwuRent::Number(Screen, TEXT("Page")) == 10)
        JiwuRent::OpenThread(Screen);
    JiwuRent::Receive(Screen, JiwuRent::Door, JiwuRent::DoorBody, JiwuRent::DoorChoices);
}

void UChenMessages::AnswerQuestion()
{
    auto* Screen = GetScreen();
    if (JiwuRent::FHistory(Screen).Find(JiwuRent::Answer) == INDEX_NONE)
        JiwuRent::Receive(Screen, JiwuRent::Answer, JiwuRent::MonthBody);
}

void UChenMessages::FormatChenReplies(UUserWidget* Screen, bool bShowingChoices)
{
    if (!Screen || !Screen->GetWorld()) return;
    auto* State = Screen->GetWorld()->GetSubsystem<UChenMessages>();
    if (!State || State->GetScreen() != Screen) return;
    if (bShowingChoices)
    {
        if (!JiwuRent::IsChen(Screen)) return;
        if (auto* Title = Cast<UTextBlock>(JiwuRent::Object(Screen, TEXT("TitleText"))))
            Title->SetText(FText::FromString(TEXT("回覆")));
        if (auto* Send = Cast<UTextBlock>(JiwuRent::Object(Screen, TEXT("SoftLeftText"))))
            Send->SetText(FText::FromString(TEXT("傳送")));
    }
    for (int32 I = 0; I < 2; ++I)
    {
        float& PreviousSize = State->PreviousSizes[I];
        if (!bShowingChoices && PreviousSize <= 0.f) continue;
        auto* Row = Cast<UTextBlock>(JiwuRent::Object(Screen, I == 0 ? TEXT("RowText0") : TEXT("RowText1")));
        if (!Row) continue;
        FSlateFontInfo Font = Row->GetFont();
        if (bShowingChoices)
        {
            PreviousSize = Font.Size;
            Font.Size = FMath::Min(PreviousSize, 15.f);
        }
        else
        {
            Font.Size = PreviousSize;
            PreviousSize = 0.f;
        }
        Row->SetFont(Font);
    }
}

bool UChenMessages::HandleChenSelection(UUserWidget* Screen)
{
    if (!JiwuRent::IsChen(Screen) || !Screen->GetWorld()) return false;
    const int32 Page = JiwuRent::Number(Screen, TEXT("Page"));
    if (Page != 3 && Page != 10) return false;
    auto* State = Screen->GetWorld()->GetSubsystem<UChenMessages>();
    if (!State || State->GetScreen() != Screen) return false;
    const JiwuRent::FHistory History(Screen);
    if (History.Find(JiwuRent::Draft) != INDEX_NONE)
    {
        if (!State->bSending) State->StartAttempt();
        return true;
    }
    if (Page != 10) return false;

    const int32 Index = JiwuRent::Number(Screen, TEXT("HuiFuMuBiao"));
    const int32 Choice = JiwuRent::Number(Screen, TEXT("Selected"));
    if (Choice < 0 || Choice >= UE_ARRAY_COUNT(JiwuRent::DoorChoices)) return false;
    if (History.At(Index).Matches(JiwuRent::Arrival))
    {
        // Use a one-shot timer, independent of the phone's once-per-second queue tick.
        if (Choice == 1)
            Screen->GetWorld()->GetTimerManager().SetTimer(State->Answer, State, &UChenMessages::AnswerQuestion, 5.f);
        return false;
    }
    if (!History.At(Index).Matches(JiwuRent::Door)) return false;
    if (History.AddDraft(Screen, JiwuRent::DoorChoices[Choice]))
    {
        History.At(Index).CloseChoices();
        JiwuRent::OpenThread(Screen);
        State->StartAttempt();
        for (const FName Event : {FName(TEXT("SavePhone")), FName(TEXT("Refresh"))})
            if (auto* Function = Screen->FindFunction(Event)) Screen->ProcessEvent(Function, nullptr);
    }
    return true;
}

void UChenMessages::StartAttempt()
{
    bSending = true;
    GetWorld()->GetTimerManager().SetTimer(Transmission, this, &UChenMessages::FailAttempt, 3.f);
    UpdateChenThread(GetScreen(), false);
    if (auto* Scroll = Cast<UScrollBox>(JiwuRent::Object(GetScreen(), TEXT("ReaderScroll"))))
        Scroll->ScrollToEnd();
}

void UChenMessages::FailAttempt()
{
    bSending = false;
    UpdateChenThread(GetScreen(), false);
}

void UChenMessages::UpdateChenThread(UUserWidget* Screen, bool bRebuilt)
{
    if (!JiwuRent::IsChen(Screen) || JiwuRent::Number(Screen, TEXT("Page")) != 3 || !Screen->GetWorld()) return;
    auto* State = Screen->GetWorld()->GetSubsystem<UChenMessages>();
    if (!State || State->GetScreen() != Screen) return;

    if (bRebuilt)
    {
        State->Status.Reset();
        const JiwuRent::FHistory History(Screen);
        auto* Rows = Cast<UVerticalBox>(JiwuRent::Object(Screen, TEXT("DuiHuaLieBiao")));
        auto* Ids = FindFProperty<FArrayProperty>(Screen->GetClass(), TEXT("DuiHuaJiLu"));
        if (!Rows || !Ids || !CastField<FIntProperty>(Ids->Inner)) return;
        FScriptArrayHelper Indices(Ids, Ids->ContainerPtrToValuePtr<void>(Screen));
        for (int32 I = 0; I < Indices.Num(); ++I)
        {
            const int32 Index = *reinterpret_cast<int32*>(Indices.GetRawPtr(I));
            const JiwuRent::FRecord Entry = History.At(Index);
            auto* Row = Cast<UUserWidget>(Rows->GetChildAt(I));
            if (!Row) continue;
            // The phone usually scrolls to the signature. Start long letters at the greeting.
            if (I == Indices.Num() - 1 && (Entry.Matches(JiwuRent::Arrival) || Entry.Matches(JiwuRent::Door)))
            {
                if (auto* Scroll = Cast<UScrollBox>(JiwuRent::Object(Screen, TEXT("ReaderScroll"))))
                {
                    Rows->ForceLayoutPrepass();
                    float Offset = 0.f;
                    for (int32 Prior = 0; Prior < I; ++Prior)
                        Offset += Rows->GetChildAt(Prior)->GetDesiredSize().Y;
                    // SetScrollOffset also cancels the stock ScrollToEnd request for this frame.
                    Scroll->SetScrollOffset(Offset);
                }
            }

            if (!Entry.Matches(JiwuRent::Draft)) continue;
            auto* Frame = Cast<UBorder>(Row->GetRootWidget());
            auto* Text = Frame ? Cast<UTextBlock>(Frame->GetContent()) : nullptr;
            if (!Text) continue;
            // Keep the status inside the existing bubble so the phone measures one scrollable row.
            auto* Stack = NewObject<UVerticalBox>(Row);
            auto* Label = NewObject<UTextBlock>(Row);
            Label->SetFont(Text->GetFont());
            Label->SetColorAndOpacity(Text->GetColorAndOpacity());
            Frame->SetContent(Stack);
            Stack->AddChildToVerticalBox(Text);
            Stack->AddChildToVerticalBox(Label);
            State->Status = Label;
        }
    }

    FString Action = JiwuRent::Number(Screen, TEXT("HuiFuMuBiao")) >= 0 ? TEXT("回覆") : TEXT("");
    if (auto* Label = State->Status.Get())
    {
        const bool bSending = State->bSending;
        const FString Caption = bSending ? TEXT("傳送中…") : TEXT("！傳送失敗");
        if (Label->GetText().ToString() != Caption)
        {
            Label->SetText(FText::FromString(Caption));
        }
        Action = bSending ? TEXT("") : TEXT("重試");
    }
    if (auto* Left = Cast<UTextBlock>(JiwuRent::Object(Screen, TEXT("SoftLeftText"))))
        if (Left->GetText().ToString() != Action) Left->SetText(FText::FromString(Action));
}
