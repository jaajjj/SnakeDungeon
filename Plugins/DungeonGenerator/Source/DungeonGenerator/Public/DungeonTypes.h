#pragma once

#include "CoreMinimal.h"
#include "DungeonTypes.generated.h"

UENUM(BlueprintType)
enum class ETileType : uint8
{
	Empty,
	Floor,
	Wall,
	Door,
	Orb
};

USTRUCT(BlueprintType)
struct DUNGEONGENERATOR_API FRoom
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	int32 Width = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	int32 Height = 0;

	//coin bas gauche de la salle dans la grille du donjon
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FIntPoint Position = FIntPoint(0, 0);

	//matrice de la salle, la case (X, Y) est a l'index Y * Width + X
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TArray<ETileType> Tiles;

	void Init(int32 InWidth, int32 InHeight, ETileType Fill)
	{
		Width = InWidth;
		Height = InHeight;
		Tiles.Init(Fill, Width * Height);
	}

	ETileType GetTile(int32 X, int32 Y) const
	{
		return Tiles[Y * Width + X];
	}

	void SetTile(int32 X, int32 Y, ETileType Type)
	{
		Tiles[Y * Width + X] = Type;
	}

	FIntPoint GetCenter() const
	{
		return Position + FIntPoint(Width / 2, Height / 2);
	}

	//vrai si les deux salles se touchent, en gardant Spacing cases vides entre elles
	bool Overlaps(const FRoom& Other, int32 Spacing) const
	{
		return Position.X < Other.Position.X + Other.Width + Spacing
			&& Other.Position.X < Position.X + Width + Spacing
			&& Position.Y < Other.Position.Y + Other.Height + Spacing
			&& Other.Position.Y < Position.Y + Height + Spacing;
	}
};
