#pragma once

#include "CoreMinimal.h"
#include "GroceryItemTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GroceryPathRecorderComponent.h"
#include "GroceryShoppingBlueprintLibrary.generated.h"

class AActor;
class APawn;
class APlayerController;
class UGroceryShoppingSubsystem;

UCLASS()
class GROCERYSHOPPER_API UGroceryShoppingBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Pass any object in the level (e.g. Player Controller, Pawn, or Game Instance). World Context meta omitted so the pin stays visible in Level Blueprint. */
	UFUNCTION(BlueprintPure, Category = "Grocery")
	static UGroceryShoppingSubsystem* GetGroceryShoppingSubsystem(UObject* WorldContextObject);

	/**
	 * Same as UGroceryShoppingSubsystem::BindPathRecorder — use this node if dragging off Get Grocery
	 * Shopping Subsystem shows no callable functions (World subsystems are inconsistent in Blueprint).
	 */
	UFUNCTION(BlueprintCallable, Category = "Grocery", meta = (DisplayName = "Bind Path Recorder"))
	static void GroceryBindPathRecorder(UObject* WorldContextObject, UGroceryPathRecorderComponent* Recorder);

	UFUNCTION(BlueprintCallable, Category = "Grocery", meta = (DisplayName = "Bind Path Recorder From Actor"))
	static void GroceryBindPathRecorderFromActor(UObject* WorldContextObject, AActor* ActorWithRecorder);

	UFUNCTION(BlueprintCallable, Category = "Grocery", meta = (DisplayName = "Checkout"))
	static void GroceryCheckout(UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "Grocery", meta = (DisplayName = "Can Checkout"))
	static bool GroceryCanCheckout(UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "Grocery", meta = (DisplayName = "Get Elapsed Shopping Seconds"))
	static float GroceryGetElapsedShoppingSeconds(UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "Grocery", meta = (DisplayName = "Is Shopping Timer Running"))
	static bool GroceryIsShoppingTimerRunning(UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "Grocery", meta = (DisplayName = "Get Last Score"))
	static FGroceryRunScore GroceryGetLastScore(UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "Grocery", meta = (DisplayName = "Try Interact At Look Target"))
	static bool GroceryTryInteractAtLookTarget(
		UObject* WorldContextObject, APawn* InteractingPawn, float MaxTraceDistance = 300.f, float SphereRadius = 10.f);

	UFUNCTION(BlueprintPure, Category = "Grocery", meta = (DisplayName = "Get Shopping List View"))
	static TArray<FGroceryListEntryView> GroceryGetShoppingListView(UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "Grocery", meta = (DisplayName = "Get Missed Items View"))
	static TArray<FGroceryListEntryView> GroceryGetMissedItemsView(UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "Grocery", meta = (DisplayName = "Get Unnecessary Items View"))
	static TArray<FGroceryListEntryView> GroceryGetUnnecessaryItemsView(UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "Grocery|UI", meta = (DisplayName = "Apply Finish Screen Mode"))
	static void GroceryApplyFinishScreenMode(UObject* WorldContextObject, APlayerController* PlayerController);

	UFUNCTION(BlueprintCallable, Category = "Grocery", meta = (DisplayName = "Initialize Grocery Run"))
	static void GroceryInitializeRun(UObject* WorldContextObject, AActor* StartActor, AActor* CheckoutActor,
		bool bUseNavMeshForOptimalPath, AActor* PathRecorderActor);

	UFUNCTION(BlueprintPure, Category = "Grocery|Path", meta = (DisplayName = "Get Player Path Points"))
	static TArray<FVector> GroceryGetPlayerPathPoints(UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "Grocery|Path", meta = (DisplayName = "Get Optimal Path Points"))
	static TArray<FVector> GroceryGetOptimalPathPoints(UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "Grocery|Score", meta = (DisplayName = "Get Letter Grade Text"))
	static FText GroceryGetLetterGradeText(int32 LetterGrade);

	UFUNCTION(BlueprintPure, Category = "Grocery|Score", meta = (DisplayName = "Get Expected Time Seconds"))
	static float GroceryGetExpectedTimeSeconds(const FGroceryRunScore& Score, float AssumedWalkSpeedUU = 600.f);

	UFUNCTION(BlueprintPure, Category = "Grocery|Score", meta = (DisplayName = "Get Expected Time With Pickup Buffer"))
	static float GroceryGetExpectedTimeWithPickupBuffer(
		const FGroceryRunScore& Score, float AssumedWalkSpeedUU = 600.f, float PickupBufferSecondsPerItem = 0.35f);

	UFUNCTION(BlueprintPure, Category = "Grocery|Score", meta = (DisplayName = "Get Path Similarity Percent"))
	static float GroceryGetPathSimilarityPercent(const FGroceryRunScore& Score);
};
