// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PLGYGameFlowSubsystem.generated.h"

/**
 * 关卡流程状态（GameInstance 级）。
 *
 * 控制“关卡开始时是否显示开始菜单”：
 * - 首次启动默认请求显示；
 * - 死亡后重开关卡不会显示（请求已被消费）；
 * - 暂停菜单点“返回开始界面”时调用 RequestStartMenu，再重载关卡即可重新显示。
 */
UCLASS()
class PANLING_API UPLGYGameFlowSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** 任意 WorldContext 对象获取 */
	UFUNCTION(BlueprintCallable, Category = "GameFlow", meta = (WorldContext = "WorldContextObject"))
	static UPLGYGameFlowSubsystem* Get(const UObject* WorldContextObject);

	/** 请求下一次关卡开始时显示开始菜单 */
	UFUNCTION(BlueprintCallable, Category = "GameFlow")
	void RequestStartMenu();

	/** 取出并清除请求（由 PlayerController 在关卡开始时调用） */
	bool ConsumeStartMenuRequest();

private:
	bool bStartMenuRequested = true;
};
