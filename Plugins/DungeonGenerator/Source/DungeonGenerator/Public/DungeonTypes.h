#pragma once

#include "CoreMinimal.h"
#include "DungeonTypes.generated.h"

UENUM(BlueprintType)
enum class ETileType : uint8
{
	Vide,
	Sol,
	Mur,
	Orbe
};

USTRUCT(BlueprintType)
struct DUNGEONGENERATOR_API FRoom
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	int32 Largeur = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	int32 Hauteur = 0;

	//coin bas gauche de la salle dans la grille du donjon
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	FIntPoint Position = FIntPoint(0, 0);

	//matrice de la salle, la case (X, Y) est a l'index Y * Largeur + X
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TArray<ETileType> Cases;

	void Init(int32 InLargeur, int32 InHauteur, ETileType Remplissage)
	{
		Largeur = InLargeur;
		Hauteur = InHauteur;
		Cases.Init(Remplissage, Largeur * Hauteur);
	}

	bool IsInside(int32 X, int32 Y) const
	{
		return X >= 0 && Y >= 0 && X < Largeur && Y < Hauteur;
	}

	ETileType GetTile(int32 X, int32 Y) const
	{
		return Cases[Y * Largeur + X];
	}

	void SetTile(int32 X, int32 Y, ETileType Type)
	{
		Cases[Y * Largeur + X] = Type;
	}

	FIntPoint GetCenter() const
	{
		return Position + FIntPoint(Largeur / 2, Hauteur / 2);
	}

	//nombre de cases vides entre les bords des deux salles (0 si elles se touchent)
	int32 DistanceTo(const FRoom& Autre) const
	{
		const int32 DistanceX = FMath::Max3(0, Autre.Position.X - (Position.X + Largeur), Position.X - (Autre.Position.X + Autre.Largeur));
		const int32 DistanceY = FMath::Max3(0, Autre.Position.Y - (Position.Y + Hauteur), Position.Y - (Autre.Position.Y + Autre.Hauteur));
		return DistanceX + DistanceY;
	}

	//vrai si les deux salles se touchent, en gardant Ecart cases vides entre elles
	bool Overlaps(const FRoom& Autre, int32 Ecart) const
	{
		return Position.X < Autre.Position.X + Autre.Largeur + Ecart
			&& Autre.Position.X < Position.X + Largeur + Ecart
			&& Position.Y < Autre.Position.Y + Autre.Hauteur + Ecart
			&& Autre.Position.Y < Position.Y + Hauteur + Ecart;
	}
};
