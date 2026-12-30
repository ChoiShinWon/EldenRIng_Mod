#pragma once

#include "CoreMinimal.h"
#include "AnimationModifier.h"
#include "AnimModifier_LockRootRotation.generated.h"

UCLASS()
class ELDENRING_MODEDITOR_API UAnimModifier_LockRootRotation : public UAnimationModifier
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere)
	FName RootBoneName = "root";

	UPROPERTY(EditAnywhere)
	TArray<FName> ChildBoneNames = { "pelvis", "ik_foot_root", "ik_hand_root", "interaction", "center_of_mass" };

	virtual void OnApply_Implementation(UAnimSequence* AnimationSequence) override;
};
