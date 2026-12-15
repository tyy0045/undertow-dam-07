#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "UndertowBakeCommandlet.generated.h"

UCLASS()
class UUndertowBakeCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UUndertowBakeCommandlet();
    virtual int32 Main(const FString& Params) override;
};
