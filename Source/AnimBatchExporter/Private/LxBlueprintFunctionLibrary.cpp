// Fill out your copyright notice in the Description page of Project Settings.


#include "LxBlueprintFunctionLibrary.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimData/IAnimationDataController.h" // Essential for UE5
#include "Animation/AnimSequenceHelpers.h"
#include "ScopedTransaction.h"

#define LOCTEXT_NAMESPACE "LxBlueprintFunctionLibrary"


void ULxBlueprintFunctionLibrary::ClipAnimAsset(UAnimSequence* anim, int startFrame, int endFrame)
{
    if (!anim || startFrame >= endFrame)
    {
        return;
    }

    const FScopedTransaction Transaction(LOCTEXT("ClipAnimation", "Clip Animation"));
    anim->Modify();

    const TRange<FFrameNumber> TrimRange1(
        TRangeBound<FFrameNumber>::Inclusive(endFrame),
        TRangeBound<FFrameNumber>::Exclusive(anim->GetNumberOfSampledKeys())
    );

    UE::Anim::AnimationData::Trim(anim, TrimRange1);

    const TRange<FFrameNumber> TrimRange2(
        TRangeBound<FFrameNumber>::Inclusive(0),
        TRangeBound<FFrameNumber>::Exclusive(startFrame)
    );

    UE::Anim::AnimationData::Trim(anim, TrimRange2);
}
#undef LOCTEXT_NAMESPACE
