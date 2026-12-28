#include "Campaign/CampaignEvent.h"
#include "Battle/BattleManager.h"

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

void UCampaignEvent::Choose(int32 Choice, ABattleManager& Manager) const
{
    if (!Choices.IsValidIndex(Choice))
    {
        return; // the Continue button of an event without choices
    }
    for (const UEventEffect* Effect : Choices[Choice].Effects)
    {
        if (Effect) // an entry can be left empty in the editor
        {
            Effect->Apply(Manager);
        }
    }
}

EEventOutcome UCampaignEvent::GetOutcome(int32 Roll, int32 BattlePercent, int32 BadPercent)
{
    if (Roll < BattlePercent)
    {
        return EEventOutcome::Battle;
    }
    return Roll < BattlePercent + BadPercent ? EEventOutcome::Bad : EEventOutcome::Good;
}
