#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GroceryItemTypes.h"
#include "GroceryFinishWidget.generated.h"

UCLASS(Abstract, BlueprintType)
class GROCERYSHOPPER_API UGroceryFinishWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Grocery|UI")
	void RefreshFromSubsystem(UObject* WorldContextObject);

	UFUNCTION(BlueprintImplementableEvent, Category = "Grocery|UI")
	void OnFinishDataUpdated(const FGroceryRunScore& Score, const TArray<FGroceryListEntryView>& MissedItems);
};
