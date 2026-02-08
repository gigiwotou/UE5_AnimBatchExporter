#include "AnimExportLibrary.h"
#include "AssetToolsModule.h"
#include "Factories/AnimSequenceFactory.h"
#include "Animation/AnimData/IAnimationDataController.h"

void UAnimExportLibrary::BatchExportAnimClips(UAnimSequence* SourceAnim, USkeleton* Skeleton, FString OutputFolder, TArray<FAnimClipRange> FrameRanges)
{
    if (!SourceAnim || !Skeleton || FrameRanges.Num() == 0) return;

    IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
    const FFrameRate FrameRate = SourceAnim->GetSamplingFrameRate();
    const IAnimationDataModel* SourceModel = SourceAnim->GetDataModel();

    for (const FAnimClipRange& Range : FrameRanges)
    {
        UAnimSequenceFactory* Factory = NewObject<UAnimSequenceFactory>();
        Factory->TargetSkeleton = Skeleton;

        UObject* NewAsset = AssetTools.CreateAsset(Range.ClipName, OutputFolder, UAnimSequence::StaticClass(), Factory);
        UAnimSequence* NewAnim = Cast<UAnimSequence>(NewAsset);
        if (!NewAnim) continue;

        IAnimationDataController& Controller = NewAnim->GetController();
        Controller.OpenBracket(FText::FromString("Exporting Clip"));
        Controller.InitializeModel();
        Controller.SetFrameRate(FrameRate);

        TArray<FName> BoneTrackNames;
        SourceModel->GetBoneTrackNames(BoneTrackNames);

        for (const FName& BoneName : BoneTrackNames)
        {
            TArray<FVector3f> P; TArray<FQuat4f> R; TArray<FVector3f> S;
            SourceModel->GetBoneTrackData(BoneName, P, R, S);

            TArray<FVector3f> CP; TArray<FQuat4f> CR; TArray<FVector3f> CS;
            for (int32 i = Range.StartFrame; i <= Range.EndFrame; ++i)
            {
                if (P.IsValidIndex(i)) { CP.Add(P[i]); CR.Add(R[i]); CS.Add(S[i]); }
            }

            Controller.AddBoneCurve(BoneName);
            Controller.SetBoneTrackKeys(BoneName, CP, CR, CS);
        }

        double Dur = (double)(Range.EndFrame - Range.StartFrame) / FrameRate.AsDecimal();
        Controller.SetPlayLength(Dur);
        Controller.NotifyPopulated();
        Controller.CloseBracket();

        NewAnim->Modify();
        NewAnim->PostEditChange();
    }
}
