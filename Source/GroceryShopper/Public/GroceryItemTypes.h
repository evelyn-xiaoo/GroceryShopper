#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "GroceryItemTypes.generated.h"

class UMaterialInterface;
class UStaticMesh;

UENUM(BlueprintType)
enum class EGroceryItemCategory : uint8
{
	Standard UMETA(DisplayName = "Standard"),
	Perishable UMETA(DisplayName = "Perishable"),
	ColdChain UMETA(DisplayName = "Cold chain")
};

USTRUCT(BlueprintType)
struct FGroceryItemDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery")
	FName ItemId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery", meta = (ClampMin = "0"))
	float SpoilAfterSeconds = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery")
	EGroceryItemCategory Category = EGroceryItemCategory::Standard;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery")
	bool bRequiresRefrigeration = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery", meta = (ClampMin = "1"))
	int32 MinRequiredQuantity = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery", meta = (ClampMin = "1"))
	int32 MaxRequiredQuantity = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery")
	bool bCanAppearInShoppingList = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Visual")
	TObjectPtr<UStaticMesh> WorldMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Visual")
	TObjectPtr<UMaterialInterface> OverrideMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Visual")
	TObjectPtr<UTexture2D> ProductLabelTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Visual", meta = (ClampMin = "0"))
	int32 LabelTextureParameterIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grocery|Visual")
	FName LabelTextureParameterName = TEXT("LabelTexture");
};

USTRUCT(BlueprintType)
struct FGroceryItemRuntimeState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	FName ItemId = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	TArray<FVector> WorldLocations;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	float SpoilAfterSeconds = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	bool bRequiresColdChain = false;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	int32 RequiredQuantity = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	int32 CollectedQuantity = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	int32 AvailableQuantity = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	int32 SpoiledQuantity = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	int32 MinRequiredQuantity = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	int32 MaxRequiredQuantity = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	bool bCanAppearInShoppingList = true;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	float SpoilDeadlineWorldTime = 0.f;
};

USTRUCT(BlueprintType)
struct FGroceryListEntryView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	FName ItemId = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	int32 RequiredQuantity = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	int32 CollectedQuantity = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	int32 MissingQuantity = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Grocery")
	bool bComplete = false;
};

USTRUCT(BlueprintType)
struct FGroceryRunScore
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Score")
	float TimeSeconds = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Score")
	float OptimalDistanceUU = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Score")
	float PlayerPathDistanceUU = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Score")
	float PathEfficiency01 = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Score")
	float TimeScore01 = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Score")
	float QualityScore01 = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Score")
	float CompositeScore01 = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Score")
	float PathAccuracy01 = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Score")
	float ItemAccuracy01 = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Score")
	int32 RequiredItemCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Score")
	int32 WrongItemCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Score")
	int32 OverCollectedCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Score")
	int32 UnderCollectedCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Score")
	int32 MissedItemCount = 0;

	/** 5 = A, 4 = B, 3 = C, 2 = D, 1 = F (from composite 0–1 thresholds). */
	UPROPERTY(BlueprintReadOnly, Category = "Score")
	int32 LetterGrade = 0;
};
