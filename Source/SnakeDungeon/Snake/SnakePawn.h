#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SnakePawn.generated.h"

class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class ASnakeGameMode;
class ASnakeCible;

//le serpent, avance case par case sur la grille du donjon
UCLASS(Blueprintable)
class SNAKEDUNGEON_API ASnakePawn : public APawn
{
	GENERATED_BODY()

public:
	ASnakePawn();

	//temps entre deux cases
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Snake")
	float DureePas = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Snake")
	int32 LongueurDepart = 3;

	//a regler si le mesh de la tete ne regarde pas vers l'avant (90, -90, 180)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Snake")
	float DecalageTete = 0.f;

	//cases du serpent, la tete en premier
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Snake")
	TArray<FIntPoint> Corps;

	UFUNCTION(BlueprintPure, Category = "Snake")
	int32 GetLongueur() const { return Corps.Num(); }

	//met le serpent sur une case, il attend une touche pour partir
	void Placer(FIntPoint Case);

	//appele quand le serpent bat une cible (son, effet...)
	UFUNCTION(BlueprintImplementableEvent, Category = "Snake")
	void QuandMange(ASnakeCible* Cible);

	//appele quand le serpent meurt
	UFUNCTION(BlueprintImplementableEvent, Category = "Snake")
	void QuandMort();

protected:
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Snake")
	TObjectPtr<UStaticMeshComponent> Tete;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Snake")
	TObjectPtr<UInstancedStaticMeshComponent> Segments;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Snake")
	TObjectPtr<USpringArmComponent> Bras;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Snake")
	TObjectPtr<UCameraComponent> Camera;

private:
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> ContexteInput;

	FIntPoint Direction = FIntPoint(0, 0);
	FIntPoint ProchaineDirection = FIntPoint(0, 0);
	float Temps = 0.f;
	bool bMort = false;

	void Avancer();
	void MettreAJourVisuels();
	void Tourner(FIntPoint Nouvelle);
	ASnakeGameMode* GetGameMode() const;

	//touches
	void Haut() { Tourner(FIntPoint(1, 0)); }
	void Bas() { Tourner(FIntPoint(-1, 0)); }
	void Gauche() { Tourner(FIntPoint(0, -1)); }
	void Droite() { Tourner(FIntPoint(0, 1)); }
};
