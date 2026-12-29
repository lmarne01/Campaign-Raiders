#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Tooltips/TooltipText.h"
#include "Keywords.generated.h"

// The explanation of one buff, debuff or other word of the rules.
USTRUCT()
struct FKeywordText
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = "Keyword")
    FString Name;

    // Other words that mean the same, e.g. "Bleeding" for Bleed.
    UPROPERTY(EditAnywhere, Category = "Keyword")
    TArray<FString> Words;

    // The small line under the name, e.g. "Debuff".
    UPROPERTY(EditAnywhere, Category = "Keyword")
    FString Kind;

    // Empty: the keyword is bold, but gets no box.
    UPROPERTY(EditAnywhere, Category = "Keyword", meta = (MultiLine = true))
    FString Text;
};

// The explanations are in Config/DefaultGame.ini, and can also be changed in
// the editor: Project Settings > Game > Keywords. Skills are not listed here:
// each one explains itself.
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Keywords"))
class MYPROJECT_API UKeywordSettings : public UDeveloperSettings
{
    GENERATED_BODY()

public:
    UPROPERTY(config, EditAnywhere, Category = "Keywords", meta = (TitleProperty = "Name"))
    TArray<FKeywordText> Keywords;

    virtual FName GetCategoryName() const override { return TEXT("Game"); }
};

// A word that tooltips show in bold and explain in a box of its own.
struct FKeyword
{
    // The name, and other words that mean the same. A word in capitals, such as
    // "DEF", only counts in capitals. Any other counts however it is written.
    TArray<FString> Words;

    FTooltipText Tooltip;
};

namespace Keywords
{
    // Everything in UKeywordSettings, and every skill in Content/Skills.
    MYPROJECT_API TArray<FKeyword> GetAll();

    // Puts <Keyword></> around each keyword in the text, which makes it bold.
    // The keywords are added to OutFound, each one once.
    MYPROJECT_API FString Mark(const FString& Text, const TArray<FKeyword>& All, TArray<const FKeyword*>& OutFound);

    // The keywords to explain next to a tooltip: those in its text, then those
    // in their explanations. Not the tooltip's own title, nor those without an
    // explanation.
    MYPROJECT_API TArray<FTooltipText> FindFor(const FTooltipText& Tooltip, const TArray<FKeyword>& All);
}
