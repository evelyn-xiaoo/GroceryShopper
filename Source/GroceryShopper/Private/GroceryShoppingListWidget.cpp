#include "GroceryShoppingListWidget.h"

#include "GroceryShoppingSubsystem.h"

void UGroceryShoppingListWidget::RefreshFromSubsystem(UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return;
	}
	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return;
	}

	const UGroceryShoppingSubsystem* Subsystem = World->GetSubsystem<UGroceryShoppingSubsystem>();
	if (!Subsystem)
	{
		return;
	}

	const TArray<FGroceryListEntryView> Entries = Subsystem->GetShoppingListView();
	OnListDataUpdated(Entries, Subsystem->GetTotalCollectedItemCount(), Subsystem->GetTotalRequiredItemCount());
}
