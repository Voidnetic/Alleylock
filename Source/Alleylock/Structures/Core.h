#pragma once

#include "CoreMinimal.h"
#include "Structures/Structure.h"
#include "Core.generated.h"

/**
 * A team's core (the final tower on the core spot). Like every structure it
 * can only be damaged once all of its team's towers in front are destroyed;
 * destroying it ends the match and the other team wins.
 *
 * OOP: POLYMORPHISM. Overrides HandleDestroyed() to tell the game mode the
 * match is over. AStructure's death code calls it without knowing it is a core.
 */
UCLASS()
class ALLEYLOCK_API ACore : public AStructure
{
	GENERATED_BODY()

public:
	ACore();

protected:
	virtual void HandleDestroyed(AActor* Killer) override;
};
