#include "Snake/SnakePawn.h"

#include "Jeu/SnakeGameMode.h"
#include "Cibles/SnakeCible.h"
#include "DungeonBuilder.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "UObject/ConstructorHelpers.h"

ASnakePawn::ASnakePawn()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	//tete
	Tete = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Tete"));
	Tete->SetStaticMesh(Sphere.Object);
	Tete->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetRootComponent(Tete);

	//corps
	Segments = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Segments"));
	Segments->SetupAttachment(Tete);
	Segments->SetUsingAbsoluteScale(true);
	Segments->SetStaticMesh(Sphere.Object);
	Segments->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	//camera au-dessus
	Bras = CreateDefaultSubobject<USpringArmComponent>(TEXT("Bras"));
	Bras->SetupAttachment(Tete);
	Bras->SetUsingAbsoluteRotation(true);
	Bras->SetRelativeRotation(FRotator(-70.f, 0.f, 0.f));
	Bras->TargetArmLength = 1500.f;
	Bras->bDoCollisionTest = false;
	Bras->bEnableCameraLag = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Bras);

	//cache tant que le donjon n'est pas fini, Placer le montre
	SetActorHiddenInGame(true);
}

void ASnakePawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	APlayerController* Joueur = Cast<APlayerController>(GetController());
	if (!Input || !Joueur)
	{
		return;
	}

	//actions creees ici
	ContexteInput = NewObject<UInputMappingContext>(this);
	auto Lier = [&](void (ASnakePawn::*Fonction)(), std::initializer_list<FKey> Touches)
	{
		UInputAction* Action = NewObject<UInputAction>(this);
		for (const FKey& Touche : Touches)
		{
			ContexteInput->MapKey(Action, Touche);
		}
		Input->BindAction(Action, ETriggerEvent::Started, this, Fonction);
	};

	//ZQSD, WASD et fleches
	Lier(&ASnakePawn::Haut, { EKeys::Z, EKeys::W, EKeys::Up });
	Lier(&ASnakePawn::Bas, { EKeys::S, EKeys::Down });
	Lier(&ASnakePawn::Gauche, { EKeys::Q, EKeys::A, EKeys::Left });
	Lier(&ASnakePawn::Droite, { EKeys::D, EKeys::Right });

	if (UEnhancedInputLocalPlayerSubsystem* Sous = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Joueur->GetLocalPlayer()))
	{
		Sous->AddMappingContext(ContexteInput, 0);
	}
}

void ASnakePawn::Tourner(FIntPoint Nouvelle)
{
	//pas de demi-tour
	if (Nouvelle == FIntPoint(-Direction.X, -Direction.Y))
	{
		return;
	}
	ProchaineDirection = Nouvelle;
}

void ASnakePawn::Placer(FIntPoint Case)
{
	//tous les segments sur la meme case, ils se deplient en avancant
	Corps.Init(Case, Corps.Num() > 0 ? Corps.Num() : LongueurDepart);
	Direction = FIntPoint(0, 0);
	ProchaineDirection = FIntPoint(0, 0);
	Temps = 0.f;
	MettreAJourVisuels();
	SetActorHiddenInGame(false);
}

void ASnakePawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	//pendant l'animation du donjon
	ASnakeGameMode* Jeu = GetGameMode();
	const bool bAnimation = Jeu && Jeu->Builder && Jeu->Builder->Phase != EPhaseDonjon::Jeu;
	if (bAnimation)
	{
		SetActorLocation(Jeu->Builder->GetActorLocation());
	}
	Bras->TargetArmLength = FMath::FInterpTo(Bras->TargetArmLength, bAnimation ? 6000.f : 1500.f, DeltaTime, 2.f);

	//attend une touche, et la fin de l'animation 
	if (bAnimation || bMort || Corps.Num() == 0 || ProchaineDirection == FIntPoint(0, 0))
	{
		return;
	}

	Temps += DeltaTime;
	if (Temps >= DureePas)
	{
		Temps = 0.f;
		Direction = ProchaineDirection;
		Avancer();
	}
}

void ASnakePawn::Avancer()
{
	ASnakeGameMode* Jeu = GetGameMode();
	if (!Jeu)
	{
		return;
	}

	const FIntPoint Suivante = Corps[0] + Direction;

	//mur ou corps 
	bool bSurCorps = false;
	for (int32 i = 0; i < Corps.Num() - 1; i++)
	{
		bSurCorps |= Corps[i] == Suivante;
	}

	//ennemi trop fort
	ASnakeCible* Cible = Jeu->CibleSur(Suivante);
	const bool bTropFort = Cible && Corps.Num() < Cible->LongueurRequise;

	if (!Jeu->EstPraticable(Suivante) || bSurCorps || bTropFort)
	{
		bMort = true;
		QuandMort();
		Jeu->FinPartie();
		return;
	}

	Corps.Insert(Suivante, 0);
	Corps.Pop();

	if (Cible)
	{
		const int32 Delta = Cible->DeltaLongueur;
		const bool bBoss = Cible->bBoss;
		Cible->QuandBattue();
		QuandMange(Cible);
		Jeu->RetirerCible(Cible);

		//grandir : on rajoute sur la queue
		const FIntPoint Queue = Corps.Last();
		for (int32 i = 0; i < Delta; i++)
		{
			Corps.Add(Queue);
		}
		//retrecir : on garde au moins la tete
		for (int32 i = 0; i < -Delta && Corps.Num() > 1; i++)
		{
			Corps.Pop();
		}

		//statue battue, l'etage suivant replace le serpent
		if (bBoss)
		{
			Jeu->EtageSuivant();
			return;
		}
	}

	MettreAJourVisuels();
}

void ASnakePawn::MettreAJourVisuels()
{
	ASnakeGameMode* Jeu = GetGameMode();
	if (!Jeu || !Jeu->Builder || Corps.Num() == 0)
	{
		return;
	}

	const float TailleCase = Jeu->Builder->TailleCase;
	const FVector Hauteur(0.f, 0.f, TailleCase / 2.f);

	SetActorLocation(Jeu->CaseVersMonde(Corps[0]) + Hauteur);

	//la tete regarde ou elle va
	if (Direction != FIntPoint(0, 0))
	{
		const FVector Vers = Jeu->CaseVersMonde(Corps[0] + Direction) - Jeu->CaseVersMonde(Corps[0]);
		SetActorRotation(FRotator(0.f, Vers.Rotation().Yaw + DecalageTete, 0.f));
	}

	TArray<FTransform> Transforms;
	for (int32 i = 1; i < Corps.Num(); i++)
	{
		Transforms.Add(FTransform(FRotator::ZeroRotator, Jeu->CaseVersMonde(Corps[i]) + Hauteur, FVector(0.8f * TailleCase / 100.f)));
	}
	Segments->ClearInstances();
	Segments->AddInstances(Transforms, false, true);

	//longueur et etage a l'ecran
	if (GEngine) GEngine->AddOnScreenDebugMessage(1, 999.f, FColor::White, FString::Printf(TEXT("Etage %d   Longueur %d"), Jeu->Etage + 1, Corps.Num()));
}

ASnakeGameMode* ASnakePawn::GetGameMode() const
{
	return GetWorld() ? GetWorld()->GetAuthGameMode<ASnakeGameMode>() : nullptr;
}
