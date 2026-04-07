#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GroceryPathComparisonWidget.generated.h"

UCLASS(Abstract, BlueprintType)
class GROCERYSHOPPER_API UGroceryPathComparisonWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Grocery|UI|Path")
	void RefreshFromSubsystem(UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "Grocery|UI|Path")
	void SetMapBounds(const FVector2D& InMinXY, const FVector2D& InMaxXY);

	UFUNCTION(BlueprintPure, Category = "Grocery|UI|Path")
	const TArray<FVector2D>& GetPlayerPathUV() const { return PlayerPathUV; }

	UFUNCTION(BlueprintPure, Category = "Grocery|UI|Path")
	const TArray<FVector2D>& GetOptimalPathUV() const { return OptimalPathUV; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|UI|Path")
	FVector2D MapWorldMinXY = FVector2D(-2000.f, -2000.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|UI|Path")
	FVector2D MapWorldMaxXY = FVector2D(2000.f, 2000.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|UI|Path")
	bool bFlipY = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|UI|Path")
	FLinearColor PlayerPathColor = FLinearColor(0.2f, 0.6f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|UI|Path")
	FLinearColor OptimalPathColor = FLinearColor(0.2f, 1.f, 0.3f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|UI|Path", meta = (ClampMin = "0.5"))
	float PathThickness = 2.f;

protected:
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
		const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	FVector2D WorldToUV(const FVector& WorldPoint) const;
	TArray<FVector2D> ConvertWorldPathToUV(const TArray<FVector>& WorldPath) const;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery|UI|Path")
	TArray<FVector2D> PlayerPathUV;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery|UI|Path")
	TArray<FVector2D> OptimalPathUV;
};
