#include "AnimModifier_LockRootRotation.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "Animation/AnimData/IAnimationDataController.h"

// 루트 본의 회전을 첫 프레임의 값으로 고정한다
// 루트 본은 캐릭터 전체가 바라보는 방향을 정하는데, 찌르기 애니메이션은
// 도중에 루트가 옆으로 90도 돌아 캐릭터도 따라서 돈다. 그 회전만 없앤다.
void UAnimModifier_LockRootRotation::OnApply_Implementation(UAnimSequence* AnimationSequence)
{
	// 적용할 애니메이션이 없으면 종료
	if (!AnimationSequence) return;

	// 애니메이션에 저장된 뼈 움직임 데이터 (읽기 전용)
	const IAnimationDataModel* AnimData = AnimationSequence->GetDataModel();
	if (!AnimData) return;

	// 지정한 이름의 뼈가 없으면, 실제 뼈 이름을 전부 로그로 보여주고 종료
	if (!AnimData->IsValidBoneTrackName(RootBoneName))
	{
		TArray<FName> BoneTrackNames;
		AnimData->GetBoneTrackNames(BoneTrackNames);

		for (const FName& Name : BoneTrackNames)
		{
			UE_LOG(LogTemp, Error, TEXT(" - %s"), *Name.ToString());
		}
		return;
	}

	// 루트 본의 프레임별 위치, 회전, 크기를 가져온다
	TArray<FTransform> TransformDatas;
	AnimData->GetBoneTrackTransforms(RootBoneName, TransformDatas);
	if (TransformDatas.IsEmpty()) return;

	// 기준 방향: 첫 프레임에서 바라보던 방향
	const FQuat4f LockedRotation = FQuat4f(TransformDatas[0].GetRotation());

	// 새로 저장할 값을 담는 목록 (애니메이션 저장 형식이 float이라 3f, 4f를 쓴다)
	TArray<FVector3f> NewPosKeys;
	NewPosKeys.Reserve(TransformDatas.Num());
	TArray<FQuat4f> NewRotKeys;
	NewRotKeys.Reserve(TransformDatas.Num());
	TArray<FVector3f> NewScaleKeys;
	NewScaleKeys.Reserve(TransformDatas.Num());

	// 회전만 기준 방향으로 바꾸고, 위치와 크기는 원본 그대로 둔다.
	// 위치까지 지우면 찌를 때 앞으로 나가는 움직임이 사라진다.
	for (const FTransform& Transform : TransformDatas)
	{
		NewPosKeys.Add(FVector3f(Transform.GetLocation()));
		NewRotKeys.Add(LockedRotation);
		NewScaleKeys.Add(FVector3f(Transform.GetScale3D()));
	}

	// 읽기 전용 데이터는 직접 못 고치므로 Controller를 통해 덮어쓴다.
	// OpenBracket ~ CloseBracket 사이의 수정은 한 묶음으로 처리된다.
	IAnimationDataController& Controller = AnimationSequence->GetController();
	Controller.OpenBracket(FText::FromString(TEXT("Lock Root Rotation")));
	Controller.SetBoneTrackKeys(RootBoneName, NewPosKeys, NewRotKeys, NewScaleKeys, true);
	const FQuat BaseRotation = TransformDatas[0].GetRotation();

	for (const FName& ChildName : ChildBoneNames)
	{
		if (!AnimData->IsValidBoneTrackName(ChildName)) continue;

		TArray<FTransform> ChildDatas;
		AnimData->GetBoneTrackTransforms(ChildName, ChildDatas);

		if (ChildDatas.Num() != TransformDatas.Num()) continue;

		NewPosKeys.Reset();
		NewRotKeys.Reset();
		NewScaleKeys.Reset();

		for (int32 Index = 0; Index < ChildDatas.Num(); Index++)
		{
			const FTransform InComponent = ChildDatas[Index] * TransformDatas[Index];

			FTransform NewRoot = TransformDatas[Index];
			NewRoot.SetRotation(BaseRotation);

			const FTransform NewLocal = InComponent.GetRelativeTransform(NewRoot);

			NewPosKeys.Add(FVector3f(NewLocal.GetLocation()));
			NewRotKeys.Add(FQuat4f(NewLocal.GetRotation()));
			NewScaleKeys.Add(FVector3f(NewLocal.GetScale3D()));
		}
		Controller.SetBoneTrackKeys(ChildName, NewPosKeys, NewRotKeys, NewScaleKeys, true);
	}
	Controller.CloseBracket();

}
