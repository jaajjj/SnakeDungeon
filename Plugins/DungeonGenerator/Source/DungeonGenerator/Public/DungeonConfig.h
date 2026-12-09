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
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1"))
	int32 NombreSalles = 12;

	//murs compris
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "3"))
	FIntPoint TailleMin = FIntPoint(5, 5);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "3"))
	FIntPoint TailleMax = FIntPoint(13, 11);

	//rayon du cercle ou les salles apparaissent avant d'etre ecartees
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0"))
	int32 RayonApparition = 10;

	//cases vides entre deux salles, pour les futurs couloirs
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0"))
	int32 EcartSalles = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0"))
	int32 OrbesParSalle = 2;
};
