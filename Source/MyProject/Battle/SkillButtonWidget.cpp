#include "Battle/SkillButtonWidget.h"
#include "Battle/BattleManager.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

void USkillButtonWidget::Setup(ABattleManager* InManager, int32 InSkillIndex)
{
    Manager = InManager;
    SkillIndex = InSkillIndex;
}

void USkillButtonWidget::SetLabel(const FString& InLabel)
{
    Label = InLabel;
    if (Text)
    {
        Text->SetText(FText::FromString(Label));
    }
}

TSharedRef<SWidget> USkillButtonWidget::RebuildWidget()
{
    // A button with a text on it, made here because there is no Blueprint.
    if (WidgetTree && !Button)
    {
        Button = WidgetTree->ConstructWidget<UButton>();
        Text = WidgetTree->ConstructWidget<UTextBlock>();
        Text->SetText(FText::FromString(Label));
        Text->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
        Button->AddChild(Text);
        Button->OnClicked.AddDynamic(this, &USkillButtonWidget::HandleClicked);
        WidgetTree->RootWidget = Button;
    }
    return Super::RebuildWidget();
}

void USkillButtonWidget::HandleClicked()
{
    if (Manager.IsValid())
    {
        Manager->StartSkill(SkillIndex);
    }
}
