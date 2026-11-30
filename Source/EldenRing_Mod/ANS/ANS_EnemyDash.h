#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "ANS_EnemyDash.generated.h"

UCLASS()
class ELDENRING_MOD_API UANS_EnemyDash : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		float TotalDuration, const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

protected:
	// 0이면 타깃 돌진, 0보다 크면 바라보는 방향으로 이 거리만큼 노티 길이 동안 전진
	UPROPERTY(EditAnywhere, Category = "Dash", meta = (ClampMin = "0"))
	float ForwardDistance = 0.f;
};
