#include "OWDCharacterCreatorStudio.h"
#include "OWDCharacter.h"
#include "OWDCharacterAppearanceComponent.h"
#include "OWDPlayerController.h"
#include "OWDSaveSubsystem.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameInstance.h"

AOWDCharacterCreatorStudio::AOWDCharacterCreatorStudio()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	CharacterStandPoint = CreateDefaultSubobject<USceneComponent>(TEXT("CharacterStandPoint"));
	CharacterStandPoint->SetupAttachment(Root);

	StudioSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("StudioSpringArm"));
	StudioSpringArm->SetupAttachment(CharacterStandPoint);
	StudioSpringArm->TargetArmLength = 240.0f;
	StudioSpringArm->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
	StudioSpringArm->SetRelativeRotation(FRotator(-4.0f, 180.0f, 0.0f));
	StudioSpringArm->bDoCollisionTest = false;

	StudioCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("StudioCamera"));
	StudioCamera->SetupAttachment(StudioSpringArm, USpringArmComponent::SocketName);
}

void AOWDCharacterCreatorStudio::GetInteractionOptions_Implementation(AActor* Interactor, TArray<FOWDInteractionOption>& OutOptions) const
{
	FOWDInteractionOption Opt;
	Opt.ActionId = TEXT("OpenCreatorStudio");
	Opt.DisplayLabel = NSLOCTEXT("OWD", "OpenCreatorStudio", "Personnaliser le personnage & vetements");
	OutOptions.Add(Opt);
}

bool AOWDCharacterCreatorStudio::ExecuteInteraction_Implementation(AActor* Interactor, FName ActionId)
{
	if (ActionId != TEXT("OpenCreatorStudio"))
	{
		return false;
	}

	if (AOWDCharacter* Char = Cast<AOWDCharacter>(Interactor))
	{
		return OpenStudio(Char);
	}
	return false;
}

FVector AOWDCharacterCreatorStudio::GetInteractionPromptLocation_Implementation() const
{
	return CharacterStandPoint->GetComponentLocation() + FVector(0.0f, 0.0f, 150.0f);
}

bool AOWDCharacterCreatorStudio::OpenStudio(AOWDCharacter* Character)
{
	if (!Character)
	{
		return false;
	}

	ActiveCharacter = Character;
	SavedPreStudioTransform = Character->GetActorTransform();

	if (UOWDCharacterAppearanceComponent* Appearance = Character->GetAppearanceComponent())
	{
		SnapshotBeforeEdit = Appearance->GetAppearanceData();
	}

	Character->SetActorTransform(CharacterStandPoint->GetComponentTransform(), false, nullptr, ETeleportType::TeleportPhysics);

	if (AOWDPlayerController* PC = Cast<AOWDPlayerController>(Character->GetController()))
	{
		PC->SwitchInputContext(EOWDInputModeContext::CharacterCreator);
		PC->SetViewTargetWithBlend(this, 0.55f, EViewTargetBlendFunction::VTBlend_Cubic);
	}

	SetCameraFocus(EOWDCreatorCameraFocus::FullBody);
	OnStudioOpened.Broadcast(Character);
	return true;
}

void AOWDCharacterCreatorStudio::CloseStudio(bool bSaveChanges)
{
	AOWDCharacter* Char = ActiveCharacter.Get();
	if (!Char)
	{
		return;
	}

	if (UOWDCharacterAppearanceComponent* Appearance = Char->GetAppearanceComponent())
	{
		if (bSaveChanges)
		{
			if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
			{
				if (UOWDSaveSubsystem* SaveSys = GI->GetSubsystem<UOWDSaveSubsystem>())
				{
					if (UOWDSaveGame* Save = SaveSys->GetCurrentSave())
					{
						Save->CharacterAppearance = Appearance->GetAppearanceData();
						SaveSys->SaveGame();
					}
				}
			}
		}
		else
		{
			Appearance->ApplyAppearanceData(SnapshotBeforeEdit);
		}
	}

	Char->SetActorTransform(SavedPreStudioTransform, false, nullptr, ETeleportType::TeleportPhysics);

	if (AOWDPlayerController* PC = Cast<AOWDPlayerController>(Char->GetController()))
	{
		PC->SetViewTargetWithBlend(Char, 0.5f, EViewTargetBlendFunction::VTBlend_Cubic);
		PC->SwitchInputContext(EOWDInputModeContext::OnFoot);
	}

	ActiveCharacter.Reset();
	OnStudioClosed.Broadcast(Char);
}

void AOWDCharacterCreatorStudio::SetCameraFocus(EOWDCreatorCameraFocus Focus)
{
	switch (Focus)
	{
	case EOWDCreatorCameraFocus::FullBody:
		StudioSpringArm->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
		StudioSpringArm->TargetArmLength = 240.0f;
		break;
	case EOWDCreatorCameraFocus::FaceCloseUp:
		StudioSpringArm->SetRelativeLocation(FVector(0.0f, 0.0f, 162.0f));
		StudioSpringArm->TargetArmLength = 75.0f;
		break;
	case EOWDCreatorCameraFocus::UpperBody:
		StudioSpringArm->SetRelativeLocation(FVector(0.0f, 0.0f, 130.0f));
		StudioSpringArm->TargetArmLength = 135.0f;
		break;
	case EOWDCreatorCameraFocus::LowerBody:
		StudioSpringArm->SetRelativeLocation(FVector(0.0f, 0.0f, 65.0f));
		StudioSpringArm->TargetArmLength = 145.0f;
		break;
	case EOWDCreatorCameraFocus::Shoes:
		StudioSpringArm->SetRelativeLocation(FVector(0.0f, 0.0f, 22.0f));
		StudioSpringArm->TargetArmLength = 95.0f;
		break;
	}
}

void AOWDCharacterCreatorStudio::RotateCharacterPreview(float DeltaYaw)
{
	if (AOWDCharacter* Char = ActiveCharacter.Get())
	{
		Char->AddActorWorldRotation(FRotator(0.0f, DeltaYaw, 0.0f));
	}
}

bool AOWDCharacterCreatorStudio::PurchaseAndEquipItem(UOWDCharacterItemDataAsset* ItemAsset)
{
	AOWDCharacter* Char = ActiveCharacter.Get();
	if (!Char || !ItemAsset)
	{
		return false;
	}

	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UOWDSaveSubsystem* SaveSys = GI ? GI->GetSubsystem<UOWDSaveSubsystem>() : nullptr;
	if (SaveSys && SaveSys->GetCurrentSave())
	{
		UOWDSaveGame* Save = SaveSys->GetCurrentSave();
		const FPrimaryAssetId ItemId = ItemAsset->GetPrimaryAssetId();
		if (!Save->UnlockedCharacterItems.Contains(ItemId))
		{
			if (!SaveSys->SpendCurrency(ItemAsset->Price))
			{
				return false;
			}
			Save->UnlockedCharacterItems.Add(ItemId);
		}
	}

	if (UOWDCharacterAppearanceComponent* Appearance = Char->GetAppearanceComponent())
	{
		return Appearance->EquipItem(ItemAsset);
	}
	return false;
}
