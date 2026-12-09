#include "DungeonBuilder.h"

#include "DungeonConfig.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ADungeonBuilder::ADungeonBuilder()
{
	//le tick sert seulement a l'animation, on l'allume quand elle demarre
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Racine = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Racine->SetMobility(EComponentMobility::Static);
	SetRootComponent(Racine);

	//un composant par type de case, chaque case = une instance
	InstancesSol = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("FloorInstances"));
	InstancesMurs = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("WallInstances"));
	InstancesOrbes = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("OrbInstances"));

	for (UInstancedStaticMeshComponent* Composant : { InstancesSol.Get(), InstancesMurs.Get(), InstancesOrbes.Get() })
	{
		Composant->SetupAttachment(Racine);
		Composant->SetMobility(EComponentMobility::Static);
	}

	//formes de base du moteur en attendant les vrais assets
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plan(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	MeshSol = Plan.Object;
	MeshMur = Cube.Object;
	MeshOrbe = Sphere.Object;
}

void ADungeonBuilder::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (bGenererDansEditeur)
	{
		Generate();
	}
}

void ADungeonBuilder::BeginPlay()
{
	Super::BeginPlay();

	//l'animation utilise le debug draw, qui n'existe pas en Shipping
	if (bAnimerGeneration && !UE_BUILD_SHIPPING)
	{
		StartAnimation();
	}
	//le donjon genere dans l'editeur est deja sauvegarde avec le niveau
	else if (Salles.Num() == 0)
	{
		Generate();
	}
	else
	{
		DrawDebugRooms();
	}
}

void ADungeonBuilder::Generate()
{
	Salles.Empty();
	Etapes.Empty();

	if (!Config)
	{
		BuildVisuals();
		DrawDebugRooms();
		return;
	}

	//tout le random part d'ici, donc meme graine = meme donjon
	Aleatoire.Initialize(Graine);

	//1. des salles de taille aleatoire, empilees pres du centre
	//pendant l'explosion les positions sont en float, on les cale sur la grille a la fin
	TArray<FVector2D> Positions;
	for (int32 i = 0; i < Config->NombreSalles; i++)
	{
		const int32 Largeur = Aleatoire.RandRange(Config->TailleMin.X, Config->TailleMax.X);
		const int32 Hauteur = Aleatoire.RandRange(Config->TailleMin.Y, Config->TailleMax.Y);

		//point au hasard dans un cercle (la racine evite d'avoir toutes les salles au centre)
		const float Angle = Aleatoire.FRandRange(0.f, 2.f * PI);
		const float Distance = Config->RayonApparition * FMath::Sqrt(Aleatoire.FRand());
		const FVector2D Centre(FMath::Cos(Angle) * Distance, FMath::Sin(Angle) * Distance);

		Salles.Add(CreateRoom(Largeur, Hauteur, Config->OrbesParSalle));
		Positions.Add(Centre - FVector2D(Largeur, Hauteur) / 2.f);
	}

	//2. explosion : les salles se repoussent toutes en meme temps jusqu'a ne plus se toucher
	ExplodeRooms(Positions, Config->EcartSalles);

	//3. on recentre le tout sur l'acteur
	CenterRooms();

	BuildVisuals();
	DrawDebugRooms();
}

FRoom ADungeonBuilder::CreateRoom(int32 Largeur, int32 Hauteur, int32 NbOrbes)
{
	FRoom Salle;
	Salle.Init(Largeur, Hauteur, ETileType::Sol);

	//murs sur le contour
	for (int32 X = 0; X < Largeur; X++)
	{
		Salle.SetTile(X, 0, ETileType::Mur);
		Salle.SetTile(X, Hauteur - 1, ETileType::Mur);
	}
	for (int32 Y = 0; Y < Hauteur; Y++)
	{
		Salle.SetTile(0, Y, ETileType::Mur);
		Salle.SetTile(Largeur - 1, Y, ETileType::Mur);
	}

	//on liste les cases de sol pour ne jamais mettre deux orbes au meme endroit
	TArray<FIntPoint> CasesLibres;
	for (int32 Y = 1; Y < Hauteur - 1; Y++)
	{
		for (int32 X = 1; X < Largeur - 1; X++)
		{
			CasesLibres.Add(FIntPoint(X, Y));
		}
	}

	for (int32 i = 0; i < NbOrbes && CasesLibres.Num() > 0; i++)
	{
		const int32 Index = Aleatoire.RandRange(0, CasesLibres.Num() - 1);
		Salle.SetTile(CasesLibres[Index].X, CasesLibres[Index].Y, ETileType::Orbe);
		CasesLibres.RemoveAt(Index);
	}

	return Salle;
}

void ADungeonBuilder::ExplodeRooms(TArray<FVector2D>& Positions, int32 Ecart)
{
	//une case de marge en plus : en arrondissant a la fin chaque salle bouge de 0.5 case max
	const float Marge = Ecart + 1.f;
	const float Pas = 0.5f;

	auto GetCenter = [&](int32 i)
	{
		return Positions[i] + FVector2D(Salles[i].Largeur, Salles[i].Hauteur) / 2.f;
	};

	auto SeTouchent = [&](int32 i, int32 j)
	{
		const FRoom& A = Salles[i];
		const FRoom& B = Salles[j];
		return Positions[i].X < Positions[j].X + B.Largeur + Marge && Positions[j].X < Positions[i].X + A.Largeur + Marge
			&& Positions[i].Y < Positions[j].Y + B.Hauteur + Marge && Positions[j].Y < Positions[i].Y + A.Hauteur + Marge;
	};

	SaveStep(Positions);

	//securite au cas ou ca ne se stabilise jamais
	for (int32 Iteration = 0; Iteration < 5000; Iteration++)
	{
		//on calcule tous les deplacements avant de bouger, pour que tout le monde bouge en meme temps
		TArray<FVector2D> Deplacements;
		Deplacements.Init(FVector2D::ZeroVector, Salles.Num());
		bool bSeTouchent = false;

		for (int32 i = 0; i < Salles.Num(); i++)
		{
			for (int32 j = i + 1; j < Salles.Num(); j++)
			{
				if (!SeTouchent(i, j))
				{
					continue;
				}

				//chaque salle s'eloigne du centre de l'autre
				FVector2D Direction = GetCenter(j) - GetCenter(i);
				if (Direction.IsNearlyZero())
				{
					//deux salles pile au meme endroit : une direction qui depend de l'index
					Direction = FVector2D(FMath::Cos(float(j)), FMath::Sin(float(j)));
				}
				Direction.Normalize();

				Deplacements[i] -= Direction * Pas;
				Deplacements[j] += Direction * Pas;
				bSeTouchent = true;
			}
		}

		if (!bSeTouchent)
		{
			break;
		}

		for (int32 i = 0; i < Salles.Num(); i++)
		{
			Positions[i] += Deplacements[i];
		}
		SaveStep(Positions);
	}

	//on cale tout sur la grille
	for (int32 i = 0; i < Salles.Num(); i++)
	{
		Salles[i].Position = FIntPoint(FMath::RoundToInt(Positions[i].X), FMath::RoundToInt(Positions[i].Y));
		Positions[i] = FVector2D(Salles[i].Position);
	}
	SaveStep(Positions);
}

void ADungeonBuilder::CenterRooms()
{
	if (Salles.Num() == 0)
	{
		return;
	}

	FIntPoint Min = Salles[0].Position;
	FIntPoint Max = Salles[0].Position;
	for (const FRoom& Salle : Salles)
	{
		Min.X = FMath::Min(Min.X, Salle.Position.X);
		Min.Y = FMath::Min(Min.Y, Salle.Position.Y);
		Max.X = FMath::Max(Max.X, Salle.Position.X + Salle.Largeur);
		Max.Y = FMath::Max(Max.Y, Salle.Position.Y + Salle.Hauteur);
	}

	const FIntPoint Decalage = (Min + Max) / 2;
	for (FRoom& Salle : Salles)
	{
		Salle.Position -= Decalage;
	}

	//les etapes de l'animation doivent finir au meme endroit
	for (TArray<FVector2D>& Etape : Etapes)
	{
		for (FVector2D& Position : Etape)
		{
			Position -= FVector2D(Decalage);
		}
	}
}

FVector ADungeonBuilder::GridToLocal(FIntPoint Case) const
{
	return FVector(Case.X * TailleCase, Case.Y * TailleCase, 0.f);
}

void ADungeonBuilder::BuildVisuals()
{
	InstancesSol->SetStaticMesh(MeshSol);
	InstancesMurs->SetStaticMesh(MeshMur);
	InstancesOrbes->SetStaticMesh(MeshOrbe);

	InstancesSol->ClearInstances();
	InstancesMurs->ClearInstances();
	InstancesOrbes->ClearInstances();

	//les formes de base font 100 unites
	const float Echelle = TailleCase / 100.f;

	for (const FRoom& Salle : Salles)
	{
		for (int32 Y = 0; Y < Salle.Hauteur; Y++)
		{
			for (int32 X = 0; X < Salle.Largeur; X++)
			{
				const FVector Emplacement = GridToLocal(Salle.Position + FIntPoint(X, Y));
				const ETileType Type = Salle.GetTile(X, Y);

				if (Type == ETileType::Mur)
				{
					//le pivot du cube est au centre, on le remonte pour qu'il soit pose sur le sol
					InstancesMurs->AddInstance(FTransform(FRotator::ZeroRotator, Emplacement + FVector(0.f, 0.f, TailleCase / 2.f), FVector(Echelle)));
				}
				else
				{
					InstancesSol->AddInstance(FTransform(FRotator::ZeroRotator, Emplacement, FVector(Echelle, Echelle, 1.f)));
				}

				if (Type == ETileType::Orbe)
				{
					InstancesOrbes->AddInstance(FTransform(FRotator::ZeroRotator, Emplacement + FVector(0.f, 0.f, TailleCase / 4.f), FVector(Echelle / 2.f)));
				}
			}
		}
	}
}

void ADungeonBuilder::DrawDebugRooms() const
{
	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return;
	}

	FlushPersistentDebugLines(Monde);
	if (!bAfficherContours)
	{
		return;
	}

	for (int32 i = 0; i < Salles.Num(); i++)
	{
		DrawRoomBox(Salles[i], FVector2D(Salles[i].Position), GetRoomColor(i), true);
	}
}

FColor ADungeonBuilder::GetRoomColor(int32 Index)
{
	//une couleur differente par salle
	return FLinearColor::MakeFromHSV8(uint8((Index * 67) % 256), 220, 255).ToFColor(true);
}

void ADungeonBuilder::DrawRoomBox(const FRoom& Salle, FVector2D Position, FColor Couleur, bool bPersistent) const
{
	//Position en cases, mais pas forcement entiere pendant l'animation
	const FVector Taille(Salle.Largeur * TailleCase, Salle.Hauteur * TailleCase, TailleCase * 1.5f);
	const FVector Coin(Position.X * TailleCase - TailleCase / 2.f, Position.Y * TailleCase - TailleCase / 2.f, 0.f);
	const FVector Centre = GetActorTransform().TransformPosition(Coin + Taille / 2.f);

	DrawDebugBox(GetWorld(), Centre, Taille / 2.f, GetActorQuat(), Couleur, bPersistent, -1.f, 0, 8.f);
}

void ADungeonBuilder::SaveStep(const TArray<FVector2D>& Positions)
{
	if (bAnimerGeneration)
	{
		Etapes.Add(Positions);
	}
}

void ADungeonBuilder::StartAnimation()
{
	//les etapes ne sont pas sauvegardees avec le niveau, on regenere (meme graine = meme donjon)
	Generate();
	if (Etapes.Num() == 0)
	{
		return;
	}

	//on cache le donjon pendant l'animation
	FlushPersistentDebugLines(GetWorld());
	InstancesSol->SetVisibility(false);
	InstancesMurs->SetVisibility(false);
	InstancesOrbes->SetVisibility(false);

	TempsAnim = 0.f;
	SetActorTickEnabled(true);
}

void ADungeonBuilder::StopAnimation()
{
	SetActorTickEnabled(false);
	Etapes.Empty();

	InstancesSol->SetVisibility(true);
	InstancesMurs->SetVisibility(true);
	InstancesOrbes->SetVisibility(true);
	DrawDebugRooms();
}

void ADungeonBuilder::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	TempsAnim += DeltaTime;

	//0 pendant que les salles sont empilees, puis de 0 a 1 pendant l'ecartement
	const float Alpha = FMath::Clamp((TempsAnim - DureeEmpilement) / FMath::Max(DureeExplosion, 0.1f), 0.f, 1.f);
	if (Alpha >= 1.f)
	{
		StopAnimation();
		return;
	}

	//on avance dans les etapes et on interpole entre deux etapes pour que ce soit fluide
	const float EtapeFloat = FMath::InterpEaseOut(0.f, 1.f, Alpha, 2.f) * (Etapes.Num() - 1);
	const int32 EtapeA = FMath::FloorToInt(EtapeFloat);
	const int32 EtapeB = FMath::Min(EtapeA + 1, Etapes.Num() - 1);
	const float Melange = EtapeFloat - EtapeA;

	for (int32 i = 0; i < Salles.Num(); i++)
	{
		const FVector2D Position = FMath::Lerp(Etapes[EtapeA][i], Etapes[EtapeB][i], Melange);
		DrawRoomBox(Salles[i], Position, GetRoomColor(i), false);
	}
}
