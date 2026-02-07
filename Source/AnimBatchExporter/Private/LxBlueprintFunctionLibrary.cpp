// Fill out your copyright notice in the Description page of Project Settings.


#include "LxBlueprintFunctionLibrary.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimData/IAnimationDataController.h" // Essential for UE5
#include "Animation/AnimSequenceHelpers.h"
#include "ScopedTransaction.h"

#define LOCTEXT_NAMESPACE "LxBlueprintFunctionLibrary"

void ULxBlueprintFunctionLibrary::ClipAnimAsset(UAnimSequence* anim, int startFrame, int endFrame)
{
    // Basic validation
    if (!anim || startFrame >= endFrame || startFrame < 0)
    {
        return;
    }

    // 1. Scoped Transaction for Undo/Redo
    const FScopedTransaction Transaction(LOCTEXT("ClipAnimation", "Clip Animation"));

    // 2. Get the Controller (Modern UE5 way)
    IAnimationDataController& Controller = anim->GetController();

    // 3. Begin modification bracket
    Controller.OpenBracket(LOCTEXT("ClipAnimBracket", "Clipping Animation Asset"));

    // 4. Calculate frames to remove
    int32 TotalFrames = anim->GetNumberOfSampledKeys();

    // UE5 Tip: Use Resize or RemoveFrames. 
    // For a simple 'Trim', we resize the range.
    // Note: UE5 frames are often 0-indexed.
    Controller.Resize(endFrame - startFrame + 1, startFrame, endFrame);

    Controller.CloseBracket();

    // 5. Notify the editor the asset has changed
    anim->MarkPackageDirty();
}

#undef LOCTEXT_NAMESPACE
