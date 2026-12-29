#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HuntWatchCam.generated.h"

/** The view of a player who is caged or out: it follows somebody else, and the mouse turns it around them. */
UCLASS()
class AWatchCam : public AActor
{
	GENERATED_BODY()
public:
	AWatchCam();
	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& Out) override;
	void Follow(AActor* Who) { if (Who != Subject.Get()) { Subject = Who; bJump = true; } }
private:
	TWeakObjectPtr<AActor> Subject;
	FVector Middle = FVector::ZeroVector;
	float Far = 400.f;
	bool bJump = true;
};
