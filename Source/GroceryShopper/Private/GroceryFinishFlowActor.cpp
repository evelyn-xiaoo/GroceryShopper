#include "GroceryFinishFlowActor.h"

#include "GroceryFinishWidget.h"
#include "GroceryShoppingSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

AGroceryFinishFlowActor::AGroceryFinishFlowActor()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AGroceryFinishFlowActor::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (UGroceryShoppingSubsystem* Subsystem = World->GetSubsystem<UGroceryShoppingSubsystem>())
	{
		Subsystem->OnRunFinished.AddDynamic(this, &AGroceryFinishFlowActor::HandleRunFinished);
	}
}

void AGroceryFinishFlowActor::HandleRunFinished(const FGroceryRunScore& Score)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(World, PlayerControllerIndex);
	if (!PC)
	{
		return;
	}

	if (APawn* Pawn = PC->GetPawn())
	{
		Pawn->DisableInput(PC);
		Pawn->SetActorHiddenInGame(true);
	}

	PC->bShowMouseCursor = true;
	UWidgetBlueprintLibrary::SetInputMode_UIOnlyEx(PC, nullptr, EMouseLockMode::DoNotLock, true);

	if (!FinishWidgetClass)
	{
		return;
	}

	UGroceryFinishWidget* FinishWidget = CreateWidget<UGroceryFinishWidget>(PC, FinishWidgetClass);
	if (!FinishWidget)
	{
		return;
	}

	FinishWidget->AddToViewport(100);
	FinishWidget->RefreshFromSubsystem(this);
}
