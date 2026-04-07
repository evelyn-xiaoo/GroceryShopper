#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GroceryPathRecorderComponent.generated.h"

UCLASS(BlueprintType, ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class GROCERYSHOPPER_API UGroceryPathRecorderComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGroceryPathRecorderComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Grocery|Path")
	void ResetPath();

	UFUNCTION(BlueprintCallable, Category = "Grocery|Path")
	void SetRecordingEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Grocery|Path")
	bool IsRecordingEnabled() const { return bRecordingEnabled; }

	UFUNCTION(BlueprintPure, Category = "Grocery|Path")
	float GetTotalPathLengthUU() const { return AccumulatedLengthUU; }

	UFUNCTION(BlueprintPure, Category = "Grocery|Path")
	const TArray<FVector>& GetSampledPoints() const { return SampledPoints; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Path", meta = (ClampMin = "1"))
	float MinSampleDistanceUU = 25.f;

protected:
	UPROPERTY()
	bool bRecordingEnabled = true;

	UPROPERTY()
	TArray<FVector> SampledPoints;

	UPROPERTY()
	float AccumulatedLengthUU = 0.f;

	FVector LastSampleLocation = FVector::ZeroVector;
	bool bHasLastSample = false;
};
