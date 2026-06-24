#include "NBGameResultWidget.h"
#include "Components/TextBlock.h"

void UNBGameResultWidget::ShowResult(const FString& ResultMessage)
{
	if (ResultText)
	{
		ResultText->SetText(FText::FromString(ResultMessage));
	}

	SetVisibility(ESlateVisibility::Visible);

	if (!IsInViewport())
	{
		AddToViewport();
	}

	OnResultShown();
}

void UNBGameResultWidget::HideResult()
{
	RemoveFromParent();
}
