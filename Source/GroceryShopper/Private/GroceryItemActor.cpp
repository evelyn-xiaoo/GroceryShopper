#include "GroceryItemActor.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GroceryShoppingSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "CollisionQueryParams.h"
#include "Engine/EngineTypes.h"

AGroceryItemActor::AGroceryItemActor()
{
	PrimaryActorTick.bCanEverTick = false;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	SetRootComponent(CollisionSphere);
	CollisionSphere->InitSphereRadius(40.f);
	CollisionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	CollisionSphere->SetGenerateOverlapEvents(true);

	ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMesh"));
	ItemMesh->SetupAttachment(CollisionSphere);
	// Interaction uses ECC_Visibility sweeps from the camera. With NoCollision, traces pass
	// through the visible mesh and hit geometry behind the actor, so pickup fails (worse on large meshes).
	ItemMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ItemMesh->SetGenerateOverlapEvents(false);
	ItemMesh->SetCollisionObjectType(ECC_WorldDynamic);
	ItemMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	ItemMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	ItemMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	ItemMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	ItemMesh->SetRelativeLocation(FVector(0.f, 0.f, -40.f));
}

void AGroceryItemActor::BeginPlay()
{
	Super::BeginPlay();

	if (!bSettleToGroundOnPlay)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector Origin = GetActorLocation();
	const FVector TraceStart = Origin + FVector(0.f, 0.f, SettleTraceStartOffset);
	const FVector TraceEnd = Origin - FVector(0.f, 0.f, GroundTraceDistance);

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GroceryItemSettle), false, this);
	Params.AddIgnoredActor(this);

	if (World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_WorldStatic, Params))
	{
		const float DeltaZ = Hit.ImpactPoint.Z - Origin.Z + GroundClearance;
		AddActorWorldOffset(FVector(0.f, 0.f, DeltaZ));
	}
}

void AGroceryItemActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyVisualsFromDefinition();
}

void AGroceryItemActor::ApplyVisualsFromDefinition()
{
	if (!ItemMesh)
	{
		return;
	}

	if (ItemDefinition.WorldMesh)
	{
		ItemMesh->SetStaticMesh(ItemDefinition.WorldMesh);
	}

	if (ItemDefinition.OverrideMaterial)
	{
		ItemMesh->SetMaterial(0, ItemDefinition.OverrideMaterial);
	}

	if (ItemDefinition.ProductLabelTexture)
	{
		UMaterialInstanceDynamic* DynamicMat = ItemMesh->CreateAndSetMaterialInstanceDynamic(
			FMath::Max(0, ItemDefinition.LabelTextureParameterIndex));
		if (DynamicMat)
		{
			DynamicMat->SetTextureParameterValue(ItemDefinition.LabelTextureParameterName, ItemDefinition.ProductLabelTexture);
		}
	}
}

void AGroceryItemActor::NotifyActorBeginOverlap(AActor* Other)
{
	Super::NotifyActorBeginOverlap(Other);

	if (APawn* Pawn = Cast<APawn>(Other))
	{
		NearbyPawns.Add(Pawn);
	}
}

void AGroceryItemActor::NotifyActorEndOverlap(AActor* Other)
{
	Super::NotifyActorEndOverlap(Other);

	if (APawn* Pawn = Cast<APawn>(Other))
	{
		NearbyPawns.Remove(Pawn);
	}
}

bool AGroceryItemActor::CanInteract(APawn* InteractingPawn) const
{
	if (!IsValid(InteractingPawn) || AvailableQuantity <= 0)
	{
		return false;
	}
	if (!NearbyPawns.Contains(InteractingPawn))
	{
		return false;
	}

	const FVector EyeLoc = InteractingPawn->GetPawnViewLocation();
	const FVector ViewDir = InteractingPawn->GetViewRotation().Vector().GetSafeNormal();
	const FVector ToItem = (GetActorLocation() - EyeLoc).GetSafeNormal();
	return FVector::DotProduct(ViewDir, ToItem) >= RequiredLookDot;
}

bool AGroceryItemActor::TryInteract(APawn* InteractingPawn)
{
	if (!CanInteract(InteractingPawn) || ItemDefinition.ItemId.IsNone())
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	UGroceryShoppingSubsystem* Sub = World->GetSubsystem<UGroceryShoppingSubsystem>();
	if (!Sub || !Sub->TryCollectItem(ItemDefinition.ItemId))
	{
		return false;
	}

	AvailableQuantity = FMath::Max(0, AvailableQuantity - 1);
	OnCollected(InteractingPawn);
	if (AvailableQuantity == 0)
	{
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
	}
	return true;
}

FText AGroceryItemActor::GetInteractPrompt() const
{
	const FText NameText =
		ItemDefinition.DisplayName.IsEmpty() ? FText::FromName(ItemDefinition.ItemId) : ItemDefinition.DisplayName;
	return FText::Format(NSLOCTEXT("GroceryItem", "InteractPrompt", "Press E to pick up {0}"), NameText);
}

void AGroceryItemActor::OnCollected_Implementation(AActor* Collector)
{
}
