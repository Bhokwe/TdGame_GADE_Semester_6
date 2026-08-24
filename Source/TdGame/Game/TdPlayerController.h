#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TdPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

UCLASS()
class TDGAME_API ATdPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ATdPlayerController();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Td|Input")
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Td|Input")
	TObjectPtr<UInputAction> ClickAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Td|Input")
	TObjectPtr<UInputAction> PauseAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Td|Input")
	TObjectPtr<UInputAction> PanAction;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	void HandleClick(const FInputActionValue& Value);
	void HandlePause(const FInputActionValue& Value);
	void HandlePan(const FInputActionValue& Value);
};
