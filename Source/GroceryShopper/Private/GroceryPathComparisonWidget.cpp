#include "GroceryPathComparisonWidget.h"

#include "GroceryShoppingSubsystem.h"
#include "Rendering/DrawElements.h"

void UGroceryPathComparisonWidget::RefreshFromSubsystem(UObject* WorldContextObject)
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

	PlayerPathUV = ConvertWorldPathToUV(Subsystem->GetPlayerPathPoints());
	OptimalPathUV = ConvertWorldPathToUV(Subsystem->GetOptimalPathPoints());
	InvalidateLayoutAndVolatility();
}

void UGroceryPathComparisonWidget::SetMapBounds(const FVector2D& InMinXY, const FVector2D& InMaxXY)
{
	MapWorldMinXY = InMinXY;
	MapWorldMaxXY = InMaxXY;
	InvalidateLayoutAndVolatility();
}

FVector2D UGroceryPathComparisonWidget::WorldToUV(const FVector& WorldPoint) const
{
	const FVector2D Span = MapWorldMaxXY - MapWorldMinXY;
	const float SafeX = FMath::Max(Span.X, 1.f);
	const float SafeY = FMath::Max(Span.Y, 1.f);

	float U = (WorldPoint.X - MapWorldMinXY.X) / SafeX;
	float V = (WorldPoint.Y - MapWorldMinXY.Y) / SafeY;
	U = FMath::Clamp(U, 0.f, 1.f);
	V = FMath::Clamp(V, 0.f, 1.f);
	if (bFlipY)
	{
		V = 1.f - V;
	}
	return FVector2D(U, V);
}

TArray<FVector2D> UGroceryPathComparisonWidget::ConvertWorldPathToUV(const TArray<FVector>& WorldPath) const
{
	TArray<FVector2D> Out;
	Out.Reserve(WorldPath.Num());
	for (const FVector& P : WorldPath)
	{
		Out.Add(WorldToUV(P));
	}
	return Out;
}

int32 UGroceryPathComparisonWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const int32 BaseLayer =
		Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

	auto DrawPath = [&](const TArray<FVector2D>& UVPath, const FLinearColor& Color, int32 InLayer) -> void
	{
		if (UVPath.Num() < 2)
		{
			return;
		}

		TArray<FVector2D> LocalPoints;
		LocalPoints.Reserve(UVPath.Num());
		for (const FVector2D& UV : UVPath)
		{
			LocalPoints.Add(FVector2D(UV.X * AllottedGeometry.GetLocalSize().X, UV.Y * AllottedGeometry.GetLocalSize().Y));
		}

		FSlateDrawElement::MakeLines(
			OutDrawElements,
			InLayer,
			AllottedGeometry.ToPaintGeometry(),
			LocalPoints,
			ESlateDrawEffect::None,
			Color,
			true,
			PathThickness);
	};

	DrawPath(OptimalPathUV, OptimalPathColor, BaseLayer + 1);
	DrawPath(PlayerPathUV, PlayerPathColor, BaseLayer + 2);

	return BaseLayer + 2;
}
