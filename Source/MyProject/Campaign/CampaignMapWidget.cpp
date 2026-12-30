#include "Campaign/CampaignMapWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

namespace
{
    constexpr float FrameTime = 1.f / 12.f;

    // Four times the 320 x 180 pixels the map is drawn with.
    const FVector2D MapSize(1280.0, 720.0);

    // The folds. Tools/MakeCampaignMap.py draws the creases in the same places.
    constexpr int32 Columns = 4;
    constexpr int32 Rows = 2;
    const FVector2D PieceSize(MapSize.X / Columns, MapSize.Y / Rows);

    // How far the folds go up and down while the map is folded.
    constexpr float FoldDepth = 60.f;

    // The places: the first one, and how far apart steps and lanes are.
    const FVector2D FirstPlace(130.0, 320.0);
    const FVector2D PlaceDistance(113.0, 165.0);
    const FVector2D PlaceSize(64.0, 64.0);
    const FVector2D LastPlaceSize(96.0, 96.0);

    const FLinearColor MapInk(0.045f, 0.02f, 0.012f);
    const FLinearColor MapRed(0.35f, 0.022f, 0.012f);

    UTextBlock* MakeMapText(UWidgetTree& Tree)
    {
        UTextBlock* Text = Tree.ConstructWidget<UTextBlock>();
        FSlateFontInfo Font = Text->GetFont();
        Font.Size = 20;
        Text->SetFont(Font);
        Text->SetColorAndOpacity(FSlateColor(MapInk));
        return Text;
    }

    // See-through, and darker under the mouse. The outline shows that it is a button.
    FButtonStyle MakeMapButtonStyle(float Outline)
    {
        auto MakeBrush = [Outline](float Opacity)
        {
            FSlateBrush Brush;
            Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
            Brush.TintColor = FLinearColor(MapInk.R, MapInk.G, MapInk.B, Opacity);
            Brush.OutlineSettings = FSlateBrushOutlineSettings(FVector4(6.0, 6.0, 6.0, 6.0),
                Outline > 0.f ? MapInk : FLinearColor::Transparent, Outline);
            return Brush;
        };
        FButtonStyle Style;
        Style.SetNormal(MakeBrush(0.f));
        Style.SetHovered(MakeBrush(0.2f));
        Style.SetPressed(MakeBrush(0.4f));
        Style.SetNormalPadding(FMargin(10.f, 4.f));
        Style.SetPressedPadding(FMargin(10.f, 4.f));
        return Style;
    }

    UImage* MakePotionImage(UWidgetTree& Tree, UTexture2D* Icon)
    {
        FSlateBrush Brush;
        Brush.SetResourceObject(Icon);
        Brush.ImageSize = FVector2D(32.0, 32.0);
        UImage* Image = Tree.ConstructWidget<UImage>();
        Image->SetBrush(Brush);
        return Image;
    }

    // The folded map lies there, opens sideways, then its lower half drops down.
    const FMapFold Unfold[] = {
        { 0.12f, 0.f }, { 0.12f, 0.f }, { 0.12f, 0.f }, { 0.25f, 0.f }, { 0.5f, 0.f }, { 0.75f, 0.f }, { 0.92f, 0.f },
        { 1.f, 0.f }, { 1.f, 0.f }, { 1.f, 0.2f }, { 1.f, 0.55f }, { 1.f, 0.9f }, { 1.f, 1.04f }, { 1.f, 1.f } };

    // Then the places pop up.
    const float ButtonSize[] = { 0.5f, 1.25f, 1.f };
}

int32 UCampaignMapWidget::GetUnfoldLength()
{
    return UE_ARRAY_COUNT(Unfold);
}

FMapFold UCampaignMapWidget::GetFold(int32 InFrame)
{
    return Unfold[FMath::Clamp(InFrame, 0, GetUnfoldLength() - 1)];
}

void UCampaignPlaceButton::Setup(UCampaignMapWidget* InMap, int32 InPlace)
{
    Map = InMap;
    Place = InPlace;
    OnClicked.AddDynamic(this, &UCampaignPlaceButton::HandleClicked);
}

void UCampaignPlaceButton::HandleClicked()
{
    if (Map.IsValid())
    {
        Map->ChoosePlace(Place);
    }
}

void UCampaignCharacterButton::Setup(UCampaignMapWidget* InMap, UTexture2D* PotionIcon, UWidgetTree& Tree)
{
    Map = InMap;
    OnClicked.AddDynamic(this, &UCampaignCharacterButton::HandleClicked);

    // Only text on the map, until the mouse is on it.
    SetStyle(MakeMapButtonStyle(/*Outline*/ 0.f));

    UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>();
    Potion = MakePotionImage(Tree, PotionIcon);
    Row->AddChildToHorizontalBox(Potion)->SetVerticalAlignment(VAlign_Center);
    Text = MakeMapText(Tree);
    Row->AddChildToHorizontalBox(Text)->SetVerticalAlignment(VAlign_Center);
    AddChild(Row);
}

void UCampaignCharacterButton::Show(const FMapCharacter& InCharacter)
{
    Entry = InCharacter.Entry;
    Text->SetText(FText::FromString(InCharacter.Text));
    Potion->SetVisibility(InCharacter.bCanDrink ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    SetToolTipText(NSLOCTEXT("CampaignMap", "GivePotion", "Give a potion"));
    // Not disabled, because that would fade the text.
    SetVisibility(InCharacter.bCanDrink ? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible);
}

void UCampaignCharacterButton::HandleClicked()
{
    if (Map.IsValid())
    {
        Map->ChooseCharacter(Entry);
    }
}

void UCampaignMapWidget::Setup(UTexture2D* InMap, UTexture2D* InBattleIcon, UTexture2D* InRestIcon, UTexture2D* InEventIcon,
                               UTexture2D* InPotionIcon, UTexture2D* InBossIcon)
{
    Map = InMap;
    BattleIcon = InBattleIcon;
    RestIcon = InRestIcon;
    EventIcon = InEventIcon;
    PotionIcon = InPotionIcon;
    BossIcon = InBossIcon;
}

void UCampaignMapWidget::ShowCampaign(const FCampaign& InCampaign, const TArray<FMapCharacter>& InParty, int32 InPotions,
                                        int32 InCleanseFlasks)
{
    Campaign = InCampaign;
    Party = InParty;
    Potions = InPotions;
    CleanseFlasks = InCleanseFlasks;
    UpdatePlaces();
}

bool UCampaignMapWidget::IsOpen() const
{
    return !bFolding && Frame >= GetUnfoldLength() + UE_ARRAY_COUNT(ButtonSize) - 1;
}

void UCampaignMapWidget::ChoosePlace(int32 Place)
{
    if (IsOpen() && Campaign.GetChoices().Contains(Place))
    {
        OnPlaceChosen.ExecuteIfBound(Place);
    }
}

void UCampaignMapWidget::ChooseCharacter(int32 Entry)
{
    const FMapCharacter* Character = Party.FindByPredicate(
        [Entry](const FMapCharacter& Other) { return Other.Entry == Entry; });
    if (IsOpen() && Character && Character->bCanDrink)
    {
        OnCharacterChosen.ExecuteIfBound(Entry);
    }
}

void UCampaignMapWidget::ChooseAttunements()
{
    if (IsOpen())
    {
        OnAttunements.ExecuteIfBound();
    }
}

void UCampaignMapWidget::FoldUp()
{
    if (!bFolding)
    {
        bFolding = true;
        Frame = GetUnfoldLength() - 1;
        TimeInFrame = 0.f;
        ApplyPose();
    }
}

FVector2D UCampaignMapWidget::GetPosition(int32 Place) const
{
    const FCampaignPlace& Entry = Campaign.Places[Place];
    const double Lane = Entry.Lane - (Entry.LanesInStep - 1) / 2.0; // 0 is the middle
    // A little out of line, always the same way, so that it looks drawn by hand.
    const FVector2D Wobble((Place * 37 % 5 - 2) * 7.0, (Place * 53 % 5 - 2) * 9.0);
    return FirstPlace + FVector2D(Entry.Step, Lane) * PlaceDistance + (Entry.LanesInStep > 1 ? Wobble : FVector2D::ZeroVector);
}

void UCampaignMapWidget::AddPath(UCanvasPanel& Area, int32 From, int32 To)
{
    const FVector2D Start = GetPosition(From);
    const FVector2D Way = GetPosition(To) - Start;
    const FVector2D Direction = Way.GetSafeNormal();
    const double Gap = 40.0; // free space around the places
    const double Spacing = 18.0;
    const int32 Count = FMath::FloorToInt32((Way.Size() - 2.0 * Gap) / Spacing) + 1;
    const double First = (Way.Size() - (Count - 1) * Spacing) / 2.0;
    for (int32 Index = 0; Index < Count; ++Index)
    {
        UImage* Dash = WidgetTree->ConstructWidget<UImage>();
        Dash->SetRenderTransformAngle(FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X)));
        UCanvasPanelSlot* DashSlot = Area.AddChildToCanvas(Dash);
        DashSlot->SetAlignment(FVector2D(0.5, 0.5));
        DashSlot->SetPosition(Start + Direction * (First + Index * Spacing));
        DashSlot->SetSize(FVector2D(11.0, 4.0));
        Dashes.Add(Dash);
        DashPaths.Add(FIntPoint(From, To));
    }
}

void UCampaignMapWidget::UpdatePlaces()
{
    if (PlaceButtons.Num() != Campaign.Places.Num() || !PartyBox)
    {
        return; // built later, in BuildTree
    }

    const TArray<int32> Choices = Campaign.GetChoices();
    const int32 Here = Campaign.Visited.IsEmpty() ? INDEX_NONE : Campaign.Visited.Last();
    for (int32 Index = 0; Index < PlaceButtons.Num(); ++Index)
    {
        // The icon is the whole button. It lights up under the mouse. Places
        // that cannot be chosen are faded, the most where the party has been.
        const ECampaignPlace Type = Campaign.Places[Index].Type;
        UTexture2D* Icon = Type == ECampaignPlace::Rest ? RestIcon : Type == ECampaignPlace::Event ? EventIcon
            : BossIcon && Campaign.Places[Index].Next.IsEmpty() ? BossIcon : BattleIcon;
        const float Fade = Campaign.Visited.Contains(Index) ? 0.35f : 0.6f;
        auto MakeBrush = [Icon](float Light, float Opacity)
        {
            FSlateBrush Brush;
            Brush.SetResourceObject(Icon);
            Brush.ImageSize = PlaceSize;
            Brush.TintColor = FLinearColor(Light, Light, Light, Opacity);
            return Brush;
        };
        FButtonStyle Style;
        Style.SetNormal(MakeBrush(0.8f, 1.f));
        Style.SetHovered(MakeBrush(1.f, 1.f));
        Style.SetPressed(MakeBrush(0.45f, 1.f));
        Style.SetDisabled(MakeBrush(0.6f, Fade));
        PlaceButtons[Index]->SetStyle(Style);
        PlaceButtons[Index]->SetIsEnabled(Choices.Contains(Index));
    }

    for (int32 Index = 0; Index < Dashes.Num(); ++Index)
    {
        // Red where the party went, dark where it can go now, and faint elsewhere.
        const FIntPoint Path = DashPaths[Index];
        const int32 Step = Campaign.Visited.Find(Path.X);
        const bool bWalked = Step != INDEX_NONE && Campaign.Visited.IsValidIndex(Step + 1) && Campaign.Visited[Step + 1] == Path.Y;
        FLinearColor Colour = bWalked ? MapRed : MapInk;
        Colour.A = bWalked || Path.X == Here ? 1.f : 0.4f;
        Dashes[Index]->SetColorAndOpacity(Colour);
    }

    if (Here != INDEX_NONE)
    {
        Cast<UCanvasPanelSlot>(PartyRing->Slot)->SetPosition(GetPosition(Here));
    }
    UpdateParty();
    ApplyPose();
}

void UCampaignMapWidget::UpdateParty()
{
    // The party stays the same during a campaign, so this happens once.
    if (CharacterButtons.Num() != Party.Num() || !PotionText)
    {
        PartyBox->ClearChildren();
        CharacterButtons.Reset();
        for (int32 Index = 0; Index < Party.Num(); ++Index)
        {
            UCampaignCharacterButton* Button = WidgetTree->ConstructWidget<UCampaignCharacterButton>();
            Button->Setup(this, PotionIcon, *WidgetTree);
            PartyBox->AddChildToHorizontalBox(Button)->SetVerticalAlignment(VAlign_Center);
            CharacterButtons.Add(Button);
        }
        PotionText = MakeMapText(*WidgetTree);
        UHorizontalBoxSlot* PotionSlot = PartyBox->AddChildToHorizontalBox(PotionText);
        PotionSlot->SetVerticalAlignment(VAlign_Center);
        PotionSlot->SetPadding(FMargin(24.f, 0.f, 0.f, 0.f));
    }
    for (int32 Index = 0; Index < Party.Num(); ++Index)
    {
        CharacterButtons[Index]->Show(Party[Index]);
    }
    PotionText->SetText(FText::FromString(FString::Printf(TEXT("Potions: %d   Cleanse flasks: %d"), Potions, CleanseFlasks)));
}

void UCampaignMapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    // At most one pose per tick, so that a slow start does not skip the unfolding.
    TimeInFrame += InDeltaTime;
    if (TimeInFrame >= FrameTime)
    {
        TimeInFrame = FMath::Min(TimeInFrame - FrameTime, FrameTime);
        AdvanceFrame();
    }
}

void UCampaignMapWidget::AdvanceFrame()
{
    if (!bFolding)
    {
        if (!IsOpen())
        {
            ++Frame;
            ApplyPose();
        }
        return;
    }

    // Folding is unfolding backwards, twice as fast.
    Frame -= 2;
    if (Frame >= 0)
    {
        ApplyPose();
    }
    else
    {
        bFolding = false;
        Frame = 0;
        RemoveFromParent();
        OnFolded.ExecuteIfBound();
    }
}

void UCampaignMapWidget::ApplyPose()
{
    const FMapFold Fold = GetFold(Frame);
    const float Folded = FMath::Sqrt(FMath::Max(0.f, 1.f - Fold.Open * Fold.Open));
    const float Depth = FoldDepth * Folded;
    const float Width = PieceSize.X * Fold.Open;
    const float Left = (MapSize.X - Width * Columns) / 2.f;
    const float Top = PieceSize.Y / 2.f * (1.f - FMath::Min(1.f, Fold.Down)); // keeps it in the middle

    for (int32 Index = 0; Index < Pieces.Num(); ++Index)
    {
        const int32 Column = Index % Columns;
        const bool bLower = Index >= Columns;
        const bool bSlopesUp = Column % 2 == 1;

        // Every second piece leans the other way, so that their edges meet.
        FWidgetTransform Place;
        Place.Translation = FVector2D(Left + Width * Column, Top + (bLower ? PieceSize.Y : 0.0) + (bSlopesUp ? Depth : 0.0));
        Place.Scale = FVector2D(Fold.Open, bLower ? Fold.Down : 1.f);
        Place.Shear.Y = FMath::RadiansToDegrees(FMath::Atan2(bSlopesUp ? -Depth : Depth, Width));
        Pieces[Index]->SetRenderTransform(Place);

        // Turned away from the light, a piece is darker.
        const float Light = (bSlopesUp ? 1.f - 0.45f * Folded : 1.f)
            * (bLower ? 0.5f + 0.5f * FMath::Min(1.f, Fold.Down) : 1.f);
        Pieces[Index]->SetColorAndOpacity(FLinearColor(Light, Light, Light));
        Pieces[Index]->SetVisibility(bLower && Fold.Down <= 0.f ? ESlateVisibility::Hidden
                                                                : ESlateVisibility::HitTestInvisible);
    }

    // What is drawn on the map shows only while it is flat.
    const int32 ButtonFrame = Frame - GetUnfoldLength();
    const bool bShown = !bFolding && ButtonFrame >= 0;
    for (UCampaignPlaceButton* Button : PlaceButtons)
    {
        Button->SetVisibility(bShown ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
        const float Size = ButtonSize[FMath::Clamp<int32>(ButtonFrame, 0, UE_ARRAY_COUNT(ButtonSize) - 1)];
        Button->SetRenderScale(FVector2D(Size, Size));
    }
    const ESlateVisibility Drawn = bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden;
    for (UImage* Dash : Dashes)
    {
        Dash->SetVisibility(Drawn);
    }
    if (PartyRing && PartyBox && AttunementButton)
    {
        AttunementButton->SetVisibility(bShown ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
        PartyRing->SetVisibility(Campaign.Visited.IsEmpty() ? ESlateVisibility::Hidden : Drawn);
        // The characters can be clicked, but not the space around them.
        PartyBox->SetVisibility(bShown ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Hidden);
    }
}

TSharedRef<SWidget> UCampaignMapWidget::RebuildWidget()
{
    if (WidgetTree && !WidgetTree->RootWidget)
    {
        BuildTree();
        UpdatePlaces();
    }
    return Super::RebuildWidget();
}

void UCampaignMapWidget::BuildTree()
{
    UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
    WidgetTree->RootWidget = Root;

    // A dark table, which hides the battlefield and catches the clicks.
    UBorder* Table = WidgetTree->ConstructWidget<UBorder>();
    Table->SetBrushColor(FLinearColor(0.022f, 0.013f, 0.008f));
    UCanvasPanelSlot* TableSlot = Root->AddChildToCanvas(Table);
    TableSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
    TableSlot->SetOffsets(FMargin(0.f));

    UCanvasPanel* Area = WidgetTree->ConstructWidget<UCanvasPanel>();
    UCanvasPanelSlot* AreaSlot = Root->AddChildToCanvas(Area);
    AreaSlot->SetAnchors(FAnchors(0.5f, 0.5f));
    AreaSlot->SetAlignment(FVector2D(0.5, 0.5));
    AreaSlot->SetPosition(FVector2D::ZeroVector);
    AreaSlot->SetSize(MapSize);

    for (int32 Index = 0; Index < Columns * Rows; ++Index)
    {
        // Each piece shows its own part of the picture.
        const FVector2f Corner(static_cast<float>(Index % Columns) / Columns, static_cast<float>(Index / Columns) / Rows);
        FSlateBrush Brush;
        Brush.SetResourceObject(Map);
        Brush.ImageSize = PieceSize;
        Brush.SetUVRegion(FBox2f(Corner, Corner + FVector2f(1.f / Columns, 1.f / Rows)));

        UImage* Piece = WidgetTree->ConstructWidget<UImage>();
        Piece->SetBrush(Brush);
        Piece->SetRenderTransformPivot(FVector2D::ZeroVector);
        UCanvasPanelSlot* PieceSlot = Area->AddChildToCanvas(Piece);
        PieceSlot->SetPosition(FVector2D::ZeroVector);
        PieceSlot->SetSize(PieceSize);
        Pieces.Add(Piece);
    }

    // The paths first, so that they are under the places.
    for (int32 From = 0; From < Campaign.Places.Num(); ++From)
    {
        for (const int32 To : Campaign.Places[From].Next)
        {
            AddPath(*Area, From, To);
        }
    }

    FSlateBrush Ring;
    Ring.DrawAs = ESlateBrushDrawType::RoundedBox;
    Ring.TintColor = FLinearColor::Transparent;
    Ring.OutlineSettings = FSlateBrushOutlineSettings(FVector4(40.0, 40.0, 40.0, 40.0), MapRed, 4.f);
    PartyRing = WidgetTree->ConstructWidget<UImage>();
    PartyRing->SetBrush(Ring);
    UCanvasPanelSlot* RingSlot = Area->AddChildToCanvas(PartyRing);
    RingSlot->SetAlignment(FVector2D(0.5, 0.5));
    RingSlot->SetSize(FVector2D(80.0, 80.0));

    for (int32 Index = 0; Index < Campaign.Places.Num(); ++Index)
    {
        const ECampaignPlace Type = Campaign.Places[Index].Type;
        const bool bLast = Campaign.Places[Index].Next.IsEmpty();
        UCampaignPlaceButton* Button = WidgetTree->ConstructWidget<UCampaignPlaceButton>();
        Button->Setup(this, Index);
        Button->SetToolTipText(Type == ECampaignPlace::Rest ? NSLOCTEXT("CampaignMap", "Rest", "Rest")
            : Type == ECampaignPlace::Event ? NSLOCTEXT("CampaignMap", "Event", "Unknown")
            : bLast && BossIcon ? NSLOCTEXT("CampaignMap", "Boss", "Boss")
            : bLast ? NSLOCTEXT("CampaignMap", "LastBattle", "Last battle") : NSLOCTEXT("CampaignMap", "Battle", "Battle"));
        UCanvasPanelSlot* ButtonSlot = Area->AddChildToCanvas(Button);
        ButtonSlot->SetAlignment(FVector2D(0.5, 0.5));
        ButtonSlot->SetPosition(GetPosition(Index));
        ButtonSlot->SetSize(bLast ? LastPlaceSize : PlaceSize);
        PlaceButtons.Add(Button);
    }

    PartyBox = WidgetTree->ConstructWidget<UHorizontalBox>();
    UCanvasPanelSlot* TextSlot = Area->AddChildToCanvas(PartyBox);
    TextSlot->SetAutoSize(true);
    TextSlot->SetAlignment(FVector2D(0.5, 0.5));
    TextSlot->SetPosition(FVector2D(MapSize.X / 2.0, 610.0));

    // In the top right corner, where there are never any places.
    AttunementButton = WidgetTree->ConstructWidget<UButton>();
    AttunementButton->SetStyle(MakeMapButtonStyle(/*Outline*/ 2.f));
    UTextBlock* Label = MakeMapText(*WidgetTree);
    Label->SetText(NSLOCTEXT("CampaignMap", "Equipment", "Equipment"));
    AttunementButton->AddChild(Label);
    AttunementButton->OnClicked.AddDynamic(this, &UCampaignMapWidget::ChooseAttunements);
    UCanvasPanelSlot* AttunementSlot = Area->AddChildToCanvas(AttunementButton);
    AttunementSlot->SetAutoSize(true);
    AttunementSlot->SetAlignment(FVector2D(1.0, 0.5));
    AttunementSlot->SetPosition(FVector2D(MapSize.X - 72.0, 100.0));
}
