#include "Items/Weapon.h"

FString UWeapon::GetEffectText() const
{
    TArray<FString> Parts = { FString::Printf(TEXT("Attack %d"), Attack) };
    if (Reach > 1)
    {
        Parts.Add(FString::Printf(TEXT("reach %d"), Reach));
    }
    if (Element != EElement::None && ElementalDamage > 0)
    {
        Parts.Add(FString::Printf(TEXT("+%d %s damage"), ElementalDamage,
                                  *UEnum::GetDisplayValueAsText(Element).ToString()));
    }
    const FString Rest = Super::GetEffectText();
    if (!Rest.IsEmpty())
    {
        Parts.Add(Rest);
    }
    return FString::Join(Parts, TEXT(", "));
}
