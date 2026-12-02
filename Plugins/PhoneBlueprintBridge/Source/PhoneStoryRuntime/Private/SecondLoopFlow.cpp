#include "SecondLoopFlow.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "UObject/UnrealType.h"
namespace {
bool Flag(AActor* A,const TCHAR* Name){auto P=A?FindFProperty<FBoolProperty>(A->GetClass(),Name):nullptr;return P&&P->GetPropertyValue_InContainer(A);}
void Call(AActor* A,const TCHAR* Name){if(A)if(auto F=A->FindFunction(Name))A->ProcessEvent(F,nullptr);}
void Lock(AActor* A,bool Value){
 auto F=A?A->FindFunction(TEXT("SetDoorLocked")):nullptr;if(!F)return;
 TArray<uint8> Params;Params.SetNumZeroed(F->ParmsSize);
 if(auto P=FindFProperty<FBoolProperty>(F,TEXT("NewLocked")))P->SetPropertyValue_InContainer(Params.GetData(),Value);
 A->ProcessEvent(F,Params.GetData());
}
void Record(AActor* A,const TCHAR* ID){
 auto F=A?A->FindFunction(TEXT("RecordCompleted")):nullptr;if(!F)return;
 TArray<uint8> Params;Params.SetNumZeroed(F->ParmsSize);
 if(auto P=FindFProperty<FNameProperty>(F,TEXT("TaskID")))P->SetPropertyValue_InContainer(Params.GetData(),FName(ID));
 A->ProcessEvent(F,Params.GetData());
}
void StopAudio(AActor* A){if(!A)return;TArray<UAudioComponent*> Audio;A->GetComponents(Audio);for(auto C:Audio)C->Stop();}
}
ASecondLoopFlow::ASecondLoopFlow(){PrimaryActorTick.bCanEverTick=true;}
void ASecondLoopFlow::BeginPlay(){
 Super::BeginPlay();
 if(Bagua)if(auto Event=FindFProperty<FMulticastDelegateProperty>(Bagua->GetClass(),TEXT("OnBaguaFlashFinished"))){
  FScriptDelegate Delegate;Delegate.BindUFunction(this,TEXT("HandleBaguaFlashFinished"));
  Event->AddDelegate(Delegate,Bagua,Event->ContainerPtrToValuePtr<void>(Bagua));
 }
}
void ASecondLoopFlow::HandleBaguaFlashFinished(){FlashFinished=true;}
void ASecondLoopFlow::Tick(float DeltaSeconds){
 Super::Tick(DeltaSeconds);
 auto P=LoopManager?FindFProperty<FIntProperty>(LoopManager->GetClass(),TEXT("CurrentLoop")):nullptr;
 if(!P||!Basin)return;
 const int32 Loop=P->GetPropertyValue_InContainer(LoopManager);
 if(Loop!=LastLoop){
  LastLoop=Loop;RecordedIncense=false;AppliedOffering=false;FlashFinished=false;StatueTurned=false;
  if(Loop==2){Lock(BedroomDoor,true);Lock(SealedDoor,true);if(SealToRemove)SealToRemove->SetVisibility(true);}
 }
 if(Loop!=2)return;
 if(!RecordedIncense&&Flag(Basin,TEXT("Having_Incense"))){RecordedIncense=true;Record(TaskManager,TEXT("L2_HasIncense"));}
 if(!AppliedOffering&&Flag(Basin,TEXT("bIncenseCompleted"))){
  AppliedOffering=true;
  if(!Flag(LoopManager,TEXT("L2_IncenseCompleted")))Call(LoopManager,TEXT("NotifyIncenseCompleted"));
  Record(TaskManager,TEXT("L2_OfferedIncense"));
  if(SealToRemove)SealToRemove->SetVisibility(false);
  StopAudio(SealedDoor);StopAudio(BedroomDoor);
  Call(LoopManager,TEXT("RefreshL2ExitDoor"));
 }
 if(AppliedOffering&&FlashFinished&&!StatueTurned){StatueTurned=true;Call(Statue,TEXT("StatueRotating"));}
}
