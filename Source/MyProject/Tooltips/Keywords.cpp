#include "Tooltips/Keywords.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Skills/Skill.h"

TArray<FKeyword> Keywords::GetAll()
{
    TArray<FKeyword> Result;
    for (const FKeywordText& Entry : GetDefault<UKeywordSettings>()->Keywords)
    {
        FKeyword& Keyword = Result.AddDefaulted_GetRef();
        Keyword.Words.Add(Entry.Name);
        Keyword.Words.Append(Entry.Words);
        Keyword.Tooltip = { Entry.Name, Entry.Kind, Entry.Text };
    }

    // The asset registry knows every asset of the project, also those that are
    // not loaded. So a new skill is a keyword without adding it to a list.
    IAssetRegistry& Registry = FAssetRegistryModule::GetRegistry();
    Registry.ScanPathsSynchronous({ TEXT("/Game/Skills") }); // only does something the first time
    TArray<FAssetData> Assets;
    Registry.GetAssetsByPath(TEXT("/Game/Skills"), Assets, /*bRecursive*/ true);
    for (const FAssetData& Asset : Assets)
    {
        if (const USkill* Skill = Cast<USkill>(Asset.GetAsset()))
        {
            FKeyword& Keyword = Result.AddDefaulted_GetRef();
            Keyword.Tooltip = Skill->GetTooltip();
            Keyword.Words = { Keyword.Tooltip.Title };
        }
    }
    return Result;
}

FString Keywords::Mark(const FString& Text, const TArray<FKeyword>& All, TArray<const FKeyword*>& OutFound)
{
    FString Result;
    int32 Index = 0;
    while (Index < Text.Len())
    {
        // The longest keyword that starts here, so that "Heavy Blow" wins from "Heavy".
        const FKeyword* Found = nullptr;
        int32 Length = 0;
        const bool bWordStarts = Index == 0 || !FChar::IsAlnum(Text[Index - 1]);
        for (int32 Entry = 0; bWordStarts && Entry < All.Num(); ++Entry)
        {
            for (const FString& Word : All[Entry].Words)
            {
                const int32 End = Index + Word.Len();
                if (Word.Len() <= Length || End > Text.Len() || (End < Text.Len() && FChar::IsAlnum(Text[End])))
                {
                    continue; // no room, or only a part of a longer word
                }
                const bool bCapitals = Word.Equals(Word.ToUpper(), ESearchCase::CaseSensitive);
                if (Text.Mid(Index, Word.Len()).Equals(Word, bCapitals ? ESearchCase::CaseSensitive : ESearchCase::IgnoreCase))
                {
                    Found = &All[Entry];
                    Length = Word.Len();
                }
            }
        }

        if (Found)
        {
            Result += TEXT("<Keyword>") + Text.Mid(Index, Length) + TEXT("</>");
            OutFound.AddUnique(Found);
            Index += Length;
        }
        else
        {
            Result += Text[Index++];
        }
    }
    return Result;
}

TArray<FTooltipText> Keywords::FindFor(const FTooltipText& Tooltip, const TArray<FKeyword>& All)
{
    TArray<const FKeyword*> Found;
    Mark(Tooltip.Text, All, Found);
    // The list grows while going through it, with the keywords of the keywords.
    for (int32 Index = 0; Index < Found.Num(); ++Index)
    {
        Mark(Found[Index]->Tooltip.Text, All, Found);
    }

    TArray<FTooltipText> Result;
    for (const FKeyword* Keyword : Found)
    {
        // One without an explanation is only bold.
        if (Keyword->Tooltip.Title != Tooltip.Title && !Keyword->Tooltip.Text.IsEmpty())
        {
            Result.Add(Keyword->Tooltip);
        }
    }
    return Result;
}
