#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HuntLoading.generated.h"

/** Shows the loading screen, with a tip, whenever a map is opened. */
UCLASS()
class UHuntLoading : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
private:
	void Show(const FString& Map);
	int32 Tip = 0;
};
