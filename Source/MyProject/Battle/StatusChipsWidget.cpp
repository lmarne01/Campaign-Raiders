#include "Battle/StatusChipsWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"

void UStatusChipsWidget::SetBuffs(const TArray<FUnitBuff>& Buffs, int32 PoisonDamage, int32 PoisonTurns)
{
    Labels.Reset();
    Colours.Reset();
    for (const FUnitBuff& Buff : Buffs)
    {
        // Green for a buff, red for a debuff.
        Labels.Add(GetChipLabel(Buff));
        Colours.Add(Buff.Amount >= 0 ? FLinearColor(0.05f, 0.45f, 0.10f) : FLinearColor(0.60f, 0.08f, 0.05f));
    }
    if (PoisonTurns > 0)
    {
        // Purple, e.g. "POISON -2 (4)": the health lost per turn, and turns left.
        Labels.Add(FString::Printf(TEXT("POISON -%d (%d)"), PoisonDamage, PoisonTurns));
        Colours.Add(FLinearColor(0.28f, 0.05f, 0.45f));
    }
    RebuildChips();
}

FString UStatusChipsWidget::GetChipLabel(const FUnitBuff& Buff)
{
    return FString::Printf(TEXT("%s %+d (%d)"), GetStatLabel(Buff.Stat), Buff.Amount, Buff.TurnsLeft);
}

TSharedRef<SWidget> UStatusChipsWidget::RebuildWidget()
{
    // There is no Blueprint for this widget, so its parts are made here.
    if (WidgetTree && !Row)
    {
        Row = WidgetTree->ConstructWidget<UHorizontalBox>();
        WidgetTree->RootWidget = Row;
        RebuildChips();
    }
    return Super::RebuildWidget();
}

void UStatusChipsWidget::RebuildChips()
{
    if (!Row || !WidgetTree)
    {
        return; // built later, in RebuildWidget
    }

    Row->ClearChildren();
    for (int32 Index = 0; Index < Labels.Num(); ++Index)
    {
        // A coloured box with the text.
        UBorder* Chip = WidgetTree->ConstructWidget<UBorder>();
        Chip->SetBrushColor(Colours[Index]);
        Chip->SetPadding(FMargin(4.f, 1.f));

        UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
        Text->SetText(FText::FromString(Labels[Index]));
        FSlateFontInfo Font = Text->GetFont();
        Font.Size = 9;
        Text->SetFont(Font);
        Text->SetColorAndOpacity(FSlateColor(FLinearColor::White));
        Chip->SetContent(Text);

        if (UHorizontalBoxSlot* ChipSlot = Row->AddChildToHorizontalBox(Chip))
        {
            ChipSlot->SetPadding(FMargin(1.f, 0.f));
        }
    }
}
