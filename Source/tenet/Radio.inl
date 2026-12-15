// Dispatch is an in-world recording. Captions remain available when muted.
void AUndertow::FirstRadio(int32 Clip)
{
    if(bDuet || Clip<0 || Clip>=32 || (RadioPlayed & (1u<<Clip))) return;
    RadioPlayed|=1u<<Clip;
    Broadcast(Clip);
}

void AUndertow::Broadcast(int32 Clip)
{
    constexpr float Duration[]={5.26f,4.44f,5.23f,4.81f,4.55f,4.96f,5.88f,4.24f,4.13f,5.14f,5.92f,4.46f,4.04f,5.3f,5.41f,2.97f,4.07f,4.71f,5.16f,4.29f};
    if(RadioVoice.IsValid()) RadioVoice->Stop();
    RadioId=Clip; RadioTime=Duration[Clip];
    int32 Count=Sounds.Num();
    Play(FString::Printf(TEXT("radio%02d"),Clip),1.33f);
    if(Sounds.Num()>Count) RadioVoice=Sounds.Last().Key;
}

FString AUndertow::Transmission() const
{
    const TCHAR* Lines[]={
        TEXT("七号坝呼叫检修员。洪水已经漫过医院的急诊入口。"),
        TEXT("孩子们还在楼里。把水引去东侧的旧船坞。"),
        TEXT("检修门断电了。用脉冲接通左边的橙色继电器。"),
        TEXT("右边的电路被水冲断了。把时间倒回事故之前。"),
        TEXT("电力恢复。去楼上，重新接通分洪电机。"),
        TEXT("桥被冲走了。让火焰吸热，在水面结一条路。"),
        TEXT("绕过货仓，去楼上启动排水泵。医院那边撑不了多久了。"),
        TEXT("这道闸得两个人开。可我只派了你一个人。"),
        TEXT("等一下……这段录音，来自七分钟以后。"),
        TEXT("七分钟前的你，在桥对面。试试和他交换位置。"),
        TEXT("水已经引到旧船坞了。医院楼下通车了。全员安全。"),
        TEXT("别关掉频道。七分钟前的你还在门外。"),
        TEXT("跟着我。两道冲击，都得躲在盾后。"),
        TEXT("两台得同时发报。先录下金台的信号，再去蓝台。"),
        TEXT("两翼连着地上的金环。像在闸门那样，举盾走一遍。"),
        TEXT("到我盾后，打中间露出的光核。"),
        TEXT("把雷引到地锁上。红圈一亮就闪开。"),
        TEXT("和泵站一样。蓝瓣用逆行，橙瓣用正行。"),
        TEXT("还记得电台吗？先录金核，再去蓝圈跟我同步。"),
        TEXT("电梯要有人一直供电。把盾留给过去的你。")
    };
    return RadioId>=0 && RadioId<UE_ARRAY_COUNT(Lines)?FString(Lines[RadioId]):FString();
}

namespace
{
    const FVector Block07(0,27000,0);
}

void AUndertow::BuildDistrict()
{
    // A separate camera set for the flooded emergency department and dam.
    const FVector O=Block07, U(0,0,1);
    const FRotator R(0,0,0);
    const uint32 Ivory=0xB7C7C5, Dark=0x152533, Cement=0x4E6068, Rail=0xE9A046;
    Box(O-U*161,FVector(14900,7250,96),0x394B52);
    for(int I=-9;I<=9;++I)
    {
        Box(O+FVector(I*394,-296,-111),FVector(246,19,3),Ivory);
        if(I%2==0) Box(O+FVector(I*394,-962,-111),FVector(19,710,4),Rail);
    }
    for(int I=0;I<8;++I)
        Box(O+FVector(322+I*99,-701,-110),FVector(62,1160,5),Ivory);
    if(LevelNo==1) Form(0,O-U*96,FVector(41000,31500,190),R,0x387487,.23f,1);
    const FVector Hospital=O+FVector(-627,-3080,0);
    Box(Hospital+U*1050,FVector(4060,1720,2680),Ivory);
    for(int32 J=0;J<7;++J)
    {
        const int32 Z=143+J*338;
        for(int I=-8;I<=8;++I)
        {
            const FVector P=Hospital+FVector(I*232,865,Z);
            ArtPart(TEXT("StationBay"),P+FVector(0,17,0),R);
            Box(P,FVector(214,38,202),Dark);
            Box(P+FVector(0,25,4),FVector(183,14,162),(I*7+J*3)%5?0x46768A:0xFFCB88,R,(I*7+J*3)%5?.2f:1.7f);
            Box(P+FVector(0,37,-5),FVector(11,10,177),Ivory);
        }
        for(int32 I=-3;I<=3;++I)
        {
            const FVector P=Hospital+FVector(-2040,I*235,Z);
            ArtPart(TEXT("StationBay"),P-FVector(9,0,0),FRotator(0,90,0));
            Box(P,FVector(22,211,197),Dark);
            Box(P-FVector(19,0,0),FVector(18,177,151),I%2?0x355F78:0xFFE7AF,R,I%2?.14f:1.2f);
        }
        Box(Hospital+U*(Z+126),FVector(4120,1795,47),Cement);
    }
    const FVector ER=Hospital+FVector(-940,1140,0);
    if(!ArtPart(TEXT("StationEmergency"),ER,R))
    {
        Box(ER+U*273,FVector(1700,957,106),0xC24439);
        Box(ER+U*219,FVector(1650,911,19),0xFFF6E1,R,2.2f);
        for(int S:{-1,1})
        {
            Box(ER+FVector(S*741,366,71),FVector(51,55,328),Ivory);
            Box(ER+FVector(S*742,366,84),FVector(56,61,72),0xCD4432);
        }
        Box(ER+FVector(-120,-145,787),FVector(555,416,1010),0xDCE2DF);
        for(int32 A:{0,1}) for(int32 Face:{0,1})
            Box(ER+FVector(-120-Face*287,73-Face*204,808),FVector(Face?(A?109:325):21,Face?21:(A?109:325),A?325:109),0xFF392A,R,2.35f);
    }
    for(int32 I=0;I<3;++I)
    {
        const FVector Van=O+FVector(-1990+I*759,-806+I%2*402,0);
        // Its roof rack is centred under the two animated strobes in DrawDistrict.
        if(ArtPart(TEXT("StationAmbulance"),Van,R)) continue;
        Box(Van+U*61,FVector(537,242,185),Ivory);
        Box(Van+FVector(-200,0,139),FVector(152,255,78),Dark);
        Box(Van+FVector(75,0,166),FVector(363,237,55),Ivory);
        for(int A:{-1,1}) for(int S:{-1,1})
        {
            const FVector Tyre=Van+FVector(167*A,114*S,-56);
            Drum(Tyre,56,49,0x0B1520,FRotator(0,0,90));
            Drum(Tyre+FVector(0,26*S,0),31,7,Ivory,FRotator(0,0,90));
        }
        Box(Van+U*66,FVector(544,246,41),0xDD4139);
        Box(Van+FVector(-91,0,207),FVector(66,145,23),Dark);
        for(int32 J:{0,1}) Box(Van+FVector(48,127,126),FVector(J?61:18,10,J?17:61),0xE64431);
    }
    for(int32 J=-4;J<7;++J)
    {
        const FVector Pole=O+FVector(J*944,172,0);
        if(ArtPart(TEXT("StationStreetLamp"),Pole,R)) continue;
        Drum(Pole+U*219,11,594,Cement);
        Bar(Pole+U*485,Pole+FVector(0,-216,544),12,Cement);
        Box(Pole+FVector(0,-190,534),FVector(57,125,17),0xFFF0CA,R,2);
    }
    for(int32 J=-4;J<=4;++J)
    {
        const FVector P=O+FVector(4560,J*1210,0);
        Box(P+U*1052,FVector(915,1170,2640),Cement);
        Box(P+FVector(-465,0,797),FVector(67,835,1780),Dark);
        for(int32 I=0;I<13;++I) Box(P+FVector(-532,0,163+I*105),FVector(85,804,81),0x395261);
        for(int32 S:{-1,1})
        {
            Box(P+FVector(-643,S*528,910),FVector(416,176,2480),0x748589,FRotator(7,0,0));
            Box(P+FVector(-858,S*530,1180),FVector(41,37,1590),Rail,R,1.2f);
        }
        Box(P+FVector(-418,0,2050),FVector(1220,1208,136),Dark);
        Box(P+FVector(-1050,0,2040),FVector(31,1020,27),0xFAD4A6,R,2);
        for(int I=-4;I<=4;++I) Bar(P+FVector(-890,I*127,2100),P+FVector(-890,I*127,2240),12,Rail);
        Box(P+FVector(-890,0,2240),FVector(19,1210,18),Rail);
        Box(P+FVector(-419,0,2506),FVector(810,987,570),Cement);
        Box(P+FVector(-832,0,2534),FVector(31,838,235),0xDF9954,R,1.42f);
        for(int I=-3;I<=3;++I) Box(P+FVector(-862,I*122,2534),FVector(30,16,238),Dark);
        Drum(P+U*3210,11,1040,Dark);
        Drum(P+U*3740,26,51,DangerUT,R,3);
    }
    FRandomStream Random(108);
    for(int I=-6;I<=6;++I)
    {
        const FVector City=O+FVector(I*984,-6185-Random.RandRange(0,2310),0);
        const float H=Random.RandRange(1780,5450);
        Box(City,FVector(1040,1540,H*2),Dark);
        for(int J=1;J<13;++J) Box(City+FVector(0,783,H-184*J),FVector(810,12,41),J%2?0x9CC1CE:0x46758C,R,.82f);
    }
}

void AUndertow::DrawDistrict()
{
    if(!bWin && (!bOpening || OpenTime>9.9f)) return;
    const float Recede=bWin?FMath::SmoothStep(0.f,3.38f,OutcomeTime):0.f;
    if(bWin) Form(0,Block07-FVector(0,0,96+161*Recede),FVector(41000,31500,190),FRotator::ZeroRotator,0x387487,.23f,1);
    if(WaterMat) WaterMat->SetScalarParameterValue(TEXT("StreamTime"),FlowTime);
    for(int I=0;I<3;++I) for(int S:{-1,1})
    {
        const FVector V=Block07+FVector(-2081+I*759,-806+I%2*402+S*46,223);
        Box(V,FVector(61,63,19),S>0?0x5A92FF:0xFF3F28,FRotator::ZeroRotator,FMath::Sin(WorldTick*13+I)*S>0?4.f:.24f);
    }
    if(Recede>.68f) return;
    for(int I=0;I<310;++I)
    {
        const float T=FMath::Frac(I*.7461f+(bWin?OutcomeTime:OpenTime)*(.19f+(I%7)*.011f));
        const FVector P=Block07+FVector(3740-7100*T,((I*719)%4790)-2180,6-161*Recede+4*FMath::Sin(T*38));
        Box(P,FVector(51+I%11*10,8,5),I%4?0x8AADB6:0xC6E5E9,FRotator(0,6,0),.86f);
    }
    for(int I=-2;I<=2;++I)
    {
        Box(Block07+FVector(3511,I*1210,2148),FVector(41),DangerUT,FRotator::ZeroRotator,FMath::Sin(WorldTick*6)>0?3.4f:.4f);
        for(int J=0;J<48;++J)
        {
            const float A=FMath::Frac(J*.377f+WorldTick*1.6f);
            Box(Block07+FVector(3890-A*422,I*1210+J%16*45-340,44+117*FMath::Sin(PI*A)),FVector(94,31,18),0xDBF4F7,FRotator(53*A-26,0,0),.83f);
        }
    }
}

void AUndertow::OpeningCamera(FMinimalViewInfo& View) const
{
    if(bWin)
    {
        const float T=FMath::SmoothStep(0.f,5.f,OutcomeTime);
        View.Location=Block07+FVector(-3980-380*T,1142+320*T,530+630*T);
        View.Rotation=(Block07+FVector(-384,-1354,229)-View.Location).Rotation();
        View.FOV=70;
        View.PostProcessSettings.SceneColorTint=FLinearColor(1.17f,1.061f,.91f);
    }
    else if(OpenTime<5.33f)
    {
        const float T=OpenTime/5.33f;
        View.Location=Block07+FVector(-3700+981*T,1222-452*T,1070-493*T);
        View.Rotation=(Block07+FVector(-1240,-1690,513-148*T)-View.Location).Rotation();
        View.FOV=68;
    }
    else if(OpenTime<9.87f)
    {
        const float T=(OpenTime-5.33f)/4.54f;
        View.Location=Block07+FVector(-767+949*T,1110-622*T,387+592*T);
        View.Rotation=(Block07+FVector(4000,0,1060)-View.Location).Rotation();
        View.FOV=77;
    }
    else
    {
        const float E=FMath::SmoothStep(9.87f,12.15f,OpenTime);
        View.Location=FMath::Lerp(FVector(-569,-251,235),Eye(),E);
        View.Rotation=FMath::Lerp((Calibrators[0]-FVector(-569,-251,235)).Rotation(),FRotator(Hero.Pitch,Hero.Yaw,0),E);
        View.FOV=FMath::Lerp(54.f,89.f,E);
    }
}
