#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GroceryPathPlanner.generated.h"

UCLASS()
class GROCERYSHOPPER_API UGroceryPathPlanner : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Grocery|Path", meta = (WorldContext = "WorldContextObject"))
	static bool ComputeOptimalShoppingRoute(
		UObject* WorldContextObject,
		const FVector& StartLocation,
		const FVector& CheckoutLocation,
		const TArray<FVector>& ItemLocations,
		bool bUseNavMeshDistances,
		float& OutTotalDistance,
		TArray<int32>& OutItemVisitOrder);

	UFUNCTION(BlueprintPure, Category = "Grocery|Path")
	static float ComputePathPolylineLength(const TArray<FVector>& Points);

private:
	static float PairwiseDistance(UWorld* World, const FVector& A, const FVector& B, bool bUseNavMesh);

	static bool SolveTSPBruteForce(const TArray<TArray<float>>& DistMatrix, int32 StartIndex, int32 EndIndex,
		const TArray<int32>& ItemIndices, float& OutBestLength, TArray<int32>& OutBestOrder);

	static bool SolveTSPHeuristicNearestNeighbor(const TArray<TArray<float>>& DistMatrix, int32 StartIndex,
		int32 EndIndex, const TArray<int32>& ItemIndices, float& OutLength, TArray<int32>& OutOrder);
};
