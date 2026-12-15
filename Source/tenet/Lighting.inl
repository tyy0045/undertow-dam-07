// Practical spill from the pack, work light, relay and moving rotor.
// Stay within four local non-shadow lights even during the collapse.
void AUndertow::UpdateLights()
{
    if(AccentLamps.IsEmpty())
    {
        for(int I=0;I<4;++I)
        {
            auto* Light=NewObject<UPointLightComponent>(this);
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetCastShadows(false);
            Light->SetSourceRadius(23);
            Light->SetSoftSourceRadius(37);
            Light->RegisterComponent();
            AccentLamps.Add(Light);
        }
    }
    auto LightAt=[&](int I,FVector Loc,uint32 Tint,float Lumen,float Reach)
    {
        auto* L=AccentLamps[I].Get();
        L->SetWorldLocation(Loc);
        L->SetLightColor(SRGB(Tint));
        L->SetIntensity(Lumen);
        L->SetAttenuationRadius(Reach);
    };
    const FVector Up(0,0,1);
    const bool Hall=!bRoute && LevelNo==5 && !bWin;
    const uint32 TimeHue=bReverse?IceBlue:AmberUT;
    const FRotator Heading(0,Hero.Yaw,0);
    const FVector Ahead=Heading.Vector();
    const FVector Right=Up^Ahead;
    LightAt(0,Hero.P+Up*189+Ahead*38-Right*126,0x6FE5FF,bTitle?7500:3150,355);
    LightAt(1,Hero.P+Up*155+Ahead*51+Right*72,TimeHue,
        bTitle?3600:340+PlayerBeam*28500+FlipFX*2740,282);
    if(Hall)
    {
        const int A=Finale.Act;
        FVector TargetUT=LensPoint;
        uint32 Tone=bReverse?0x22D5FF:0xFF8837;
        if(A==2) { TargetUT=Finale.Well(Finale.Fault)+Up*68; Tone=Marks.Num()?0xFF2F14:0xFF9836; }
        if(A==3) { TargetUT=Finale.Halo(Finale.Index()); Tone=Finale.Cold()?0x2ADFFF:0xFF842C; }
        if(A==4) TargetUT=Finale.Heart(bReverse);
        if(A==5) Tone=0x8DF2FF;
        const float Impact=FMath::Min(1.f,Finale.Flash*1.5f+CoreFX*2.f);
        const float Cast=A==1 && !bReverse?7600:24500+7100*FMath::Sin(WorldTick*5);
        LightAt(2,TargetUT-FVector(119,0,0),Tone,Cast+Impact*141000,840);
        LightAt(3,FVector(1010,310*FMath::Cos(FlowTime*.68),720),A==2?0xFF5424:0x53D9FF,201000+Impact*145000,1537);
    }
    else
    {
        const bool Recording=bEcho && LevelNo>=4;
        const FVector P=Recording?Echo.P:(bRoute?Hero.P+Ahead*480:FVector(230,0,0));
        LightAt(2,P+Up*(Recording?165:462),Recording?AmberUT:0x98E3FF,Recording?5320:15600,Recording?410:893);
        LightAt(3,Hero.P+Ahead*613-Right*321+Up*284,0xFF8239,bTitle?63000:5350,651);
    }
}

// Pressure drops at the hub free loose parts from the casing. After the
// second lock they orbit the iris. Reversing time inverts the current.
void AUndertow::TidalField()
{
    const auto& F=Finale;
    const float Lift=F.Act==0?FMath::SmoothStep(.56f,4.4f,F.Time):1.f;
    const float Sunk=F.Act==5?FMath::SmoothStep(.7f,3.75f,F.Time):0;
    const float R=F.Act==3?1.12f:F.Act==4?.82f:.62f;
    const float Flux=FlowTime*.234f;
    // Fifteen radial gates open when the earth locks break. Two tracks
    // follow different rotation rates, then wind down into the same phase.
    for(int32 I=0;I<15;++I)
    {
        const float Outer=I*24+4*Flux;
        const float Inner=I*24-10*Flux+36*FMath::SmoothStep(0.f,4.f,F.Time)*(F.Act==3);
        const float Aperture=F.Act==2?F.Fault/4.f:F.Act>=3?1.f:0.f;
        const float Rim=FMath::DegreesToRadians(Inner);
        const float Shift=26+194*(1-Lift)+117*Aperture+25*FMath::Cos(Rim*3+Flux)+451*Sunk;
        const uint32 RailLight=F.Act==2?0xD57838:F.Act>=3?0x5596A3:0x487884;
        ArtPart(TEXT("VaultBay"),FVector(1410,0,446),FRotator(0,0,-Outer),FVector(1),RailLight);
        ArtPart(TEXT("VaultShutter"),FVector(1350-77*Aperture,Shift*FMath::Cos(Rim),446+Shift*FMath::Sin(Rim)),
                FRotator(0,0,-Inner),FVector(1),RailLight);
    }
    for(int32 I=0;I<88;++I)
    {
        const float Phase=I*2.3999632f+Flux*(1+(I%7)*.05f);
        const float Radius=836+I%9*54+R*44*FMath::Sin(Phase*3);
        const float A=Phase+.22f*FMath::Sin(Phase+I*2);
        const float Y=FMath::Cos(A)*Radius;
        const float Z=(FMath::Sin(A)*Radius+552)*Lift;
        if(Z<30) continue;
        const FVector At(1127+224*FMath::Sin(I*.75f+Flux),Y,Z-1316*Sunk);
        if(I%4==0)
        {
            const float Scale=.20f+.072f*(I%5);
            ArtPart(TEXT("WardenSplinter"),At,FRotator(I*32+46*A,A*31,I*9-27*A),FVector(Scale));
        }
        else
        {
            const FVector Tangent(0,-FMath::Sin(A),FMath::Cos(A));
            Bar(At,At+Tangent*(8+I%4*5),I%2?1.5f:2.9f,F.Act==2?AmberUT:IceBlue,I%5?.64f:2.3f);
        }
    }
    if(F.Act!=5) return;
    // The collapse briefly draws the hall's rain back up the casing.
    const float Rise=FMath::SmoothStep(.72f,2.72f,F.Time);
    const float Light=1-FMath::SmoothStep(2.6f,4.1f,F.Time);
    if(Rise<.01f || Light<=0) return;
    for(int32 I=0;I<110;++I)
    {
        const float T=FMath::Frac(I*.618034f+Rise*.915f);
        const FVector P(662+T*1040,I%2?-531+I*10:491-I*10,325+FMath::Sin(40.f*I)*(91+T*350));
        const FVector Axis=FVector(1,FMath::Sin(17.f*I)*.13,FMath::Cos(15.f*I)*.31).GetSafeNormal();
        Bar(P,P+Axis*(32+92*Rise),1.5f+I%3,I%9?IceBlue:AmberUT,Light*2);
    }
}
