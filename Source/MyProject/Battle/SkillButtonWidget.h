#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Tooltips/TooltipText.h"
#include "SkillButtonWidget.generated.h"

class ABattleManager;
class UButton;
class UTextBlock;
class UTexture2D;

// One skill's button in the action menu. ABattleManager creates one for each
// skill of the selected unit, one for the party's potions and one for its
// cleanse flasks. There is no Blueprint for it: it is made in C++.
UCLASS()
class MYPROJECT_API USkillButtonWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // In place of a skill: the button drinks one of these.
    static constexpr int32 PotionIndex = -1;
    static constexpr int32 CleanseIndex = -2;

    // Which skill of the selected unit this button uses, or one of the two
    // above. Without an icon the button shows its label.
    void Setup(ABattleManager* InManager, int32 InSkillIndex, UTexture2D* InIcon);

    // The label is shown on a button without an icon. The badge is a number on the icon: the
    // turns until the skill is ready, how many potions or flasks there are, or empty.
    void SetLabel(const FString& InLabel, const FString& InBadge);

    // Shown while the mouse is on the button.
    void SetTooltip(const FTooltipText& InTooltip);
    const FString& GetLabel() const { return Label; }

protected:
    // Unreal calls this when the widget is about to be shown.
    virtual TSharedRef<SWidget> RebuildWidget() override;

private:
    UFUNCTION()
    void HandleClicked();

    UPROPERTY(Transient)
    TObjectPtr<UButton> Button;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> Text;

    TWeakObjectPtr<ABattleManager> Manager;
    int32 SkillIndex = INDEX_NONE;
    FString Label;
    FString Badge;
    FTooltipText Tooltip;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> Icon;

    // The badge on an icon, or the label on a button without one.
    void UpdateText();
};
