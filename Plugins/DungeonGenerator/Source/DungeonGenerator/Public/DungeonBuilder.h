#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DungeonTypes.h"
#include "DungeonBuilder.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMesh;

/**
 * Genere une salle de donjon a partir d'une seed et l'affiche avec
 * un UInstancedStaticMeshComponent par type de case.
 */
UCLASS(Blueprintable)
class DUNGEONGENERATOR_API ADungeonBuilder : public AActor
{
	GENERATED_BODY()

public:
	ADungeonBuilder();

	/** Seed de generation : meme seed = meme salle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Generation")
	int32 Seed = 12345;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Generation", meta = (ClampMin = "3"))
	int32 RoomWidth = 15;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Generation", meta = (ClampMin = "3"))
	int32 RoomHeight = 11;

	/** Nombre d'orbes places au hasard sur le sol. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Generation", meta = (ClampMin = "0"))
	int32 OrbCount = 5;

	/** Regenere automatiquement dans l'editeur quand une propriete change. */
	UPROPERTY(EditAnywhere, Category = "Dungeon|Generation")
	bool bGenerateInEditor = true;

	/** Taille d'une case en unites Unreal. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Rendering", meta = (ClampMin = "1"))
	float TileSize = 100.f;

	/** Meshes provisoires (formes de base du moteur), remplacables plus tard par un DataAsset. */
	UPROPERTY(EditAnywhere, Category = "Dungeon|Rendering")
	TObjectPtr<UStaticMesh> FloorMesh;

	UPROPERTY(EditAnywhere, Category = "Dungeon|Rendering")
	TObjectPtr<UStaticMesh> WallMesh;

	UPROPERTY(EditAnywhere, Category = "Dungeon|Rendering")
	TObjectPtr<UStaticMesh> DoorMesh;

	UPROPERTY(EditAnywhere, Category = "Dungeon|Rendering")
	TObjectPtr<UStaticMesh> OrbMesh;

	/** Derniere salle generee. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	FRoom CurrentRoom;

	/** Genere une salle : murs sur le bord, sol a l'interieur, quelques orbes. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	FRoom GenerateRoom(int32 Width, int32 Height);

	/** Reinitialise la seed, genere la salle et reconstruit l'affichage. */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Dungeon")
	void Generate();

	/** Reconstruit les instances a partir de CurrentRoom. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	void BuildVisuals();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Dungeon|Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Dungeon|Components")
	TObjectPtr<UInstancedStaticMeshComponent> FloorInstances;

	UPROPERTY(VisibleAnywhere, Category = "Dungeon|Components")
	TObjectPtr<UInstancedStaticMeshComponent> WallInstances;

	UPROPERTY(VisibleAnywhere, Category = "Dungeon|Components")
	TObjectPtr<UInstancedStaticMeshComponent> DoorInstances;

	UPROPERTY(VisibleAnywhere, Category = "Dungeon|Components")
	TObjectPtr<UInstancedStaticMeshComponent> OrbInstances;

private:
	FRandomStream RandomStream;

	UInstancedStaticMeshComponent* CreateTileComponent(FName Name);

	/** Centre d'une case (X, Y) en espace local de l'acteur, au niveau du sol. */
	FVector TileToLocal(int32 X, int32 Y) const;
};
