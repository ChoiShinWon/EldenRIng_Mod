

#include "EldenRing_Mod/Actor/EldenGrace.h"
#include "Blueprint/UserWidget.h"
#include "GameFrameWork/PlayerController.h"
#include "GameFrameWork/CharacterMovementComponent.h"
#include "EldenRing_Mod/Component/EldenInventoryComponent.h"
#include "EldenRing_Mod/Component/EldenGraceRestComponent.h"
#include "EldenRing_Mod/Component/EldenInteractionComponent.h"
#include "EldenRing_Mod/Controller/EldenPlayerController.h"
#include "EldenRing_Mod/EldenGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "EldenRing_Mod/Character/EldenCharacter.h"
#include "Camera/CameraComponent.h"


AEldenGrace::AEldenGrace()
{
 	
	PrimaryActorTick.bCanEverTick = false;
	// 컴포넌트 생성 및 계층 구조
	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractSphere"));
	RootComponent = InteractionSphere;

	GraceMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComp"));
	GraceMesh->SetupAttachment(RootComponent);

	InteractionSphere->OnComponentBeginOverlap.AddDynamic(this, &AEldenGrace::OnOverlapBegin);
	InteractionSphere->OnComponentEndOverlap.AddDynamic(this, &AEldenGrace::OnOverlapEnd);

	RespawnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("RespawnPoint"));
	RespawnPoint->SetupAttachment(RootComponent);
	RespawnPoint->SetRelativeLocation(FVector(150.0f, 0.f, 90.f));

	GraceCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("GraceCamera"));
	GraceCamera->SetupAttachment(RootComponent);
}


void AEldenGrace::BeginPlay()
{
	Super::BeginPlay();
	
}



void AEldenGrace::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AEldenCharacter* Player = Cast<AEldenCharacter>(OtherActor);
	if (Player)
	{
		Player->InteractionComponent->SetInteractableTarget(this);
	}
}


void AEldenGrace::OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	AEldenCharacter* Player = Cast<AEldenCharacter>(OtherActor);
	if (Player)
	{
		Player->InteractionComponent->ClearInteractableTarget(this);
	}
}

FTransform AEldenGrace::GetRespawnTransform() const
{
	return RespawnPoint->GetComponentTransform();
}

void AEldenGrace::Interact(AEldenCharacter* Player)
{
	if (!Player) return;

	if (Player->GetState() != ECharacterState::Idle) return;
	Player->GraceRestComponent->EnterRest();

	PendingPlayer = Player;

	if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
	{
		PC->SetViewTargetWithBlend(this, CameraBlendTime);
	}

	GetWorldTimerManager().SetTimer(OpenMenuTimerHandle, this, &AEldenGrace::OnMenuDelayed,
		CameraBlendTime, false);

	if (AEldenGameMode* GM = GetWorld()->GetAuthGameMode<AEldenGameMode>())
	{
		GM->HandleGraceRest(this, Player);
	}

}

FText AEldenGrace::GetInteractionPrompt() const
{
	return FText::FromString(TEXT("은총에서 쉬기"));
}

void AEldenGrace::OnMenuDelayed()
{
	if (PendingPlayer.IsValid())
	{
		if(AEldenPlayerController* PC = PendingPlayer->GetEldenController())
		PC->OpenLevelUpMenu(LevelUpWidgetClass);
	}
}

