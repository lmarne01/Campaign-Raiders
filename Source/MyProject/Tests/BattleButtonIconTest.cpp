#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Battle/SkillButtonWidget.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleButtonIconTest, "MyProject.Battle.ButtonIcon",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleButtonIconTest::RunTest(const FString& Parameters)
{
    // A temporary, empty level, so the test does not touch the open map.
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    // The images and the text of a button.
    auto Look = [](USkillButtonWidget& Button, int32& OutImages, FString& OutText)
    {
        OutImages = 0;
        OutText.Reset();
        Button.WidgetTree->ForEachWidget([&](UWidget* Widget)
        {
            OutImages += Widget->IsA<UImage>() ? 1 : 0;
            if (const UTextBlock* Text = Cast<UTextBlock>(Widget))
            {
                OutText = Text->GetText().ToString();
            }
        });
    };

    UTexture2D* Icon = UTexture2D::CreateTransient(16, 16);
    USkillButtonWidget* WithIcon = CreateWidget<USkillButtonWidget>(World);
    USkillButtonWidget* WithoutIcon = CreateWidget<USkillButtonWidget>(World);
    if (TestTrue(TEXT("Everything was created"), Icon && WithIcon && WithoutIcon))
    {
        int32 Images = 0;
        FString Text;
        const FString Label = TEXT("Heavy Blow (ready in 2)");

        WithIcon->Setup(nullptr, 0, Icon);
        WithIcon->SetLabel(Label, TEXT("2"));
        WithIcon->TakeWidget(); // builds what is on the button
        Look(*WithIcon, Images, Text);
        TestEqual(TEXT("An icon is shown"), Images, 1);
        TestEqual(TEXT("with the turns left on it"), Text, FString(TEXT("2")));
        TestEqual(TEXT("The label is the tooltip"), WithIcon->GetToolTipText().ToString(), Label);

        WithIcon->SetLabel(TEXT("Heavy Blow"), FString());
        Look(*WithIcon, Images, Text);
        TestEqual(TEXT("Ready: no number"), Text, FString());

        WithoutIcon->Setup(nullptr, 0, nullptr);
        WithoutIcon->SetLabel(Label, TEXT("2"));
        WithoutIcon->TakeWidget();
        Look(*WithoutIcon, Images, Text);
        TestEqual(TEXT("No icon"), Images, 0);
        TestEqual(TEXT("The button shows its label instead"), Text, Label);
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
