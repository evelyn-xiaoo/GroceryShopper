#include "GroceryPathRecorderComponent.h"

#include "GameFramework/Actor.h"

UGroceryPathRecorderComponent::UGroceryPathRecorderComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UGroceryPathRecorderComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bRecordingEnabled || !GetOwner())
	{
		return;
	}

	const FVector Loc = GetOwner()->GetActorLocation();
	if (!bHasLastSample)
	{
		LastSampleLocation = Loc;
		bHasLastSample = true;
		SampledPoints.Add(Loc);
		return;
	}

	const float Dist = FVector::Dist(LastSampleLocation, Loc);
	if (Dist >= MinSampleDistanceUU)
	{
		AccumulatedLengthUU += Dist;
		LastSampleLocation = Loc;
		SampledPoints.Add(Loc);
	}
}

void UGroceryPathRecorderComponent::ResetPath()
{
	SampledPoints.Reset();
	AccumulatedLengthUU = 0.f;
	bHasLastSample = false;
	LastSampleLocation = FVector::ZeroVector;
}

void UGroceryPathRecorderComponent::SetRecordingEnabled(bool bEnabled)
{
	bRecordingEnabled = bEnabled;
}
