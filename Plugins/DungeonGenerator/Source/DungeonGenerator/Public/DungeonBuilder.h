#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DungeonTypes.h"
#include "DungeonBuilder.generated.h"

class UDungeonConfig;
class UInstancedStaticMeshComponent;
class UStaticMesh;

UCLASS(Blueprintable)
class DUNGEONGENERATOR_API ADungeonBuilder : public AActor
{
	GENERATED_BODY()

public:
	ADungeonBuilder();

	//meme seed = meme donjon
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon")
	int32 Seed = 12345;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon")
	TObjectPtr<UDungeonConfig> Config;

	UPROPERTY(EditAnywhere, Category = "Dungeon")
	bool bGenerateInEditor = true;

	UPROPERTY(EditAnywhere, Category = "Dungeon")
	bool bDrawDebugRooms = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Rendering")
	float TileSize = 100.f;

	UPROPERTY(EditAnywhere, Category = "Dungeon|Rendering")
	TObjectPtr<UStaticMesh> FloorMesh;

	UPROPERTY(EditAnywhere, Category = "Dungeon|Rendering")
	TObjectPtr<UStaticMesh> WallMesh;

	UPROPERTY(EditAnywhere, Category = "Dungeon|Rendering")
	TObjectPtr<UStaticMesh> OrbMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dungeon")
	TArray<FRoom> Rooms;

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Dungeon")
	void Generate();

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Dungeon")
	void DrawDebugRooms() const;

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
	TObjectPtr<UInstancedStaticMeshComponent> OrbInstances;

private:
	FRandomStream RandomStream;

	FRoom CreateRoom(int32 Width, int32 Height, int32 NumOrbs);
	void SeparateRooms(int32 Spacing);
	void CenterRooms();
	void BuildVisuals();

	FVector GridToLocal(FIntPoint Cell) const;
};
