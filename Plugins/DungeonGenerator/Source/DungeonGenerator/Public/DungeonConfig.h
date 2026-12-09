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
	int32 RoomCount = 12;

	//murs compris
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "3"))
	FIntPoint MinRoomSize = FIntPoint(5, 5);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "3"))
	FIntPoint MaxRoomSize = FIntPoint(13, 11);

	//rayon du cercle ou les salles apparaissent avant d'etre ecartees
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0"))
	int32 SpawnRadius = 10;

	//cases vides entre deux salles, pour les futurs couloirs
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0"))
	int32 RoomSpacing = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0"))
	int32 OrbsPerRoom = 2;
};
