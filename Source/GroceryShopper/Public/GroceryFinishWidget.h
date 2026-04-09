#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GroceryItemTypes.h"
#include "GroceryFinishWidget.generated.h"

class UGroceryPathComparisonWidget;

UCLASS(Abstract, BlueprintType)
class GROCERYSHOPPER_API UGroceryFinishWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Grocery|UI")
	void RefreshFromSubsystem(UObject* WorldContextObject);

	UFUNCTION(BlueprintImplementableEvent, Category = "Grocery|UI")
	void OnFinishDataUpdated(const FGroceryRunScore& Score, const TArray<FGroceryListEntryView>& MissedItems);

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Grocery|UI|Path")
	TObjectPtr<UGroceryPathComparisonWidget> PathComparisonWidget = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|UI|Path")
	bool bRefreshPathComparisonOnFinishData = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|UI|Path")
	bool bApplyMapBoundsOnRefresh = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|UI|Path", meta = (EditCondition = "bApplyMapBoundsOnRefresh"))
	FVector2D PathMapWorldMinXY = FVector2D(-2000.f, -2000.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|UI|Path", meta = (EditCondition = "bApplyMapBoundsOnRefresh"))
	FVector2D PathMapWorldMaxXY = FVector2D(2000.f, 2000.f);
};
