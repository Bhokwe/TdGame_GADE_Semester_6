#include "TdPlayerController.h"
#include "TdPawn.h"
#include "TdGameMode.h"
#include "Actors/TdClickable.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

ATdPlayerController::ATdPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
	DefaultMouseCursor = EMouseCursor::Default;
}

void ATdPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Sub = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			if (MappingContext)
			{
				Sub->AddMappingContext(MappingContext, 0);
			}
		}
	}
}

void ATdPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent))
	{
		if (ClickAction)
		{
			EIC->BindAction(ClickAction, ETriggerEvent::Started, this, &ATdPlayerController::HandleClick);
		}
		if (PauseAction)
		{
			EIC->BindAction(PauseAction, ETriggerEvent::Started, this, &ATdPlayerController::HandlePause);
		}
		if (PanAction)
		{
			EIC->BindAction(PanAction, ETriggerEvent::Triggered, this, &ATdPlayerController::HandlePan);
		}
	}
}

void ATdPlayerController::HandleClick(const FInputActionValue& Value)
{
	(void)Value;

	// TODO: You write this.
	// 1. Convert mouse to world: GetHitResultUnderCursor(ECC_Visibility, false, Hit).
	// 2. If Hit.GetActor() implements ITdClickable, call OnClickedByPlayer(this).
	//    Defender slots implement that interface.
	// 3. Optional hover: on tick, if the actor is a slot, highlight; if you hit a Path
	//    cell instead, show a deny cursor. Paths are not clickable because they have
	//    no slot actor — that is how the brief's "cannot place on the path" is enforced.
}

void ATdPlayerController::HandlePause(const FInputActionValue& Value)
{
	(void)Value;
	if (ATdGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ATdGameMode>() : nullptr)
	{
		const bool bNowPaused = UGameplayStatics::IsGamePaused(this);
		GM->SetPausedMatch(!bNowPaused);
	}
}

void ATdPlayerController::HandlePan(const FInputActionValue& Value)
{
	if (ATdPawn* ControlledPawn = Cast<ATdPawn>(GetPawn()))
	{
		ControlledPawn->Pan(Value.Get<FVector2D>());
	}
}
