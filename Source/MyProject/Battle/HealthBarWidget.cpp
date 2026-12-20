#include "Battle/HealthBarWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ProgressBar.h"

void UHealthBarWidget::SetHealth(int32 Health, int32 MaxHealth)
{
    Percent = MaxHealth > 0 ? static_cast<float>(Health) / MaxHealth : 0.f;
    if (Bar)
    {
        Bar->SetPercent(Percent);
    }
}

TSharedRef<SWidget> UHealthBarWidget::RebuildWidget()
{
    // There is no Blueprint for this widget, so its only part is made here.
    if (WidgetTree && !Bar)
    {
        Bar = WidgetTree->ConstructWidget<UProgressBar>();
        Bar->SetFillColorAndOpacity(FLinearColor(0.10f, 0.80f, 0.15f)); // green
        Bar->SetPercent(Percent);
        WidgetTree->RootWidget = Bar;
    }
    return Super::RebuildWidget();
}
