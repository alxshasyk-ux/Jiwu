#pragma once

#include "CoreMinimal.h"

class AActor;
class UWidgetComponent;
class SWidget;

TSharedRef<SWidget> MakePhoneMirrorInput(AActor* Phone, UWidgetComponent* Screen);
