#include "EldenRing_Mod/Component/EldenLocomotionComponent.h"
#include "EldenRing_Mod/Component/EldenStatComponent.h"
#include "EldenRing_Mod/Character/EldenCharacter.h"
#include "EldenRing_Mod/Component/EldenCombatComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimInstance.h"

UEldenLocomotionComponent::UEldenLocomotionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

}


void UEldenLocomotionComponent::BeginPlay()
{
	Super::BeginPlay();
	OwnerCharacter = Cast<AEldenCharacter>(GetOwner());
	if (!OwnerCharacter) return;
	CachedStatComp = OwnerCharacter->StatComponent;
	CMC = OwnerCharacter->GetCharacterMovement();
	UpdateMovementState();
}


void UEldenLocomotionComponent::Dodge()
{
	if (!OwnerCharacter) return;

	if (CachedStatComp->GetCurrentStamina() < DodgeStaminaCost) return;

	const bool bCanRoll = OwnerCharacter->GetState() == ECharacterState::Idle || OwnerCharacter->GetState() == ECharacterState::Attacking
		|| OwnerCharacter->GetState() == ECharacterState::Blocking;

	if (!bCanRoll) return;

	// 공격 중이면 예약만 하고 끝
	if (OwnerCharacter->GetState() == ECharacterState::Attacking)
	{
		OwnerCharacter->CombatComponent->QueueDodge();
		return;
	}

	// 몽타주 준비
	UAnimInstance* AnimInstance = OwnerCharacter->GetMesh()->GetAnimInstance();
	if (!AnimInstance || !RollMontage) return;

	if (OwnerCharacter->GetState() == ECharacterState::Blocking)
	{
		OwnerCharacter->CombatComponent->EndBlock();
	}

	// 스태미너 소모 + SetState(Rolling) + 회전3종 해제
	CachedStatComp->ConsumeStamina(DodgeStaminaCost);
	OwnerCharacter->SetState(ECharacterState::Rolling);

	CMC->bOrientRotationToMovement = false;
	CMC->bUseControllerDesiredRotation = false;
	OwnerCharacter->bUseControllerRotationYaw = false;

	AController* Controller = OwnerCharacter->GetController();
	FVector DodgeDir = OwnerCharacter->GetVelocity().GetSafeNormal();

	//만약 제자리에 서서 구르기만 눌렀다면?
	if (DodgeDir.IsNearlyZero() && !LastMoveInput.IsNearlyZero())
	{
		if (Controller != nullptr)
		{
			const FRotator Rotation = Controller->GetControlRotation();
			const FRotator YawRotation(0, Rotation.Yaw, 0);

			const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
			const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
			DodgeDir = (ForwardDirection * LastMoveInput.Y + RightDirection * LastMoveInput.X).GetSafeNormal();
		}
	}
	else if (DodgeDir.IsNearlyZero() && LastMoveInput.IsNearlyZero())
	{
		DodgeDir = OwnerCharacter->GetActorForwardVector();
	}

	// 구를 방향으로 회전값 계산
	FRotator DodgeRotation = DodgeDir.Rotation();
	DodgeRotation.Pitch = 0.0f; // 바닥으로 처박히는 것 방지
	DodgeRotation.Roll = 0.0f;

	// 캐릭터 몸통을 즉시 강제로 돌려버림!
	OwnerCharacter->SetActorRotation(DodgeRotation, ETeleportType::TeleportPhysics);

	// 몽타주 재생
	AnimInstance->Montage_Play(RollMontage);

	// --- 구르기 종료 감지 예약 ---
	FOnMontageEnded RollEndDelegate;
	RollEndDelegate.BindUObject(this, &UEldenLocomotionComponent::OnRollMontageEnded);
	AnimInstance->Montage_SetEndDelegate(RollEndDelegate, RollMontage);


}

void UEldenLocomotionComponent::OnRollMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (!OwnerCharacter) return;
	if (OwnerCharacter->GetState() == ECharacterState::Rolling)
	{
		OwnerCharacter->SetState(ECharacterState::Idle);
	}
	if (OwnerCharacter->GetIsLockedOn())
	{
		CMC->bUseControllerDesiredRotation = true;
		CMC->bOrientRotationToMovement = false;
	}
	else
	{
		// 평소 모드 복구
		CMC->bUseControllerDesiredRotation = false;
		CMC->bOrientRotationToMovement = true;
	}
}

void UEldenLocomotionComponent::UpdateMovementState()
{
	SetComponentTickEnabled(bIsSprinting || bIsLunging);

	if (bIsLunging)
	{
		CMC->MaxWalkSpeed = CurrentLungeSpeed;
	}
	else if (bIsSprinting)
	{
		CMC->MaxWalkSpeed = SprintSpeed;
	}
	else
	{
		CMC->MaxWalkSpeed = WalkSpeed;
	}
}

void UEldenLocomotionComponent::StartSprint()
{
	if (!OwnerCharacter) return;
	if (OwnerCharacter->GetState() == ECharacterState::Drinking) return;

	if (CachedStatComp->GetCurrentStamina() > 0.0f)
	{
		bIsSprinting = true;
	}
	UpdateMovementState();
}

void UEldenLocomotionComponent::StopSprint()
{
	if (!OwnerCharacter || !bIsSprinting) return;

	bIsSprinting = false;
	UpdateMovementState();
}

void UEldenLocomotionComponent::StartAttackLunge(float Speed)
{
	if (!OwnerCharacter) return;
	bIsLunging = true;
	CurrentLungeSpeed = Speed;

	UpdateMovementState();
}

void UEldenLocomotionComponent::StopAttackLunge()
{
	if (!OwnerCharacter) return;

	bIsLunging = false;
	UpdateMovementState();
}

void UEldenLocomotionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!OwnerCharacter) return;

	if (bIsSprinting && OwnerCharacter->GetVelocity().Size() > 0.0f)
	{
		CachedStatComp->ConsumeStamina(SprintStaminaCost * DeltaTime);

		// 달리다가 스태미너 떨어지면 멈춤
		if (CachedStatComp->GetCurrentStamina() <= 0.0f)
		{
			StopSprint();
		}
	}

	if (bIsLunging)
	{
		// 애니메이션 에셋 Root Motion 오류로, 이동은 코드가 매 프레임 밀어준다.
		// AddMovementInput은 "방향 + 세기"만 제출
		// 실제 속도는 CharacterMovementComponent의 MaxWalkSpeed, MaxAcceleration이 결정
		OwnerCharacter->AddMovementInput(OwnerCharacter->GetActorForwardVector(), 1.0f);
	}

}
