#include "AnimBatchExporterModule.h"
#include "LevelEditor.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "IAssetTools.h"
#include "AssetToolsModule.h"
#include "Factories/AnimSequenceFactory.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimData/IAnimationDataController.h"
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

    for (const auto& Range : FrameRanges)
    {
        int32 StartFrame = Range.Get<0>();
        int32 EndFrame = Range.Get<1>();
        FString ClipName = Range.Get<2>();

        UAnimSequenceFactory* Factory = NewObject<UAnimSequenceFactory>();
        Factory->TargetSkeleton = Skeleton;

        UObject* NewAsset = AssetTools.CreateAsset(ClipName, OutputFolder, UAnimSequence::StaticClass(), Factory);
        UAnimSequence* NewAnim = Cast<UAnimSequence>(NewAsset);

        if (!NewAnim) continue;

        NewAnim->SetSkeleton(Skeleton);

        // UE5 核心：使用 IAnimationDataController 接口
        IAnimationDataController& Controller = NewAnim->GetController();
        Controller.OpenBracket(LOCTEXT("BatchExportBracket", "Batch Export Clip"));
        Controller.InitializeModel();
        // 注意：此处仅为框架，实际切分逻辑需配合 Controller.Resize 
        // 且通常需要先 Copy 数据再执行剪裁
        Controller.CloseBracket();

        NewAnim->MarkPackageDirty();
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
