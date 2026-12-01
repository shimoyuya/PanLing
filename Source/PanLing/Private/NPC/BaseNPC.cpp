// Fill out your copyright notice in the Description page of Project Settings.


#include "NPC/BaseNPC.h"
#include "Components/SphereComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "Interfaces/InteractInterface.h"

ABaseNPC::ABaseNPC()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->SetupAttachment(GetRootComponent());

	InteractWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("InteractWidget"));
	InteractWidget->SetupAttachment(GetRootComponent());
	InteractWidget->SetVisibility(false);
}

void ABaseNPC::BeginPlay()
{
	Super::BeginPlay();

	Sphere->OnComponentBeginOverlap.AddDynamic(this, &ABaseNPC::SphereBeginOverlap);
	Sphere->OnComponentEndOverlap.AddDynamic(this, &ABaseNPC::SphereEndOverlap);
}

void ABaseNPC::SphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	IInteractInterface* InteractInterface = Cast<IInteractInterface>(OtherActor);
	if (InteractInterface)
	{
		InteractInterface->Interact(this);
		SetWidgetVisibility(InteractWidget, true);
	}
}

void ABaseNPC::SphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	IInteractInterface* InteractInterface = Cast<IInteractInterface>(OtherActor);
	if (InteractInterface)
	{
		// 传入离开的 NPC，由角色判断是否结束对话，避免把 OverlappingNPC 直接清空
		InteractInterface->InteractEnd(this);
		SetWidgetVisibility(InteractWidget, false);
	}
}

void ABaseNPC::SetWidgetVisibility(UWidgetComponent* Widget, bool Visibility)
{
	if (Widget)
	{
		Widget->SetVisibility(Visibility);
	}
}

void ABaseNPC::PlayDialoguekMontage()
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && DialogueMontage)
	{
		AnimInstance->Montage_Play(DialogueMontage);
	}
}

void ABaseNPC::StopDialoguekMontage()
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && DialogueMontage)
	{
		AnimInstance->Montage_Stop(0.25f, DialogueMontage);
	}
}
