#include "Campaign/CampaignEvent.h"
#include "Battle/BattleManager.h"
#include "Campaign/CampaignSettings.h"

namespace
{
    void ApplyEffects(const TArray<TObjectPtr<UEventEffect>>& Effects, ABattleManager& Manager)
    {
        for (const UEventEffect* Effect : Effects)
        {
            if (Effect) // an entry can be left empty in the editor
            {
                Effect->Apply(Manager);
            }
        }
    }

    bool CanApplyAll(const TArray<TObjectPtr<UEventEffect>>& Effects, const ABattleManager& Manager)
    {
        return !Effects.ContainsByPredicate([&Manager](const UEventEffect* Effect)
        {
            return Effect && !Effect->CanApply(Manager);
        });
    }
}

void UEventHealthEffect::Apply(ABattleManager& Manager) const
{
    if (Percent >= 0)
    {
        Manager.HealParty(Percent);
    }
    else
    {
        Manager.HurtParty(-Percent);
    }
}

void UEventDamageEffect::Apply(ABattleManager& Manager) const
{
    Manager.DamageParty(Damage);
}

void UEventHealMostDamagedEffect::Apply(ABattleManager& Manager) const
{
    Manager.HealMostDamaged();
}

void UEventLearnSkillEffect::Apply(ABattleManager& Manager) const
{
    Manager.LearnSkill(Skill);
}

bool UEventLearnSkillEffect::CanApply(const ABattleManager& Manager) const
{
    return Manager.FindLearner(Skill) != INDEX_NONE;
}

void UEventBattleEffect::Apply(ABattleManager& Manager) const
{
    Manager.StartMapBattle();
}

bool UCampaignEvent::CanHappen(const ABattleManager& Manager) const
{
    for (const FEventChoice& Choice : Choices)
    {
        if (!CanApplyAll(Choice.Effects, Manager))
        {
            return false;
        }
        //If the choice has a Next, and that page can't happen, return false.
        if (Choice.Next && !Choice.Next->CanHappen(Manager))
        {
            return false;
        }
    }
    return CanApplyAll(StartEffects, Manager);
}

void UCampaignEvent::Start(ABattleManager& Manager) const
{
    ApplyEffects(StartEffects, Manager);
}

void UCampaignEvent::Choose(int32 Choice, ABattleManager& Manager) const
{
    if (!Choices.IsValidIndex(Choice))
    {
        return; // the Continue button of an event without choices
    }
    ApplyEffects(Choices[Choice].Effects, Manager);
}

TArray<FString> UCampaignEvent::GetRarityOptions() const
{
    TArray<FString> Names;
    for (const FEventRarityChance& Entry : GetDefault<UCampaignSettings>()->EventRarities)
    {
        Names.Add(Entry.Name.ToString());
    }
    return Names;
}
