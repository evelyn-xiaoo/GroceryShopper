#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GroceryItemTypes.h"
#include "GroceryShoppingListWidget.generated.h"

UCLASS(Abstract, BlueprintType)
class GROCERYSHOPPER_API UGroceryShoppingListWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Grocery|UI")
	void RefreshFromSubsystem(UObject* WorldContextObject);

	UFUNCTION(BlueprintImplementableEvent, Category = "Grocery|UI")
	void OnListDataUpdated(const TArray<FGroceryListEntryView>& Entries, int32 CollectedTotal, int32 RequiredTotal);
};
