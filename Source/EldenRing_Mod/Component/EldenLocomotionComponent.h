
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EldenLocomotionComponent.generated.h"

class AEldenCharacter;
class UAnimMontage;
class UEldenStatComponent;
class UCharacterMovementComponent;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class ELDENRING_MOD_API UEldenLocomotionComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UEldenLocomotionComponent();

	// 입력 노티파이 콤보 컴포넌트가 부르는 진입점들
	void Dodge();
	void StartSprint();
	void StopSprint();
	// 공격 중 전진: 몽타주의 ANS_AttackLunge 구간 동안 캐릭터를 앞으로 보낸다 (루트 모션 대용)
	void StartAttackLunge(float Speed);
	void StopAttackLunge();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Character::Move가 입력마다 기록 -> 제자리 구르기 방향 계산용
	FVector2D LastMoveInput = FVector2D::ZeroVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category ="Locomotion")
	UAnimMontage* RollMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Locomotion")
	float DodgeStaminaCost = 25.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Locomotion")
	float SprintStaminaCost = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Locomotion")
	float WalkSpeed = 500.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Locomotion")
	float SprintSpeed = 800.0f;

protected:
	virtual void BeginPlay() override;


private:
	void OnRollMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	// Tick과 MaxWalkSpeed를 정하는 곳(전진 > 달리기 > 걷기)
	void UpdateMovementState();

	// GC가 지우지 않게 / 이 컴포넌트는 Owner 수명과 같으니 캐시 OK
	UPROPERTY()
	AEldenCharacter* OwnerCharacter = nullptr;

	UPROPERTY()
	UEldenStatComponent* CachedStatComp = nullptr;

	// 캐릭터 이동 컴포넌트
	UPROPERTY()
	UCharacterMovementComponent* CMC = nullptr;

	// 달리는 중/ 키를 떼거나, 스태미너가 바닥나거나, 물약을 마시면 꺼진다.
	bool bIsSprinting = false;

	// 공격 중 전진 구간인지. ANS_AttackLunge 구간 시작에 켜지고 끝에 꺼진다.
	bool bIsLunging = false;

	// 이번 전진 구간의 속도. 노티파이가 넘겨주며 bIsLunging일 때만 쓴다.
	float CurrentLungeSpeed = 0.0f;

};
