#pragma once

#include "CoreMinimal.h"
#include "GroceryItemTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "GroceryShoppingSubsystem.generated.h"

class UGroceryPathRecorderComponent;
class APawn;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGroceryRunFinished, const FGroceryRunScore&, Score);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGroceryItemStateChanged, FName, ItemId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShoppingListGenerated);

UCLASS(BlueprintType)
class GROCERYSHOPPER_API UGroceryShoppingSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Grocery")
	void ResetShoppingRun();

	UFUNCTION(BlueprintCallable, Category = "Grocery")
	void BeginShoppingRun(const FVector& InStartLocation, const FVector& InCheckoutLocation, bool bNavMeshForOptimal);

	UFUNCTION(BlueprintCallable, Category = "Grocery")
	void RegisterItem(const FGroceryItemDefinition& Definition, const FVector& WorldLocation, int32 Quantity = 1);

	UFUNCTION(BlueprintCallable, Category = "Grocery", meta = (ToolTip = "Registers every AGroceryItemActor in the world (call before BeginShoppingRun)."))
	void RegisterAllPlacedItemActors();

	UFUNCTION(BlueprintCallable, Category = "Grocery")
	bool TryCollectItem(FName ItemId);

	UFUNCTION(BlueprintCallable, Category = "Grocery|Interaction")
	bool TryInteractAtLookTarget(APawn* InteractingPawn, float MaxTraceDistance = 300.f, float SphereRadius = 10.f);

	UFUNCTION(BlueprintCallable, Category = "Grocery", meta = (DisplayName = "Bind Path Recorder"))
	void BindPathRecorder(UGroceryPathRecorderComponent* Recorder);

	/** Finds GroceryPathRecorder on the actor (e.g. player pawn) and binds it — use this if Bind Path Recorder does not appear. */
	UFUNCTION(BlueprintCallable, Category = "Grocery", meta = (DisplayName = "Bind Path Recorder From Actor"))
	void BindPathRecorderFromActor(AActor* ActorWithRecorder);

	UFUNCTION(BlueprintCallable, Category = "Grocery")
	void Checkout();

	UFUNCTION(BlueprintPure, Category = "Grocery")
	bool CanCheckout() const;

	UFUNCTION(BlueprintPure, Category = "Grocery", meta = (ToolTip = "True when every list item is in the cart."))
	bool AreAllItemsCollected() const;

	UFUNCTION(BlueprintPure, Category = "Grocery", meta = (ToolTip = "True when nothing is left to pick up (collected or spoiled)."))
	bool HasOutstandingItems() const;

	UFUNCTION(BlueprintPure, Category = "Grocery")
	float GetElapsedShoppingSeconds() const;

	UFUNCTION(BlueprintPure, Category = "Grocery")
	bool IsShoppingTimerRunning() const { return bTimerStarted; }

	UFUNCTION(BlueprintPure, Category = "Grocery")
	FGroceryRunScore GetLastScore() const { return CachedScore; }

	UFUNCTION(BlueprintPure, Category = "Grocery")
	const TArray<FGroceryItemRuntimeState>& GetItemStates() const { return ItemStates; }

	UFUNCTION(BlueprintPure, Category = "Grocery")
	TArray<FGroceryListEntryView> GetShoppingListView() const;

	UFUNCTION(BlueprintPure, Category = "Grocery")
	TArray<FGroceryListEntryView> GetMissedItemsView() const;

	UFUNCTION(BlueprintPure, Category = "Grocery")
	TArray<FGroceryListEntryView> GetUnnecessaryItemsView() const;

	UFUNCTION(BlueprintPure, Category = "Grocery")
	int32 GetTotalRequiredItemCount() const;

	UFUNCTION(BlueprintPure, Category = "Grocery")
	int32 GetTotalCollectedItemCount() const;

	UFUNCTION(BlueprintPure, Category = "Grocery|Path")
	TArray<FVector> GetPlayerPathPoints() const;

	UFUNCTION(BlueprintPure, Category = "Grocery|Path")
	TArray<FVector> GetOptimalPathPoints() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Score")
	float AssumedWalkSpeedUU = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Score", meta = (ClampMin = "0", ClampMax = "1"))
	float WeightTime = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Score", meta = (ClampMin = "0", ClampMax = "1"))
	float WeightPath = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Score", meta = (ClampMin = "0", ClampMax = "1"))
	float WeightQuality = 0.30f;

	UPROPERTY(BlueprintAssignable, Category = "Grocery")
	FOnGroceryRunFinished OnRunFinished;

	UPROPERTY(BlueprintAssignable, Category = "Grocery")
	FOnGroceryItemStateChanged OnItemSpoiled;

	UPROPERTY(BlueprintAssignable, Category = "Grocery")
	FOnGroceryItemStateChanged OnItemCollected;

	UPROPERTY(BlueprintAssignable, Category = "Grocery")
	FOnShoppingListGenerated OnShoppingListGenerated;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|List", meta = (ClampMin = "1"))
	int32 MinListTypesPerRun = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|List", meta = (ClampMin = "1"))
	int32 MaxListTypesPerRun = 8;

protected:
	void MaybeStartRunTimerFromMovement();
	void ProcessSpoilage();
	void ApplySpoilageDeadlinesFromRunStart();
	void GenerateShoppingList();
	int32 FindItemStateIndex(FName ItemId) const;
	TArray<FVector> BuildRequiredItemLocationsForRoute() const;
	FGroceryRunScore BuildScore(float ShoppingSeconds, float PlayerPathUU) const;

	UPROPERTY()
	TArray<FGroceryItemRuntimeState> ItemStates;

	UPROPERTY()
	TWeakObjectPtr<UGroceryPathRecorderComponent> PathRecorder;

	FVector StartLocation = FVector::ZeroVector;
	FVector CheckoutLocation = FVector::ZeroVector;
	bool bNavMeshForOptimal = false;
	bool bRunActive = false;
	bool bTimerStarted = false;
	double RunStartTime = 0.0;

	FGroceryRunScore CachedScore;

	FTimerHandle SpoilageTimerHandle;
};
