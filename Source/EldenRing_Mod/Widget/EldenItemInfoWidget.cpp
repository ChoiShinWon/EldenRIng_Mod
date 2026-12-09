
#include "EldenRing_Mod/Widget/EldenItemInfoWidget.h"
#include "EldenRing_Mod/Item/EldenItemDefinition.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UEldenItemInfoWidget::ShowItem(const UEldenItemDefinition* Def)
{
	if (!Def) return;

	ItemImage->SetBrushFromTexture(Def->Icon);
	ItemName->SetText(Def->DisplayName);
	ItemDescription->SetText(Def->ItemDescription);
	ItemCategoryText->SetText(CategoryDisplayNames.FindRef(Def->Category));

	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UEldenItemInfoWidget::ClearItem()
{
	SetVisibility(ESlateVisibility::Hidden);
}
