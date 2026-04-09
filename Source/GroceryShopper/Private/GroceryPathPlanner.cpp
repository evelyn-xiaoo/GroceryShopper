#include "GroceryPathPlanner.h"

#include "Engine/World.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

#include <algorithm>

float UGroceryPathPlanner::PairwiseDistance(UWorld* World, const FVector& A, const FVector& B, bool bUseNavMesh)
{
	if (!bUseNavMesh || !World)
	{
		return FVector::Dist(A, B);
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	const auto ProjectToNav = [&](const FVector& P) -> FVector
	{
		if (!NavSys)
		{
			return P;
		}
		FNavLocation Out;
		return NavSys->ProjectPointToNavigation(P, Out, FVector(150.f, 150.f, 300.f)) ? Out.Location : P;
	};
	const FVector NavA = ProjectToNav(A);
	const FVector NavB = ProjectToNav(B);

	UNavigationPath* Path =
		UNavigationSystemV1::FindPathToLocationSynchronously(World, NavA, NavB, nullptr, nullptr);
	if (!Path || !Path->IsValid() || Path->PathPoints.Num() < 2)
	{
		return FVector::Dist(NavA, NavB);
	}

	float Len = 0.f;
	for (int32 i = 1; i < Path->PathPoints.Num(); ++i)
	{
		Len += FVector::Dist(Path->PathPoints[i - 1], Path->PathPoints[i]);
	}
	return Len;
}

float UGroceryPathPlanner::ComputePathPolylineLength(const TArray<FVector>& Points)
{
	if (Points.Num() < 2)
	{
		return 0.f;
	}
	float Len = 0.f;
	for (int32 i = 1; i < Points.Num(); ++i)
	{
		Len += FVector::Dist(Points[i - 1], Points[i]);
	}
	return Len;
}

bool UGroceryPathPlanner::SolveTSPBruteForce(const TArray<TArray<float>>& DistMatrix, int32 StartIndex,
	int32 EndIndex, const TArray<int32>& ItemIndices, float& OutBestLength, TArray<int32>& OutBestOrder)
{
	const int32 N = ItemIndices.Num();
	if (N == 0)
	{
		OutBestLength = DistMatrix[StartIndex][EndIndex];
		OutBestOrder.Reset();
		return true;
	}

	TArray<int32> Perm = ItemIndices;
	std::sort(Perm.GetData(), Perm.GetData() + Perm.Num());

	OutBestLength = TNumericLimits<float>::Max();
	OutBestOrder.Reset();

	do
	{
		float Len = DistMatrix[StartIndex][Perm[0]];
		for (int32 i = 0; i < N - 1; ++i)
		{
			Len += DistMatrix[Perm[i]][Perm[i + 1]];
		}
		Len += DistMatrix[Perm[N - 1]][EndIndex];

		if (Len < OutBestLength)
		{
			OutBestLength = Len;
			OutBestOrder = Perm;
		}
	} while (std::next_permutation(Perm.GetData(), Perm.GetData() + Perm.Num()));

	return true;
}

bool UGroceryPathPlanner::SolveTSPHeuristicNearestNeighbor(const TArray<TArray<float>>& DistMatrix, int32 StartIndex,
	int32 EndIndex, const TArray<int32>& ItemIndices, float& OutLength, TArray<int32>& OutOrder)
{
	TArray<int32> Remaining = ItemIndices;
	OutOrder.Reset();

	int32 Current = StartIndex;
	float Len = 0.f;

	while (Remaining.Num() > 0)
	{
		int32 BestIdx = 0;
		float BestDist = TNumericLimits<float>::Max();
		for (int32 i = 0; i < Remaining.Num(); ++i)
		{
			const int32 Candidate = Remaining[i];
			const float D = DistMatrix[Current][Candidate];
			if (D < BestDist)
			{
				BestDist = D;
				BestIdx = i;
			}
		}

		const int32 NextNode = Remaining[BestIdx];
		Remaining.RemoveAtSwap(BestIdx);
		Len += DistMatrix[Current][NextNode];
		Current = NextNode;
		OutOrder.Add(NextNode);
	}

	Len += DistMatrix[Current][EndIndex];
	OutLength = Len;
	return true;
}

bool UGroceryPathPlanner::ComputeOptimalShoppingRoute(UObject* WorldContextObject, const FVector& StartLocation,
	const FVector& CheckoutLocation, const TArray<FVector>& ItemLocations, bool bUseNavMeshDistances,
	float& OutTotalDistance, TArray<int32>& OutItemVisitOrder)
{
	OutTotalDistance = 0.f;
	OutItemVisitOrder.Reset();

	UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;

	const int32 ItemCount = ItemLocations.Num();
	if (ItemCount == 0)
	{
		OutTotalDistance = PairwiseDistance(World, StartLocation, CheckoutLocation, bUseNavMeshDistances);
		return true;
	}

	const int32 NodeCount = ItemCount + 2;
	const int32 StartIndex = 0;
	const int32 EndIndex = NodeCount - 1;

	TArray<FVector> Nodes;
	Nodes.Reserve(NodeCount);
	Nodes.Add(StartLocation);
	for (const FVector& P : ItemLocations)
	{
		Nodes.Add(P);
	}
	Nodes.Add(CheckoutLocation);

	TArray<TArray<float>> DistMatrix;
	DistMatrix.SetNum(NodeCount);
	for (int32 i = 0; i < NodeCount; ++i)
	{
		DistMatrix[i].SetNumZeroed(NodeCount);
	}

	for (int32 i = 0; i < NodeCount; ++i)
	{
		for (int32 j = i + 1; j < NodeCount; ++j)
		{
			const float D = PairwiseDistance(World, Nodes[i], Nodes[j], bUseNavMeshDistances);
			DistMatrix[i][j] = D;
			DistMatrix[j][i] = D;
		}
	}

	TArray<int32> ItemIndices;
	ItemIndices.Reserve(ItemCount);
	for (int32 i = 0; i < ItemCount; ++i)
	{
		ItemIndices.Add(i + 1);
	}

	const int32 MaxBrute = 10;
	if (ItemCount <= MaxBrute)
	{
		SolveTSPBruteForce(DistMatrix, StartIndex, EndIndex, ItemIndices, OutTotalDistance, OutItemVisitOrder);
		for (int32& Idx : OutItemVisitOrder)
		{
			Idx = Idx - 1;
		}
		return true;
	}

	TArray<int32> InternalOrder;
	SolveTSPHeuristicNearestNeighbor(DistMatrix, StartIndex, EndIndex, ItemIndices, OutTotalDistance, InternalOrder);
	OutItemVisitOrder.Reset();
	for (const int32 Idx : InternalOrder)
	{
		OutItemVisitOrder.Add(Idx - 1);
	}
	return true;
}
