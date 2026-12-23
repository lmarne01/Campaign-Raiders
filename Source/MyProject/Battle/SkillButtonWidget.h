#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SkillButtonWidget.generated.h"

class ABattleManager;
class UButton;
class UTextBlock;

// One skill's button in the action menu. ABattleManager creates one for each
// skill of the selected unit. There is no Blueprint for it: it is made in C++.
UCLASS()
class MYPROJECT_API USkillButtonWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // Which skill of the selected unit this button uses.
    void Setup(ABattleManager* InManager, int32 InSkillIndex);

    void SetLabel(const FString& InLabel);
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
};
