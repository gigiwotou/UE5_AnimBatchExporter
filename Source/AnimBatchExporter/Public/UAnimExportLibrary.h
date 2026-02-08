#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Animation/AnimSequence.h"
#include "AnimExportLibrary.generated.h"

USTRUCT(BlueprintType)
struct FAnimClipRange {
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 StartFrame = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 EndFrame = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString ClipName;
};

UCLASS(){
class ANIMBATCHEXPORTER_API UAnimExportLibrary : public UBlueprintFunctionLibrary 
{

	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "AnimBatch")
	static void BatchExportAnimClips(UAnimSequence* SourceAnim, USkeleton* Skeleton, FString OutputFolder, TArray<FAnimClipRange> FrameRanges);
};
