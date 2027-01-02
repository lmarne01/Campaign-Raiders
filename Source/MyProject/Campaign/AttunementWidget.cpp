#include "Campaign/AttunementWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WrapBox.h"
#include "Engine/Texture2D.h"
#include "Items/Attunement.h"
#include "Items/Weapon.h"
#include "Tooltips/TooltipWidget.h"

namespace
{
    constexpr float AttuneWidth = 1526.f; // fits 5 attunements: 3 slots and 2 extra
    constexpr float AttuneBagHeight = 190.f;
    const FVector2D AttuneSlotSize(200.0, 52.0);
    const FVector2D AttuneNameSize(240.0, 52.0);

    const FLinearColor AttuneText(0.85f, 0.78f, 0.62f);
    const FLinearColor AttuneFaint(0.3f, 0.27f, 0.22f);
    const FLinearColor AttuneGold(0.9f, 0.55f, 0.1f);

    const TCHAR* const AttuneHelp = TEXT("Choose a character, then click something in the bag. A weapon is swapped. Click an attunement to take it off.");

    UTextBlock* MakeAttuneText(UWidgetTree& Tree, const FString& Text, int32 Size, const FLinearColor& Colour)
    {
        UTextBlock* Block = Tree.ConstructWidget<UTextBlock>();
        FSlateFontInfo Font = Block->GetFont();
        Font.Size = Size;
        Block->SetFont(Font);
        Block->SetColorAndOpacity(FSlateColor(Colour));
        Block->SetText(FText::FromString(Text));
        return Block;
    }

    FSlateBrush MakeAttuneBrush(const FLinearColor& Colour, const FLinearColor& Outline)
    {
        FSlateBrush Brush;
        Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
        Brush.TintColor = Colour;
        Brush.OutlineSettings = FSlateBrushOutlineSettings(FVector4(4.0, 4.0, 4.0, 4.0), Outline, 2.f);
        return Brush;
    }

    void SetAttuneStyle(UButton& Button, const FLinearColor& Outline)
    {
        FButtonStyle Style;
        Style.SetNormal(MakeAttuneBrush(FLinearColor(0.05f, 0.035f, 0.03f), Outline));
        Style.SetHovered(MakeAttuneBrush(FLinearColor(0.13f, 0.08f, 0.05f), Outline));
        Style.SetPressed(MakeAttuneBrush(FLinearColor(0.02f, 0.015f, 0.012f), Outline));
        Style.SetNormalPadding(FMargin(8.f, 4.f));
        Style.SetPressedPadding(FMargin(8.f, 4.f));
        Button.SetStyle(Style);
    }

    // Gives a widget a fixed size, so that the slots line up.
    USizeBox* MakeAttuneBox(UWidgetTree& Tree, UWidget* Content, const FVector2D& Size)
    {
        USizeBox* Box = Tree.ConstructWidget<USizeBox>();
        Box->SetWidthOverride(Size.X);
        Box->SetHeightOverride(Size.Y);
        Box->AddChild(Content);
        return Box;
    }
}

void UAttunementButton::Setup(UAttunementWidget* InScreen, int32 InEntry, int32 InIndex)
{
    Screen = InScreen;
    Entry = InEntry;
    Index = InIndex;
    OnClicked.AddDynamic(this, &UAttunementButton::HandleClicked);
}

void UAttunementButton::HandleClicked()
{
    if (!Screen.IsValid())
    {
        return;
    }
    if (Entry != INDEX_NONE && Index != INDEX_NONE)
    {
        Screen->ChooseSlot(Entry, Index);
    }
    else if (Entry != INDEX_NONE)
    {
        Screen->ChooseCharacter(Entry);
    }
    else if (Index != INDEX_NONE)
    {
        Screen->ChooseFromBag(Index);
    }
    else
    {
        Screen->Close();
    }
}

void UAttunementWidget::Show(const TArray<FAttunementCharacter>& InParty, const TArray<TObjectPtr<UAttunement>>& InBag,
                             const TArray<TObjectPtr<UWeapon>>& InWeapons)
{
    Party = InParty;
    Bag = InBag;
    Weapons = InWeapons;
    if (!FindCharacter(Chosen))
    {
        Chosen = Party.IsEmpty() ? INDEX_NONE : Party[0].Entry;
    }
    Refresh();
}

const FAttunementCharacter* UAttunementWidget::FindCharacter(int32 Entry) const
{
    return Party.FindByPredicate([Entry](const FAttunementCharacter& Other) { return Other.Entry == Entry; });
}

void UAttunementWidget::ChooseCharacter(int32 Entry)
{
    if (FindCharacter(Entry))
    {
        Chosen = Entry;
        Refresh(); // the bag shows what this character can wear
    }
}

void UAttunementWidget::ChooseSlot(int32 Entry, int32 SlotIndex)
{
    const FAttunementCharacter* Character = FindCharacter(Entry);
    if (!Character)
    {
        return;
    }
    // An empty slot only chooses its character, and so does the weapon: it can
    // be swapped, but not taken off.
    const bool bWorn = Character->Worn.IsValidIndex(SlotIndex);
    ChooseCharacter(Entry);
    if (bWorn)
    {
        OnTakeOff.ExecuteIfBound(Entry, SlotIndex);
    }
}

const UEquipment* UAttunementWidget::GetInBag(int32 Index) const
{
    if (Bag.IsValidIndex(Index))
    {
        return Bag[Index];
    }
    const int32 WeaponIndex = Index - Bag.Num();
    return Weapons.IsValidIndex(WeaponIndex) ? Weapons[WeaponIndex].Get() : nullptr;
}

FString UAttunementWidget::GetBagProblem(const FAttunementCharacter& Character, int32 Index) const
{
    const UEquipment* Equipment = GetInBag(Index);
    const UAttunement* Attunement = Cast<UAttunement>(Equipment);
    return Attunement ? Attunement->GetProblem(Character.UnitClass, Character.Worn)
        : Equipment ? Equipment->GetClassProblem(Character.UnitClass) : FString();
}

void UAttunementWidget::ChooseFromBag(int32 Index)
{
    const FAttunementCharacter* Character = FindCharacter(Chosen);
    if (!Character || !GetInBag(Index) || !GetBagProblem(*Character, Index).IsEmpty())
    {
        return;
    }
    if (Bag.IsValidIndex(Index))
    {
        OnPutOn.ExecuteIfBound(Chosen, Index);
    }
    else
    {
        OnSwapWeapon.ExecuteIfBound(Chosen, Index - Bag.Num());
    }
}

void UAttunementWidget::Close()
{
    RemoveFromParent();
}

FTooltipText UAttunementWidget::GetItemTooltip(int32 Entry, int32 Index) const
{
    const FAttunementCharacter* Character = FindCharacter(Entry == INDEX_NONE ? Chosen : Entry);
    if (Entry != INDEX_NONE && Index == WeaponSlot)
    {
        return Character && Character->Weapon ? Character->Weapon->GetTooltip() : FTooltipText();
    }
    if (Entry != INDEX_NONE)
    {
        return Character && Character->Worn.IsValidIndex(Index) && Character->Worn[Index]
            ? Character->Worn[Index]->GetTooltip() : FTooltipText();
    }
    const UEquipment* Equipment = GetInBag(Index);
    if (!Equipment)
    {
        return FTooltipText();
    }

    // In the bag, it also says why the chosen character cannot use it.
    FTooltipText Result = Equipment->GetTooltip();
    const FString Problem = Character ? GetBagProblem(*Character, Index) : FString();
    if (!Problem.IsEmpty())
    {
        Result.Text += TEXT("\n\n") + Problem;
    }
    return Result;
}

TSharedRef<SWidget> UAttunementWidget::RebuildWidget()
{
    if (WidgetTree && !WidgetTree->RootWidget)
    {
        BuildTree();
        Refresh();
    }
    return Super::RebuildWidget();
}

void UAttunementWidget::BuildTree()
{
    UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
    WidgetTree->RootWidget = Root;

    // Darkens the map and catches the clicks, so that no place can be chosen.
    UBorder* Shade = WidgetTree->ConstructWidget<UBorder>();
    Shade->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
    UCanvasPanelSlot* ShadeSlot = Root->AddChildToCanvas(Shade);
    ShadeSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
    ShadeSlot->SetOffsets(FMargin(0.f));

    UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
    Panel->SetBrush(MakeAttuneBrush(FLinearColor(0.012f, 0.009f, 0.014f, 0.97f), AttuneText * 0.5f));
    Panel->SetPadding(FMargin(32.f, 20.f));
    UCanvasPanelSlot* PanelSlot = Root->AddChildToCanvas(Panel);
    PanelSlot->SetAnchors(FAnchors(0.5f, 0.5f));
    PanelSlot->SetAlignment(FVector2D(0.5, 0.5));
    PanelSlot->SetPosition(FVector2D::ZeroVector);
    PanelSlot->SetAutoSize(true);

    USizeBox* Frame = WidgetTree->ConstructWidget<USizeBox>();
    Frame->SetWidthOverride(AttuneWidth);
    Panel->SetContent(Frame);
    UVerticalBox* Lines = WidgetTree->ConstructWidget<UVerticalBox>();
    Frame->AddChild(Lines);
    auto Add = [Lines](UWidget* Line, float Space)
    {
        Lines->AddChildToVerticalBox(Line)->SetPadding(FMargin(0.f, 0.f, 0.f, Space));
    };

    // The title, with the Close button at the other end.
    UHorizontalBox* Top = WidgetTree->ConstructWidget<UHorizontalBox>();
    UHorizontalBoxSlot* TitleSlot = Top->AddChildToHorizontalBox(
        MakeAttuneText(*WidgetTree, TEXT("Equipment"), 28, AttuneText));
    TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    TitleSlot->SetVerticalAlignment(VAlign_Center);
    UAttunementButton* CloseButton = WidgetTree->ConstructWidget<UAttunementButton>();
    CloseButton->Setup(this, INDEX_NONE, INDEX_NONE);
    SetAttuneStyle(*CloseButton, AttuneText * 0.5f);
    CloseButton->AddChild(MakeAttuneText(*WidgetTree, TEXT("Close"), 16, AttuneText));
    Top->AddChildToHorizontalBox(CloseButton)->SetVerticalAlignment(VAlign_Center);
    Add(Top, 16.f);

    PartyBox = WidgetTree->ConstructWidget<UVerticalBox>();
    Add(PartyBox, 12.f);

    // The bag has no limit, so it scrolls.
    Add(MakeAttuneText(*WidgetTree, TEXT("Bag"), 20, AttuneText), 6.f);
    BagBox = WidgetTree->ConstructWidget<UWrapBox>();
    BagBox->SetInnerSlotPadding(FVector2D(8.0, 8.0));
    UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
    Scroll->AddChild(BagBox);
    Add(MakeAttuneBox(*WidgetTree, Scroll, FVector2D(AttuneWidth, AttuneBagHeight)), 12.f);

    Add(MakeAttuneText(*WidgetTree, AttuneHelp, 14, AttuneText), 0.f);
}

UAttunementButton* UAttunementWidget::MakeItem(const UEquipment* Equipment, int32 Entry, int32 Index, bool bFaded)
{
    UAttunementButton* Button = WidgetTree->ConstructWidget<UAttunementButton>();
    Button->Setup(this, Entry, Index);
    SetAttuneStyle(*Button, Equipment && !bFaded ? AttuneText * 0.5f : AttuneFaint * 0.5f);
    if (Equipment)
    {
        UTooltipWidget::SetOn(*Button, GetItemTooltip(Entry, Index));
    }

    UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
    if (Equipment && Equipment->Icon)
    {
        FSlateBrush Brush;
        Brush.SetResourceObject(Equipment->Icon);
        Brush.ImageSize = FVector2D(32.0, 32.0);
        UImage* Image = WidgetTree->ConstructWidget<UImage>();
        Image->SetBrush(Brush);
        Image->SetRenderOpacity(bFaded ? 0.4f : 1.f);
        UHorizontalBoxSlot* ImageSlot = Row->AddChildToHorizontalBox(Image);
        ImageSlot->SetVerticalAlignment(VAlign_Center);
        ImageSlot->SetPadding(FMargin(0.f, 0.f, 6.f, 0.f));
    }
    UTextBlock* Name = MakeAttuneText(*WidgetTree, Equipment ? Equipment->GetLabel()
                                          : Index == WeaponSlot ? TEXT("Unarmed") : TEXT("Empty"), 14,
                                      Equipment && !bFaded ? AttuneText : AttuneFaint);
    // A name that is too long ends in "...". The whole name is in the tooltip.
    Name->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    Name->SetClipping(EWidgetClipping::ClipToBounds);
    UHorizontalBoxSlot* NameSlot = Row->AddChildToHorizontalBox(Name);
    NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    NameSlot->SetVerticalAlignment(VAlign_Center);
    Cast<UButtonSlot>(Button->AddChild(Row))->SetHorizontalAlignment(HAlign_Fill);
    return Button;
}

void UAttunementWidget::Refresh()
{
    if (!PartyBox || !BagBox)
    {
        return; // built later, in BuildTree
    }

    PartyBox->ClearChildren();
    for (const FAttunementCharacter& Character : Party)
    {
        // The chosen character has a gold name.
        const bool bChosen = Character.Entry == Chosen;
        UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
        UAttunementButton* Name = WidgetTree->ConstructWidget<UAttunementButton>();
        Name->Setup(this, Character.Entry, INDEX_NONE);
        SetAttuneStyle(*Name, bChosen ? AttuneGold : AttuneFaint * 0.5f);
        Name->AddChild(MakeAttuneText(*WidgetTree, Character.Text, 16, bChosen ? AttuneGold : AttuneText));
        Row->AddChildToHorizontalBox(MakeAttuneBox(*WidgetTree, Name, AttuneNameSize))->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
        Row->AddChildToHorizontalBox(MakeAttuneBox(*WidgetTree,
            MakeItem(Character.Weapon, Character.Entry, WeaponSlot, /*bFaded*/ false), AttuneSlotSize))->SetPadding(FMargin(0.f, 0.f, 14.f, 0.f));
        const int32 NumSlots = UAttunement::GetNumSlots(Character.Worn);
        for (int32 Index = 0; Index < NumSlots; ++Index)
        {
            const UAttunement* Worn = Character.Worn.IsValidIndex(Index) ? Character.Worn[Index].Get() : nullptr;
            Row->AddChildToHorizontalBox(MakeAttuneBox(*WidgetTree,
                MakeItem(Worn, Character.Entry, Index, /*bFaded*/ false), AttuneSlotSize))->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
        }
        PartyBox->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
    }

    // What the chosen character cannot use is faded.
    BagBox->ClearChildren();
    const FAttunementCharacter* Wearer = FindCharacter(Chosen);
    for (int32 Index = 0; Index < Bag.Num() + Weapons.Num(); ++Index)
    {
        if (const UEquipment* Equipment = GetInBag(Index))
        {
            const bool bFits = Wearer && GetBagProblem(*Wearer, Index).IsEmpty();
            BagBox->AddChildToWrapBox(MakeAttuneBox(*WidgetTree,
                MakeItem(Equipment, INDEX_NONE, Index, !bFits), AttuneSlotSize));
        }
    }
    if (BagBox->GetChildrenCount() == 0)
    {
        BagBox->AddChildToWrapBox(MakeAttuneText(*WidgetTree, TEXT("The bag is empty."), 14, AttuneFaint));
    }
}
