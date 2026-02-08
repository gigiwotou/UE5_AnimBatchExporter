#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "Framework/Commands/Commands.h"
#include "Framework/Commands/UICommandList.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Styling/AppStyle.h"

typedef TArray<TTuple<int32, int32, FString>> FAnimBatchFrameRangeArray;
// Define the delegate type for the export callback
DECLARE_DELEGATE_FourParams(FOnExportClicked, const FString&, const FString&, const FString&, const FAnimBatchFrameRangeArray&);

/** 菜单命令定义 */
class FAnimBatchExporterCommands : public TCommands<FAnimBatchExporterCommands>
{
public:
	FAnimBatchExporterCommands()
		: TCommands<FAnimBatchExporterCommands>(
			TEXT("AnimBatchExporter"),
			NSLOCTEXT("Contexts", "AnimBatchExporter", "Animation Batch Exporter"),
			NAME_None,
			FAppStyle::GetAppStyleSetName())
	{
	}

	virtual void RegisterCommands() override;
	TSharedPtr<FUICommandInfo> OpenExporterWindow;
};

/** 插件主模块 */
class FAnimBatchExporterModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void RegisterMenus();
	void OnOpenExporterWindow();
	void CopyRawAnimationData(IAnimationDataController& TargetController, const IAnimationDataModel& SourceModel, int32 StartFrame,	 int32 EndFrame);

	/** 实现批量动画片段导出核心函数 */
	// Note: Removed 'const' from TArray to match delegate signature if needed, or keep consistent
	//void BatchExportAnimClips(FString AnimPath, FString SkeletonPath, FString OutputFolder, TArray<TTuple<int32, int32, FString>> FrameRanges);
	void BatchExportAnimClips(const FString& AnimPath, const FString& SkeletonPath, const FString& OutputFolder, const FAnimBatchFrameRangeArray& FrameRanges);
	TSharedPtr<FUICommandList> PluginCommands;
};

/** Slate弹窗，用于输入参数 */
class SAnimBatchExportDialog : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SAnimBatchExportDialog) {}
		// 3. Define the event. This creates the .ExportCallback_Raw() function
		SLATE_EVENT(FOnExportClicked, ExportCallback)
	SLATE_END_ARGS()

	/**
	 * Standard Slate Construct.
	 * Note: TFunction replaced by SLATE_EVENT for compatibility with SNew()
	 */
	void Construct(const FArguments& InArgs);

private:
	TSharedPtr<class SEditableTextBox> AnimAssetPathBox;
	TSharedPtr<class SEditableTextBox> SkeletonAssetPathBox;
	TSharedPtr<class SEditableTextBox> OutputFolderBox;
	TSharedPtr<class SEditableTextBox> FrameRangesBox;

	FOnExportClicked OnExportCallback;

	FReply OnExportClicked();
};
