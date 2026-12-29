#include "Tooltips/TooltipWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/RichTextBlock.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/DataTable.h"
#include "Styling/CoreStyle.h"
#include "Tooltips/Keywords.h"

namespace
{
    constexpr float TooltipWidth = 300.f;
    constexpr float TooltipSideWidth = 240.f;

    const FLinearColor TooltipColour(0.85f, 0.78f, 0.62f);
    const FLinearColor TooltipFaint(0.42f, 0.38f, 0.31f);
    const FLinearColor TooltipGold(0.9f, 0.55f, 0.1f);
}

UTooltipWidget* UTooltipWidget::SetOn(UWidget& Target, const FTooltipText& Tooltip)
{
    UWorld* World = Target.GetWorld();
    UTooltipWidget* Widget = World ? CreateWidget<UTooltipWidget>(World) : nullptr;
    if (Widget)
    {
        Widget->Setup(Tooltip, Keywords::GetAll());
        Target.SetToolTip(Widget);
    }
    return Widget;
}

void UTooltipWidget::Setup(const FTooltipText& InTooltip, const TArray<FKeyword>& All)
{
    Boxes = { InTooltip };
    Boxes.Append(Keywords::FindFor(InTooltip, All));
    for (FTooltipText& Box : Boxes)
    {
        TArray<const FKeyword*> Found; // already known
        Box.Text = Keywords::Mark(Box.Text, All, Found);
    }
}

void UTooltipWidget::MakeStyles()
{
    // A rich text block takes its styles from a table: the row called Default is
    // for normal text, and the row called Keyword for what is in <Keyword></>.
    Styles = NewObject<UDataTable>(this);
    Styles->RowStruct = FRichTextStyleRow::StaticStruct();
    auto Add = [this](FName Name, const TCHAR* Typeface, const FLinearColor& Colour)
    {
        FRichTextStyleRow Row;
        Row.TextStyle.SetFont(FCoreStyle::GetDefaultFontStyle(Typeface, 12));
        Row.TextStyle.SetColorAndOpacity(FSlateColor(Colour));
        Styles->AddRow(Name, Row);
    };
    Add(TEXT("Default"), TEXT("Regular"), TooltipColour);
    Add(TEXT("Keyword"), TEXT("Bold"), FLinearColor::White);
}

TSharedRef<SWidget> UTooltipWidget::RebuildWidget()
{
    // There is no Blueprint for this widget, so its parts are made here.
    if (WidgetTree && !WidgetTree->RootWidget)
    {
        MakeStyles();
        UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
        WidgetTree->RootWidget = Row;
        UVerticalBox* Side = nullptr;
        for (int32 Index = 0; Index < Boxes.Num(); ++Index)
        {
            UWidget* Box = MakeBox(Boxes[Index], Index == 0 ? TooltipWidth : TooltipSideWidth);
            if (Index == 0)
            {
                Row->AddChildToHorizontalBox(Box)->SetVerticalAlignment(VAlign_Top);
                continue;
            }
            // The keywords are below each other, beside the first box.
            if (!Side)
            {
                Side = WidgetTree->ConstructWidget<UVerticalBox>();
                Row->AddChildToHorizontalBox(Side)->SetPadding(FMargin(6.f, 0.f, 0.f, 0.f));
            }
            Side->AddChildToVerticalBox(Box)->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));
        }
    }
    return Super::RebuildWidget();
}

UWidget* UTooltipWidget::MakeBox(const FTooltipText& Box, float Width)
{
    FSlateBrush Brush;
    Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
    Brush.TintColor = FLinearColor(0.012f, 0.009f, 0.014f, 0.97f);
    Brush.OutlineSettings = FSlateBrushOutlineSettings(FVector4(4.0, 4.0, 4.0, 4.0), TooltipColour * 0.5f, 1.f);
    UBorder* Border = WidgetTree->ConstructWidget<UBorder>();
    Border->SetBrush(Brush);
    Border->SetPadding(FMargin(12.f, 8.f));

    UVerticalBox* Lines = WidgetTree->ConstructWidget<UVerticalBox>();
    Border->SetContent(Lines);
    auto AddLine = [&](const FString& Text, const TCHAR* Typeface, int32 Size, const FLinearColor& Colour)
    {
        if (!Text.IsEmpty())
        {
            UTextBlock* Line = WidgetTree->ConstructWidget<UTextBlock>();
            Line->SetText(FText::FromString(Text));
            Line->SetFont(FCoreStyle::GetDefaultFontStyle(Typeface, Size));
            Line->SetColorAndOpacity(FSlateColor(Colour));
            Line->SetAutoWrapText(true);
            Lines->AddChildToVerticalBox(Line);
        }
    };
    AddLine(Box.Title, TEXT("Bold"), 14, TooltipGold);
    AddLine(Box.Kind, TEXT("Regular"), 10, TooltipFaint);
    if (!Box.Text.IsEmpty())
    {
        URichTextBlock* Text = WidgetTree->ConstructWidget<URichTextBlock>();
        Text->SetTextStyleSet(Styles);
        Text->SetText(FText::FromString(Box.Text));
        Text->SetAutoWrapText(true);
        Lines->AddChildToVerticalBox(Text)->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
    }

    USizeBox* Frame = WidgetTree->ConstructWidget<USizeBox>();
    Frame->SetWidthOverride(Width);
    Frame->AddChild(Border);
    return Frame;
}
