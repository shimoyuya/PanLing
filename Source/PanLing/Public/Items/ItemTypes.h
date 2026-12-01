#pragma once

UENUM(BlueprintType)
enum class EItemType : uint8
{
	EIT_Common UMETA(DisplayName = "Common"),
	EIT_Weapon UMETA(DisplayName = "Weapon"),
	EIT_Consume  UMETA(DisplayName = "Consume")
};