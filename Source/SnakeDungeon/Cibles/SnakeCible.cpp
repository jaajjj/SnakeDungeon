#include "Cibles/SnakeCible.h"

#include "Animation/AnimationAsset.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"

ASnakeCible::ASnakeCible()
{
	Racine = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Racine);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Racine);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	MeshAnime = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MeshAnime"));
	MeshAnime->SetupAttachment(Racine);
	MeshAnime->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	//texte tourne vers la camera
	Texte = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Texte"));
	Texte->SetupAttachment(Racine);
	Texte->SetRelativeLocation(FVector(0.f, 0.f, 150.f));
	Texte->SetRelativeRotation(FRotator(70.f, 180.f, 0.f));
	Texte->SetHorizontalAlignment(EHTA_Center);
	Texte->SetVerticalAlignment(EVRTA_TextCenter);
	Texte->SetWorldSize(80.f);
}

void ASnakeCible::BeginPlay()
{
	Super::BeginPlay();

	if (Anim)
	{
		MeshAnime->PlayAnimation(Anim, true);
	}

	//vert = grandir, rouge = retrecir, jaune = statue
	Texte->SetText(LongueurRequise > 0 ? FText::AsNumber(LongueurRequise) : FText::GetEmpty());
	Texte->SetTextRenderColor(bBoss ? FColor::Yellow : (DeltaLongueur >= 0 ? FColor::Green : FColor::Red));
}
