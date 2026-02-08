#include "AnimExportLibrary.h"
#include "AssetToolsModule.h"
#include "Factories/AnimSequenceFactory.h"
#include "Animation/AnimData/IAnimationDataController.h"

void UAnimExportLibrary::BatchExportAnimClips(UAnimSequence* SourceAnim, USkeleton* Skeleton, FString OutputFolder, TArray<FAnimClipRange> FrameRanges)
{
    if (!SourceAnim || !Skeleton || FrameRanges.Num() == 0) return;

    IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
    const FFrameRate FrameRate = SourceAnim->GetSamplingFrameRate();

    // 获取最新的数据模型接口
    const IAnimationDataModel* SourceModel = SourceAnim->GetDataModel();
    if (!SourceModel) return;

    for (const FAnimClipRange& Range : FrameRanges)
    {
        // 1. 创建资产
        UAnimSequenceFactory* Factory = NewObject<UAnimSequenceFactory>();
        Factory->TargetSkeleton = Skeleton;

        UObject* NewAsset = AssetTools.CreateAsset(Range.ClipName, OutputFolder, UAnimSequence::StaticClass(), Factory);
        UAnimSequence* NewAnim = Cast<UAnimSequence>(NewAsset);
        if (!NewAnim) continue;

        IAnimationDataController& Controller = NewAnim->GetController();
        Controller.OpenBracket(FText::FromString("Batch Exporting Clip"));
        Controller.InitializeModel();
        Controller.SetFrameRate(FrameRate);

        // 2. 最新 API：直接获取所有骨骼动画轨道数组
        const TArray<FBoneAnimationTrack>& AllTracks = SourceModel->GetBoneAnimationTracks();

        for (const FBoneAnimationTrack& SourceTrack : AllTracks)
        {
            FName BoneName = SourceTrack.Name;

            // 提取源轨道的 Raw 数据（包含 Pos, Rot, Scale）
            const TArray<FVector3f>& PosKeys = SourceTrack.InternalTrackData.PosKeys;
            const TArray<FQuat4f>& RotKeys = SourceTrack.InternalTrackData.RotKeys;
            const TArray<FVector3f>& ScaleKeys = SourceTrack.InternalTrackData.ScaleKeys;

            TArray<FVector3f> CP; TArray<FQuat4f> CR; TArray<FVector3f> CS;

            // 3. 裁剪数据 (Range.StartFrame 到 Range.EndFrame)
            for (int32 i = Range.StartFrame; i <= Range.EndFrame; ++i)
            {
                if (PosKeys.IsValidIndex(i))
                {
                    CP.Add(PosKeys[i]);
                    CR.Add(RotKeys[i]);
                    CS.Add(ScaleKeys[i]);
                }
            }

            // 4. 通过 Controller 将裁剪后的数据注入新资源
            if (CP.Num() > 0)
            {
                Controller.AddBoneCurve(BoneName);
                Controller.SetBoneTrackKeys(BoneName, CP, CR, CS);
            }
        }

        // 5. 设置逻辑时长与刷新
        double NewDur = (double)(Range.EndFrame - Range.StartFrame) / FrameRate.AsDecimal();
        Controller.SetPlayLength(FMath::Max(0.001, NewDur));

        // 触发数据同步与模型更新
        Controller.NotifyPopulated();
        Controller.CloseBracket();

        NewAnim->Modify();
        NewAnim->PostEditChange();
    }
    
}
