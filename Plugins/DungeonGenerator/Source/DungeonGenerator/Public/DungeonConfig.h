#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DungeonConfig.generated.h"

//reglages d'un donjon, tailles en cases
UCLASS(BlueprintType)
class DUNGEONGENERATOR_API UDungeonConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Salles", meta = (ClampMin = "1"))
	int32 NombreSalles = 12;

	//murs compris
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Salles", meta = (ClampMin = "3"))
	FIntPoint TailleMin = FIntPoint(5, 5);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Salles", meta = (ClampMin = "3"))
	FIntPoint TailleMax = FIntPoint(13, 11);

	//rayon du cercle ou les salles apparaissent avant d'etre ecartees
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Salles", meta = (ClampMin = "0"))
	int32 RayonApparition = 10;

	//cases vides entre deux salles apres l'explosion (au moins LargeurCouloir)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Salles", meta = (ClampMin = "0"))
	int32 EcartSalles = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Salles", meta = (ClampMin = "0"))
	int32 OrbesParSalle = 2;

	//si deux salles sont plus loin que ca, on ajoute une petite salle entre les deux
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Couloirs", meta = (ClampMin = "1"))
	int32 LongueurMaxCouloir = 8;

	//cases de sol en largeur (des murs sont ajoutes de chaque cote)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Couloirs", meta = (ClampMin = "1"))
	int32 LargeurCouloir = 3;

	//liens en plus de l'arbre pour faire des boucles, en % du nombre de liens de l'arbre
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Couloirs", meta = (ClampMin = "0", ClampMax = "100"))
	int32 PourcentageBoucles = 15;

	//taille du sol des salles intermediaires, sans les murs
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Salles intermediaires", meta = (ClampMin = "1"))
	FIntPoint TailleMinIntermediaire = FIntPoint(3, 3);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Salles intermediaires", meta = (ClampMin = "1"))
	FIntPoint TailleMaxIntermediaire = FIntPoint(5, 5);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Salles intermediaires", meta = (ClampMin = "0", ClampMax = "1"))
	float ChanceOrbeIntermediaire = 0.5f;
};
