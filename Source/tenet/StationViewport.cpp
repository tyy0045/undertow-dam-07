#include "StationViewport.h"
#include "Undertow.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"

// This layer holds a single short-lived, world-anchored interaction tip.
// It is deliberately independent of the persistent clock, health and tape.
void UStationViewport::Draw(FViewport* InViewport,FCanvas* SceneCanvas)
{
    Super::Draw(InViewport,SceneCanvas);
    if(!InViewport || !SceneCanvas || GUsingNullRHI) return;
    if(!TipSurface) TipSurface=NewObject<UCanvas>(this);
    const auto Size=InViewport->GetSizeXY();
    TipSurface->Init(Size.X,Size.Y,nullptr,SceneCanvas);
    TipSurface->Update();
    DrawInteraction(TipSurface);
    TipSurface->Canvas=nullptr;
    SceneCanvas->Flush_GameThread();
}

void UStationViewport::DrawInteraction(UCanvas* Canvas)
{
    auto* PC=GetWorld()?GetWorld()->GetFirstPlayerController():nullptr;
    const auto* G=PC?Cast<AUndertow>(PC->GetPawn()):nullptr;
    if(!G || !Canvas || !Canvas->SizeX || !Canvas->SizeY || G->bPausedUT || G->bWin || G->bDead ||
        G->bTitle || G->bOpening || G->Transition>0 || G->BridgeFilm>0 ||
        (G->LevelNo==5 && !G->bRoute && G->Finale.Cinema()))
    {
        LastCue.Reset();
        return;
    }
    if(Session!=G->SessionUT)
    {
        Session=G->SessionUT; Learned=Assists=0; LastCue.Reset(); PreviousRequest=0;
    }
    const auto Tip=G->SceneTip();
    const bool Ask=G->TipRecall>PreviousRequest+.03f;
    PreviousRequest=G->TipRecall;
    if(Tip.Text.IsEmpty() || (G->LevelNo==5 && !G->bRoute && G->Finale.Survey>0))
    {
        LastCue.Reset();
        return;
    }
    const float Time=G->WorldTick;
    const int32 N=G->LevelNo;
    // Teach a control at its first playable example. Returning to the object,
    // changing times, standing still or failing a jump cannot re-arm it.
    int32 Lesson=0;
    if(!G->bDuet)
    {
        if(N==1 && !G->bRoute && !G->Calibrated && Tip.Key==TEXT("左键")) Lesson=1;
        if(N==1 && !G->bRoute && G->Calibrated==1 && Tip.Key==TEXT("F")) Lesson=2;
        if(N==1 && G->bRoute && !G->RunNode && Tip.Key.Contains(TEXT("Shift"))) Lesson=3;
        if(N==1 && G->bRoute && !G->bTrainingJump && Tip.Key==TEXT("空格")) Lesson=4;
        if(N==2 && !G->bRoute && !G->bBottle) Lesson=5;
        if(N==2 && !G->bRoute && G->bReverse && Tip.Key.Contains(TEXT("左键")) &&
            !G->Tiles.ContainsByPredicate([](const FPoolTile& Tile){return Tile.Cold;})) Lesson=6;
        if(N==3 && G->bRoute && Tip.Key.Contains(TEXT("Ctrl"))) Lesson=7;
        if(N==3 && !G->bRoute && G->Swarm==1 && G->Threat()) Lesson=8;
        if(N==4 && !G->bRoute && !G->bReverse && !G->GatePractice.Contacts) Lesson=9;
        if(N==4 && !G->bRoute && G->GatePractice.Contacts==2 && !G->bReverse) Lesson=10;
        if(N==5 && G->bRoute && Tip.Key==TEXT("F")) Lesson=11;
    }
    const bool Boss=N==5 && !G->bRoute;
    const bool New=LastCue!=Tip.Text || ChangedAt>Time;
    if(New)
    {
        LastCue=Tip.Text; ChangedAt=Time;
        Requested=false;
        FirstLesson=Lesson && !(Learned & (1u<<Lesson));
        if(FirstLesson) Learned|=1u<<Lesson;
    }
    if(Ask) Requested=true;
    const float Age=Time-ChangedAt;
    // A single rescue per distinct puzzle if the player really stalls.
    // Traversal, forks and the jump never receive automatic follow-ups.
    const int32 Section=Boss?G->Finale.Act*3+int(G->bReverse):
        N==4?(G->bRoute?16+G->ArchiveUT.Part:14):N==3 && !G->bRoute?20+G->Swarm:N==2?24:25;
    const bool Rescue=(!G->bRoute || N==4 || N==2) && (!G->bCleared || N==2) && !G->bDuet &&
        !FirstLesson && !Tip.Key.IsEmpty() && !G->Hero.Guard && !G->Hero.Fire &&
        !(Assists & (1u<<Section)) && Age>(Boss?5.8f:8.f);
    if(Rescue)
    {
        Assists|=1u<<Section; FirstLesson=true; ChangedAt=Time;
    }
    if(!FirstLesson && (!Requested || G->TipRecall<=0)) return;
    const float Lifetime=Lesson==4?4.5f:3.25f;
    const float Fade=Requested && G->TipRecall>0?FMath::Min(1.f,G->TipRecall*4.f):
        1-FMath::SmoothStep(Lifetime-.32f,Lifetime,Time-ChangedAt);
    if(Fade<.01f) return;
    if(G->bTest && (New || Ask || Rescue))
        UE_LOG(LogTemp,Display,TEXT("UT_TIP n=%d lesson=%d rescue=%d requested=%d %s %s"),N,Lesson,Rescue,Ask,*Tip.Key,*Tip.Text);
    const float S=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/810.f);
    const float W=Canvas->SizeX/S,H=Canvas->SizeY/S;
    FVector2D Q;
    const bool Front=PC->ProjectWorldLocationToScreen(Tip.At,Q,true);
    if(Front) Q/=S; else Q=FVector2D(W*.5,H*.5);
    const bool Off=!Front || Q.X<26 || Q.X>W-26 || Q.Y<75 || Q.Y>H-97;
    const bool Urgent=Tip.Tint==0xFF3E27;
    const float Appear=Urgent?1.f:FMath::SmoothStep(-.075f,.12f,Time-ChangedAt);
    const float Alpha=Fade*Appear;
    const FLinearColor Tint=FLinearColor::FromSRGBColor(FColor(Tip.Tint>>16,(Tip.Tint>>8)&255,Tip.Tint&255));
    const FLinearColor Ink(.004f,.014f,.023f), White(.96f,.984f,1);
    auto Rect=[&](float X,float Y,float L,float D,FLinearColor Color,float Opacity=1.f)
    {
        Color.A=Alpha*Opacity;
        FCanvasTileItem Tile(FVector2D(X*S,Y*S),FVector2D(L*S,D*S),Color);
        Tile.BlendMode=SE_BLEND_Translucent;
        Canvas->DrawItem(Tile);
    };
    auto Stroke=[&](float X,float Y,float X1,float Y1,float Width,FLinearColor Color)
    {
        Color.A=Alpha;
        Canvas->K2_DrawLine(FVector2D(X*S,Y*S),FVector2D(X1*S,Y1*S),FMath::Max(1.f,S*Width),Color);
    };
    const auto Metrics=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    const FSlateFontInfo Font(GEngine->GetLargeFont(),FMath::RoundToFloat(15*S),TEXT("Regular"));
    const FSlateFontInfo Bold(GEngine->GetLargeFont(),FMath::RoundToFloat(13*S),TEXT("Bold"));
    auto Label=[&](float X,float Y,const FString& Text,const FSlateFontInfo& Face,FLinearColor Color)
    {
        Color.A=Alpha;
        FCanvasTextItem Item(FVector2D(X*S,Y*S),FText::FromString(Text),Face,Color);
        Item.bCentreX=true; Item.bCentreY=true;
        Canvas->DrawItem(Item);
    };
    FString Key=Tip.Key;
    const bool Find=Off && !Urgent && FVector::Dist2D(G->Hero.P,Tip.At)>300;

    const float Button=Key.IsEmpty()?0.f:FMath::Max(32.f,float(Metrics->Measure(Key,Bold).X)/S+20);
    const float Body=Metrics->Measure(Tip.Text,Font).X/S;
    const float Width=Body+34+(Button?Button+6:0);
    const float Rise=(1-Appear)*9;
    float X,Y;
    if(Off)
    {
        const FVector D=FRotator(0,G->Hero.Yaw,0).UnrotateVector(Tip.At-G->Hero.P);
        const bool Right=D.Y>=0;
        const bool Vertical=Front && Q.X>=26 && Q.X<=W-26;
        if(Vertical)
        {
            X=FMath::Clamp(float(Q.X),Width*.5f+36,W-Width*.5f-36);
            Y=Q.Y<75?180:H-237;
        }
        else
        {
            X=Right?W-Width*.5f-60:Width*.5f+60;
            Y=H*.48f;
            const float Edge=Right?W-34:34;
            Stroke(Edge+(Right?-9:9),Y-11,Edge,Y,3,Tint);
            Stroke(Edge,Y,Edge+(Right?-9:9),Y+11,3,Tint);
        }
    }
    else
    {
        const float DX=float(Q.X)-W*.5f;
        const float Side=DX<0?-1:1;
        const bool Close=FVector::Dist2D(Tip.At,G->Hero.P)<415;
        const float Lift=Tip.Aim?121.f:Close?156.f:94.f;
        X=FMath::Clamp(float(Q.X)+Side*27,Width*.5f+38,W-Width*.5f-38);
        Y=float(Q.Y)-Lift;
        if(Y<152) Y=float(Q.Y)+92;
        Y=FMath::Clamp(Y,156.f,H-239);
        if(Close && !Tip.Aim && X>W*.5f-350 && X<W*.5f+45 && Y>H*.5f-91)
            X=W*.5f-312-Width*.5f;
        if(FMath::Abs(Y-H*.5f)<53 && FMath::Abs(X-W*.5f)<Width*.5f+55)
            X=W*.5f+Side*(Width*.5f+78);
        if(Lesson==4)
        {
            // Leave the left shoulder and the far edge of the gap in view.
            X=FMath::Clamp(float(Q.X)+148.f,W*.5f+Width*.5f+42,W-Width*.5f-38);
            Y=FMath::Clamp(float(Q.Y)-140.f,150.f,H-240.f);
        }
        Y+=Rise;
        const float ToY=Q.Y>Y?Y+22:Y-22;
        const float FromY=Q.Y+(ToY<Q.Y?-1:1)*(Tip.Aim?49:18);
        const float ToX=FMath::Clamp(float(Q.X),X-Width*.5f+14,X+Width*.5f-14);
        if(FMath::Abs(FromY-ToY)>8)
        {
            Stroke(ToX,ToY,Q.X,FromY,1.5f,Tint);
            Rect(Q.X-3,FromY-3,6,6,Tint);
        }
    }
    const float L=X-Width*.5f;
    Rect(L,Y-23,Width,46,Ink,.91f);
    Rect(L,Y-23,3,46,Tint);
    if(Button>0)
    {
        Rect(L+10,Y-15,Button,30,Tint);
        Label(L+10+Button*.5f,Y,Key,Bold,Ink);
    }
    Label(X+(Button?Button*.5f+3:0),Y,Tip.Text,Font,White);
    if(Tip.Fill>=0)
    {
        Rect(L,Y+23,Width,4,Ink,.91f);
        Rect(L,Y+23,Width*FMath::Clamp(Tip.Fill,0.f,1.f),4,Tint);
    }
    if(Find) Label(X,Y+40,TEXT("E    看向目标"),Bold,White);
}
