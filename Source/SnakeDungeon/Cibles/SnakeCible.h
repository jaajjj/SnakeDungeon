#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SnakeCible.generated.h"

class UStaticMeshComponent;
class USkeletalMeshComponent;
class UTextRenderComponent;
class UAnimationAsset;

//pomme, ennemi ou statue : tout ce que le serpent peut percuter
//les visuels se reglent dans les BP enfants
UCLASS(Blueprintable)
class SNAKEDUNGEON_API ASnakeCible : public AActor
{
	GENERATED_BODY()

public:
	ASnakeCible();

	//segments gagnes (+) ou perdus (-) quand on la bat
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Snake")
	int32 DeltaLongueur = 1;

	//anim jouee en boucle sur le mesh squelettique
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Snake")
	TObjectPtr<UAnimationAsset> Anim;

	//longueur min pour la battre (0 = pomme), donnee par le game mode
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Snake")
	int32 LongueurRequise = 0;

	//statue de l'etage, donne par le game mode
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Snake")
	bool bBoss = false;

	//case dans la grille
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Snake")
	FIntPoint Case = FIntPoint(0, 0);

	//appele juste avant d'etre detruite par le serpent (son, effet...)
	UFUNCTION(BlueprintImplementableEvent, Category = "Snake")
	void QuandBattue();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Snake")
	TObjectPtr<USceneComponent> Racine;

	//mesh fixe (pomme, statue)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Snake")
	TObjectPtr<UStaticMeshComponent> Mesh;

	//mesh anime (slime)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Snake")
	TObjectPtr<USkeletalMeshComponent> MeshAnime;

	//texte de la longueur requise
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Snake")
	TObjectPtr<UTextRenderComponent> Texte;
};
