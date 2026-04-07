#include "GroceryShoppingSubsystem.h"

#include "GroceryItemActor.h"
#include "GroceryPathPlanner.h"
#include "GroceryPathRecorderComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "EngineUtils.h"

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
	RunStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;

	GenerateShoppingList();
	ApplySpoilageDeadlinesFromRunStart();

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
			if (S.AvailableQuantity <= 0 || S.CollectedQuantity >= S.RequiredQuantity || S.RequiredQuantity <= 0)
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
	if (!bHit)
	{
		return false;
	}

	AGroceryItemActor* ItemActor = Cast<AGroceryItemActor>(HitResult.GetActor());
	return ItemActor ? ItemActor->TryInteract(InteractingPawn) : false;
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
	for (const FGroceryItemRuntimeState& S : ItemStates)
	{
		if (S.RequiredQuantity <= 0 || S.WorldLocations.Num() == 0)
		{
			continue;
		}

		const FVector Representative = S.WorldLocations[0];
		for (int32 i = 0; i < S.RequiredQuantity; ++i)
		{
			Locs.Add(Representative);
		}
	}
	return Locs;
}

TArray<FVector> UGroceryShoppingSubsystem::GetOptimalPathPoints() const
{
	TArray<FVector> RoutePoints;
	RoutePoints.Add(StartLocation);

	const TArray<FVector> ItemLocs = BuildRequiredItemLocationsForRoute();
	if (ItemLocs.Num() == 0)
	{
		RoutePoints.Add(CheckoutLocation);
		return RoutePoints;
	}

	float OptimalDist = 0.f;
	TArray<int32> VisitOrder;
	UGroceryPathPlanner::ComputeOptimalShoppingRoute(
		GetWorld(), StartLocation, CheckoutLocation, ItemLocs, bNavMeshForOptimal, OptimalDist, VisitOrder);

	for (const int32 Idx : VisitOrder)
	{
		if (ItemLocs.IsValidIndex(Idx))
		{
			RoutePoints.Add(ItemLocs[Idx]);
		}
	}
	RoutePoints.Add(CheckoutLocation);
	return RoutePoints;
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

	const float PathDenom = FMath::Max(PlayerPathUU, KINDA_SMALL_NUMBER);
	Score.PathEfficiency01 = FMath::Clamp(OptimalDist / PathDenom, 0.f, 1.f);
	Score.PathAccuracy01 = Score.PathEfficiency01;

	int32 QualityCount = 0;
	float QualitySum = 0.f;
	for (const FGroceryItemRuntimeState& S : ItemStates)
	{
		if (S.RequiredQuantity <= 0)
		{
			continue;
		}
		QualityCount += S.RequiredQuantity;
		QualitySum += static_cast<float>(S.CollectedQuantity);
		Score.MissedItemCount += FMath::Max(0, S.RequiredQuantity - S.CollectedQuantity);
	}
	Score.QualityScore01 = QualityCount > 0 ? QualitySum / static_cast<float>(QualityCount) : 1.f;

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
