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

	//meme graine = meme donjon
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Donjon")
	int32 Graine = 12345;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Donjon")
	TObjectPtr<UDungeonConfig> Config;

	UPROPERTY(EditAnywhere, Category = "Donjon")
	bool bGenererDansEditeur = true;

	UPROPERTY(EditAnywhere, Category = "Donjon")
	bool bAfficherContours = true;

	//en jeu, rejoue l'ecartement des salles avant d'afficher le donjon (juste visuel)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Donjon|Animation")
	bool bAnimerGeneration = false;

	//temps ou les salles restent empilees au centre
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Donjon|Animation")
	float DureeEmpilement = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Donjon|Animation")
	float DureeExplosion = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Donjon|Rendu")
	float TailleCase = 100.f;

	UPROPERTY(EditAnywhere, Category = "Donjon|Rendu")
	TObjectPtr<UStaticMesh> MeshSol;

	UPROPERTY(EditAnywhere, Category = "Donjon|Rendu")
	TObjectPtr<UStaticMesh> MeshMur;

	UPROPERTY(EditAnywhere, Category = "Donjon|Rendu")
	TObjectPtr<UStaticMesh> MeshOrbe;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Donjon")
	TArray<FRoom> Salles;

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Donjon")
	void Generate();

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Donjon")
	void DrawDebugRooms() const;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, Category = "Donjon|Composants")
	TObjectPtr<USceneComponent> Racine;

	UPROPERTY(VisibleAnywhere, Category = "Donjon|Composants")
	TObjectPtr<UInstancedStaticMeshComponent> InstancesSol;

	UPROPERTY(VisibleAnywhere, Category = "Donjon|Composants")
	TObjectPtr<UInstancedStaticMeshComponent> InstancesMurs;

	UPROPERTY(VisibleAnywhere, Category = "Donjon|Composants")
	TObjectPtr<UInstancedStaticMeshComponent> InstancesOrbes;

private:
	FRandomStream Aleatoire;

	//positions de toutes les salles a chaque deplacement, pour l'animation
	TArray<TArray<FVector2D>> Etapes;
	float TempsAnim = 0.f;

	FRoom CreateRoom(int32 Largeur, int32 Hauteur, int32 NbOrbes);
	void ExplodeRooms(TArray<FVector2D>& Positions, int32 Ecart);
	void CenterRooms();
	void BuildVisuals();
	void SaveStep(const TArray<FVector2D>& Positions);
	void StartAnimation();
	void StopAnimation();
	void DrawRoomBox(const FRoom& Salle, FVector2D Position, FColor Couleur, bool bPersistent) const;
	static FColor GetRoomColor(int32 Index);

	FVector GridToLocal(FIntPoint Case) const;
};
