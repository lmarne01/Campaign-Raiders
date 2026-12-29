#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Components/Button.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleTypes.h"
#include "Battle/SkillButtonWidget.h"
#include "Skills/Skill.h"
#include "Tooltips/Keywords.h"
#include "Tooltips/TooltipWidget.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTooltipKeywordsTest, "MyProject.Tooltips.Keywords",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTooltipKeywordsTest::RunTest(const FString& Parameters)
{
    // Finding keywords.
    const TArray<FKeyword> All = {
        { { TEXT("Fire") }, { TEXT("Fire"), FString(), TEXT("Hot") } },
        { { TEXT("Fire Wall") }, { TEXT("Fire Wall"), FString(), TEXT("Gives Bleed, like a Fire Wall") } },
        { { TEXT("Bleed"), TEXT("Bleeding") }, { TEXT("Bleed"), FString(), TEXT("Hurts") } },
        { { TEXT("DEF") }, { TEXT("DEF"), FString(), TEXT("Defense") } },
        { { TEXT("Ice damage") }, { TEXT("Ice damage"), FString(), FString() } } };
    auto Mark = [&All](const TCHAR* Text)
    {
        TArray<const FKeyword*> Found;
        return Keywords::Mark(Text, All, Found);
    };
    TestEqual(TEXT("The longest keyword wins"), Mark(TEXT("A Fire Wall.")), FString(TEXT("A <Keyword>Fire Wall</>.")));
    TestEqual(TEXT("Only whole words"), Mark(TEXT("Fireplace, campfire")), FString(TEXT("Fireplace, campfire")));
    TestTrue(TEXT("However it is written"), Mark(TEXT("BLEED or bleeding")).Equals(
        TEXT("<Keyword>BLEED</> or <Keyword>bleeding</>"), ESearchCase::CaseSensitive));
    TestTrue(TEXT("but capitals only in capitals"), Mark(TEXT("DEF, def")).Equals(
        TEXT("<Keyword>DEF</>, def"), ESearchCase::CaseSensitive));

    auto Titles = [&All](const FTooltipText& Tooltip)
    {
        FString Result;
        for (const FTooltipText& Box : Keywords::FindFor(Tooltip, All))
        {
            Result += Box.Title + TEXT(";");
        }
        return Result;
    };
    TestEqual(TEXT("Keywords of keywords are explained too, each once"),
              Titles({ TEXT("Wand"), FString(), TEXT("Fire Wall, Fire Wall") }), FString(TEXT("Fire Wall;Bleed;")));
    TestEqual(TEXT("A tooltip does not explain itself"),
              Titles({ TEXT("Fire Wall"), FString(), TEXT("A Fire Wall with Bleed") }), FString(TEXT("Bleed;")));

    TestEqual(TEXT("A keyword without an explanation is bold"),
              Mark(TEXT("Ice damage 6")), FString(TEXT("<Keyword>Ice damage</> 6")));
    TestEqual(TEXT("but has no box"), Titles({ TEXT("Wand"), FString(), TEXT("Ice damage, Bleed") }), FString(TEXT("Bleed;")));

    // The real ones: every buff and debuff is a keyword, with the right number.
    const TArray<FKeyword> Real = Keywords::GetAll();
    const UEnum* Stats = StaticEnum<EUnitStat>();
    for (int32 Index = 0; Index < Stats->NumEnums() - 1; ++Index) // the last one is made by Unreal
    {
        const EUnitStat Stat = static_cast<EUnitStat>(Stats->GetValueByIndex(Index));
        TArray<const FKeyword*> Found;
        Keywords::Mark(GetStatLabel(Stat), Real, Found);
        if (TestEqual(FString::Printf(TEXT("%s is a keyword"), GetStatLabel(Stat)), Found.Num(), 1) && GetFixedAmount(Stat) > 1)
        {
            TestTrue(FString::Printf(TEXT("%s has the right number"), GetStatLabel(Stat)),
                     Found[0]->Tooltip.Text.Contains(FString::FromInt(GetFixedAmount(Stat))));
        }
    }
    TestTrue(TEXT("Skills are keywords"), Real.ContainsByPredicate(
        [](const FKeyword& Keyword) { return Keyword.Tooltip.Title == TEXT("Fireball"); }));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTooltipWidgetTest, "MyProject.Tooltips.Widget",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FTooltipWidgetTest::RunTest(const FString& Parameters)
{
    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    // What a skill says about itself.
    USkill* Skill = NewObject<USkill>(World);
    Skill->DisplayName = TEXT("Ice Ball");
    Skill->AllowedClasses = { EUnitClass::Wizard };
    Skill->bIsSpell = true;
    Skill->Power = 8;
    Skill->Range = 4;
    Skill->Radius = 1;
    Skill->Cooldown = 3;
    TestTrue(TEXT("Only numbers without a text"), Skill->GetTooltip() == FTooltipText{
        TEXT("Ice Ball"), TEXT("Wizard spell"), TEXT("Damage 8, radius 1\nRange 4\nCooldown 3 turns") });
    Skill->Element = EElement::Ice;
    TestTrue(TEXT("With an element"), Skill->GetTooltip().Text.StartsWith(TEXT("Ice damage 8, radius 1")));
    Skill->Text = FText::FromString(TEXT("Cold."));
    TestTrue(TEXT("The text comes first"), Skill->GetTooltip().Text.StartsWith(TEXT("Cold.\n\nIce damage 8")));

    USkill* Guard = NewObject<USkill>(World);
    Guard->DisplayName = TEXT("Guard");
    Guard->Target = ESkillTarget::Self;
    Guard->Effect = ESkillEffect::Buff;
    Guard->BuffStat = EUnitStat::Fortify;
    Guard->BuffTurns = 2;
    Guard->UsesPerBattle = 1;
    TestTrue(TEXT("A buff on itself"), Guard->GetTooltip() == FTooltipText{
        TEXT("Guard"), TEXT("Skill"), TEXT("FORTIFY for 2 turns\nOnly on itself\n1 use per battle") });

    // On a button.
    USkillButtonWidget* Button = CreateWidget<USkillButtonWidget>(World);
    UTooltipWidget* Tooltip = Button ? UTooltipWidget::SetOn(*Button, Guard->GetTooltip()) : nullptr;
    if (TestNotNull(TEXT("The tooltip was created"), Tooltip))
    {
        Tooltip->TakeWidget(); // builds what is in it
        const TArray<FTooltipText>& Boxes = Tooltip->GetBoxes();
        if (TestEqual(TEXT("It has a box beside it"), Boxes.Num(), 2))
        {
            TestTrue(TEXT("The keyword is bold"), Boxes[0].Text.StartsWith(TEXT("<Keyword>FORTIFY</> for 2 turns")));
            TestEqual(TEXT("and explained"), Boxes[1].Title, FString(TEXT("Fortify")));
        }
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
