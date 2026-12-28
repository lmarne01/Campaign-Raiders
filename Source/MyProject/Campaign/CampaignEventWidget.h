#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "CampaignEventWidget.generated.h"

class UCampaignEvent;
class UCampaignEventWidget;

// The button of one choice. It knows which choice it is.
UCLASS()
class MYPROJECT_API UEventChoiceButton : public UButton
{
    GENERATED_BODY()

public:
    void Setup(UCampaignEventWidget* InScreen, int32 InChoice);

private:
    UFUNCTION()
    void HandleClicked();

    TWeakObjectPtr<UCampaignEventWidget> Screen;
    int32 Choice = INDEX_NONE;
};

// The screen of an event: its picture, with the text and a button for each
// choice on top. Covers the campaign map. Made entirely in C++, without a
// widget Blueprint.
UCLASS()
class MYPROJECT_API UCampaignEventWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // Call before showing it.
    void Setup(const UCampaignEvent* InEvent);

    // Called once, when a choice is made. The screen is gone by then.
    TDelegate<void(int32)> OnChosen;

    // What a choice's button does.
    void Choose(int32 Choice);

    // At least one, so that every event can be left.
    int32 GetNumButtons() const { return Buttons.Num(); }

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;

private:
    void BuildTree();

    UPROPERTY(Transient)
    TObjectPtr<const UCampaignEvent> Event;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UEventChoiceButton>> Buttons;

    bool bChosen = false;
};
