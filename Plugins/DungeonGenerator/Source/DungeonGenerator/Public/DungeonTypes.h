#pragma once

#include "CoreMinimal.h"
#include "DungeonTypes.generated.h"

/** Type de case d'une salle du donjon. */
UENUM(BlueprintType)
enum class ETileType : uint8
{
	Empty	UMETA(DisplayName = "Empty"),
	Floor	UMETA(DisplayName = "Floor"),
	Wall	UMETA(DisplayName = "Wall"),
	Door	UMETA(DisplayName = "Door"),
	Orb		UMETA(DisplayName = "Orb")
};

/** Une salle : une grille Width x Height de cases, placee a Position dans la grille du donjon. */
USTRUCT(BlueprintType)
struct DUNGEONGENERATOR_API FRoom
{
	GENERATED_BODY()

	/** Largeur en cases (axe X). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room")
	int32 Width = 0;

	/** Hauteur en cases (axe Y). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room")
	int32 Height = 0;

	/** Position du coin (0,0) de la salle, en cases, dans la grille du donjon. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room")
	FIntPoint Position = FIntPoint::ZeroValue;

	/** Matrice des cases, stockee ligne par ligne : index = Y * Width + X. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room")
	TArray<ETileType> Tiles;

	/** Redimensionne la salle et remplit toutes les cases avec Fill. */
	void Init(int32 InWidth, int32 InHeight, ETileType Fill = ETileType::Empty)
	{
		Width = FMath::Max(0, InWidth);
		Height = FMath::Max(0, InHeight);
		Tiles.Init(Fill, Width * Height);
	}

	bool IsInside(int32 X, int32 Y) const
	{
		return X >= 0 && Y >= 0 && X < Width && Y < Height;
	}

	int32 ToIndex(int32 X, int32 Y) const
	{
		return Y * Width + X;
	}

	ETileType GetTile(int32 X, int32 Y) const
	{
		return IsInside(X, Y) ? Tiles[ToIndex(X, Y)] : ETileType::Empty;
	}

	void SetTile(int32 X, int32 Y, ETileType Type)
	{
		if (IsInside(X, Y))
		{
			Tiles[ToIndex(X, Y)] = Type;
		}
	}
};
