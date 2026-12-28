#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SkillButtonWidget.generated.h"

class ABattleManager;
class UButton;
class UTextBlock;
class UTexture2D;

// One skill's button in the action menu. ABattleManager creates one for each
// skill of the selected unit, and one for the party's potions. There is no Blueprint for it: it is made in C++.
UCLASS()
class MYPROJECT_API USkillButtonWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // Which skill of the selected unit this button uses, or INDEX_NONE to drink
    // a potion. Without an icon the
    // button shows its label.
    void Setup(ABattleManager* InManager, int32 InSkillIndex, UTexture2D* InIcon);

    // The label is also the tooltip. The badge is a number on the icon: the
    // turns until the skill is ready, how many potions there are, or empty.
    void SetLabel(const FString& InLabel, const FString& InBadge);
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

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> Icon;

    // The badge on an icon, or the label on a button without one.
    void UpdateText();
};
