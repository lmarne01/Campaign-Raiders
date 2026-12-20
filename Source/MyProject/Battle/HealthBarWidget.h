#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HealthBarWidget.generated.h"

class UProgressBar;

// The bar above a unit. It only shows health: ABattleUnit decides what it is.
UCLASS()
class MYPROJECT_API UHealthBarWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void SetHealth(int32 Health, int32 MaxHealth);

    // How full the bar is, from 0 to 1.
    float GetPercent() const { return Percent; }

protected:
    // Unreal calls this when the widget is about to be shown.
    virtual TSharedRef<SWidget> RebuildWidget() override;

private:
    UPROPERTY(Transient)
    TObjectPtr<UProgressBar> Bar;

    float Percent = 1.f;
};
