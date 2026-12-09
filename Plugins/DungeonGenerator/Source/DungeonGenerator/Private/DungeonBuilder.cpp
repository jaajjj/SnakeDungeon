#include "DungeonBuilder.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ADungeonBuilder::ADungeonBuilder()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	SetRootComponent(Root);

	FloorInstances = CreateTileComponent(TEXT("FloorInstances"));
	WallInstances = CreateTileComponent(TEXT("WallInstances"));
	DoorInstances = CreateTileComponent(TEXT("DoorInstances"));
	OrbInstances = CreateTileComponent(TEXT("OrbInstances"));

	// Formes de base du moteur, en attendant les vrais assets.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	FloorMesh = PlaneFinder.Object;
	WallMesh = CubeFinder.Object;
	DoorMesh = CubeFinder.Object;
	OrbMesh = SphereFinder.Object;
}

UInstancedStaticMeshComponent* ADungeonBuilder::CreateTileComponent(FName Name)
{
	UInstancedStaticMeshComponent* Component = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
	Component->SetupAttachment(Root);
	Component->SetMobility(EComponentMobility::Static);
	return Component;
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

	// Les instances creees dans l'editeur sont deja sauvegardees avec le niveau :
	// on ne regenere en jeu que si rien n'a ete construit.
	if (CurrentRoom.Tiles.Num() == 0)
	{
		Generate();
	}
}

void ADungeonBuilder::Generate()
{
	RandomStream.Initialize(Seed);
	CurrentRoom = GenerateRoom(RoomWidth, RoomHeight);
	BuildVisuals();
}

FRoom ADungeonBuilder::GenerateRoom(int32 Width, int32 Height)
{
	FRoom Room;
	Room.Init(FMath::Max(3, Width), FMath::Max(3, Height), ETileType::Floor);

	// Murs sur tout le contour.
	for (int32 X = 0; X < Room.Width; ++X)
	{
		Room.SetTile(X, 0, ETileType::Wall);
		Room.SetTile(X, Room.Height - 1, ETileType::Wall);
	}
	for (int32 Y = 0; Y < Room.Height; ++Y)
	{
		Room.SetTile(0, Y, ETileType::Wall);
		Room.SetTile(Room.Width - 1, Y, ETileType::Wall);
	}

	// Orbes sur des cases de sol choisies au hasard (sans doublon).
	TArray<FIntPoint> FreeFloor;
	for (int32 Y = 1; Y < Room.Height - 1; ++Y)
	{
		for (int32 X = 1; X < Room.Width - 1; ++X)
		{
			FreeFloor.Add(FIntPoint(X, Y));
		}
	}

	const int32 OrbsToPlace = FMath::Min(OrbCount, FreeFloor.Num());
	for (int32 i = 0; i < OrbsToPlace; ++i)
	{
		const int32 Pick = RandomStream.RandRange(0, FreeFloor.Num() - 1);
		const FIntPoint Cell = FreeFloor[Pick];
		FreeFloor.RemoveAtSwap(Pick);
		Room.SetTile(Cell.X, Cell.Y, ETileType::Orb);
	}

	return Room;
}

FVector ADungeonBuilder::TileToLocal(int32 X, int32 Y) const
{
	const FIntPoint Cell = CurrentRoom.Position + FIntPoint(X, Y);
	return FVector(Cell.X * TileSize, Cell.Y * TileSize, 0.f);
}

void ADungeonBuilder::BuildVisuals()
{
	FloorInstances->SetStaticMesh(FloorMesh);
	WallInstances->SetStaticMesh(WallMesh);
	DoorInstances->SetStaticMesh(DoorMesh);
	OrbInstances->SetStaticMesh(OrbMesh);

	FloorInstances->ClearInstances();
	WallInstances->ClearInstances();
	DoorInstances->ClearInstances();
	OrbInstances->ClearInstances();

	// Les formes de base font 100 unites : on les met a l'echelle de TileSize.
	const float Scale = TileSize / 100.f;

	TArray<FTransform> Floors, Walls, Doors, Orbs;

	for (int32 Y = 0; Y < CurrentRoom.Height; ++Y)
	{
		for (int32 X = 0; X < CurrentRoom.Width; ++X)
		{
			const ETileType Type = CurrentRoom.GetTile(X, Y);
			const FVector Center = TileToLocal(X, Y);

			switch (Type)
			{
			case ETileType::Floor:
				Floors.Add(FTransform(FRotator::ZeroRotator, Center, FVector(Scale, Scale, 1.f)));
				break;

			case ETileType::Wall:
				// Cube pose sur le sol (pivot au centre du cube).
				Walls.Add(FTransform(FRotator::ZeroRotator, Center + FVector(0.f, 0.f, TileSize * 0.5f), FVector(Scale)));
				break;

			case ETileType::Door:
				Floors.Add(FTransform(FRotator::ZeroRotator, Center, FVector(Scale, Scale, 1.f)));
				Doors.Add(FTransform(FRotator::ZeroRotator, Center + FVector(0.f, 0.f, TileSize * 0.25f), FVector(Scale, Scale * 0.2f, Scale * 0.5f)));
				break;

			case ETileType::Orb:
				// Un orbe repose sur une case de sol.
				Floors.Add(FTransform(FRotator::ZeroRotator, Center, FVector(Scale, Scale, 1.f)));
				Orbs.Add(FTransform(FRotator::ZeroRotator, Center + FVector(0.f, 0.f, TileSize * 0.25f), FVector(Scale * 0.5f)));
				break;

			default:
				break;
			}
		}
	}

	FloorInstances->AddInstances(Floors, false, false);
	WallInstances->AddInstances(Walls, false, false);
	DoorInstances->AddInstances(Doors, false, false);
	OrbInstances->AddInstances(Orbs, false, false);
}
