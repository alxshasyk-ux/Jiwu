#include "JiwuMenuSupport.h"
#include "Algo/Reverse.h"
#include "Blueprint/GameViewportSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"

namespace JiwuMenu
{
    template <typename T>
    T* Child(UUserWidget* M, const TCHAR* Key)
    {
        return M ? Cast<T>(M->GetWidgetFromName(Key)) : nullptr;
    }

    // Slate dispatches editor shortcuts before the pawn's key binding. Only take
    // plain Escape in this PIE viewport. Keep the existing binding in the EXE.
#if WITH_EDITOR
    class FPIEEscape final : public IInputProcessor
    {
        TWeakObjectPtr<UUserWidget> Menu;
    public:
        explicit FPIEEscape(UUserWidget* M) : Menu(M) {}
        virtual void Tick(float, FSlateApplication&, TSharedRef<ICursor>) override {}
        virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& E) override
        {
            if (E.GetKey()!=EKeys::Escape || E.IsAltDown() || E.IsControlDown() ||
                E.IsShiftDown() || E.IsCommandDown()) return false;
            UUserWidget* M=Menu.Get();
            UWorld* W=M ? M->GetWorld() : nullptr;
            if (!W || W->WorldType!=EWorldType::PIE || !M->IsInViewport()) return false;
            auto* PC=M->GetOwningPlayer();
            auto* V=W->GetGameViewport();
            if (!PC || !V || !PC->GetPawn()) return false;
            auto VP=V->GetGameViewportWidget();
            auto UI=M->GetCachedWidget();
            if (!(VP && VP->HasAnyUserFocusOrFocusedDescendants()) &&
                !(UI && UI->HasAnyUserFocusOrFocusedDescendants())) return false;
            if (E.IsRepeat() || V->IgnoreInput()) return true;
            const bool Paused=UGameplayStatics::IsGamePaused(W);
            if (Paused!=M->IsVisible()) return false;
            // Inspection and diary keep ownership of their own close keys.
            if (!Paused && (PC->bShowMouseCursor || !PC->GetPawn()->InputEnabled())) return false;
            auto* F=M->FindFunction(Paused ? TEXT("HandleMenuEscape") : TEXT("ShowPause"));
            if (!F || F->ParmsSize!=0) return false;
            M->ProcessEvent(F,nullptr);
            return true;
        }
    };
#endif

    struct FDisplay
    {
        FIntPoint Size;
        EWindowMode::Type Mode;
    };

    FDisplay Read(UWorld* W, UGameUserSettings& Settings)
    {
        FDisplay D{Settings.GetScreenResolution(),Settings.GetFullscreenMode()};
        if (auto* V=W->GetGameViewport(); V && V->Viewport)
        {
            const FIntPoint S=V->Viewport->GetSizeXY();
            if (S.X>0 && S.Y>0) D.Size=S;
            D.Mode=V->Viewport->GetWindowMode();
        }
        return D;
    }

    TArray<FIntPoint> Sizes(EWindowMode::Type Mode, FIntPoint Desktop)
    {
        TArray<FIntPoint> Result;
        if (Mode==EWindowMode::WindowedFullscreen) return Result;
        if (Mode==EWindowMode::Windowed)
        {
            UKismetSystemLibrary::GetConvenientWindowedResolutions(Result);
            for (auto S : {FIntPoint(1280,720),FIntPoint(1280,800),FIntPoint(1600,900),
                           FIntPoint(1920,1080),FIntPoint(1920,1200),FIntPoint(2560,1440)})
                Result.AddUnique(S);
            Result.RemoveAll([Desktop](FIntPoint S){
                return S.X<800 || S.Y<540 || S.X>Desktop.X-32 || S.Y>Desktop.Y-96;
            });
        }
        else
        {
            UKismetSystemLibrary::GetSupportedFullscreenResolutions(Result);
            Result.RemoveAll([](FIntPoint S){return S.X<800 || S.Y<540;});
        }
        Result.Sort([](FIntPoint A,FIntPoint B){return A.X==B.X ? A.Y<B.Y : A.X<B.X;});
        for (int32 I=Result.Num()-1; I>0; --I)
            if (Result[I]==Result[I-1]) Result.RemoveAt(I);
        return Result;
    }
}

void UJiwuMenuSupport::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    if (auto* GS=UGameViewportSubsystem::Get())
    {
        GS->OnWidgetAdded.AddUObject(this,&UJiwuMenuSupport::Added);
        GS->OnWidgetRemoved.AddUObject(this,&UJiwuMenuSupport::Removed);
    }
}

void UJiwuMenuSupport::Deinitialize()
{
    if (auto* GS=UGameViewportSubsystem::Get())
    {
        GS->OnWidgetAdded.RemoveAll(this);
        GS->OnWidgetRemoved.RemoveAll(this);
    }
    Detach();
    Super::Deinitialize();
}

void UJiwuMenuSupport::Added(UWidget* Widget, ULocalPlayer*)
{
    auto* M=Cast<UUserWidget>(Widget);
    if (!M || M->GetWorld()!=GetWorld() || M->GetClass()->GetFName()!=TEXT("WBP_JiwuMenu_C")) return;
    Detach();
    Menu=M;
#if WITH_EDITOR
    if (M->GetWorld()->WorldType==EWorldType::PIE && FSlateApplication::IsInitialized())
    {
        EscapeInput=MakeShared<JiwuMenu::FPIEEscape>(M);
        FSlateApplication::Get().RegisterInputPreProcessor(EscapeInput,0);
    }
#endif
    // Do not rely on world time. The main menu and the pause page both pause it.
    Ticker=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this,&UJiwuMenuSupport::Update),.08f);
}

void UJiwuMenuSupport::Removed(UWidget* Widget)
{
    if (Widget==Menu.Get()) Detach();
}

void UJiwuMenuSupport::Detach()
{
    if (EscapeInput && FSlateApplication::IsInitialized())
        FSlateApplication::Get().UnregisterInputPreProcessor(EscapeInput);
    EscapeInput.Reset();
    FTSTicker::GetCoreTicker().RemoveTicker(Ticker);
    Ticker.Reset();
    Menu.Reset();
    bBound=false;
    bDisplayPageOpen=false;
    LastMode=-1;
    ConfirmAt=0;
    WindowedSize=FIntPoint::ZeroValue;
    bExclusiveAvailable=true;
}

void UJiwuMenuSupport::BindDisplayControls()
{
    using namespace JiwuMenu;
    auto* M=Menu.Get();
    auto* L=Child<UButton>(M,TEXT("OptResolutionPrev"));
    auto* R=Child<UButton>(M,TEXT("OptResolutionNext"));
    auto* A=Child<UButton>(M,TEXT("OptDisplayPrev"));
    auto* B=Child<UButton>(M,TEXT("OptDisplayNext"));
    if (!L || !R || !A || !B || !Child<UTextBlock>(M,TEXT("OptResolutionValue")) ||
        !Child<UTextBlock>(M,TEXT("OptDisplayValue"))) return;
    // Replace only these four Blueprint click handlers. Leave the rest of the menu alone.
    for (auto* Button : {L,R,A,B}) Button->OnClicked.RemoveAll(M);
    L->OnClicked.AddUniqueDynamic(this,&UJiwuMenuSupport::PrevSize);
    R->OnClicked.AddUniqueDynamic(this,&UJiwuMenuSupport::NextSize);
    A->OnClicked.AddUniqueDynamic(this,&UJiwuMenuSupport::PrevMode);
    B->OnClicked.AddUniqueDynamic(this,&UJiwuMenuSupport::NextMode);
    bBound=true;
}

bool UJiwuMenuSupport::Update(float)
{
    using namespace JiwuMenu;
    auto* M=Menu.Get();
    if (!M || !M->GetWorld()) return false;
    if (!bBound) BindDisplayControls();
    auto* Pages=Child<UWidgetSwitcher>(M,TEXT("Pages"));
    const bool Open=Pages && M->IsVisible() && Pages->GetActiveWidget()==M->GetWidgetFromName(TEXT("Settings"));
    if (bBound && (Open || ConfirmAt>0) && GEngine && GEngine->GetGameUserSettings())
    {
        auto* S=GEngine->GetGameUserSettings();
        const auto D=Read(M->GetWorld(),*S);
        if (ConfirmAt>0 && FPlatformTime::Seconds()>=ConfirmAt)
        {
            // A driver can turn an exclusive request into borderless. Persist the
            // actual result and avoid trapping the next click on the same entry.
            if (S->GetFullscreenMode()==EWindowMode::Fullscreen && D.Mode!=EWindowMode::Fullscreen)
                bExclusiveAvailable=false;
            S->SetFullscreenMode(D.Mode);
            S->SetScreenResolution(D.Size);
            S->ConfirmVideoMode();
            S->SaveSettings();
            ConfirmAt=0;
        }
        if (Open && (!bDisplayPageOpen || D.Size!=LastSize || D.Mode!=LastMode)) Refresh();
    }
    bDisplayPageOpen=Open;
    return true;
}

void UJiwuMenuSupport::Refresh()
{
    using namespace JiwuMenu;
    auto* M=Menu.Get();
    auto& S=*GEngine->GetGameUserSettings();
    const auto D=Read(M->GetWorld(),S);
    const bool PIE=M->GetWorld()->WorldType==EWorldType::PIE;
    LastSize=D.Size;
    LastMode=D.Mode;
    const TCHAR* Mode=PIE ? TEXT("编辑器预览") : D.Mode==EWindowMode::Windowed ? TEXT("窗口") :
        D.Mode==EWindowMode::WindowedFullscreen ? TEXT("无边框全屏") : TEXT("全屏");
    if (auto* T=Child<UTextBlock>(M,TEXT("OptDisplayValue"))) T->SetText(FText::FromString(Mode));
    if (auto* T=Child<UTextBlock>(M,TEXT("OptResolutionValue")))
        T->SetText(FText::FromString(FString::Printf(TEXT("%d×%d"),D.Size.X,D.Size.Y)));
    const bool CanResize=!PIE && D.Mode!=EWindowMode::WindowedFullscreen &&
        Sizes(D.Mode,S.GetDesktopResolution()).ContainsByPredicate([D](FIntPoint P){return P!=D.Size;});
    for (const auto* Name:{TEXT("OptResolutionPrev"),TEXT("OptResolutionNext")})
        if (auto* B=Child<UButton>(M,Name)) B->SetIsEnabled(CanResize);
    for (const auto* Name:{TEXT("OptDisplayPrev"),TEXT("OptDisplayNext")})
        if (auto* B=Child<UButton>(M,Name)) B->SetIsEnabled(!PIE);
}

void UJiwuMenuSupport::PrevSize(){ Cycle(-1,false); }
void UJiwuMenuSupport::NextSize(){ Cycle(1,false); }
void UJiwuMenuSupport::PrevMode(){ Cycle(-1,true); }
void UJiwuMenuSupport::NextMode(){ Cycle(1,true); }

void UJiwuMenuSupport::Cycle(int32 Direction, bool bChangeMode)
{
    using namespace JiwuMenu;
    auto* M=Menu.Get();
    auto* S=GEngine ? GEngine->GetGameUserSettings() : nullptr;
    auto* W=M ? M->GetWorld() : nullptr;
    if (!W || W->WorldType!=EWorldType::Game || !S || !M->IsVisible()) return;
    auto D=Read(W,*S);
    const FIntPoint Desktop=S->GetDesktopResolution();
    if (Desktop.X<=0 || Desktop.Y<=0) return;
    if (bChangeMode)
    {
        if (D.Mode==EWindowMode::Windowed) WindowedSize=D.Size;
        if (bExclusiveAvailable)
            bExclusiveAvailable=!Sizes(EWindowMode::Fullscreen,Desktop).IsEmpty();
        if (bExclusiveAvailable)
        {
            constexpr EWindowMode::Type Modes[]={EWindowMode::Windowed,EWindowMode::WindowedFullscreen,EWindowMode::Fullscreen};
            const int32 N=D.Mode==EWindowMode::Windowed?0:(D.Mode==EWindowMode::WindowedFullscreen?1:2);
            D.Mode=Modes[(N+3+Direction)%3];
        }
        else D.Mode=D.Mode==EWindowMode::Windowed ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed;
        if (D.Mode==EWindowMode::Windowed && WindowedSize.X>0 && WindowedSize.Y>0 &&
            WindowedSize.X<=Desktop.X && WindowedSize.Y<=Desktop.Y)
            D.Size=WindowedSize;
    }
    auto Options=Sizes(D.Mode,Desktop);
    if (D.Mode==EWindowMode::WindowedFullscreen)
    {
        if (!bChangeMode) return;
        D.Size=Desktop;
    }
    else if (Options.Num())
    {
        if (bChangeMode)
        {
            if (!Options.Contains(D.Size) && !(D.Mode==EWindowMode::Windowed && D.Size==WindowedSize))
            {
                auto Best=Options[0];
                auto Dist=[D](FIntPoint P){return FMath::Abs(P.X-D.Size.X)+FMath::Abs(P.Y-D.Size.Y);};
                for (auto P:Options) if (Dist(P)<Dist(Best)) Best=P;
                D.Size=Best;
            }
        }
        else
        {
            if (Direction<0) Algo::Reverse(Options);
            auto Next=Options.FindByPredicate([D,Direction](FIntPoint P){
                return P.X==D.Size.X ? (P.Y-D.Size.Y)*Direction>0 : (P.X-D.Size.X)*Direction>0;
            });
            D.Size=Next ? *Next : Options[0];
        }
    }
    else if (!(bChangeMode && D.Mode==EWindowMode::Windowed)) return;
    S->SetFullscreenMode(D.Mode);
    S->SetScreenResolution(D.Size);
    S->ApplyResolutionSettings(false);
    ConfirmAt=FPlatformTime::Seconds()+.35;
}
