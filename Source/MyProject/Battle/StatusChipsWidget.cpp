#include "Battle/StatusChipsWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"

void UStatusChipsWidget::SetBuffs(const TArray<FUnitBuff>& InBuffs)
{
    Buffs = InBuffs;
    Labels.Reset();
    for (const FUnitBuff& Buff : Buffs)
    {
        Labels.Add(GetChipLabel(Buff));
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
    for (int32 Index = 0; Index < Buffs.Num(); ++Index)
    {
        // A coloured box with the text: green for a buff, red for a debuff.
        UBorder* Chip = WidgetTree->ConstructWidget<UBorder>();
        Chip->SetBrushColor(Buffs[Index].Amount >= 0 ? FLinearColor(0.05f, 0.45f, 0.10f)
                                                     : FLinearColor(0.60f, 0.08f, 0.05f));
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
