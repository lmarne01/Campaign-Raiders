#include "Battle/ButtonIcon.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

namespace
{
    // Twice the 16 pixels the icons are drawn with, so the pixels stay square.
    const FVector2D IconSize(32.0, 32.0);
}

void ButtonIcon::Set(UWidgetTree& Tree, UButton& Button, UTexture2D& Icon, UTextBlock* Badge)
{
    // A button holds one widget, so the icon and the badge share an overlay.
    UOverlay* Overlay = Tree.ConstructWidget<UOverlay>();
    UImage* Image = Tree.ConstructWidget<UImage>();
    Image->SetBrushFromTexture(&Icon);
    Image->SetDesiredSizeOverride(IconSize);
    UOverlaySlot* ImageSlot = Overlay->AddChildToOverlay(Image);

    if (Badge)
    {
        // Room beside the icon, so that the badge covers only its corner.
        ImageSlot->SetPadding(FMargin(14.f, 0.f));

        Badge->RemoveFromParent();
        FSlateFontInfo Font = Badge->GetFont();
        Font.Size = 10;
        Font.OutlineSettings = FFontOutlineSettings(2, FLinearColor::Black);
        Badge->SetFont(Font);
        Badge->SetColorAndOpacity(FSlateColor(FLinearColor::White));

        UOverlaySlot* BadgeSlot = Overlay->AddChildToOverlay(Badge);
        BadgeSlot->SetHorizontalAlignment(HAlign_Right);
        BadgeSlot->SetVerticalAlignment(VAlign_Bottom);
    }

    Button.SetContent(Overlay); // replaces what was there
}
