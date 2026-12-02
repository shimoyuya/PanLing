// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/AttributeComponent.h"

UAttributeComponent::UAttributeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

}

void UAttributeComponent::BeginPlay()
{
	Super::BeginPlay();

}

void UAttributeComponent::ReceiveDamage(float Damage)
{
	Health = FMath::Clamp(Health - Damage, 0.f, MaxHealth);
}

void UAttributeComponent::AddHealth(float Value)
{
	Health = FMath::Clamp(Health + Value, 0.f, MaxHealth);
}

void UAttributeComponent::UseStamina(float StaminaCosrt)
{
	Stamina = FMath::Clamp(Stamina - StaminaCosrt, 0.f, MaxStamina);
}

void UAttributeComponent::ResetAttributes()
{
	Health = MaxHealth;
	Stamina = MaxStamina;
}

float UAttributeComponent::GetHealthPercent()
{
	return Health / MaxHealth;
}

float UAttributeComponent::GetStaminaPercent()
{
	return Stamina / MaxStamina;
}

bool UAttributeComponent::IsAlive()
{
	return Health > 0.f;
}

void UAttributeComponent::RegenStamina(float DeltaTime)
{
	Stamina = FMath::Clamp(Stamina + StaminaRegenRate * DeltaTime, 0.f, MaxStamina);
}