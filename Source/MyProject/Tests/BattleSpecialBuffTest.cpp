#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Battle/BattleManager.h"
#include "Battle/BattleUnit.h"
#include "Battle/StatusChipsWidget.h"
#include "Grid/HexGridActor.h"
#include "Items/Weapon.h"
#include "Skills/Skill.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleSpecialBuffTest, "MyProject.Battle.SpecialBuffs",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleSpecialBuffTest::RunTest(const FString& Parameters)
{
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

    UWeapon* Sword = NewObject<UWeapon>();
    Sword->Attack = 8;
    UWeapon* Bow = NewObject<UWeapon>();
    Bow->Attack = 8;
    Bow->Reach = 4;

    auto MakeBuff = [](EUnitStat Stat, int32 Amount, int32 Turns = -1)
    {
        FUnitBuff Buff;
        Buff.Stat = Stat;
        Buff.Amount = Amount;
        Buff.TurnsLeft = Turns;
        return Buff;
    };
    auto MakeUnit = [World](UWeapon* Weapon)
    {
        // A Warrior: 30 health, 3 defense. A Sword or Bow does 5 to another one.
        ABattleUnit* Unit = World->SpawnActor<ABattleUnit>();
        Unit->InitUnit(EBattleTeam::Ally, EUnitClass::Warrior, FHexCoord(0, 0), Weapon);
        return Unit;
    };

    // Temporary health goes first, then the unit's own.
    {
        ABattleUnit* Unit = MakeUnit(Sword);
        Unit->AddBuff(MakeBuff(EUnitStat::TempHealth, 4));
        Unit->AddBuff(MakeBuff(EUnitStat::TempHealth, 3, 2));
        TestEqual(TEXT("Temporary health stacks"), Unit->GetTempHealth(), 7);
        Unit->LoseHealth(5);
        TestEqual(TEXT("It is lost first"), Unit->GetHealth(), 30);
        TestEqual(TEXT("2 are left"), Unit->GetTempHealth(), 2);
        TestEqual(TEXT("An empty buff is gone"), Unit->GetBuffs().Num(), 1);
        Unit->LoseHealth(6);
        TestEqual(TEXT("The rest is real"), Unit->GetHealth(), 26);
        Unit->Heal(100);
        TestEqual(TEXT("Healing does not bring it back"), Unit->GetTempHealth(), 0);
    }

    // The whole battle, or some turns.
    {
        ABattleUnit* Unit = MakeUnit(Sword);
        Unit->AddBuff(MakeBuff(EUnitStat::Attack, 2));
        Unit->AddBuff(MakeBuff(EUnitStat::Defense, 1, 1));
        for (int32 Turn = 0; Turn < 20; ++Turn)
        {
            Unit->StartTurn();
        }
        TestEqual(TEXT("A buff without turns stays"), Unit->GetAttack(), 10);
        TestEqual(TEXT("one with turns ends"), Unit->GetDefense(), 3);
        TestEqual(TEXT("Its chip has no turns"), UStatusChipsWidget::GetChipLabel(Unit->GetBuffs()[0]), FString(TEXT("ATK +2")));
        TestEqual(TEXT("Less cooldown is a minus"),
                  UStatusChipsWidget::GetChipLabel(MakeBuff(EUnitStat::CooldownReduction, 1, 3)), FString(TEXT("COOLDOWN -1 (3)")));
    }

    // Cooldown reduction: never less than 1, and nothing for a skill without one.
    {
        auto GetCooldown = [&MakeUnit, &MakeBuff, Sword](int32 Cooldown, int32 Reduction)
        {
            USkill* Skill = NewObject<USkill>();
            Skill->Target = ESkillTarget::Self;
            Skill->Effect = ESkillEffect::Heal;
            Skill->Cooldown = Cooldown;
            ABattleUnit* Unit = MakeUnit(Sword);
            Unit->SetSkills({ Skill });
            Unit->AddBuff(MakeBuff(EUnitStat::CooldownReduction, Reduction));
            Unit->UseSkill(0, *Unit);
            int32 Blocked = 0; // turns that it cannot be used
            for (Unit->StartTurn(); !Unit->CanUseSkill(0); Unit->StartTurn())
            {
                ++Blocked;
            }
            return Blocked;
        };
        TestEqual(TEXT("A cooldown of 4 is 3"), GetCooldown(4, 1), 3);
        TestEqual(TEXT("A cooldown of 2 is 1"), GetCooldown(2, 1), 1);
        TestEqual(TEXT("but never less"), GetCooldown(2, 5), 1);
        TestEqual(TEXT("1 stays 1"), GetCooldown(1, 1), 1);
        TestEqual(TEXT("No cooldown stays none"), GetCooldown(0, 1), 0);
    }

    // Thorns: only melee, and for each hit.
    {
        ABattleUnit* Thorny = MakeUnit(Sword);
        ABattleUnit* Melee = MakeUnit(Sword);
        ABattleUnit* Ranged = MakeUnit(Bow);
        Thorny->AddBuff(MakeBuff(EUnitStat::Thorns, 2));
        Melee->AttackUnit(*Thorny);
        Melee->AttackUnit(*Thorny);
        Ranged->AttackUnit(*Thorny);
        TestEqual(TEXT("Thorns hurt a melee attacker for each hit"), Melee->GetHealth(), 26);
        TestEqual(TEXT("but not a ranged one"), Ranged->GetHealth(), 30);
        TestEqual(TEXT("The hits do their damage"), Thorny->GetHealth(), 15);

        USkill* Blow = NewObject<USkill>();
        USkill* Bolt = NewObject<USkill>();
        Bolt->bIsSpell = true;
        Bolt->Power = 5;
        Melee->SetSkills({ Blow, Bolt });
        Melee->UseSkill(1, *Thorny);
        TestEqual(TEXT("A spell is not melee"), Melee->GetHealth(), 26);
        Melee->UseSkill(0, *Thorny);
        TestEqual(TEXT("A melee skill is"), Melee->GetHealth(), 24);
    }

    // Immunity: the next hits do nothing.
    {
        UWeapon* Flask = NewObject<UWeapon>();
        Flask->HitDebuffs.AddDefaulted_GetRef().Stat = EUnitStat::Poison;
        Flask->HitDebuffs[0].Turns = 2;
        ABattleUnit* Unit = MakeUnit(Sword);
        ABattleUnit* Attacker = MakeUnit(Flask);
        Unit->AddBuff(MakeBuff(EUnitStat::Immunity, 2));
        Unit->AddBuff(MakeBuff(EUnitStat::Thorns, 1));
        TestEqual(TEXT("The 1st hit does no damage"), Attacker->AttackUnit(*Unit), 0);
        TestEqual(TEXT("and does not poison"), Unit->GetBuffTurns(EUnitStat::Poison), 0);
        TestEqual(TEXT("but thorns still hurt"), Attacker->GetHealth(), 29);
        Unit->LoseHealth(1);
        TestEqual(TEXT("Other damage is not a hit"), Unit->GetHealth(), 29);
        Attacker->AttackUnit(*Unit);
        TestFalse(TEXT("Used up after 2"), Unit->IsImmune());
        TestEqual(TEXT("The 3rd hurts"), Attacker->AttackUnit(*Unit), 1);
        TestEqual(TEXT("and poisons"), Unit->GetBuffTurns(EUnitStat::Poison), 2);
    }

    // Ice thorns that last as long as the temporary health, like Frost Armour in Docs/Skills.md.
    {
        USkill* Armour = NewObject<USkill>();
        Armour->Target = ESkillTarget::Self;
        Armour->Effect = ESkillEffect::Buff;
        Armour->BuffStat = EUnitStat::TempHealth;
        Armour->BuffAmount = 10;
        Armour->ExtraBuffs = { { EUnitStat::IceThorns, 5, 0, true } };
        TestTrue(TEXT("The tooltip says how long"),
                 Armour->GetTooltip().Text.StartsWith(TEXT("TEMP HP +10\nICE THORNS +5 while TEMP HP lasts\n")));
        ABattleUnit* Unit = MakeUnit(Sword);
        ABattleUnit* Attacker = MakeUnit(Sword);
        ABattleUnit* Archer = MakeUnit(Bow);
        Unit->SetSkills({ Armour });
        Unit->StartTurn();
        Unit->UseSkill(0, *Unit);
        for (int32 Turn = 0; Turn < 5; ++Turn)
        {
            Unit->StartTurn();
        }
        Attacker->AttackUnit(*Unit);
        TestEqual(TEXT("It does not end by turns"), Attacker->GetHealth(), 25);
        TestEqual(TEXT("Half of the temporary health is left"), Unit->GetTempHealth(), 5);
        Unit->AddBonus({ EUnitStat::IceDamage, 2, 0 });
        Unit->AddBonus({ EUnitStat::FireDamage, 4, 0 });
        Attacker->AttackUnit(*Unit);
        TestEqual(TEXT("The hit that breaks it hurts too, with the Ice bonus"), Attacker->GetHealth(), 18);
        TestEqual(TEXT("Then they are gone"), Unit->GetBuffTotal(EUnitStat::IceThorns), 0);
        Attacker->AttackUnit(*Unit);
        TestEqual(TEXT("and the Ice bonus alone does nothing"), Attacker->GetHealth(), 18);

        // Other thorns stay, and temporary health can also end by turns.
        Unit->AddBonus({ EUnitStat::TempHealth, 20, 1 });
        Unit->AddBonus({ EUnitStat::IceThorns, 5, 0, true });
        Unit->AddBonus({ EUnitStat::Thorns, 1, 0 });
        Archer->AttackUnit(*Unit);
        TestEqual(TEXT("An arrow is not melee"), Archer->GetHealth(), 30);
        Unit->StartTurn();
        TestEqual(TEXT("They end with it"), Unit->GetBuffTotal(EUnitStat::IceThorns), 0);
        TestEqual(TEXT("but the others do not"), Unit->GetBuffTotal(EUnitStat::Thorns), 1);
    }

    // Extra attacks, with the weapon only.
    {
        ABattleUnit* Unit = MakeUnit(Sword);
        ABattleUnit* Target = MakeUnit(Sword);
        USkill* Blow = NewObject<USkill>();
        Unit->SetSkills({ Blow });
        Unit->AddBuff(MakeBuff(EUnitStat::ExtraAttacks, 1));
        Unit->StartTurn();
        Unit->AttackUnit(*Target);
        TestTrue(TEXT("After the extra attack a skill is still possible"), Unit->CanUseSkill(0));
        Unit->AttackUnit(*Target);
        TestFalse(TEXT("Two attacks are all"), Unit->CanAttack());
        TestFalse(TEXT("and the action is used"), Unit->CanUseSkill(0));
        Unit->StartTurn();
        Unit->UseSkill(0, *Target);
        TestTrue(TEXT("After a skill it can still attack"), Unit->CanAttack());
        TestFalse(TEXT("but not use a skill"), Unit->CanUseSkill(0));
        Unit->AttackUnit(*Target);
        TestFalse(TEXT("once"), Unit->CanAttack());
    }

    // In a battle: buffs from a weapon, a monster with two attacks, and a
    // unit that is defeated by thorns in its own turn.
    AHexGridActor* Grid = World->SpawnActor<AHexGridActor>();
    ABattleManager* Manager = World->SpawnActor<ABattleManager>();
    if (TestTrue(TEXT("Everything was created"), Grid && Manager))
    {
        UWeapon* Special = NewObject<UWeapon>();
        Special->Attack = 8;
        Special->Buffs.AddDefaulted_GetRef().Stat = EUnitStat::Thorns;
        Special->Buffs[0].Amount = 3;
        Special->Buffs.AddDefaulted_GetRef().Stat = EUnitStat::ExtraAttacks;
        Special->Buffs[1].Amount = 1;
        Special->Buffs.AddDefaulted_GetRef().Stat = EUnitStat::TempHealth;
        Special->Buffs[2].Amount = 4;

        FBattleUnitSpawn Hero;
        Hero.Column = 2;
        Hero.Weapon = Sword;
        FBattleUnitSpawn Second = Hero;
        Second.Column = 0;
        FBattleUnitSpawn Monster;
        Monster.Team = EBattleTeam::Enemy;
        Monster.Column = 3;
        Monster.Weapon = Special;
        Monster.Health = 20;
        Manager->Grid = Grid;
        Grid->SetLayout(6, 1, {});
        Manager->Lineup = { Hero, Second, Monster };
        Manager->SpawnLineup();
        if (TestEqual(TEXT("All were placed"), Manager->Units.Num(), 3))
        {
            ABattleUnit* First = Manager->Units[0];
            ABattleUnit* Enemy = Manager->Units[2];
            TestEqual(TEXT("Wounds do not use up temporary health"), Enemy->GetTempHealth(), 4);
            TestEqual(TEXT("and it has its wounds"), Enemy->GetHealth(), 20);

            Manager->TakeMonsterTurn(*Enemy);
            TestEqual(TEXT("A monster uses its extra attack"), First->GetHealth(), 20);

            First->LoseHealth(18); // 2 left, less than the thorns
            Manager->StartNextTurn();
            TestTrue(TEXT("It is the first one's turn"), Manager->GetActiveUnit() == First);
            TestTrue(TEXT("It attacks"), Manager->AttackWithSelectedUnit(Enemy));
            TestFalse(TEXT("Thorns defeat it"), First->IsAlive());
            TestTrue(TEXT("and the next unit has its turn"), Manager->GetActiveUnit() == Manager->Units[1]);
            TestTrue(TEXT("The battle goes on"), Manager->GetResult() == EBattleResult::Ongoing);
        }
    }

    GEngine->DestroyWorldContext(World);
    World->DestroyWorld(/*bInformEngineOfWorld*/ false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
