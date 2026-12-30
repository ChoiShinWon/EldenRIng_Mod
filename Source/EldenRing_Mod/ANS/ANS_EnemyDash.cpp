#include "EldenRing_Mod/ANS/ANS_EnemyDash.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "EldenRing_Mod/Component/EnemyCombatComponent.h"

void UANS_EnemyDash::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	if (!MeshComp || !MeshComp->GetOwner()) return;

	UEnemyCombatComponent* CombatComp = MeshComp->GetOwner()->FindComponentByClass<UEnemyCombatComponent>();
	if (!CombatComp) return;
	CombatComp->BeginDash(TotalDuration, ForwardDistance);
}

void UANS_EnemyDash::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	if (!MeshComp || !MeshComp->GetOwner()) return;

	UEnemyCombatComponent* CombatComp = MeshComp->GetOwner()->FindComponentByClass<UEnemyCombatComponent>();
	if (!CombatComp) return;
	CombatComp->EndDash();
}
