        const auto& F=G->Finale;
        const TCHAR* Phases[]={TEXT(""),TEXT("断翼"),TEXT("引雷"),TEXT("光冕"),TEXT("双心")};
        // One instrument. The lower edge measures the current operation.
        // Its divisions correspond to the contacts visible on the floor.
        FString StateLabel;
        FLinearColor StatusTint=Tone;
        float Fill[FFinaleUT::PetalCount]={};
        int32 Divisions=2;
        if(F.Act==1)
        {
            int32 Ready=0;
            for(int32 Side=0;Side<2;++Side)
            {
                const bool Gone=G->Armor[Side]<=0;
                Fill[Side]=Rev?1-G->Armor[Side]/8.f:Gone?1.f:FMath::Min(1.f,float(G->Charged[Side])/FFinaleUT::Hold);
                if(Gone || G->Charged[Side]>=FFinaleUT::Hold) ++Ready;
            }
            const int32 Live=G->bEcho && G->Echo.Guard?G->PadAt(G->Echo.P):-1;
            const bool Powered=Live>=0 && G->Armor[Live]>0;
            if(Rev)
            {
                StateLabel=Powered?(G->Protected()?TEXT("光核暴露"):TEXT("掩护范围外")):TEXT("翼甲闭合");
                StatusTint=Powered?(G->Protected()?Blue:Gold):Ash;
            }
            else
            {
                StateLabel=Ready==2?FString(TEXT("举盾录制完成")):FString::Printf(TEXT("举盾录制    %d / 2"),Ready);
                StatusTint=Ready==2?Blue:Gold;
            }
        }
        if(F.Act==2)
        {
            Divisions=FFinaleUT::FaultCount;
            const bool Alarm=!G->Marks.IsEmpty();
            for(int32 I=0;I<Divisions;++I)
                Fill[I]=I<F.Fault?1.f:I==F.Fault?(Alarm?1.f:F.Charge/FFinaleUT::Windup):0.f;
            StateLabel=FString::Printf(TEXT("%s    %d / %d"),Alarm?TEXT("落雷锁定"):F.Charge>0?TEXT("地锁充能"):TEXT("地锁击破"),F.Fault,Divisions);
            StatusTint=Alarm?Red:Gold;
        }
        if(F.Act==3)
        {
            Divisions=FFinaleUT::PetalCount;
            const bool Open=F.Bloom>=FFinaleUT::BloomTime;
            for(int32 I=0;I<Divisions;++I)
                Fill[I]=I<F.Petal?1.f:I==F.Petal?F.Hits/6.f:0.f;
            StateLabel=FString::Printf(TEXT("%s    %d / %d"),F.Cold()!=Rev?
                (F.Cold()?TEXT("逆行光瓣"):TEXT("正行光瓣")):Open?TEXT("光瓣展开"):TEXT("光瓣蓄能"),F.Petal,Divisions);
            StatusTint=F.Cold()?Blue:Gold;
        }
        if(F.Act==4)
        {
            const int32 Needed=9-F.Hits%9;
            const int32 Saved=FMath::Min(G->RecordedPulses,Needed);
            const bool Complete=Saved==Needed;
            Fill[0]=FMath::Min(1.f,F.Hits/9.f);
            Fill[1]=FMath::Max(0.f,(F.Hits-9)/9.f);
            if(!Rev) Fill[F.CoreSide()?1:0]=(F.Hits%9+Saved)/9.f;
            StateLabel=Rev?FString::Printf(TEXT("双核同步    %d / 18"),F.Hits):
                Complete?FString(TEXT("金核录制完成")):FString::Printf(TEXT("金核录制    %d / %d"),Saved,Needed);
            StatusTint=Rev || Complete?Blue:Gold;
        }
        Panel(C-178,28,356,44,Ink,.74f);
        TextUT(FString(TEXT("守闸者    /    "))+Phases[F.Act],C-98,49,17,Paper,true,true);
        Panel(C-14,41,1,16,Ash,.47f);
        TextUT(StateLabel,C+82,49,17,StatusTint,true,true);
        const float Segment=360.f/Divisions;
        for(int32 I=0;I<Divisions;++I)
        {
            const float X=C-178+I*Segment;
            const float Part=FMath::Clamp(Fill[I],0.f,1.f);
            Panel(X,69,Segment-4,3,Ash,.27f);
            if(Part>0) Panel(X,69,(Segment-4)*Part,3,Part==1.f && !(F.Act==2 && I==F.Fault)?Blue:StatusTint);
        }
