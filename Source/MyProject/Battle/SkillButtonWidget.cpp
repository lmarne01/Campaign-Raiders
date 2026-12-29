#include "Battle/SkillButtonWidget.h"
#include "Battle/BattleManager.h"
#include "Battle/ButtonIcon.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Tooltips/TooltipWidget.h"

void USkillButtonWidget::Setup(ABattleManager* InManager, int32 InSkillIndex, UTexture2D* InIcon)
{
    Icon = InIcon;
    Manager = InManager;
    SkillIndex = InSkillIndex;
}

void USkillButtonWidget::SetLabel(const FString& InLabel, const FString& InBadge)
{
    Label = InLabel;
    Badge = InBadge;
    UpdateText();
}

void USkillButtonWidget::SetTooltip(const FTooltipText& InTooltip)
{
    // The menu is updated often, but the tooltip rarely changes.
    if (!(Tooltip == InTooltip))
    {
        Tooltip = InTooltip;
        UTooltipWidget::SetOn(*this, Tooltip);
    }
}

void USkillButtonWidget::UpdateText()
{
    if (Text)
    {
        Text->SetText(FText::FromString(Icon ? Badge : Label));
    }
}

TSharedRef<SWidget> USkillButtonWidget::RebuildWidget()
{
    // A button with an icon or a text on it, made here because there is no Blueprint.
    if (WidgetTree && !Button)
    {
        Button = WidgetTree->ConstructWidget<UButton>();
        Text = WidgetTree->ConstructWidget<UTextBlock>();
        if (Icon)
        {
            ButtonIcon::Set(*WidgetTree, *Button, *Icon, Text);
        }
        else
        {
            Text->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
            Button->AddChild(Text);
        }
        UpdateText();
        Button->OnClicked.AddDynamic(this, &USkillButtonWidget::HandleClicked);
        WidgetTree->RootWidget = Button;
    }
    return Super::RebuildWidget();
}

void USkillButtonWidget::HandleClicked()
{
    if (Manager.IsValid() && SkillIndex == PotionIndex)
    {
        Manager->DrinkPotion();
    }
    else if (Manager.IsValid() && SkillIndex == CleanseIndex)
    {
        Manager->DrinkCleanseFlask();
    }
    else if (Manager.IsValid())
    {
        Manager->StartSkill(SkillIndex);
    }
}
