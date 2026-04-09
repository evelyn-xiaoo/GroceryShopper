#include "GroceryShoppingSubsystem.h"

#include "GroceryItemActor.h"
#include "GroceryPathPlanner.h"
#include "GroceryPathRecorderComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "EngineUtils.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

void UGroceryShoppingSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UGroceryShoppingSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpoilageTimerHandle);
	}
	Super::Deinitialize();
}

void UGroceryShoppingSubsystem::ResetShoppingRun()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpoilageTimerHandle);
	}
	ItemStates.Reset();
	PathRecorder.Reset();
	bRunActive = false;
	bTimerStarted = false;
	RunStartTime = 0.0;
	CachedScore = FGroceryRunScore();
}

void UGroceryShoppingSubsystem::BeginShoppingRun(const FVector& InStartLocation, const FVector& InCheckoutLocation,
	bool bNavMeshForOptimalIn)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpoilageTimerHandle);
	}
	CachedScore = FGroceryRunScore();

	StartLocation = InStartLocation;
	CheckoutLocation = InCheckoutLocation;
	bNavMeshForOptimal = bNavMeshForOptimalIn;
	bRunActive = true;
	bTimerStarted = false;
	RunStartTime = 0.0;

	GenerateShoppingList();
	// Spoilage deadlines are initialized when movement starts the run timer.
	for (FGroceryItemRuntimeState& S : ItemStates)
	{
		S.SpoilDeadlineWorldTime = TNumericLimits<float>::Max();
	}

	if (PathRecorder.IsValid())
	{
		PathRecorder->ResetPath();
		PathRecorder->SetRecordingEnabled(true);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			SpoilageTimerHandle, this, &UGroceryShoppingSubsystem::ProcessSpoilage, 0.25f, true);
	}
}

void UGroceryShoppingSubsystem::RegisterItem(const FGroceryItemDefinition& Definition, const FVector& WorldLocation, int32 Quantity)
{
	if (Definition.ItemId.IsNone() || Quantity <= 0)
	{
		return;
	}

	const int32 ExistingIndex = FindItemStateIndex(Definition.ItemId);
	if (ExistingIndex != INDEX_NONE)
	{
		FGroceryItemRuntimeState& Existing = ItemStates[ExistingIndex];
		Existing.AvailableQuantity += Quantity;
		Existing.WorldLocations.Add(WorldLocation);
		return;
	}

	FGroceryItemRuntimeState State;
	State.ItemId = Definition.ItemId;
	State.DisplayName = Definition.DisplayName.IsEmpty() ? FText::FromName(Definition.ItemId) : Definition.DisplayName;
	State.WorldLocations.Add(WorldLocation);
	State.SpoilAfterSeconds = Definition.SpoilAfterSeconds;
	State.bRequiresColdChain = Definition.bRequiresRefrigeration
		|| Definition.Category == EGroceryItemCategory::ColdChain
		|| Definition.Category == EGroceryItemCategory::Perishable;
	State.RequiredQuantity = 0;
	State.CollectedQuantity = 0;
	State.AvailableQuantity = Quantity;
	State.SpoiledQuantity = 0;
	State.MinRequiredQuantity = FMath::Max(1, Definition.MinRequiredQuantity);
	State.MaxRequiredQuantity = FMath::Max(State.MinRequiredQuantity, Definition.MaxRequiredQuantity);
	State.bCanAppearInShoppingList = Definition.bCanAppearInShoppingList;
	State.SpoilDeadlineWorldTime = TNumericLimits<float>::Max();
	ItemStates.Add(State);
}

void UGroceryShoppingSubsystem::RegisterAllPlacedItemActors()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	for (TActorIterator<AGroceryItemActor> It(World); It; ++It)
	{
		AGroceryItemActor* A = *It;
		if (IsValid(A))
		{
			RegisterItem(A->ItemDefinition, A->GetActorLocation(), A->AvailableQuantity);
		}
	}
}

void UGroceryShoppingSubsystem::ApplySpoilageDeadlinesFromRunStart()
{
	if (!GetWorld())
	{
		return;
	}
	const float Start = static_cast<float>(RunStartTime);
	for (FGroceryItemRuntimeState& S : ItemStates)
	{
		if (S.SpoilAfterSeconds > 0.f && S.RequiredQuantity > 0)
		{
			S.SpoilDeadlineWorldTime = Start + S.SpoilAfterSeconds;
		}
		else
		{
			S.SpoilDeadlineWorldTime = TNumericLimits<float>::Max();
		}
	}
}

void UGroceryShoppingSubsystem::BindPathRecorder(UGroceryPathRecorderComponent* Recorder)
{
	PathRecorder = Recorder;
	if (Recorder)
	{
		Recorder->ResetPath();
		Recorder->SetRecordingEnabled(true);
	}
}

void UGroceryShoppingSubsystem::BindPathRecorderFromActor(AActor* ActorWithRecorder)
{
	if (!ActorWithRecorder)
	{
		return;
	}
	UGroceryPathRecorderComponent* Recorder =
		ActorWithRecorder->FindComponentByClass<UGroceryPathRecorderComponent>();
	BindPathRecorder(Recorder);
}

bool UGroceryShoppingSubsystem::TryCollectItem(FName ItemId)
{
	if (ItemId.IsNone())
	{
		return false;
	}
	for (FGroceryItemRuntimeState& S : ItemStates)
	{
		if (S.ItemId == ItemId)
		{
			if (S.AvailableQuantity <= 0)
			{
				return false;
			}
			S.AvailableQuantity = FMath::Max(0, S.AvailableQuantity - 1);
			S.CollectedQuantity += 1;
			OnItemCollected.Broadcast(S.ItemId);
			return true;
		}
	}
	return false;
}

bool UGroceryShoppingSubsystem::TryInteractAtLookTarget(APawn* InteractingPawn, float MaxTraceDistance, float SphereRadius)
{
	if (!IsValid(InteractingPawn) || !GetWorld())
	{
		return false;
	}

	const FVector Start = InteractingPawn->GetPawnViewLocation();
	const FVector End = Start + InteractingPawn->GetViewRotation().Vector() * FMath::Max(50.f, MaxTraceDistance);
	FHitResult HitResult;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GroceryInteractTrace), false, InteractingPawn);
	const bool bHit = GetWorld()->SweepSingleByChannel(
		HitResult, Start, End, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(FMath::Max(1.f, SphereRadius)),
		Params);

	if (bHit)
	{
		if (AGroceryItemActor* ItemActor = Cast<AGroceryItemActor>(HitResult.GetActor()))
		{
			return ItemActor->TryInteract(InteractingPawn);
		}
	}

	// Fallback for items whose visible meshes don't provide reliable trace hits.
	// Pick the best candidate that the pawn can currently interact with.
	const FVector ViewDir = InteractingPawn->GetViewRotation().Vector().GetSafeNormal();
	const float MaxDist = FMath::Max(50.f, MaxTraceDistance) + FMath::Max(1.f, SphereRadius);
	AGroceryItemActor* BestItem = nullptr;
	float BestScore = -TNumericLimits<float>::Max();

	for (TActorIterator<AGroceryItemActor> It(GetWorld()); It; ++It)
	{
		AGroceryItemActor* Item = *It;
		if (!IsValid(Item) || !Item->CanInteract(InteractingPawn))
		{
			continue;
		}

		const FVector ToItem = Item->GetActorLocation() - Start;
		const float Dist = ToItem.Size();
		if (Dist > MaxDist)
		{
			continue;
		}

		const float Align = FVector::DotProduct(ViewDir, ToItem.GetSafeNormal());
		const float DistScore = 1.f - FMath::Clamp(Dist / MaxDist, 0.f, 1.f);
		const float Score = Align * 0.8f + DistScore * 0.2f;
		if (Score > BestScore)
		{
			BestScore = Score;
			BestItem = Item;
		}
	}

	return BestItem ? BestItem->TryInteract(InteractingPawn) : false;
}

bool UGroceryShoppingSubsystem::AreAllItemsCollected() const
{
	if (ItemStates.Num() == 0)
	{
		return false;
	}
	for (const FGroceryItemRuntimeState& S : ItemStates)
	{
		if (S.RequiredQuantity <= 0)
		{
			continue;
		}
		if (S.CollectedQuantity < S.RequiredQuantity)
		{
			return false;
		}
	}
	return true;
}

bool UGroceryShoppingSubsystem::HasOutstandingItems() const
{
	for (const FGroceryItemRuntimeState& S : ItemStates)
	{
		if (S.RequiredQuantity <= 0)
		{
			continue;
		}
		if (S.CollectedQuantity + S.SpoiledQuantity < S.RequiredQuantity)
		{
			return true;
		}
	}
	return false;
}

float UGroceryShoppingSubsystem::GetElapsedShoppingSeconds() const
{
	if (!bRunActive || !GetWorld())
	{
		return 0.f;
	}
	const_cast<UGroceryShoppingSubsystem*>(this)->MaybeStartRunTimerFromMovement();
	if (!bTimerStarted)
	{
		return 0.f;
	}
	return static_cast<float>(GetWorld()->GetTimeSeconds() - RunStartTime);
}

bool UGroceryShoppingSubsystem::CanCheckout() const
{
	return bRunActive && ItemStates.Num() > 0;
}

void UGroceryShoppingSubsystem::Checkout()
{
	if (!GetWorld() || !bRunActive || !CanCheckout())
	{
		return;
	}
	MaybeStartRunTimerFromMovement();

	const float Elapsed = GetElapsedShoppingSeconds();
	float PlayerPath = 0.f;
	if (PathRecorder.IsValid())
	{
		PlayerPath = PathRecorder->GetTotalPathLengthUU();
	}

	CachedScore = BuildScore(Elapsed, PlayerPath);
	bRunActive = false;
	GetWorld()->GetTimerManager().ClearTimer(SpoilageTimerHandle);
	if (PathRecorder.IsValid())
	{
		PathRecorder->SetRecordingEnabled(false);
	}
	OnRunFinished.Broadcast(CachedScore);
}

void UGroceryShoppingSubsystem::ProcessSpoilage()
{
	if (!GetWorld() || !bRunActive)
	{
		return;
	}
	MaybeStartRunTimerFromMovement();
	if (!bTimerStarted)
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	for (FGroceryItemRuntimeState& S : ItemStates)
	{
		if (S.SpoilAfterSeconds <= 0.f || S.RequiredQuantity <= 0)
		{
			continue;
		}
		const int32 Missing = S.RequiredQuantity - (S.CollectedQuantity + S.SpoiledQuantity);
		if (Missing <= 0)
		{
			continue;
		}
		if (Now >= S.SpoilDeadlineWorldTime)
		{
			S.SpoiledQuantity += Missing;
			OnItemSpoiled.Broadcast(S.ItemId);
		}
	}
}

void UGroceryShoppingSubsystem::MaybeStartRunTimerFromMovement()
{
	if (!bRunActive || bTimerStarted || !GetWorld())
	{
		return;
	}

	bool bStartNow = false;
	if (PathRecorder.IsValid())
	{
		// Recorder accumulates only after movement above its sampling threshold.
		bStartNow = PathRecorder->GetTotalPathLengthUU() > KINDA_SMALL_NUMBER;
	}
	else
	{
		// Fallback when no recorder is bound: keep gameplay functional.
		bStartNow = true;
	}

	if (!bStartNow)
	{
		return;
	}

	bTimerStarted = true;
	RunStartTime = GetWorld()->GetTimeSeconds();
	ApplySpoilageDeadlinesFromRunStart();
}

void UGroceryShoppingSubsystem::GenerateShoppingList()
{
	TArray<int32> CandidateIndices;
	for (int32 i = 0; i < ItemStates.Num(); ++i)
	{
		FGroceryItemRuntimeState& State = ItemStates[i];
		State.RequiredQuantity = 0;
		State.CollectedQuantity = 0;
		State.SpoiledQuantity = 0;
		if (State.AvailableQuantity > 0 && State.bCanAppearInShoppingList)
		{
			CandidateIndices.Add(i);
		}
	}

	if (CandidateIndices.Num() == 0)
	{
		return;
	}

	const int32 MinTypes = FMath::Clamp(MinListTypesPerRun, 1, CandidateIndices.Num());
	const int32 MaxTypes = FMath::Clamp(MaxListTypesPerRun, MinTypes, CandidateIndices.Num());
	const int32 ChosenTypes = FMath::RandRange(MinTypes, MaxTypes);

	for (int32 i = CandidateIndices.Num() - 1; i > 0; --i)
	{
		const int32 j = FMath::RandRange(0, i);
		CandidateIndices.Swap(i, j);
	}

	for (int32 i = 0; i < ChosenTypes; ++i)
	{
		FGroceryItemRuntimeState& State = ItemStates[CandidateIndices[i]];
		const int32 MinRequired = FMath::Clamp(State.MinRequiredQuantity, 1, State.AvailableQuantity);
		const int32 MaxRequired = FMath::Clamp(State.MaxRequiredQuantity, MinRequired, State.AvailableQuantity);
		State.RequiredQuantity = FMath::RandRange(MinRequired, MaxRequired);
	}

	OnShoppingListGenerated.Broadcast();
}

int32 UGroceryShoppingSubsystem::FindItemStateIndex(FName ItemId) const
{
	for (int32 i = 0; i < ItemStates.Num(); ++i)
	{
		if (ItemStates[i].ItemId == ItemId)
		{
			return i;
		}
	}
	return INDEX_NONE;
}

TArray<FGroceryListEntryView> UGroceryShoppingSubsystem::GetShoppingListView() const
{
	TArray<FGroceryListEntryView> OutEntries;
	for (const FGroceryItemRuntimeState& State : ItemStates)
	{
		if (State.RequiredQuantity <= 0)
		{
			continue;
		}

		FGroceryListEntryView Entry;
		Entry.ItemId = State.ItemId;
		Entry.DisplayName = State.DisplayName;
		Entry.RequiredQuantity = State.RequiredQuantity;
		Entry.CollectedQuantity = State.CollectedQuantity;
		Entry.MissingQuantity = FMath::Max(0, State.RequiredQuantity - State.CollectedQuantity);
		Entry.bComplete = State.CollectedQuantity >= State.RequiredQuantity;
		OutEntries.Add(Entry);
	}
	return OutEntries;
}

TArray<FGroceryListEntryView> UGroceryShoppingSubsystem::GetMissedItemsView() const
{
	TArray<FGroceryListEntryView> OutEntries;
	for (const FGroceryItemRuntimeState& State : ItemStates)
	{
		if (State.RequiredQuantity <= 0)
		{
			continue;
		}
		const int32 Missing = FMath::Max(0, State.RequiredQuantity - State.CollectedQuantity);
		if (Missing <= 0)
		{
			continue;
		}

		FGroceryListEntryView Entry;
		Entry.ItemId = State.ItemId;
		Entry.DisplayName = State.DisplayName;
		Entry.RequiredQuantity = State.RequiredQuantity;
		Entry.CollectedQuantity = State.CollectedQuantity;
		Entry.MissingQuantity = Missing;
		Entry.bComplete = false;
		OutEntries.Add(Entry);
	}
	return OutEntries;
}

TArray<FGroceryListEntryView> UGroceryShoppingSubsystem::GetUnnecessaryItemsView() const
{
	TArray<FGroceryListEntryView> OutEntries;
	for (const FGroceryItemRuntimeState& State : ItemStates)
	{
		// "Unnecessary" means the item was not requested this run but was collected anyway.
		if (State.RequiredQuantity > 0 || State.CollectedQuantity <= 0)
		{
			continue;
		}

		FGroceryListEntryView Entry;
		Entry.ItemId = State.ItemId;
		Entry.DisplayName = State.DisplayName;
		Entry.RequiredQuantity = 0;
		Entry.CollectedQuantity = State.CollectedQuantity;
		Entry.MissingQuantity = 0;
		Entry.bComplete = false;
		OutEntries.Add(Entry);
	}
	return OutEntries;
}

int32 UGroceryShoppingSubsystem::GetTotalRequiredItemCount() const
{
	int32 Total = 0;
	for (const FGroceryItemRuntimeState& State : ItemStates)
	{
		Total += State.RequiredQuantity;
	}
	return Total;
}

int32 UGroceryShoppingSubsystem::GetTotalCollectedItemCount() const
{
	int32 Total = 0;
	for (const FGroceryItemRuntimeState& State : ItemStates)
	{
		Total += State.CollectedQuantity;
	}
	return Total;
}

TArray<FVector> UGroceryShoppingSubsystem::GetPlayerPathPoints() const
{
	if (!PathRecorder.IsValid())
	{
		return TArray<FVector>();
	}
	return PathRecorder->GetSampledPoints();
}

TArray<FVector> UGroceryShoppingSubsystem::BuildRequiredItemLocationsForRoute() const
{
	TArray<FVector> Locs;
	UNavigationSystemV1* NavSys = GetWorld() ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()) : nullptr;
	const auto ProjectToNavIfPossible = [&](const FVector& P) -> FVector
	{
		if (!NavSys)
		{
			return P;
		}
		FNavLocation Out;
		return NavSys->ProjectPointToNavigation(P, Out, FVector(150.f, 150.f, 300.f)) ? Out.Location : P;
	};

	for (const FGroceryItemRuntimeState& S : ItemStates)
	{
		if (S.RequiredQuantity <= 0 || S.WorldLocations.Num() == 0)
		{
			continue;
		}

		const FVector Representative = ProjectToNavIfPossible(S.WorldLocations[0]);
		for (int32 i = 0; i < S.RequiredQuantity; ++i)
		{
			Locs.Add(Representative);
		}
	}
	return Locs;
}

TArray<FVector> UGroceryShoppingSubsystem::GetOptimalPathPoints() const
{
	TArray<FVector> Waypoints;
	Waypoints.Add(StartLocation);
	const TArray<FVector> ItemLocs = BuildRequiredItemLocationsForRoute();
	if (ItemLocs.Num() == 0)
	{
		Waypoints.Add(CheckoutLocation);
	}
	else
	{
		float OptimalDist = 0.f;
		TArray<int32> VisitOrder;
		UGroceryPathPlanner::ComputeOptimalShoppingRoute(
			GetWorld(), StartLocation, CheckoutLocation, ItemLocs, bNavMeshForOptimal, OptimalDist, VisitOrder);

		for (const int32 Idx : VisitOrder)
		{
			if (ItemLocs.IsValidIndex(Idx))
			{
				Waypoints.Add(ItemLocs[Idx]);
			}
		}
		Waypoints.Add(CheckoutLocation);
	}

	// Always expand waypoint segments into navmesh polylines for display.
	// Straight fallback segments visually cut through shelves/walls.
	if (!GetWorld() || Waypoints.Num() < 2)
	{
		return Waypoints;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!NavSys)
	{
		return Waypoints;
	}
	const auto ProjectToNav = [&](const FVector& P) -> FVector
	{
		FNavLocation Out;
		return NavSys->ProjectPointToNavigation(P, Out, FVector(150.f, 150.f, 300.f)) ? Out.Location : P;
	};

	TArray<FVector> RoutePoints;
	for (int32 i = 1; i < Waypoints.Num(); ++i)
	{
		const FVector A = ProjectToNav(Waypoints[i - 1]);
		const FVector B = ProjectToNav(Waypoints[i]);

		UNavigationPath* NavPath =
			UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), A, B, nullptr, nullptr);
		if (NavPath && NavPath->IsValid() && NavPath->PathPoints.Num() >= 2)
		{
			for (int32 p = 0; p < NavPath->PathPoints.Num(); ++p)
			{
				if (RoutePoints.Num() > 0 && p == 0)
				{
					continue;
				}
				RoutePoints.Add(NavPath->PathPoints[p]);
			}
		}
		else
		{
			// No valid nav route for this leg. Skip drawing this segment instead of drawing
			// an invalid straight line through blocked geometry.
		}
	}

	return RoutePoints.Num() >= 2 ? RoutePoints : Waypoints;
}

FGroceryRunScore UGroceryShoppingSubsystem::BuildScore(float ShoppingSeconds, float PlayerPathUU) const
{
	FGroceryRunScore Score;
	Score.TimeSeconds = ShoppingSeconds;
	Score.PlayerPathDistanceUU = PlayerPathUU;

	const TArray<FVector> Locs = BuildRequiredItemLocationsForRoute();

	float OptimalDist = 0.f;
	TArray<int32> Order;
	UGroceryPathPlanner::ComputeOptimalShoppingRoute(GetWorld(), StartLocation, CheckoutLocation, Locs,
		bNavMeshForOptimal, OptimalDist, Order);
	Score.OptimalDistanceUU = OptimalDist;

	const float OptimalTime = AssumedWalkSpeedUU > KINDA_SMALL_NUMBER ? OptimalDist / AssumedWalkSpeedUU : 0.f;
	Score.TimeScore01 = OptimalTime <= KINDA_SMALL_NUMBER
		? 1.f
		: FMath::Clamp(OptimalTime / FMath::Max(ShoppingSeconds, KINDA_SMALL_NUMBER), 0.f, 1.f);

	// Path length "similarity" to optimal: penalize both detours (player >> optimal) and
	// shortcuts that skip required pickups (player << optimal). Pure optimal/player clamps
	// to 1.0 when player is too short, which falsely shows 100% accuracy.
	float PathSimilarity01 = 1.f;
	if (OptimalDist > KINDA_SMALL_NUMBER)
	{
		const float Ratio = PlayerPathUU / OptimalDist;
		PathSimilarity01 = FMath::Clamp(FMath::Min(Ratio, 1.f / FMath::Max(Ratio, KINDA_SMALL_NUMBER)), 0.f, 1.f);
	}
	else
	{
		PathSimilarity01 = PlayerPathUU <= KINDA_SMALL_NUMBER ? 1.f : 0.f;
	}
	Score.PathEfficiency01 = PathSimilarity01;
	Score.PathAccuracy01 = PathSimilarity01;

	int32 PenaltyCount = 0;
	for (const FGroceryItemRuntimeState& S : ItemStates)
	{
		if (S.RequiredQuantity > 0)
		{
			Score.RequiredItemCount += S.RequiredQuantity;
			const int32 Under = FMath::Max(0, S.RequiredQuantity - S.CollectedQuantity);
			const int32 Over = FMath::Max(0, S.CollectedQuantity - S.RequiredQuantity);
			Score.UnderCollectedCount += Under;
			Score.OverCollectedCount += Over;
			Score.MissedItemCount += Under;
		}
		else if (S.CollectedQuantity > 0)
		{
			Score.WrongItemCount += S.CollectedQuantity;
		}
	}
	PenaltyCount = Score.UnderCollectedCount + Score.OverCollectedCount + Score.WrongItemCount;
	const int32 ItemAccuracyDenom = Score.RequiredItemCount + Score.OverCollectedCount + Score.WrongItemCount;
	Score.ItemAccuracy01 = ItemAccuracyDenom > 0
		? FMath::Clamp(1.f - (static_cast<float>(PenaltyCount) / static_cast<float>(ItemAccuracyDenom)), 0.f, 1.f)
		: 1.f;
	Score.QualityScore01 = Score.ItemAccuracy01;

	const float WSum = WeightTime + WeightPath + WeightQuality;
	const float Norm = WSum > KINDA_SMALL_NUMBER ? WSum : 1.f;
	Score.CompositeScore01 = FMath::Clamp(
		(WeightTime * Score.TimeScore01 + WeightPath * Score.PathEfficiency01 + WeightQuality * Score.QualityScore01)
			/ Norm,
		0.f, 1.f);

	const float P = Score.CompositeScore01;
	if (P >= 0.9f)
	{
		Score.LetterGrade = 5;
	}
	else if (P >= 0.8f)
	{
		Score.LetterGrade = 4;
	}
	else if (P >= 0.7f)
	{
		Score.LetterGrade = 3;
	}
	else if (P >= 0.6f)
	{
		Score.LetterGrade = 2;
	}
	else
	{
		Score.LetterGrade = 1;
	}

	return Score;
}
