#include "AnimBatchExporterModule.h"
#include "LevelEditor.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "IAssetTools.h"
#include "AssetToolsModule.h"
#include "Factories/AnimSequenceFactory.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "Animation/AnimCurveTypes.h"
#include "Animation/AnimData/AnimDataModel.h"
#include "AnimationUtils.h"
#include "Styling/AppStyle.h" // 替换 EditorStyle
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Misc/MessageDialog.h"
#include "Misc/Paths.h"
#include "UObject/SoftObjectPath.h"
#include "Framework/Application/SlateApplication.h"




#define LOCTEXT_NAMESPACE "FAnimBatchExporterModule"

// --- Commands Implementation ---

void FAnimBatchExporterCommands::RegisterCommands()
{
    UI_COMMAND(OpenExporterWindow, "Anim Batch Exporter", "Open Animation Batch Exporter Window", EUserInterfaceActionType::Button, FInputChord());
}

// --- Module Implementation ---

void FAnimBatchExporterModule::StartupModule()
{
    FAnimBatchExporterCommands::Register();

    PluginCommands = MakeShareable(new FUICommandList);
    PluginCommands->MapAction(
        FAnimBatchExporterCommands::Get().OpenExporterWindow,
        FExecuteAction::CreateRaw(this, &FAnimBatchExporterModule::OnOpenExporterWindow),
        FCanExecuteAction());

    RegisterMenus();
}

void FAnimBatchExporterModule::ShutdownModule()
{
    FAnimBatchExporterCommands::Unregister();
}

void FAnimBatchExporterModule::RegisterMenus()
{
    FLevelEditorModule& LevelEditorModule = FModuleManager::LoadModuleChecked<FLevelEditorModule>("LevelEditor");

    TSharedPtr<FExtender> MenuExtender = MakeShareable(new FExtender());
    MenuExtender->AddMenuExtension(
        "WindowLayout",
        EExtensionHook::After,
        PluginCommands,
        FMenuExtensionDelegate::CreateLambda([this](FMenuBuilder& Builder)
            {
                Builder.AddMenuEntry(FAnimBatchExporterCommands::Get().OpenExporterWindow);
            }));

    LevelEditorModule.GetMenuExtensibilityManager()->AddExtender(MenuExtender);
}

void FAnimBatchExporterModule::OnOpenExporterWindow()
{
    TSharedRef<SWindow> ExportWindow = SNew(SWindow)
        .Title(LOCTEXT("AnimBatchExporterTitle", "Animation Batch Exporter"))
        .ClientSize(FVector2D(600, 450))
        .SupportsMinimize(false)
        .SupportsMaximize(false);

    ExportWindow->SetContent(
        SNew(SAnimBatchExportDialog)
            .ExportCallback_Raw(this, &FAnimBatchExporterModule::BatchExportAnimClips)
    );

    if (FGlobalTabmanager::Get()->GetRootWindow().IsValid())
    {
        FSlateApplication::Get().AddWindowAsNativeChild(ExportWindow, FGlobalTabmanager::Get()->GetRootWindow().ToSharedRef());
    }
    else
    {
        FSlateApplication::Get().AddWindow(ExportWindow);
    }
}

void FAnimBatchExporterModule::CopyRawAnimationData(IAnimationDataController& TargetController, const IAnimationDataModel& SourceModel, int32 StartFrame, int32 EndFrame)
{
    //// 复制骨骼关键帧
    //const TArray<FBoneAnimationTrack>& BoneTracks = SourceModel.GetBoneAnimationTracks();
    //for (const FBoneAnimationTrack& BoneTrack : BoneTracks)
    //{
    //    const FName& BoneName = BoneTrack.Name;
    //    const FRawAnimSequenceTrack& SourceTrack = BoneTrack.InternalTrackData;

    //    TArray<FVector3f> NewPosKeys;
    //    TArray<FQuat4f> NewRotKeys;
    //    TArray<FVector3f> NewScaleKeys;

    //    // 从StartFrame到EndFrame复制关键帧
    //    for (int32 Index = StartFrame; Index <= EndFrame; ++Index)
    //    {
    //        if (SourceTrack.PosKeys.IsValidIndex(Index) &&
    //            SourceTrack.RotKeys.IsValidIndex(Index) &&
    //            SourceTrack.ScaleKeys.IsValidIndex(Index))
    //        {
    //            NewPosKeys.Add(SourceTrack.PosKeys[Index]);
    //            NewRotKeys.Add(SourceTrack.RotKeys[Index]);
    //            NewScaleKeys.Add(SourceTrack.ScaleKeys[Index]);
    //        }
    //    }

    //    // 更新目标骨骼轨迹关键帧（EndFrame+1为闭区间）
    //    TargetController.UpdateBoneTrackKeys(
    //        BoneName,
    //        FInt32Range(StartFrame, EndFrame + 1),
    //        NewPosKeys,
    //        NewRotKeys,
    //        NewScaleKeys
    //    );
    //}

    //// 复制Float曲线
    //const TArray<FFloatCurve>& FloatCurves = SourceModel.GetFloatCurves();
    //for (const FFloatCurve& Curve : FloatCurves)
    //{
    //    const FName& CurveName = Curve.GetName();

    //    // 获取原曲线关键帧数据
    //    TArray<float> Times;
    //    TArray<float> Values;
    //    Curve.GetKeys(Times, Values);

    //    TArray<float> NewTimes;
    //    TArray<float> NewValues;

    //    // 过滤选中时间范围内的关键帧，并重定位时间
    //    for (int32 i = 0; i < Times.Num(); ++i)
    //    {
    //        if (Times[i] >= StartFrame && Times[i] <= EndFrame)
    //        {
    //            NewTimes.Add(Times[i] - StartFrame); // 重新归零时间轴
    //            NewValues.Add(Values[i]);
    //        }
    //    }

    //    // 如果目标没有该曲线，需要先添加
    //    TargetController.AddCurve(CurveName.ToString(), false);

    //    // 添加关键帧到目标曲线
    //    for (int32 i = 0; i < NewTimes.Num(); ++i)
    //    {
    //        TargetController.AddFloatCurveKey(CurveName.DisplayName, NewTimes[i], NewValues[i]);
    //    }
    //}
}

void FAnimBatchExporterModule::BatchExportAnimClips(const FString& AnimPath, const FString& SkeletonPath, const FString& OutputFolder, const FAnimBatchFrameRangeArray& FrameRanges)
{
    UAnimSequence* SourceAnim = Cast<UAnimSequence>(StaticLoadObject(UAnimSequence::StaticClass(), nullptr, *AnimPath));
    USkeleton* Skeleton = Cast<USkeleton>(StaticLoadObject(USkeleton::StaticClass(), nullptr, *SkeletonPath));

    if (!SourceAnim || !Skeleton)
    {
        FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("InvalidAssets", "Invalid AnimSequence or Skeleton asset path."));
        return;
    }

    IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
    const FFrameRate FrameRate = SourceAnim->GetSamplingFrameRate();
    const IAnimationDataModel* SourceModel = SourceAnim->GetDataModel();

    for (const auto& Range : FrameRanges)
    {
        int32 StartFrame = Range.Get<0>();
        int32 EndFrame = Range.Get<1>();
        FString ClipName = Range.Get<2>();

        // 1. 创建资源
        UAnimSequenceFactory* Factory = NewObject<UAnimSequenceFactory>();
        Factory->TargetSkeleton = Skeleton;
        UObject* NewAsset = AssetTools.CreateAsset(ClipName, OutputFolder, UAnimSequence::StaticClass(), Factory);
        UAnimSequence* NewAnim = Cast<UAnimSequence>(NewAsset);
        if (!NewAnim) continue;

        IAnimationDataController& Controller = NewAnim->GetController();
        Controller.OpenBracket(FText::FromString("Exporting Clip"));
        Controller.InitializeModel();
        Controller.SetFrameRate(FrameRate);

        TArray<FName> BoneTrackNames;
        SourceModel->GetBoneTrackNames(BoneTrackNames);

        int32 TotalExportedFrames = 0;

        // 2. 遍历骨骼轨道
        for (const FName& BoneName : BoneTrackNames)
        {
            // 使用最通用的 GetBoneTrackTransforms (UE5.1 - 5.4 通用)
            TArray<FTransform> SourceTransforms;
            SourceModel->GetBoneTrackTransforms(BoneName, SourceTransforms);

            TArray<FVector3f> CP;
            TArray<FQuat4f> CR;
            TArray<FVector3f> CS;

            // 3. 裁剪关键帧
            for (int32 i = StartFrame; i <= EndFrame; ++i)
            {
                if (SourceTransforms.IsValidIndex(i))
                {
                    const FTransform& T = SourceTransforms[i];
                    CP.Add((FVector3f)T.GetLocation());
                    CR.Add((FQuat4f)T.GetRotation());
                    CS.Add((FVector3f)T.GetScale3D());
                }
            }

            if (CP.Num() > 0)
            {
                Controller.AddBoneCurve(BoneName);
                Controller.SetBoneTrackKeys(BoneName, CP, CR, CS);
                TotalExportedFrames = CP.Num(); // 记录导出的有效帧数
            }
        }

        // 4. 设置时长（基于实际导出的帧数）
        if (TotalExportedFrames > 0)
        {
            double Dur = (double)(TotalExportedFrames - 1) / FrameRate.AsDecimal();
            Controller.SetPlayLength(FMath::Max(0.001, Dur));
        }

        Controller.NotifyPopulated();
        Controller.CloseBracket();

        NewAnim->Modify();
        NewAnim->PostEditChange();
    }

    FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("ExportComplete", "Animation batch export complete."));
}

// --- SAnimBatchExportDialog Implementation ---

void SAnimBatchExportDialog::Construct(const FArguments& InArgs)
{
    OnExportCallback = InArgs._ExportCallback;

    ChildSlot
        [
            SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().Padding(10)
                [
                    SNew(STextBlock).Text(LOCTEXT("LabelAnim", "Source Anim Path:"))
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(10, 0)
                [
                    SAssignNew(AnimAssetPathBox, SEditableTextBox).Text(FText::FromString(TEXT("/Game/")))
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(10)
                [
                    SNew(STextBlock).Text(LOCTEXT("LabelSkel", "Skeleton Path:"))
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(10, 0)
                [
                    SAssignNew(SkeletonAssetPathBox, SEditableTextBox).Text(FText::FromString(TEXT("/Game/")))
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(10)
                [
                    SNew(STextBlock).Text(LOCTEXT("LabelRange", "Ranges (Start-End:Name):"))
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(10, 0)
                [
                    SAssignNew(FrameRangesBox, SEditableTextBox).HintText(LOCTEXT("Hint", "0-30:Run,31-60:Jump"))
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(10, 20)
                [
                    SNew(SButton)
                        .HAlign(HAlign_Center)
                        .Text(LOCTEXT("BtnExport", "Start Batch Export"))
                        .OnClicked(this, &SAnimBatchExportDialog::OnExportClicked)
                ]
        ];
}

FReply SAnimBatchExportDialog::OnExportClicked()
{
    TArray<TTuple<int32, int32, FString>> ParsedRanges;
    FString RawText = FrameRangesBox->GetText().ToString();
    TArray<FString> Tokens;
    RawText.ParseIntoArray(Tokens, TEXT(","), true);

    for (const FString& Token : Tokens)
    {
        FString RangePart, NamePart;
        if (Token.Split(TEXT(":"), &RangePart, &NamePart))
        {
            FString StartS, EndS;
            if (RangePart.Split(TEXT("-"), &StartS, &EndS))
            {
                ParsedRanges.Add(MakeTuple(FCString::Atoi(*StartS), FCString::Atoi(*EndS), NamePart));
            }
        }
    }

    if (OnExportCallback.IsBound())
    {
        OnExportCallback.Execute(
            AnimAssetPathBox->GetText().ToString(),
            SkeletonAssetPathBox->GetText().ToString(),
            TEXT("/Game/ExportedAnims"), // 默认路径
            ParsedRanges
        );
    }

    return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FAnimBatchExporterModule, AnimBatchExporter)
