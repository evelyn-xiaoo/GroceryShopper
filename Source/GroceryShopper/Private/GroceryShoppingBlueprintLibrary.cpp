#include "GroceryShoppingBlueprintLibrary.h"

#include "GroceryShoppingSubsystem.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Blueprint/WidgetBlueprintLibrary.h"

UGroceryShoppingSubsystem* UGroceryShoppingBlueprintLibrary::GetGroceryShoppingSubsystem(UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return nullptr;
	}
	UWorld* World = WorldContextObject->GetWorld();
	return World ? World->GetSubsystem<UGroceryShoppingSubsystem>() : nullptr;
}

void UGroceryShoppingBlueprintLibrary::GroceryBindPathRecorder(UObject* WorldContextObject, UGroceryPathRecorderComponent* Recorder)
{
	if (UGroceryShoppingSubsystem* Sub = GetGroceryShoppingSubsystem(WorldContextObject))
	{
		Sub->BindPathRecorder(Recorder);
	}
}

void UGroceryShoppingBlueprintLibrary::GroceryBindPathRecorderFromActor(UObject* WorldContextObject, AActor* ActorWithRecorder)
{
	if (UGroceryShoppingSubsystem* Sub = GetGroceryShoppingSubsystem(WorldContextObject))
	{
		Sub->BindPathRecorderFromActor(ActorWithRecorder);
	}
}

void UGroceryShoppingBlueprintLibrary::GroceryCheckout(UObject* WorldContextObject)
{
	if (UGroceryShoppingSubsystem* Sub = GetGroceryShoppingSubsystem(WorldContextObject))
	{
		Sub->Checkout();
	}
}

bool UGroceryShoppingBlueprintLibrary::GroceryCanCheckout(UObject* WorldContextObject)
{
	const UGroceryShoppingSubsystem* Sub = GetGroceryShoppingSubsystem(WorldContextObject);
	return Sub ? Sub->CanCheckout() : false;
}

float UGroceryShoppingBlueprintLibrary::GroceryGetElapsedShoppingSeconds(UObject* WorldContextObject)
{
	const UGroceryShoppingSubsystem* Sub = GetGroceryShoppingSubsystem(WorldContextObject);
	return Sub ? Sub->GetElapsedShoppingSeconds() : 0.f;
}

bool UGroceryShoppingBlueprintLibrary::GroceryIsShoppingTimerRunning(UObject* WorldContextObject)
{
	const UGroceryShoppingSubsystem* Sub = GetGroceryShoppingSubsystem(WorldContextObject);
	return Sub ? Sub->IsShoppingTimerRunning() : false;
}

FGroceryRunScore UGroceryShoppingBlueprintLibrary::GroceryGetLastScore(UObject* WorldContextObject)
{
	const UGroceryShoppingSubsystem* Sub = GetGroceryShoppingSubsystem(WorldContextObject);
	return Sub ? Sub->GetLastScore() : FGroceryRunScore();
}

bool UGroceryShoppingBlueprintLibrary::GroceryTryInteractAtLookTarget(
	UObject* WorldContextObject, APawn* InteractingPawn, float MaxTraceDistance, float SphereRadius)
{
	if (UGroceryShoppingSubsystem* Sub = GetGroceryShoppingSubsystem(WorldContextObject))
	{
		return Sub->TryInteractAtLookTarget(InteractingPawn, MaxTraceDistance, SphereRadius);
	}
	return false;
}

TArray<FGroceryListEntryView> UGroceryShoppingBlueprintLibrary::GroceryGetShoppingListView(UObject* WorldContextObject)
{
	const UGroceryShoppingSubsystem* Sub = GetGroceryShoppingSubsystem(WorldContextObject);
	return Sub ? Sub->GetShoppingListView() : TArray<FGroceryListEntryView>();
}

TArray<FGroceryListEntryView> UGroceryShoppingBlueprintLibrary::GroceryGetMissedItemsView(UObject* WorldContextObject)
{
	const UGroceryShoppingSubsystem* Sub = GetGroceryShoppingSubsystem(WorldContextObject);
	return Sub ? Sub->GetMissedItemsView() : TArray<FGroceryListEntryView>();
}

TArray<FGroceryListEntryView> UGroceryShoppingBlueprintLibrary::GroceryGetUnnecessaryItemsView(UObject* WorldContextObject)
{
	const UGroceryShoppingSubsystem* Sub = GetGroceryShoppingSubsystem(WorldContextObject);
	return Sub ? Sub->GetUnnecessaryItemsView() : TArray<FGroceryListEntryView>();
}

void UGroceryShoppingBlueprintLibrary::GroceryApplyFinishScreenMode(UObject* WorldContextObject, APlayerController* PlayerController)
{
	if (!WorldContextObject || !PlayerController)
	{
		return;
	}

	APawn* Pawn = PlayerController->GetPawn();
	if (Pawn)
	{
		Pawn->DisableInput(PlayerController);
		Pawn->SetActorHiddenInGame(true);
	}

	PlayerController->bShowMouseCursor = true;
	UWidgetBlueprintLibrary::SetInputMode_UIOnlyEx(PlayerController, nullptr, EMouseLockMode::DoNotLock, true);
}

void UGroceryShoppingBlueprintLibrary::GroceryInitializeRun(UObject* WorldContextObject, AActor* StartActor,
	AActor* CheckoutActor, bool bUseNavMeshForOptimalPath, AActor* PathRecorderActor)
{
	UGroceryShoppingSubsystem* Sub = GetGroceryShoppingSubsystem(WorldContextObject);
	if (!Sub)
	{
		return;
	}

	const FVector StartLoc = StartActor ? StartActor->GetActorLocation() : FVector::ZeroVector;
	const FVector CheckoutLoc = CheckoutActor ? CheckoutActor->GetActorLocation() : FVector::ZeroVector;

	Sub->ResetShoppingRun();
	Sub->RegisterAllPlacedItemActors();
	Sub->BeginShoppingRun(StartLoc, CheckoutLoc, bUseNavMeshForOptimalPath);
	if (PathRecorderActor)
	{
		Sub->BindPathRecorderFromActor(PathRecorderActor);
	}
}

TArray<FVector> UGroceryShoppingBlueprintLibrary::GroceryGetPlayerPathPoints(UObject* WorldContextObject)
{
	const UGroceryShoppingSubsystem* Sub = GetGroceryShoppingSubsystem(WorldContextObject);
	return Sub ? Sub->GetPlayerPathPoints() : TArray<FVector>();
}

TArray<FVector> UGroceryShoppingBlueprintLibrary::GroceryGetOptimalPathPoints(UObject* WorldContextObject)
{
	const UGroceryShoppingSubsystem* Sub = GetGroceryShoppingSubsystem(WorldContextObject);
	return Sub ? Sub->GetOptimalPathPoints() : TArray<FVector>();
}

FText UGroceryShoppingBlueprintLibrary::GroceryGetLetterGradeText(int32 LetterGrade)
{
	switch (LetterGrade)
	{
	case 5:
		return FText::FromString(TEXT("A"));
	case 4:
		return FText::FromString(TEXT("B"));
	case 3:
		return FText::FromString(TEXT("C"));
	case 2:
		return FText::FromString(TEXT("D"));
	default:
		return FText::FromString(TEXT("F"));
	}
}

float UGroceryShoppingBlueprintLibrary::GroceryGetExpectedTimeSeconds(const FGroceryRunScore& Score, float AssumedWalkSpeedUU)
{
	const float SafeSpeed = FMath::Max(AssumedWalkSpeedUU, KINDA_SMALL_NUMBER);
	return Score.OptimalDistanceUU / SafeSpeed;
}

float UGroceryShoppingBlueprintLibrary::GroceryGetExpectedTimeWithPickupBuffer(
	const FGroceryRunScore& Score, float AssumedWalkSpeedUU, float PickupBufferSecondsPerItem)
{
	const float TravelTime = GroceryGetExpectedTimeSeconds(Score, AssumedWalkSpeedUU);
	const float PickupBuffer = FMath::Max(0.f, PickupBufferSecondsPerItem) * FMath::Max(0, Score.RequiredItemCount);
	return TravelTime + PickupBuffer;
}

float UGroceryShoppingBlueprintLibrary::GroceryGetPathSimilarityPercent(const FGroceryRunScore& Score)
{
	return FMath::Clamp(Score.PathEfficiency01 * 100.f, 0.f, 100.f);
}
