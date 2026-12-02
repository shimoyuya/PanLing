// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

/**
 * 敌人行为树 / 黑板使用的键名约定。
 *
 * 需要在 BB_Enemy 中建立**同名**键：
 * - TargetActor          : Object（Actor）—— 当前战斗目标
 * - FinalTargetLocation  : Vector          —— 玩家消失（被墙挡住/超出视野）的最后位置，供搜索分支使用
 * - PatrolTarget         : Object（Actor）—— 当前巡逻点（无战斗目标时由服务维护）
 * - DistanceToTarget     : Float          —— 与目标的距离（没有目标时为 FLT_MAX）
 * - CanAttack            : Bool           —— 当前是否允许发起攻击（已在攻击距离内且不在攻击/受击/死亡）
 * - EnemyState           : Enum           —— EEnemyState 的数值
 * - IsDead               : Bool           —— 是否已死亡
 *
 * 服务 UBService_UpdateCombat 负责写入这些键，任务 UBTTask_Attack 负责消费 CanAttack/TargetActor。
 */
namespace EnemyBlackboardKeys
{
	inline const FName TargetActor(TEXT("TargetActor"));

	/**
	 * 最后目击位置（Vector 键）：
	 * 视觉被墙挡住或超出 LoseSightRadius 时写入玩家消失的位置；重新看见玩家时写入
	 * FAISystem::InvalidLocation 使其 “Is Set” 为 false。
	 */
	inline const FName FinalTargetLocation(TEXT("FinalTargetLocation"));
	inline const FName PatrolTarget(TEXT("PatrolTarget"));
	inline const FName DistanceToTarget(TEXT("DistanceToTarget"));
	inline const FName CanAttack(TEXT("CanAttack"));
	inline const FName EnemyState(TEXT("EnemyState"));
	inline const FName IsDead(TEXT("IsDead"));
}
