#include "Undertow.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"

FString AUndertow::Chapter() const
{
    if(bRoute) return FString::Printf(TEXT("0%d    /    %s"),LevelNo,*RouteName);
    switch(LevelNo)
    {
        case 1: return TEXT("01    /    配电室");
        case 2: return TEXT("02    /    溢洪道");
        case 3: return TEXT("03    /    离心泵站");
        case 4: return TEXT("04    /    回声闸门");
        default: return bDuet?TEXT("05    /    双向夹击"):TEXT("05    /    涡轮大厅");
    }
}

void AUndertowHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* G=Cast<AUndertow>(GetOwningPlayerController()->GetPawn());
    if(!Canvas || !G) return;
    const float S=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/810.f);
    if(S<=0) return;
    const float W=Canvas->SizeX/S, H=Canvas->SizeY/S, C=W/2;
    const FLinearColor Ink(.003f,.012f,.02f), Paper(.91f,.96f,.99f), Ash(.55f,.72f,.77f);
    const FLinearColor Blue(.095f,.81f,1.f), Gold(1,.367f,.083f), Red(1,.109f,.063f);
    const FLinearColor Tone=G->bReverse?Blue:Gold;
    auto Panel=[&](float X,float Y,float Width,float Height,FLinearColor Col,float Alpha=1)
    { Col.A=Alpha; DrawRect(Col,X*S,Y*S,Width*S,Height*S); };
    auto Rule=[&](float X,float Y,float X2,float Y2,float T,FLinearColor Col)
    { DrawLine(X*S,Y*S,X2*S,Y2*S,Col,FMath::Max(1.f,T*S)); };
    auto TextUT=[&](const FString& Str,float X,float Y,float Size,FLinearColor Col,bool Center=false,bool Bold=false)
    {
        if(Str.IsEmpty()) return;
        const FSlateFontInfo Font(GEngine->GetLargeFont(),FMath::RoundToFloat(Size*S*.76f),Bold?TEXT("Bold"):TEXT("Regular"));
        FCanvasTextItem T(FVector2D(X*S,Y*S),FText::FromString(Str),Font,Col);
        T.bCentreX=Center; T.bCentreY=true; T.EnableShadow(FLinearColor(0,0,0,.68f),FVector2D(1,1));
        Canvas->DrawItem(T);
    };
    auto Chev=[&](float X,float Y,float R,float Sign,FLinearColor Col)
    {
        Rule(X,Y-R,X+R*Sign,Y,R*.24f,Col);
        Rule(X+R*Sign,Y,X,Y+R,R*.24f,Col);
    };
    auto TimeStr=[](float Time)
    {
        int32 T=FMath::Max(0,int32(Time*100));
        return FString::Printf(TEXT("%02d:%02d.%02d"),T/6000,T/100%60,T%100);
    };
    auto Grad=[&](float Width,float Height,bool Horizontal,bool Flip,float Alpha)
    {
        for(int32 I=0;I<110;++I)
        {
            const float A=float(I)/110;
            const int32 Band=Flip?109-I:I;
            const float Stride=(Horizontal?Width:Height)*S/110;
            const float Start=FMath::RoundToFloat(Band*Stride)/S;
            const float Span=FMath::RoundToFloat((Band+1)*Stride)/S-Start;
            Panel(Horizontal?Start:0,Horizontal?0:Start,Horizontal?Span:Width,
                Horizontal?Height:Span,Ink,Alpha*FMath::Square(1-A));
        }
    };

    if(G->bTitle)
    {
        Grad(W*.77f,H,true,false,1);
        Grad(W,H*.43f,false,false,.45f);
        Panel(0,H-54,W,54,Ink,.78f);
        const float L=W*.084f, Y=H*.41f;
        Chev(L,64,10,1,Gold); Chev(L+28,64,10,-1,Blue);
        TextUT(TEXT("D A M    /    0 7      +      逆 熵 行 动"),L+52,64,14,Paper,false,true);
        TextUT(TEXT("逆   潮"),L-6,Y-53,113,Paper,false,true);
        TextUT(TEXT("U  N  D  E  R  T  O  W"),L+4,Y+46,23,Blue,false,true);
        Rule(L+3,Y+88,L+106,Y+88,3,Gold); Rule(L+108,Y+88,L+277,Y+88,1,Ash);
        TextUT(TEXT("洪水已经漫过急诊入口。"),L+2,Y+130,21,Paper);
        TextUT(TEXT("七分钟后，另一个你会在桥对面等你。"),L+2,Y+166,21,Paper);
        float Pulse=.72f+.24f*FMath::Sin(G->WorldTick*3);
        Panel(L+1,Y+225,286,61,Ink,.81f);
        Panel(L+1,Y+225,4,61,Blue,Pulse);
        TextUT(TEXT("ENTER"),L+28,Y+255,17,Blue,false,true);
        TextUT(G->Selected==1?TEXT("开始行动"):TEXT("从此关开始"),L+109,Y+255,20,Paper);
        Chev(L+249,Y+255,8,1,Blue);
        TextUT(TEXT("1 – 5    选择起始关卡"),L,H-28,15,Ash);
        if(G->SaveChapter>0)
        {
            const FString Phase=G->SaveAct?FString::Printf(TEXT("守闸者 · 第 %d 阶段"),G->SaveAct):
                FString::Printf(TEXT("第 0%d 章"),G->SaveChapter);
            TextUT(TEXT("C"),L+29,Y+318,18,Gold,false,true);
            TextUT(TEXT("继续行动      ")+Phase+TEXT("      ")+TimeStr(G->SaveSeconds),L+68,Y+318,17,Paper);
        }
        TextUT(TEXT("游戏中按 E 查看线索    ·    P 查看操作"),L+1,Y+(G->SaveChapter?361:320),16,Ash);
        const TCHAR* Titles[]={TEXT("紧急分洪"),TEXT("溢洪道"),TEXT("雾港渗透"),TEXT("回声闸门"),TEXT("涡轮大厅")};
        for(int32 I=0;I<5;++I)
        {
            const float X=C-364+I*153;
            const bool On=G->Selected==I+1;
            if(On) Panel(X-12,H-54,135,3,Blue);
            TextUT(FString::Printf(TEXT("0%d   %s"),I+1,Titles[I]),X,H-27,17,On?Blue:Ash);
        }
        TextUT(G->bMuted?TEXT("M    声音      X    退出"):TEXT("M    静音      X    退出"),W-212,H-27,15,Ash);
        return;
    }
    const int32 N=G->LevelNo;
    const bool Rev=G->bReverse, River=N==2, WardenRoom=N==5 && !G->bRoute;
    const bool InTape=(N==4 && G->bRoute && !G->bCleared) || (WardenRoom && G->Finale.Act==4 && !G->Finale.Survey);

    const FString Title=G->Chapter();
    const bool End=G->bWin || G->bDead || G->bPausedUT;
    if(End)
    {
        Panel(0,0,W,H,Ink,(G->bWin && !G->bDuet)?.53f:.79f);
        const float Y=H*.43f;
        const FLinearColor V=G->bDead?Red:Blue;
        TextUT(G->bWin?TEXT("0 7     /     S Y N C H R O N I Z E D"):G->bDead?TEXT("S I G N A L    L O S T"):Title,C,Y-99,18,V,true,true);
        TextUT(G->bWin?(G->bDuet?TEXT("双向夹击成功"):TEXT("因果闭环")):G->bDead?TEXT("时间线断裂"):TEXT("行动暂停"),C,Y-27,56,Paper,true,true);
        Rule(C-155,Y+34,C+155,Y+34,2,V);
        if(G->bWin)
        {
            if(!G->bDuet)
            {
                Panel(0,H-84,W,84,Ink,.74f);
                TextUT(G->RadioTime>0?G->Transmission():FString(TEXT("03 : 24     /     分洪完成    ·    急诊通道恢复通行")),C,H-41,20,Paper,true);
            }
            TextUT(G->bDuet?TEXT("最早打出的脉冲，击碎了最后的核心。"):G->Blocks>0?TEXT("医院已撤空。替你挡下冲击的，正是过去的你。"):TEXT("分洪成功。医院已撤空。"),C,Y+80,24,Paper,true);
            TextUT(FString::Printf(TEXT("用时  %s        首领逆行  %d 次        拦截  %d 次        失误  %d 次"),*TimeStr(G->Elapsed),G->Cycles,G->Blocks,G->Falls),C,Y+131,18,Ash,true);
            TextUT(TEXT("H   挑战双向夹击        ENTER   重玩五关        TAB   选关        X   退出"),C,Y+219,19,V,true,true);
        }
        else
        {
            const FSceneTipUT T=G->SceneTip();
            const FString Task=T.Text.IsEmpty()?Title:T.Key+TEXT("    ")+T.Text;
            TextUT(Task,C,Y+78,22,Paper,true);
            TextUT(TEXT("WASD  移动       鼠标  视角       左键  行动       右键  瞄准       E  看向目标"),C,Y+128,17,Ash,true);
            TextUT(TEXT("Q  燃烧瓶     F  逆行     Ctrl  潜行     空格  跳跃 / 举盾     Shift  冲刺 / 按住快跑     M  声音"),C,Y+163,17,Ash,true);
            TextUT(G->bDead?TEXT("ENTER   重试        TAB   选关        X   退出"):TEXT("ENTER   继续        R   重试        TAB   选关        X   退出"),C,Y+238,19,V,true,true);
        }
        return;
    }

    auto Caption=[&](float Y)
    {
        const bool Future=G->RadioId==8 || G->RadioId==9 || G->RadioId==12 || G->RadioId==15;
        Panel(C-367,Y-23,734,46,Ink,.86f);
        Panel(C-367,Y-23,4,46,Future?Blue:Gold);
        TextUT(Future?TEXT("录音  +07′"):TEXT("调度  07"),C-341,Y,16,Future?Blue:Gold,false,true);
        TextUT(G->Transmission(),C-228,Y,19,Paper);
    };
    if(G->bOpening)
    {
        const float T=G->OpenTime;
        Grad(W,H*.54f,false,false,.71f);
        const float Matte=84*(1-FMath::SmoothStep(10.f,12.15f,T));
        Panel(0,0,W,Matte,Ink); Panel(0,H-Matte,W,Matte,Ink);
        if(T<9.87f)
        {
            const bool First=T<5.33f;
            TextUT(TEXT("07    /    应 急 调 度 频 道"),69,43,16,Gold,false,true);
            TextUT(First?TEXT("03 : 17 : 00"):TEXT("03 : 17 : 05"),W-185,43,21,Paper,false,true);
            TextUT(First?TEXT("下游   /   儿童医院"):TEXT("上游   /   七号分洪坝"),73,H-226,34,Paper,false,true);
            Rule(74,H-186,264,H-186,3,Gold);
            Rule(266,H-186,366,H-186,3,Blue);
        }
        if(T<11.1f) TextUT(TEXT("ENTER    跳过"),W-162,H-42,16,Ash);
        Caption(H-127);
        const float Cut=FMath::Min(FMath::Abs(T-5.33f),FMath::Abs(T-9.87f));
        if(Cut<.18f) Panel(0,0,W,H,Ink,(.18f-Cut)*5.4f);
        return;
    }
    if(WardenRoom && G->Finale.Cinema())
    {
#include "FinaleFilm.inl"
        return;
    }
    if(G->BridgeFilm>0)
    {
        const float T=4.65f-G->BridgeFilm;
        const float Matte=65;
        Panel(0,0,W,Matte,Ink); Panel(0,H-Matte,W,Matte,Ink);
        TextUT(TEXT("01     /     分 洪 机 房"),54,Matte*.5f,17,Gold,false,true);
        TextUT(TEXT("ENTER    跳过"),W-165,H-Matte*.5f,16,Ash);
        TextUT(T<.82f?TEXT("上层检修桥"):T<2.65f?TEXT("检修桥断了。对面的蓝门通往溢洪道。"):
            TEXT("先接通楼上的电机，再逆行复原断桥。"),C,H-Matte*.5f,21,Paper,true);
        const float Cut=FMath::Min(FMath::Abs(T-2.65f),FMath::Abs(T-3.61f));
        if(Cut<.12f) Panel(0,0,W,H,Ink,1-Cut/.12f);
        return;
    }

    Grad(W,115,false,false,.48f);
    if(G->FlipFX>0) Panel(0,0,W,H,Tone,G->FlipFX*.32f);
    if(G->Hurt>0) Panel(0,0,W,H,Red,G->Hurt*.46f);
    // Keep only the diegetic clock and vitals here. Object tips have their
    // own lifecycle, independent of this HUD.
    const int32 ClockTime=FMath::FloorToInt(G->DamClock+86400.)%86400;
    const float MeterX=W-230;
    Panel(MeterX,28,201,44,Ink,.73f);
    Panel(MeterX,28,3,44,Tone);
    for(int I=0;I<3;++I)
    {
        const float A=FMath::Frac(10000.f+G->FlowTime*1.28f-I*.24f);
        FLinearColor Glow=Tone; Glow.A=.32f+.68f*A;
        Chev(MeterX+16+9*I,50,6,Rev?-1:1,Glow);
    }
    TextUT(Rev?TEXT("逆行"):TEXT("正行"),MeterX+67,50,16,Tone,true,true);
    TextUT(FString::Printf(TEXT("%02d:%02d:%02d"),ClockTime/3600,ClockTime/60%60,ClockTime%60),MeterX+143,50,21,Paper,true,true);
    if(G->EntropySweep>.08f)
    {
        const float V=G->EntropySweep/.74f;
        Panel(MeterX,72,201*V,3,Tone,.96f);
    }
    if(WardenRoom)
    {
#include "FinaleHUD.inl"
    }
    else if(N==4 && !G->bRoute && !G->bCleared && !G->bGateBlocked)
    {
        const auto& A=G->GatePractice;
        const float X=C-104;
        Panel(X,30,208,41,Ink,.78f);
        TextUT(FString::Printf(TEXT("%s    %d / 2"),Rev?TEXT("回声拦截"):TEXT("举盾接点"),Rev?A.Catches:A.Contacts),C,50,17,Paper,true,true);
        for(int I=0;I<2;++I)
            Panel(X+106*I,70,102,3,I<(Rev?A.Catches:A.Contacts)?Tone:Ash,I<(Rev?A.Catches:A.Contacts)?1.f:.35f);
    }
    else if(G->StageTime<2.3f && !G->bOpening)
    {
        TextUT(Title,C,46,19,Paper,true,true);
        Rule(C-43,65,C+43,65,2,Tone);
    }
    else if(G->bRoute && N==3 && !G->RouteStatus.IsEmpty() && !G->RouteGoal.IsNearlyZero() &&
        (G->RouteStatus.Contains(TEXT("警")) || G->RouteStatus.Contains(TEXT("%"))))
    {
        TextUT(G->RouteStatus,C,45,16,Paper,true,true);
    }
    if(!(WardenRoom && G->Finale.Survey>0) && !G->Hero.Guard && (!River || G->Hero.Focus) &&
        (G->Hero.Focus || G->Hero.Braced || G->SceneTip().Aim || WardenRoom))
    {
        const float V=H*.5f;
        const bool Flash=G->HitFlash>0;
        const float Gap=G->Hero.Focus?5.f:9.f;
        for(int32 D:{-1,1})
        {
            Rule(C+Gap*D,V,C+(Gap+8)*D,V,4,Ink);
            Rule(C,V+Gap*D,C,V+(Gap+8)*D,4,Ink);
            Rule(C+Gap*D,V,C+(Gap+8)*D,V,2,Paper);
            Rule(C,V+Gap*D,C,V+(Gap+8)*D,2,Paper);
            if(Flash) for(int32 I:{-1,1})
                Rule(C+D*10,V+I*10,C+D*16,V+I*16,3,Tone);
        }
        Panel(C-2,V-2,4,4,Paper);
    }
    if(G->RadioTime>0) Caption(H-(InTape?135:87));
    else if(G->ToastLeft>0 && !G->Threat())
    {
        const float Y=H-146;
        Panel(C-302,Y-21,604,42,Ink,.82f);
        Panel(C-302,Y-21,3,42,Tone);
        TextUT(G->Toast,C,Y,18,Paper,true);
    }
    if(WardenRoom && G->BlockFX>0)
        TextUT(TEXT("回声拦截"),C,131,17,Gold,true,true);
    if(InTape && G->History.Num()>0 && !(G->bRoute && N==4 && (G->ArchiveUT.Part==1 || G->ArchiveUT.Part==3)))
    {
        const float X=C-248, Y=H-39;
        Panel(X,Y,496,9,Ink,.78f);
        Panel(X,Y,496.f*G->History.Num()/G->LifeFrames,9,Tone,.76f);
        for(int32 I=0;I<G->History.Num();I+=3)
            if(G->History[I].Guard) Panel(X+496.f*I/G->LifeFrames,Y,1.5f,9,Blue);
        if(G->bDuet || (N==4 && G->bRoute) || (N==5 && G->Finale.Act==4)) for(int32 I=0;I<G->History.Num();++I)
            if(G->History[I].Fire && G->History[I].OnTarget) Panel(X+496.f*I/G->LifeFrames,Y-2,2,13,Paper);
        FString Tape=Rev?FString::Printf(TEXT("回声倒放    %.1f s"),G->History.Num()/60.f):FString::Printf(TEXT("行动录制    %.1f / 18 s"),G->History.Num()/60.f);
        TextUT(Tape,C,Y-20,16,Paper,true);
    }
    const bool Combat=(WardenRoom && G->Finale.Survey<=0) || (N==3 && !G->bRoute && !G->bCleared);
    if(Combat)
    {
        Panel(29,H-74,175,45,Ink,.71f);
        TextUT(FString::Printf(TEXT("%03d"),G->Health),42,H-52,20,Paper,false,true);
        for(int I=0;I<10;++I)
            Panel(91+I*10,H-55,8,8,G->Health>32?Blue:Red,I*10<G->Health?.95f:.2f);
    }
    if(River && G->bBottle && (!G->bRoute || !G->Rapids.Thawed))
    {
        Panel(29,H-74,183,45,Ink,.75f);
        TextUT(Rev?TEXT("吸热   /   冰面  9 s"):TEXT("放热   /   融冰"),120,H-52,17,Tone,true,true);
    }
    if(G->DashCool>0)
    {
        Panel(W-173,H-71,144,42,Ink,.72f);
        TextUT(FString::Printf(TEXT("SHIFT     %.1f s"),G->DashCool),W-101,H-52,15,Paper,true,true);
        Panel(W-173,H-32,144*(1-G->DashCool/1.54f),3,Tone);
    }
    if(G->Transition>0)
    {
        Panel(0,0,W,H,Ink,FMath::Min(.96f,(.8f-G->Transition)*3.7f));
        TextUT(Title+TEXT("     /     完成"),C,H*.5f,30,Paper,true,true);
    }
}
