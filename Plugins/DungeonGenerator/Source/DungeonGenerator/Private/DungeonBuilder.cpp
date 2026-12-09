#include "DungeonBuilder.h"

#include "DungeonConfig.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ADungeonBuilder::ADungeonBuilder()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	SetRootComponent(Root);

	//un composant par type de case, chaque case = une instance
	FloorInstances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("FloorInstances"));
	WallInstances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("WallInstances"));
	OrbInstances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("OrbInstances"));

	for (UInstancedStaticMeshComponent* Instances : { FloorInstances.Get(), WallInstances.Get(), OrbInstances.Get() })
	{
		Instances->SetupAttachment(Root);
		Instances->SetMobility(EComponentMobility::Static);
	}

	//formes de base du moteur en attendant les vrais assets
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	FloorMesh = Plane.Object;
	WallMesh = Cube.Object;
	OrbMesh = Sphere.Object;
}

void ADungeonBuilder::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (bGenerateInEditor)
	{
		Generate();
	}
}

void ADungeonBuilder::BeginPlay()
{
	Super::BeginPlay();

	//le donjon genere dans l'editeur est deja sauvegarde avec le niveau
	if (Rooms.Num() == 0)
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
	Rooms.Empty();

	if (!Config)
	{
		BuildVisuals();
		DrawDebugRooms();
		return;
	}

	//tout le random part d'ici, donc meme seed = meme donjon
	RandomStream.Initialize(Seed);

	//1. des salles de taille aleatoire, empilees pres du centre
	for (int32 i = 0; i < Config->RoomCount; i++)
	{
		const int32 Width = RandomStream.RandRange(Config->MinRoomSize.X, Config->MaxRoomSize.X);
		const int32 Height = RandomStream.RandRange(Config->MinRoomSize.Y, Config->MaxRoomSize.Y);

		//point au hasard dans un cercle (la racine evite d'avoir toutes les salles au centre)
		const float Angle = RandomStream.FRandRange(0.f, 2.f * PI);
		const float Distance = Config->SpawnRadius * FMath::Sqrt(RandomStream.FRand());
		const FIntPoint Center(FMath::RoundToInt(FMath::Cos(Angle) * Distance), FMath::RoundToInt(FMath::Sin(Angle) * Distance));

		FRoom Room = CreateRoom(Width, Height, Config->OrbsPerRoom);
		Room.Position = Center - FIntPoint(Width / 2, Height / 2);
		Rooms.Add(Room);
	}

	//2. on les ecarte jusqu'a ce qu'elles ne se touchent plus
	SeparateRooms(Config->RoomSpacing);

	//3. on recentre le tout sur l'acteur
	CenterRooms();

	BuildVisuals();
	DrawDebugRooms();
}

FRoom ADungeonBuilder::CreateRoom(int32 Width, int32 Height, int32 NumOrbs)
{
	FRoom Room;
	Room.Init(Width, Height, ETileType::Floor);

	//murs sur le contour
	for (int32 X = 0; X < Width; X++)
	{
		Room.SetTile(X, 0, ETileType::Wall);
		Room.SetTile(X, Height - 1, ETileType::Wall);
	}
	for (int32 Y = 0; Y < Height; Y++)
	{
		Room.SetTile(0, Y, ETileType::Wall);
		Room.SetTile(Width - 1, Y, ETileType::Wall);
	}

	//on liste les cases de sol pour ne jamais mettre deux orbes au meme endroit
	TArray<FIntPoint> FreeCells;
	for (int32 Y = 1; Y < Height - 1; Y++)
	{
		for (int32 X = 1; X < Width - 1; X++)
		{
			FreeCells.Add(FIntPoint(X, Y));
		}
	}

	for (int32 i = 0; i < NumOrbs && FreeCells.Num() > 0; i++)
	{
		const int32 Index = RandomStream.RandRange(0, FreeCells.Num() - 1);
		Room.SetTile(FreeCells[Index].X, FreeCells[Index].Y, ETileType::Orb);
		FreeCells.RemoveAt(Index);
	}

	return Room;
}

void ADungeonBuilder::SeparateRooms(int32 Spacing)
{
	//les salles proches du centre bougent en premier, ca garde le donjon compact
	Rooms.StableSort([](const FRoom& A, const FRoom& B)
	{
		return A.GetCenter().SizeSquared() < B.GetCenter().SizeSquared();
	});

	//chaque salle est placee a son tour : tant qu'elle touche une salle deja placee,
	//on la pousse vers l'exterieur sur l'axe ou il faut bouger le moins
	for (int32 i = 0; i < Rooms.Num(); i++)
	{
		FRoom& Room = Rooms[i];

		bool bTouching = true;
		while (bTouching)
		{
			bTouching = false;

			for (int32 j = 0; j < i; j++)
			{
				const FRoom& Other = Rooms[j];
				if (!Room.Overlaps(Other, Spacing))
				{
					continue;
				}

				//toujours vers l'exterieur, sinon deux salles peuvent se renvoyer a l'infini
				const int32 DirX = Room.GetCenter().X >= 0 ? 1 : -1;
				const int32 DirY = Room.GetCenter().Y >= 0 ? 1 : -1;

				const int32 PushX = DirX > 0
					? Other.Position.X + Other.Width + Spacing - Room.Position.X
					: Room.Position.X + Room.Width + Spacing - Other.Position.X;
				const int32 PushY = DirY > 0
					? Other.Position.Y + Other.Height + Spacing - Room.Position.Y
					: Room.Position.Y + Room.Height + Spacing - Other.Position.Y;

				if (PushX <= PushY)
				{
					Room.Position.X += DirX * PushX;
				}
				else
				{
					Room.Position.Y += DirY * PushY;
				}

				bTouching = true;
				break;
			}
		}
	}
}

void ADungeonBuilder::CenterRooms()
{
	if (Rooms.Num() == 0)
	{
		return;
	}

	FIntPoint Min = Rooms[0].Position;
	FIntPoint Max = Rooms[0].Position;
	for (const FRoom& Room : Rooms)
	{
		Min.X = FMath::Min(Min.X, Room.Position.X);
		Min.Y = FMath::Min(Min.Y, Room.Position.Y);
		Max.X = FMath::Max(Max.X, Room.Position.X + Room.Width);
		Max.Y = FMath::Max(Max.Y, Room.Position.Y + Room.Height);
	}

	const FIntPoint Offset = (Min + Max) / 2;
	for (FRoom& Room : Rooms)
	{
		Room.Position -= Offset;
	}
}

FVector ADungeonBuilder::GridToLocal(FIntPoint Cell) const
{
	return FVector(Cell.X * TileSize, Cell.Y * TileSize, 0.f);
}

void ADungeonBuilder::BuildVisuals()
{
	FloorInstances->SetStaticMesh(FloorMesh);
	WallInstances->SetStaticMesh(WallMesh);
	OrbInstances->SetStaticMesh(OrbMesh);

	FloorInstances->ClearInstances();
	WallInstances->ClearInstances();
	OrbInstances->ClearInstances();

	//les formes de base font 100 unites
	const float Scale = TileSize / 100.f;

	for (const FRoom& Room : Rooms)
	{
		for (int32 Y = 0; Y < Room.Height; Y++)
		{
			for (int32 X = 0; X < Room.Width; X++)
			{
				const FVector Location = GridToLocal(Room.Position + FIntPoint(X, Y));
				const ETileType Type = Room.GetTile(X, Y);

				if (Type == ETileType::Wall)
				{
					//le pivot du cube est au centre, on le remonte pour qu'il soit pose sur le sol
					WallInstances->AddInstance(FTransform(FRotator::ZeroRotator, Location + FVector(0.f, 0.f, TileSize / 2.f), FVector(Scale)));
				}
				else
				{
					FloorInstances->AddInstance(FTransform(FRotator::ZeroRotator, Location, FVector(Scale, Scale, 1.f)));
				}

				if (Type == ETileType::Orb)
				{
					OrbInstances->AddInstance(FTransform(FRotator::ZeroRotator, Location + FVector(0.f, 0.f, TileSize / 4.f), FVector(Scale / 2.f)));
				}
			}
		}
	}
}

void ADungeonBuilder::DrawDebugRooms() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FlushPersistentDebugLines(World);
	if (!bDrawDebugRooms)
	{
		return;
	}

	for (int32 i = 0; i < Rooms.Num(); i++)
	{
		const FRoom& Room = Rooms[i];

		//une couleur differente par salle
		const FColor Color = FLinearColor::MakeFromHSV8(uint8((i * 67) % 256), 220, 255).ToFColor(true);

		const FVector Size(Room.Width * TileSize, Room.Height * TileSize, TileSize * 1.5f);
		const FVector Corner = GridToLocal(Room.Position) - FVector(TileSize / 2.f, TileSize / 2.f, 0.f);
		const FVector Center = GetActorTransform().TransformPosition(Corner + Size / 2.f);

		DrawDebugBox(World, Center, Size / 2.f, GetActorQuat(), Color, true, -1.f, 0, 8.f);
	}
}
