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

void UEventBattleEffect::Apply(ABattleManager& Manager) const
{
    Manager.StartMapBattle();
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
