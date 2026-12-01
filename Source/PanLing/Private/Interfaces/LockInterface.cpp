// Fill out your copyright notice in the Description page of Project Settings.


#include "Interfaces/LockInterface.h"

// Add default functionality here for any ILockInterface functions that are not pure virtual.

FVector ILockInterface::GetLockTargetLocation()
{
    return FVector();
}

void ILockInterface::ShowLockedWidget()
{
}

void ILockInterface::HideLockedWidget()
{
}