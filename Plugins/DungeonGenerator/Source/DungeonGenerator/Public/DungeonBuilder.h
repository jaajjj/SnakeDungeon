#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DungeonTypes.h"
#include "DungeonBuilder.generated.h"

class UDungeonConfig;
class UInstancedStaticMeshComponent;
class UStaticMesh;

//les etapes de la construction du donjon, dans l'ordre
UENUM(BlueprintType)
enum class EPhaseDonjon : uint8
{
	Empilement,
	Explosion,
	Fin,
	Jeu
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDonjonPret);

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

	//en jeu, construit le donjon etape par etape : empilement, explosion, couloirs, objets
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Donjon|Animation")
	bool bAnimerGeneration = false;

	//temps entre l'apparition de deux salles
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Donjon|Animation")
	float DureeEntreSalles = 0.2f;

	//temps ou les salles restent empilees au centre, une fois toutes apparues
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Donjon|Animation")
	float DureeEmpilement = 1.0f;

	//temps entre deux etapes de l'explosion (plus petit = plus rapide)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Donjon|Animation")
	float DureeEtapeExplosion = 0.03f;

	//pause sur le donjon fini (couloirs et murs) avant de lancer le jeu
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Donjon|Animation")
	float DureePause = 1.0f;

	//appele quand le donjon est fini (pour lancer la camera, le serpent...)
	UPROPERTY(BlueprintAssignable, Category = "Donjon")
	FOnDonjonPret OnDonjonPret;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Donjon")
	EPhaseDonjon Phase = EPhaseDonjon::Jeu;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Donjon|Rendu")
	float TailleCase = 100.0f;

	UPROPERTY(EditAnywhere, Category = "Donjon|Rendu")
	TObjectPtr<UStaticMesh> MeshSol;

	UPROPERTY(EditAnywhere, Category = "Donjon|Rendu")
	TObjectPtr<UStaticMesh> MeshMur;

	//index dans Salles de la salle ou commence le serpent
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Donjon")
	int32 SalleDepart = 0;

	//index dans Salles de la salle du gardien (avec l'escalier vers l'etage suivant)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Donjon")
	int32 SalleGardien = 0;

	//position dans le monde d'une case de la grille (pour placer pommes, ennemis...)
	UFUNCTION(BlueprintPure, Category = "Donjon")
	FVector GridToWorld(FIntPoint Case) const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Donjon")
	TArray<FRoom> Salles;

	//chaque lien relie deux salles (leurs index dans Salles) par un couloir
	TArray<TPair<int32, int32>> Liens;

	//tout le donjon dans une seule grande matrice : salles + couloirs
	FRoom Grille;

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Donjon")
	void Generate();

	//en jeu : genere avec l'animation si bAnimerGeneration est coche, sinon d'un coup
	//OnDonjonPret est appele a la fin dans les deux cas
	UFUNCTION(BlueprintCallable, Category = "Donjon")
	void LancerGeneration();

	//outil : passe a la graine suivante et regenere, pour tester vite plein de donjons
	UFUNCTION(CallInEditor, Category = "Donjon")
	void GraineSuivante();

	//outil : graine au hasard et regenere
	UFUNCTION(CallInEditor, Category = "Donjon")
	void GraineAuHasard();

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


private:
	FRandomStream Aleatoire;

	//position de chaque salle pendant l'explosion (en float)
	TArray<FVector2D> Positions;
	float TempsPhase = 0.f;
	int32 NbSallesVisibles = 0;

	//composants de chaque salle pendant l'explosion (index = index de la salle)
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> SolsSalles;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> MursSalles;

	FRoom CreateRoom(int32 Largeur, int32 Hauteur, int32 NbOrbes);
	void StartGeneration(bool bAvecAnimation);
	bool ExplodeStep();
	void FinishExplosion();
	void ChooseSpecialRooms();
	void CreateRoomComponents();
	void MoveRoomComponents();
	void ClearRoomComponents();
	void CreateLinks();
	void ConnectRooms(int32 A, int32 B, int32 Profondeur);
	void BuildGrid();
	void CarveCorridor(int32 A, int32 B);
	void CarveLine(FIntPoint Debut, FIntPoint Fin);
	void CarveCell(FIntPoint Case);
	void BuildVisuals();
	FTransform GetTileTransform(UStaticMesh* Mesh, FVector Emplacement, bool bMur, bool bVertical) const;
	bool IsVerticalWall(const FRoom& Matrice, int32 X, int32 Y) const;
	void AddTileTransforms(const FRoom& Matrice, FIntPoint Origine, TArray<FTransform>& Sols, TArray<FTransform>& Murs) const;

	FVector GridToLocal(FIntPoint Case) const;
};
