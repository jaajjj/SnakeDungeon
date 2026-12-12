#include "Jeu/SnakeGameMode.h"

#include "DungeonBuilder.h"
#include "DungeonConfig.h"
#include "Cibles/SnakeCible.h"
#include "Snake/SnakePawn.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ASnakeGameMode::ASnakeGameMode()
{
	DefaultPawnClass = ASnakePawn::StaticClass();

	//a remplacer par les BP dans BP_SnakeGameMode
	ClassePomme = ASnakeCible::StaticClass();
	ClasseEnnemiCroissance = ASnakeCible::StaticClass();
	ClasseEnnemiReducteur = ASnakeCible::StaticClass();
	ClasseStatue = ASnakeCible::StaticClass();
}

void ASnakeGameMode::BeginPlay()
{
	Super::BeginPlay();

	Builder = Cast<ADungeonBuilder>(UGameplayStatics::GetActorOfClass(this, ADungeonBuilder::StaticClass()));
	if (!Builder)
	{
		UE_LOG(LogTemp, Warning, TEXT("SnakeGameMode : pas de DungeonBuilder dans le niveau"));
		return;
	}

	//on cache les orbes du donjon, on met des pommes a la place
	Builder->MeshOrbe = nullptr;
	Builder->OnDonjonPret.AddDynamic(this, &ASnakeGameMode::PreparerEtage);
	Builder->LancerGeneration();
}

void ASnakeGameMode::PreparerEtage()
{
	//on vide l'etage d'avant
	for (ASnakeCible* Cible : Cibles)
	{
		if (Cible)
		{
			Cible->Destroy();
		}
	}
	Cibles.Empty();

	if (!Builder || Builder->Salles.Num() == 0)
	{
		return;
	}

	//on cache les marqueurs du donjon (le cylindre cachait la statue)
	TArray<UStaticMeshComponent*> Composants;
	Builder->GetComponents(Composants);
	for (UStaticMeshComponent* Comp : Composants)
	{
		if (Comp->GetFName() == TEXT("StartMarker") || Comp->GetFName() == TEXT("GuardianMarker"))
		{
			Comp->SetVisibility(false);
		}
	}

	//serpent dans la salle de depart
	ASnakePawn* Serpent = Cast<ASnakePawn>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (Serpent)
	{
		Serpent->Placer(Builder->Salles[Builder->SalleDepart].GetCenter());
	}

	FRandomStream Hasard(Builder->Graine);

	//une pomme sur certaines orbes
	const FRoom& Grille = Builder->Grille;
	int32 NbPommes = 0;
	for (int32 Y = 0; Y < Grille.Hauteur; Y++)
	{
		for (int32 X = 0; X < Grille.Largeur; X++)
		{
			if (Grille.GetTile(X, Y) == ETileType::Orbe && Hasard.FRand() < ChancePomme)
			{
				SpawnCible(ClassePomme, Grille.Position + FIntPoint(X, Y), 0, false);
				NbPommes++;
			}
		}
	}

	//un ennemi par grande salle (pas le depart ni la statue)
	const int32 NbGrandesSalles = Builder->Config ? FMath::Min(Builder->Config->NombreSalles, Builder->Salles.Num()) : Builder->Salles.Num();
	for (int32 i = 0; i < NbGrandesSalles; i++)
	{
		if (i == Builder->SalleDepart || i == Builder->SalleGardien || Hasard.FRand() >= ChanceEnnemi)
		{
			continue;
		}

		const FRoom& Salle = Builder->Salles[i];
		const FIntPoint Case = Salle.Position + FIntPoint(Hasard.RandRange(1, Salle.Largeur - 2), Hasard.RandRange(1, Salle.Hauteur - 2));
		if (CibleSur(Case))
		{
			continue;
		}

		const int32 Requise = EnnemiBase + Etage * EnnemiParEtage;
		SpawnCible(Hasard.FRand() < 0.5f ? ClasseEnnemiCroissance : ClasseEnnemiReducteur, Case, Requise, false);
	}

	//la statue, jamais plus dure que ce qu'on peut atteindre avec les pommes
	const FIntPoint CaseStatue = Builder->Salles[Builder->SalleGardien].GetCenter();
	if (ASnakeCible* Dessous = CibleSur(CaseStatue))
	{
		RetirerCible(Dessous);
		NbPommes--;
	}
	int32 RequiseStatue = StatueBase + Etage * StatueParEtage;
	if (Serpent)
	{
		RequiseStatue = FMath::Min(RequiseStatue, Serpent->GetLongueur() + NbPommes);
	}
	SpawnCible(ClasseStatue, CaseStatue, FMath::Max(1, RequiseStatue), true);

	QuandNouvelEtage(Etage + 1);
}

ASnakeCible* ASnakeGameMode::SpawnCible(TSubclassOf<ASnakeCible> Classe, FIntPoint Case, int32 LongueurRequise, bool bBoss)
{
	if (!Classe)
	{
		return nullptr;
	}

	const FTransform Transform(CaseVersMonde(Case));
	ASnakeCible* Cible = GetWorld()->SpawnActorDeferred<ASnakeCible>(Classe, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Cible->Case = Case;
	Cible->LongueurRequise = LongueurRequise;
	Cible->bBoss = bBoss;
	Cible->FinishSpawning(Transform);
	Cibles.Add(Cible);
	return Cible;
}

ASnakeCible* ASnakeGameMode::CibleSur(FIntPoint Case) const
{
	for (ASnakeCible* Cible : Cibles)
	{
		if (Cible && Cible->Case == Case)
		{
			return Cible;
		}
	}
	return nullptr;
}

void ASnakeGameMode::RetirerCible(ASnakeCible* Cible)
{
	Cibles.Remove(Cible);
	Cible->Destroy();
}

bool ASnakeGameMode::EstPraticable(FIntPoint Case) const
{
	if (!Builder)
	{
		return false;
	}

	const FIntPoint Locale = Case - Builder->Grille.Position;
	if (!Builder->Grille.IsInside(Locale.X, Locale.Y))
	{
		return false;
	}

	const ETileType Type = Builder->Grille.GetTile(Locale.X, Locale.Y);
	return Type == ETileType::Sol || Type == ETileType::Orbe;
}

FVector ASnakeGameMode::CaseVersMonde(FIntPoint Case) const
{
	if (!Builder)
	{
		return FVector::ZeroVector;
	}

	//meme calcul que GridToLocal du builder
	return Builder->GetActorTransform().TransformPosition(FVector(Case.X, Case.Y, 0.f) * Builder->TailleCase);
}

void ASnakeGameMode::EtageSuivant()
{
	Etage++;
	if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Yellow, FString::Printf(TEXT("Etage %d !"), Etage + 1));

	//on enleve l'ancien etage avant l'animation du nouveau
	for (ASnakeCible* Cible : Cibles)
	{
		if (Cible)
		{
			Cible->Destroy();
		}
	}
	Cibles.Empty();
	if (APawn* Serpent = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		Serpent->SetActorHiddenInGame(true);
	}

	//nouvelle graine = nouveau donjon, PreparerEtage est rappele a la fin
	Builder->Graine++;
	Builder->LancerGeneration();
}

void ASnakeGameMode::FinPartie()
{
	if (bFini)
	{
		return;
	}
	bFini = true;

	if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Red, TEXT("Fin de la partie"));
	QuandFinPartie();

	//on relance le niveau apres 2 secondes
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
	}), 2.f, false);
}
