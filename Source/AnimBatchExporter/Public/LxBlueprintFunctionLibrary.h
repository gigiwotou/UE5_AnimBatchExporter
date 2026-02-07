// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Animation/AnimSequence.h" // Add this to ensure UAnimSequence is known
#include "LxBlueprintFunctionLibrary.generated.h"

UCLASS()
class ANIMBATCHEXPORTER_API ULxBlueprintFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Animation|ClipAnim")
	static void ClipAnimAsset(UAnimSequence* anim, int startFrame, int endFrame);
};

