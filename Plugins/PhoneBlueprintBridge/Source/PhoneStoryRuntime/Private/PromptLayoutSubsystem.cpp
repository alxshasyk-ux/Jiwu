#include "PromptLayoutSubsystem.h"
#include "Blueprint/GameViewportSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Components/CanvasPanelSlot.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Actor.h"

void UPromptLayoutSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
 Super::Initialize(Collection);
 if (auto* Viewport = UGameViewportSubsystem::Get())
 {
  Viewport->OnWidgetAdded.AddUObject(this, &UPromptLayoutSubsystem::Added);
  Viewport->OnWidgetRemoved.AddUObject(this, &UPromptLayoutSubsystem::Removed);
 }
}

void UPromptLayoutSubsystem::Deinitialize()
{
 if (auto* Viewport = UGameViewportSubsystem::Get())
 {
  Viewport->OnWidgetAdded.RemoveAll(this);
  Viewport->OnWidgetRemoved.RemoveAll(this);
 }
 Super::Deinitialize();
}

bool UPromptLayoutSubsystem::HasOpenItemScreen() const
{
 for (const auto& Screen : ItemScreens)
  if (Screen.IsValid() && Screen->IsVisible() && Screen->GetRenderOpacity() > 0.f) return true;
 return false;
}

void UPromptLayoutSubsystem::Added(UWidget* Widget, ULocalPlayer*)
{
 auto* W = Cast<UUserWidget>(Widget);
 if (!W || W->GetWorld() != GetWorld()) return;
 const FName Type = W->GetClass()->GetFName();
 if (Type == TEXT("W_DisplayObject1_C") || Type == TEXT("W_DisplayObject_C") ||
     Type == TEXT("DiaryReader") || Type == TEXT("note_widget_C") ||
     Type == TEXT("Calendar_widget_C") || Type == TEXT("NewWidgetBlueprint_C") ||
     Type == TEXT("WBP_MainMenu110_C"))
 {
  ItemScreens.Add(W);
  return;
 }
 if (Type == TEXT("WBP_InspectionPrompt_C")) Inspect = W;
 else if (Type == TEXT("WBP_InteractPrompt_C")) Interact = W;
 else if (Type == TEXT("WBP_InteractPrompt1_C")) PaperInteract = W;
 else return;
 W->OnNativeVisibilityChanged.RemoveAll(this);
 W->OnNativeVisibilityChanged.AddWeakLambda(this, [this](ESlateVisibility){ Refresh(); });
 Refresh();
}

void UPromptLayoutSubsystem::Removed(UWidget* Widget)
{
 if (!Widget) return;
 if (auto* Screen = Cast<UUserWidget>(Widget)) ItemScreens.Remove(Screen);
 if (Widget == Inspect.Get()) Inspect.Reset();
 else if (Widget == Interact.Get()) Interact.Reset();
 else if (Widget == PaperInteract.Get()) PaperInteract.Reset();
 else return;
 CastChecked<UUserWidget>(Widget)->OnNativeVisibilityChanged.RemoveAll(this);
 Refresh();
}

void UPromptLayoutSubsystem::Refresh()
{
 auto Visible = [](UUserWidget* W)
 {
  return W && W->GetVisibility()!=ESlateVisibility::Collapsed && W->GetVisibility()!=ESlateVisibility::Hidden;
 };
 const bool HasE = Visible(Interact.Get());
 const bool Pair = Visible(Inspect.Get()) && (HasE || Visible(PaperInteract.Get()));
 if (Inspect.IsValid())
  if (auto* Slash = Inspect->GetWidgetFromName(TEXT("PairSeparator")))
   Slash->SetVisibility(Pair ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
 if (Interact.IsValid())
  Interact->SetRenderTranslation(FVector2D(Pair ? 138.f : 0.f, 0.f));

 // The paper actor can supply its own E prompt in addition to the player's.
 if (PaperInteract.IsValid())
 {
  PaperInteract->SetRenderOpacity(HasE && Pair ? 0.f : 1.f);
  for (const bool Key : {true,false})
  {
   auto* Child = PaperInteract->GetWidgetFromName(Key ? TEXT("CapCanvasPanel_48E") : TEXT("CapAction"));
   auto* Slot = Child ? Cast<UCanvasPanelSlot>(Child->Slot) : nullptr;
   if (!Slot) continue;
   Slot->SetAnchors(FAnchors(.5f, Pair ? .5f : 1.f));
   Slot->SetPosition(Pair ? FVector2D(Key ? 202.f : 282.f,44.f) : FVector2D(Key ? -52.f : 28.f,-170.f));
  }
 }
}
