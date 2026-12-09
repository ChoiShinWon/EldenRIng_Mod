#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EldenItemInfoWidget.generated.h"

class UTextBlock;
class UImage;
class UEldenItemDefinition;

UCLASS()
class ELDENRING_MOD_API UEldenItemInfoWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void ShowItem(const UEldenItemDefinition* Def) ;

	UFUNCTION(BlueprintCallable, Category = "Item")
	void ClearItem();

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> ItemImage;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ItemDescription;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ItemName;

};
