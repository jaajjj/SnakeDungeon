#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SnakeGameMode.generated.h"

class ADungeonBuilder;
class ASnakeCible;

//gere les etages : pommes, ennemis, statue, fin de partie
UCLASS()
class SNAKEDUNGEON_API ASnakeGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASnakeGameMode();

	//BP a spawner (enfants de SnakeCible)
	UPROPERTY(EditAnywhere, Category = "Snake|Classes")
	TSubclassOf<ASnakeCible> ClassePomme;

	UPROPERTY(EditAnywhere, Category = "Snake|Classes")
	TSubclassOf<ASnakeCible> ClasseEnnemiCroissance;

	UPROPERTY(EditAnywhere, Category = "Snake|Classes")
	TSubclassOf<ASnakeCible> ClasseEnnemiReducteur;

	UPROPERTY(EditAnywhere, Category = "Snake|Classes")
	TSubclassOf<ASnakeCible> ClasseStatue;

	//longueur requise d'un ennemi = EnnemiBase + Etage * EnnemiParEtage
	UPROPERTY(EditAnywhere, Category = "Snake|Regles")
	int32 EnnemiBase = 4;

	UPROPERTY(EditAnywhere, Category = "Snake|Regles")
	int32 EnnemiParEtage = 2;

	//chance qu'une grande salle ait un ennemi
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Snake|Regles", meta = (ClampMin = "0", ClampMax = "1"))
	float ChanceEnnemi = 1.f;

	//chance qu'une orbe du donjon devienne une pomme
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Snake|Regles", meta = (ClampMin = "0", ClampMax = "1"))
	float ChancePomme = 1.f;

	//longueur requise de la statue = StatueBase + Etage * StatueParEtage (max : ce qu'on peut atteindre avec les pommes)
	UPROPERTY(EditAnywhere, Category = "Snake|Regles")
	int32 StatueBase = 8;

	UPROPERTY(EditAnywhere, Category = "Snake|Regles")
	int32 StatueParEtage = 4;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Snake")
	int32 Etage = 0;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Snake")
	TObjectPtr<ADungeonBuilder> Builder;

	UFUNCTION(BlueprintCallable, Category = "Snake")
	void EtageSuivant();

	UFUNCTION(BlueprintCallable, Category = "Snake")
	void FinPartie();

	//appele quand un etage est pret (ui, son...)
	UFUNCTION(BlueprintImplementableEvent, Category = "Snake")
	void QuandNouvelEtage(int32 NumeroEtage);

	//appele quand la partie est perdue
	UFUNCTION(BlueprintImplementableEvent, Category = "Snake")
	void QuandFinPartie();

	ASnakeCible* CibleSur(FIntPoint Case) const;
	void RetirerCible(ASnakeCible* Cible);

	//sol ou orbe = on peut y aller
	bool EstPraticable(FIntPoint Case) const;

	FVector CaseVersMonde(FIntPoint Case) const;

protected:
	virtual void BeginPlay() override;

	//appele quand le donjon est pret
	UFUNCTION()
	void PreparerEtage();

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<ASnakeCible>> Cibles;

	bool bFini = false;

	ASnakeCible* SpawnCible(TSubclassOf<ASnakeCible> Classe, FIntPoint Case, int32 LongueurRequise, bool bBoss);
};
