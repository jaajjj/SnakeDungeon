#include "DungeonBuilder.h"

#include "DungeonConfig.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ADungeonBuilder::ADungeonBuilder()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	//Movable car le donjon est construit pendant le jeu
	Racine = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Racine->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Racine);

	//init des instance des meshs
	InstancesSol = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("FloorInstances"));
	InstancesMurs = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("WallInstances"));
	InstancesOrbes = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("OrbInstances"));

	for (UInstancedStaticMeshComponent* Composant : { InstancesSol.Get(), InstancesMurs.Get(), InstancesOrbes.Get() })
	{
		Composant->SetupAttachment(Racine);
		Composant->SetMobility(EComponentMobility::Movable);
	}

	//formes de base du moteur en attendant les vrais assets
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plan(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylindre(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	MeshSol = Plan.Object;
	MeshMur = Cube.Object;
	MeshOrbe = Sphere.Object;

	//marqueurs du depart et du gardien : on peut changer leur mesh, taille et hauteur dans le BP
	MarqueurDepart = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StartMarker"));
	MarqueurGardien = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GuardianMarker"));
	MarqueurDepart->SetStaticMesh(Cylindre.Object);
	MarqueurGardien->SetStaticMesh(Cylindre.Object);
	MarqueurDepart->SetRelativeLocation(FVector(0.f, 0.f, 5.f));
	MarqueurDepart->SetRelativeScale3D(FVector(2.f, 2.f, 0.1f));
	MarqueurGardien->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
	MarqueurGardien->SetRelativeScale3D(FVector(1.f, 1.f, 2.f));
	for (UStaticMeshComponent* Marqueur : { MarqueurDepart.Get(), MarqueurGardien.Get() })
	{
		Marqueur->SetupAttachment(Racine);
		Marqueur->SetMobility(EComponentMobility::Movable);
		Marqueur->SetVisibility(false);
	}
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

	if (GraineAleatoire)
	{
		Graine = FMath::Rand();
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor::Yellow, FString::Printf(TEXT("graine : %d"), Graine));
	}

	LancerGeneration();
}

void ADungeonBuilder::LancerGeneration()
{
	if (bAnimerGeneration)
	{
		//le donjon se build etape par etape ingame
		StartGeneration(true);
	}
	else
	{
		Generate();
	}
}

void ADungeonBuilder::Generate()
{
	//sans animation on enchaine toutes les etapes d'un coup
	StartGeneration(false);
	//si pas de DA du donjon, on quitte
	if (!Config)
	{
		return;
	}

	//ExplodeStep return trus si au moins 2 salle se chevauche --> On continue l'explosion des salles
	bool EncoreDesChevauchements = true;
	while (EncoreDesChevauchements)
	{
		EncoreDesChevauchements = ExplodeStep();
	}
	
	FinishExplosion();
	SpawnObjects();

	Phase = EPhaseDonjon::Jeu;
	OnDonjonPret.Broadcast();
}

void ADungeonBuilder::GraineSuivante()
{
	Graine++;
	Generate();
}

void ADungeonBuilder::GraineAuHasard()
{
	Graine = FMath::Rand();
	Generate();
}

void ADungeonBuilder::StartGeneration(bool bAvecAnimation)
{
	//reset
	SetActorTickEnabled(false);
	Salles.Empty();
	Positions.Empty();
	Liens.Empty();
	Grille = FRoom();
	TempsPhase = 0.f;

	ClearRoomComponents();
	InstancesSol->ClearInstances();
	InstancesMurs->ClearInstances();
	InstancesOrbes->ClearInstances();
	MarqueurDepart->SetVisibility(false);
	MarqueurGardien->SetVisibility(false);
	SalleDepart = 0;
	SalleGardien = 0;

	//skip la gen si pas de DA
	if (!Config)
	{
		Phase = EPhaseDonjon::Jeu;
		return;
	}

	//meme graine = meme donjon
	Aleatoire.Initialize(Graine);

	//empilement des salles de taille aleatoire près du centre
	for (int32 i = 0; i < Config->NombreSalles; i++)
	{
		const int32 Largeur = Aleatoire.RandRange(Config->TailleMin.X, Config->TailleMax.X);
		const int32 Hauteur = Aleatoire.RandRange(Config->TailleMin.Y, Config->TailleMax.Y);

		//point random au centre + RayonApparition
		const float Angle = Aleatoire.FRandRange(0.f, 2.f * PI);
		const float Distance = Config->RayonApparition * FMath::Sqrt(Aleatoire.FRand());
		const FVector2D Centre(FMath::Cos(Angle) * Distance, FMath::Sin(Angle) * Distance);

		Salles.Add(CreateRoom(Largeur, Hauteur, Config->OrbesParSalle));
		Positions.Add(Centre - FVector2D(Largeur, Hauteur) / 2.f);
	}

	Phase = EPhaseDonjon::Empilement;

	if (bAvecAnimation)
	{
		CreateRoomComponents();
		SetActorTickEnabled(true);
	}
}

void ADungeonBuilder::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	TempsPhase += DeltaTime;

	switch (Phase)
	{
	case EPhaseDonjon::Empilement:
		//les salles apparaissent une par une
		if (NbSallesVisibles < Salles.Num())
		{
			if (TempsPhase >= DureeEntreSalles)
			{
				ComposantsSalles[2 * NbSallesVisibles]->SetVisibility(true);
				ComposantsSalles[2 * NbSallesVisibles + 1]->SetVisibility(true);
				NbSallesVisibles++;
				TempsPhase = 0.0f;
			}
		}
		//puis on attend un peu avant l'explosion
		else if (TempsPhase >= DureeEmpilement)
		{
			//passe à l'étape Explosion
			Phase = EPhaseDonjon::Explosion;
			TempsPhase = 0.0f;
		}
		break;

	case EPhaseDonjon::Explosion:
		if (TempsPhase >= DureeEtapeExplosion)
		{
			TempsPhase = 0.0f;
			//si les salles bougent encore, on les dépacent
			if (ExplodeStep())
			{
				MoveRoomComponents();
			}
			else
			{
				FinishExplosion();
				Phase = EPhaseDonjon::Couloirs;
			}
		}
		break;

	case EPhaseDonjon::Couloirs:
		if (TempsPhase >= DureePause)
		{
			SpawnObjects();
			Phase = EPhaseDonjon::Objets;
			TempsPhase = 0.0f;
		}
		break;

	case EPhaseDonjon::Objets:
		if (TempsPhase >= DureePause)
		{
			//fini : plus besoin du tick
			Phase = EPhaseDonjon::Jeu;
			SetActorTickEnabled(false);
			OnDonjonPret.Broadcast();
		}
		break;

	default:
		break;
	}
}

FRoom ADungeonBuilder::CreateRoom(int32 Largeur, int32 Hauteur, int32 NbOrbes)
{
	FRoom Salle;
	Salle.Init(Largeur, Hauteur, ETileType::Sol);

	//murs sur le contour X
	for (int32 X = 0; X < Largeur; X++)
	{
		Salle.SetTile(X, 0, ETileType::Mur);
		Salle.SetTile(X, Hauteur - 1, ETileType::Mur);
	}
	//murs sur le contour Y
	for (int32 Y = 0; Y < Hauteur; Y++)
	{
		Salle.SetTile(0, Y, ETileType::Mur);
		Salle.SetTile(Largeur - 1, Y, ETileType::Mur);
	}

	//on liste les cases de sol pour jamais mettre deux orbes au meme endroit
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

bool ADungeonBuilder::ExplodeStep()
{
	//une case de marge en plus : en arrondissant a la fin chaque salle bouge de 0.5 case max
	const float Marge = Config->EcartSalles + 1.0f;
	const float Pas = 0.5f;

	auto GetCenter = [&](int32 i)
	{
		return Positions[i] + FVector2D(Salles[i].Largeur, Salles[i].Hauteur) / 2.f;
	};

	//verifie si deux salles se chevauchent (avec marge)
    auto SeTouchent = [&](int32 i, int32 j)
    {
        const FRoom& A = Salles[i];
        const FRoom& B = Salles[j];
    
        //une salle est completement a gauche ou a droite de l'autre
        if (Positions[i].X >= Positions[j].X + B.Largeur + Marge) return false;
        if (Positions[j].X >= Positions[i].X + A.Largeur + Marge) return false;
    
        //une salle est completement au dessus ou en dessous de l'autre
        if (Positions[i].Y >= Positions[j].Y + B.Hauteur + Marge) return false;
        if (Positions[j].Y >= Positions[i].Y + A.Hauteur + Marge) return false;
    
        return true;
    };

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

	for (int32 i = 0; i < Salles.Num(); i++)
	{
		Positions[i] += Deplacements[i];
	}

	return bSeTouchent;
}

void ADungeonBuilder::FinishExplosion()
{
	//on cale tout sur la grille
	for (int32 i = 0; i < Salles.Num(); i++)
	{
		Salles[i].Position = FIntPoint(FMath::RoundToInt(Positions[i].X), FMath::RoundToInt(Positions[i].Y));
	}

	//les salles animees sont remplacees par la grande grille
	ClearRoomComponents();

	//on choisit quelles salles relier (et on ajoute les salles intermediaires)
	CreateLinks();

	ChooseSpecialRooms();

	//on met tout dans une grande matrice et on creuse les couloirs
	BuildGrid();

	BuildVisuals();
}

void ADungeonBuilder::CreateRoomComponents()
{
	//toutes les salles sont cachees au debut, le Tick les montre une par une
	NbSallesVisibles = 0;

	//pendant l'explosion chaque salle a ses propres composants (sol + murs)
	//pour la bouger on deplace juste le composant, sans toucher aux instances
	for (const FRoom& Salle : Salles)
	{
		UInstancedStaticMeshComponent* Sol = NewObject<UInstancedStaticMeshComponent>(this);
		UInstancedStaticMeshComponent* Mur = NewObject<UInstancedStaticMeshComponent>(this);
		Sol->SetStaticMesh(MeshSol);
		Mur->SetStaticMesh(MeshMur);

		TArray<FTransform> Sols;
		TArray<FTransform> Murs;
		for (int32 Y = 0; Y < Salle.Hauteur; Y++)
		{
			for (int32 X = 0; X < Salle.Largeur; X++)
			{
				const FVector Emplacement = GridToLocal(FIntPoint(X, Y));
				if (Salle.GetTile(X, Y) == ETileType::Mur)
				{
					Murs.Add(GetTileTransform(MeshMur, Emplacement, true, IsVerticalWall(Salle, X, Y)));
				}
				else
				{
					//les orbes arrivent plus tard, ici juste du sol
					Sols.Add(GetTileTransform(MeshSol, Emplacement, false, false));
				}
			}
		}
		Sol->AddInstances(Sols, false);
		Mur->AddInstances(Murs, false);

		for (UInstancedStaticMeshComponent* Composant : { Sol, Mur })
		{
			Composant->SetupAttachment(Racine);
			Composant->SetVisibility(false);
			Composant->RegisterComponent();
			ComposantsSalles.Add(Composant);
		}
	}

	MoveRoomComponents();
}

void ADungeonBuilder::MoveRoomComponents()
{
	//On déplace le sol puis le murs
	for (int32 i = 0; i < Salles.Num(); i++)
	{
		const FVector Emplacement(Positions[i].X * TailleCase, Positions[i].Y * TailleCase, 0.f);
		ComposantsSalles[2 * i]->SetRelativeLocation(Emplacement); //sol
		ComposantsSalles[2 * i + 1]->SetRelativeLocation(Emplacement); //mur
	}
}

void ADungeonBuilder::ClearRoomComponents()
{
	for (UInstancedStaticMeshComponent* Composant : ComposantsSalles)
	{
		if (Composant)
		{
			Composant->DestroyComponent();
		}
	}
	ComposantsSalles.Empty();
}

void ADungeonBuilder::CreateLinks()
{
	const int32 NbSalles = Salles.Num();
	if (NbSalles < 2)
	{
		return;
	}

	//arbre couvrant : on part de la salle 0 et on ajoute a chaque fois la salle la plus proche de l'arbre
	//comme ca toutes les salles sont reliees, avec les couloirs les plus courts possible
	TArray<TPair<int32, int32>> Arbre;
	TArray<bool> DansArbre;
	DansArbre.Init(false, NbSalles);
	DansArbre[0] = true;

	for (int32 n = 1; n < NbSalles; n++)
	{
		int32 MeilleurA = -1;
		int32 MeilleurB = -1;
		int32 MeilleureDistance = MAX_int32;

		for (int32 A = 0; A < NbSalles; A++)
		{
			for (int32 B = 0; B < NbSalles; B++)
			{
				if (!DansArbre[A] || DansArbre[B])
				{
					continue;
				}

				const int32 Distance = Salles[A].DistanceTo(Salles[B]);
				if (Distance < MeilleureDistance)
				{
					MeilleureDistance = Distance;
					MeilleurA = A;
					MeilleurB = B;
				}
			}
		}

		DansArbre[MeilleurB] = true;
		Arbre.Add(TPair<int32, int32>(MeilleurA, MeilleurB));
	}

	//boucles : on ajoute quelques liens en plus, les plus courts qui ne sont pas deja dans l'arbre
	//sans ca chaque branche de l'arbre finit en cul-de-sac
	TArray<TPair<int32, int32>> Autres;
	for (int32 A = 0; A < NbSalles; A++)
	{
		for (int32 B = A + 1; B < NbSalles; B++)
		{
			if (!Arbre.Contains(TPair<int32, int32>(A, B)) && !Arbre.Contains(TPair<int32, int32>(B, A)))
			{
				Autres.Add(TPair<int32, int32>(A, B));
			}
		}
	}

	Autres.StableSort([this](const TPair<int32, int32>& L1, const TPair<int32, int32>& L2)
	{
		return Salles[L1.Key].DistanceTo(Salles[L1.Value]) < Salles[L2.Key].DistanceTo(Salles[L2.Value]);
	});

	const int32 NbBoucles = FMath::RoundToInt(Arbre.Num() * Config->PourcentageBoucles / 100.f);
	for (int32 i = 0; i < NbBoucles && i < Autres.Num(); i++)
	{
		Arbre.Add(Autres[i]);
	}

	for (const TPair<int32, int32>& Lien : Arbre)
	{
		ConnectRooms(Lien.Key, Lien.Value, 0);
	}
}

void ADungeonBuilder::ConnectRooms(int32 A, int32 B, int32 Profondeur)
{
	//assez proche : un simple couloir (Profondeur evite de couper a l'infini)
	if (Salles[A].DistanceTo(Salles[B]) <= Config->LongueurMaxCouloir || Profondeur >= 3)
	{
		Liens.Add(TPair<int32, int32>(A, B));
		return;
	}

	//trop loin : une petite salle aleatoire au milieu, +2 pour les murs
	const int32 Largeur = Aleatoire.RandRange(Config->TailleMinIntermediaire.X, Config->TailleMaxIntermediaire.X) + 2;
	const int32 Hauteur = Aleatoire.RandRange(Config->TailleMinIntermediaire.Y, Config->TailleMaxIntermediaire.Y) + 2;
	const int32 NbOrbes = Aleatoire.FRand() < Config->ChanceOrbeIntermediaire ? 1 : 0;

	FRoom Milieu = CreateRoom(Largeur, Hauteur, NbOrbes);
	const FIntPoint Centre = (Salles[A].GetCenter() + Salles[B].GetCenter()) / 2;
	Milieu.Position = Centre - FIntPoint(Largeur / 2, Hauteur / 2);

	//si elle tombe sur une autre salle, tant pis, on garde le long couloir
	for (const FRoom& Salle : Salles)
	{
		if (Milieu.Overlaps(Salle, 1))
		{
			Liens.Add(TPair<int32, int32>(A, B));
			return;
		}
	}

	//si c'est encore trop loin des deux cotes, ConnectRooms en rajoutera une autre
	const int32 M = Salles.Add(Milieu);
	ConnectRooms(A, M, Profondeur + 1);
	ConnectRooms(M, B, Profondeur + 1);
}

void ADungeonBuilder::BuildGrid()
{
	if (Salles.Num() == 0)
	{
		return;
	}

	//taille de la grille : toutes les salles + une marge pour les murs des couloirs
	FIntPoint Min = Salles[0].Position;
	FIntPoint Max = Salles[0].Position;
	for (const FRoom& Salle : Salles)
	{
		Min.X = FMath::Min(Min.X, Salle.Position.X);
		Min.Y = FMath::Min(Min.Y, Salle.Position.Y);
		Max.X = FMath::Max(Max.X, Salle.Position.X + Salle.Largeur);
		Max.Y = FMath::Max(Max.Y, Salle.Position.Y + Salle.Hauteur);
	}

	const int32 Marge = Config->LargeurCouloir / 2 + 3;
	Grille.Init(Max.X - Min.X + 2 * Marge, Max.Y - Min.Y + 2 * Marge, ETileType::Vide);
	Grille.Position = Min - FIntPoint(Marge, Marge);

	//on recopie la matrice de chaque salle dans la grande grille
	for (const FRoom& Salle : Salles)
	{
		for (int32 Y = 0; Y < Salle.Hauteur; Y++)
		{
			for (int32 X = 0; X < Salle.Largeur; X++)
			{
				//on ne recopie que le sol : les murs sont recalcules a la fin autour de tout le sol
				const ETileType Type = Salle.GetTile(X, Y);
				if (Type != ETileType::Mur)
				{
					const FIntPoint Case = Salle.Position + FIntPoint(X, Y) - Grille.Position;
					Grille.SetTile(Case.X, Case.Y, Type);
				}
			}
		}
	}

	//un couloir pour chaque lien
	for (const TPair<int32, int32>& Lien : Liens)
	{
		CarveCorridor(Lien.Key, Lien.Value);
	}

	//murs : une case vide qui touche du sol (meme en diagonale) devient un mur
	//comme ca il n'y a jamais de trou dans les murs, ni de mur au milieu du sol
	TArray<FIntPoint> NouveauxMurs;
	for (int32 Y = 0; Y < Grille.Hauteur; Y++)
	{
		for (int32 X = 0; X < Grille.Largeur; X++)
		{
			if (Grille.GetTile(X, Y) != ETileType::Vide)
			{
				continue;
			}

			for (int32 DY = -1; DY <= 1; DY++)
			{
				for (int32 DX = -1; DX <= 1; DX++)
				{
					if (Grille.IsInside(X + DX, Y + DY) && Grille.GetTile(X + DX, Y + DY) != ETileType::Vide && Grille.GetTile(X + DX, Y + DY) != ETileType::Mur)
					{
						NouveauxMurs.AddUnique(FIntPoint(X, Y));
					}
				}
			}
		}
	}

	for (const FIntPoint& Case : NouveauxMurs)
	{
		Grille.SetTile(Case.X, Case.Y, ETileType::Mur);
	}
}

void ADungeonBuilder::CarveCorridor(int32 A, int32 B)
{
	//couloir en L du centre de A au centre de B, le sens du coude est tire au hasard
	//si le couloir passe dans une autre salle, ce n'est pas grave : il s'ouvre dedans
	const FIntPoint Depart = Salles[A].GetCenter();
	const FIntPoint Arrivee = Salles[B].GetCenter();
	const FIntPoint Coude = Aleatoire.FRand() < 0.5f ? FIntPoint(Arrivee.X, Depart.Y) : FIntPoint(Depart.X, Arrivee.Y);

	CarveLine(Depart, Coude);
	CarveLine(Coude, Arrivee);
}

void ADungeonBuilder::CarveLine(FIntPoint Debut, FIntPoint Fin)
{
	const FIntPoint Pas(FMath::Sign(Fin.X - Debut.X), FMath::Sign(Fin.Y - Debut.Y));
	FIntPoint Case = Debut;
	CarveCell(Case);
	while (Case != Fin)
	{
		Case += Pas;
		CarveCell(Case);
	}
}

void ADungeonBuilder::CarveCell(FIntPoint Case)
{
	//on met du sol sur un carre de LargeurCouloir cases autour de la case
	const int32 Debut = -(Config->LargeurCouloir / 2);
	const int32 Fin = Debut + Config->LargeurCouloir - 1;

	for (int32 DY = Debut; DY <= Fin; DY++)
	{
		for (int32 DX = Debut; DX <= Fin; DX++)
		{
			const FIntPoint Locale = Case + FIntPoint(DX, DY) - Grille.Position;
			if (Grille.IsInside(Locale.X, Locale.Y) && Grille.GetTile(Locale.X, Locale.Y) == ETileType::Vide)
			{
				Grille.SetTile(Locale.X, Locale.Y, ETileType::Sol);
			}
		}
	}
}

FVector ADungeonBuilder::GridToLocal(FIntPoint Case) const
{
	return FVector(Case.X * TailleCase, Case.Y * TailleCase, 0.f);
}

FTransform ADungeonBuilder::GetTileTransform(UStaticMesh* Mesh, FVector Emplacement, bool bMur, bool bVertical) const
{
	//on adapte n'importe quel mesh a une case : on lit sa taille et on l'etire pour qu'il fasse TailleCase
	//comme ca la taille de l'import ne compte pas (cube du moteur, mesh d'un pack...)
	const FBox Boite = Mesh ? Mesh->GetBoundingBox() : FBox(FVector(-50.f), FVector(50.f));
	const FVector Taille = Boite.GetSize().ComponentMax(FVector(1.f));

	//un mur de pack est long dans un sens : on le tourne pour qu'il suive la direction du mur
	const bool bMeshLongEnY = Taille.Y > Taille.X;
	const FRotator Rotation(0.f, bVertical != bMeshLongEnY ? 90.f : 0.f, 0.f);

	//le mur fait un cube de TailleCase, le sol garde son epaisseur
	const float EchelleX = TailleCase / Taille.X;
	const FVector Echelle(EchelleX, TailleCase / Taille.Y, bMur ? TailleCase / Taille.Z : EchelleX);

	//centre du mesh au centre de la case, le mur pose sur le sol et le sol juste en dessous de 0
	FVector Decalage = -Boite.GetCenter() * Echelle;
	Decalage.Z = bMur ? -Boite.Min.Z * Echelle.Z : -Boite.Max.Z * Echelle.Z;

	return FTransform(Rotation, Emplacement + Rotation.RotateVector(Decalage), Echelle);
}

bool ADungeonBuilder::IsVerticalWall(const FRoom& Matrice, int32 X, int32 Y) const
{
	//vertical = le mur continue en haut ou en bas, mais pas a gauche ni a droite
	auto EstMur = [&Matrice](int32 PX, int32 PY) { return Matrice.IsInside(PX, PY) && Matrice.GetTile(PX, PY) == ETileType::Mur; };
	const bool bHorizontal = EstMur(X - 1, Y) || EstMur(X + 1, Y);
	const bool bVertical = EstMur(X, Y - 1) || EstMur(X, Y + 1);
	return bVertical && !bHorizontal;
}

void ADungeonBuilder::BuildVisuals()
{
	InstancesSol->SetStaticMesh(MeshSol);
	InstancesMurs->SetStaticMesh(MeshMur);
	InstancesSol->ClearInstances();
	InstancesMurs->ClearInstances();

	//on remplit des tableaux puis on ajoute tout d'un coup, c'est plus rapide qu'une instance a la fois
	TArray<FTransform> Sols;
	TArray<FTransform> Murs;

	for (int32 Y = 0; Y < Grille.Hauteur; Y++)
	{
		for (int32 X = 0; X < Grille.Largeur; X++)
		{
			const FVector Emplacement = GridToLocal(Grille.Position + FIntPoint(X, Y));
			const ETileType Type = Grille.GetTile(X, Y);

			if (Type == ETileType::Mur)
			{
				Murs.Add(GetTileTransform(MeshMur, Emplacement, true, IsVerticalWall(Grille, X, Y)));
			}
			else if (Type != ETileType::Vide)
			{
				//sol et orbe ont tous les deux du sol dessous
				Sols.Add(GetTileTransform(MeshSol, Emplacement, false, false));
			}
		}
	}

	InstancesSol->AddInstances(Sols, false);
	InstancesMurs->AddInstances(Murs, false);
}

void ADungeonBuilder::SpawnObjects()
{
	InstancesOrbes->SetStaticMesh(MeshOrbe);
	InstancesOrbes->ClearInstances();

	const float Echelle = TailleCase / 100.f;
	TArray<FTransform> Orbes;

	for (int32 Y = 0; Y < Grille.Hauteur; Y++)
	{
		for (int32 X = 0; X < Grille.Largeur; X++)
		{
			if (Grille.GetTile(X, Y) == ETileType::Orbe)
			{
				const FVector Emplacement = GridToLocal(Grille.Position + FIntPoint(X, Y));
				Orbes.Add(FTransform(FRotator::ZeroRotator, Emplacement + FVector(0.f, 0.f, TailleCase / 4.f), FVector(Echelle / 2.f)));
			}
		}
	}

	InstancesOrbes->AddInstances(Orbes, false);

	if (Salles.Num() == 0)
	{
		return;
	}

	//on place les marqueurs au centre de leur salle (la hauteur reglee dans le BP est gardee)
	MarqueurDepart->SetRelativeLocation(GridToLocal(Salles[SalleDepart].GetCenter()) + FVector(0.f, 0.f, MarqueurDepart->GetRelativeLocation().Z));
	MarqueurGardien->SetRelativeLocation(GridToLocal(Salles[SalleGardien].GetCenter()) + FVector(0.f, 0.f, MarqueurGardien->GetRelativeLocation().Z));
	MarqueurDepart->SetVisibility(true);
	MarqueurGardien->SetVisibility(true);

	//plus tard : props et monstres
}

void ADungeonBuilder::ChooseSpecialRooms()
{
	//depart : la premiere salle
	//gardien : la salle la plus loin du depart en nombre de couloirs (parcours en largeur sur les liens)
	SalleDepart = 0;
	SalleGardien = 0;
	if (Salles.Num() == 0)
	{
		return;
	}

	TArray<int32> Distances;
	Distances.Init(-1, Salles.Num());
	Distances[SalleDepart] = 0;
	TArray<int32> File = { SalleDepart };

	for (int32 i = 0; i < File.Num(); i++)
	{
		const int32 Salle = File[i];
		for (const TPair<int32, int32>& Lien : Liens)
		{
			//le lien marche dans les deux sens
			int32 Voisine = -1;
			if (Lien.Key == Salle)
			{
				Voisine = Lien.Value;
			}
			else if (Lien.Value == Salle)
			{
				Voisine = Lien.Key;
			}

			if (Voisine != -1 && Distances[Voisine] == -1)
			{
				Distances[Voisine] = Distances[Salle] + 1;
				File.Add(Voisine);
			}
		}
	}

	//on ne prend pas les petites salles intermediaires (ajoutees apres les NombreSalles premieres)
	SalleGardien = SalleDepart;
	for (int32 i = 0; i < FMath::Min(Config->NombreSalles, Salles.Num()); i++)
	{
		if (Distances[i] > Distances[SalleGardien])
		{
			SalleGardien = i;
		}
	}

	//pas d'orbe dans la salle de depart
	for (ETileType& Case : Salles[SalleDepart].Cases)
	{
		if (Case == ETileType::Orbe)
		{
			Case = ETileType::Sol;
		}
	}
}

FVector ADungeonBuilder::GetRoomCenter(int32 Index) const
{
	if (!Salles.IsValidIndex(Index))
	{
		return GetActorLocation();
	}
	return GetActorTransform().TransformPosition(GridToLocal(Salles[Index].GetCenter()));
}
