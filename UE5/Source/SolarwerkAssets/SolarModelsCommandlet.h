#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "SolarModelsCommandlet.generated.h"

// Editor-only builder for the original workwear, delivery worker and landscape assets.
UCLASS()
class USolarModelsCommandlet final : public UCommandlet
{
    GENERATED_BODY()
public:
    USolarModelsCommandlet();
    virtual int32 Main(const FString& Params) override;
};
