#pragma once

#include "CoreMinimal.h"
#include "Engine/GameViewportClient.h"
#include "StationViewport.generated.h"

UCLASS()
class UStationViewport : public UGameViewportClient
{
    GENERATED_BODY()
public:
    virtual void Draw(FViewport* InViewport,FCanvas* SceneCanvas) override;
private:
    UPROPERTY(Transient) TObjectPtr<UCanvas> TipSurface;
    void DrawInteraction(UCanvas* Canvas);
    FString LastCue;
    uint32 Session=0, Learned=0, Assists=0;
    bool FirstLesson=false, Requested=false;
    float ChangedAt=0, PreviousRequest=0;
};
