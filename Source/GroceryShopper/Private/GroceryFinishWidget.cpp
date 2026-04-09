#include "GroceryFinishWidget.h"

#include "GroceryPathComparisonWidget.h"
#include "GroceryShoppingSubsystem.h"

void UGroceryFinishWidget::RefreshFromSubsystem(UObject* WorldContextObject)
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

	OnFinishDataUpdated(Subsystem->GetLastScore(), Subsystem->GetMissedItemsView());

	if (bRefreshPathComparisonOnFinishData && PathComparisonWidget)
	{
		if (bApplyMapBoundsOnRefresh)
		{
			PathComparisonWidget->SetMapBounds(PathMapWorldMinXY, PathMapWorldMaxXY);
		}
		PathComparisonWidget->RefreshFromSubsystem(WorldContextObject);
	}
}
