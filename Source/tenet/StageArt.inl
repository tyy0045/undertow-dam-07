void AUndertow::SetupWorld()
{
    for(const TCHAR* MeshName:{TEXT("StockPanel"),TEXT("StockBarrel"),TEXT("StockDome"),TEXT("StockFlush")})
        Shapes.Add(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Undertow/Forge/%s.%s"),MeshName,MeshName)));
    for(const TCHAR* NameUT:{TEXT("M_Metal"),TEXT("M_Flow"),TEXT("M_Rime")})
        Surfaces.Add(LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Undertow/%s.%s"),NameUT,NameUT)));
    Moves.Add(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle")));
    Moves.Add(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd")));
    auto AddClip=[&](const FString& Relative)
    {
        const FString Path=TEXT("/Game/Characters/Mannequins/Anims/")+Relative+TEXT(".")+FPaths::GetCleanFilename(Relative);
        Moves.Add(LoadObject<UAnimSequence>(nullptr,*Path));
    };
    for(const TCHAR* Stride:{TEXT("Bwd"),TEXT("Left"),TEXT("Right")})
        AddClip(FString(TEXT("Unarmed/Jog/MF_Unarmed_Jog_"))+Stride);
    AddClip(TEXT("Pistol/MF_Pistol_Idle_ADS"));
    for(const TCHAR* Stride:{TEXT("Fwd"),TEXT("Bwd"),TEXT("Left"),TEXT("Right")})
        AddClip(FString(TEXT("Pistol/Jog/MF_Pistol_Jog_"))+Stride);
    AddClip(TEXT("Unarmed/Jump/MM_Jump"));
    AddClip(TEXT("Unarmed/Jump/MM_Fall_Loop"));
    auto* Body=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
    for(int32 I=0;I<2;++I)
    {
        auto* Mesh=NewObject<USkeletalMeshComponent>(this);
        Mesh->SetSkeletalMeshAsset(Body);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        Mesh->RegisterComponent();
        Mesh->SetWorldScale3D(FVector(1.12));
        Mesh->SetVisibility(false);
        ActorsUT.Add(Mesh);
    }
    auto Sun=[&](FRotator Direction,uint32 Tint,float Lux,bool Shadows)
    {
        auto* L=NewObject<UDirectionalLightComponent>(this);
        L->SetMobility(EComponentMobility::Movable);
        L->SetWorldRotation(Direction);
        L->SetLightColor(SRGB(Tint));
        L->SetIntensity(Lux);
        L->SetCastShadows(Shadows);
        L->SetDynamicShadowDistanceMovableLight(8500);
        L->RegisterComponent();
    };
    Sun(FRotator(-48,49,0),0xD6EDFF,3.56f,true);
    Sun(FRotator(-20,-128,0),0x88D9FD,2.04f,false);
    Sun(FRotator(-23,-42,0),0xFFD0A0,.83f,false);
    auto Lamp=[&](FVector P,uint32 Tint,float Power,float Radius)
    {
        auto* L=NewObject<UPointLightComponent>(this);
        L->SetMobility(EComponentMobility::Movable);
        L->SetWorldLocation(P);
        L->SetLightColor(SRGB(Tint));
        L->SetIntensity(Power);
        L->SetAttenuationRadius(Radius);
        L->SetCastShadows(false);
        L->RegisterComponent();
    };
    for(int32 S:{-1,1})
    {
        Lamp(FVector(1450,S*1100,395),0xFF772B,60000,1270);
        Lamp(FVector(-850,S*1250,175),0x42C6FF,18500,820);
    }
    Lamp(FVector(1320,0,220),0x34C3FB,20300,700);
    auto* Fog=NewObject<UExponentialHeightFogComponent>(this);
    Fog->SetFogInscatteringColor(FLinearColor(.11f,.21f,.295f));
    Fog->SetFogDensity(.078f); Fog->SetFogHeightFalloff(.11f);
    Fog->SetStartDistance(770); Fog->SetFogMaxOpacity(.79f);
    Fog->RegisterComponent();
}

void AUndertow::CalcCamera(float DeltaTime,FMinimalViewInfo& View)
{
    const float Intro=bTitle?1.f:0.f;
    View.Location=bTitle?FVector(-2460,-470+FMath::Sin(WorldTick*.18f)*48,452):Eye();
    View.Rotation=bTitle?FRotator(-10,-6,0):FRotator(Hero.Pitch,Hero.Yaw,0);
    if(Shake>0 && !bPausedUT) View.Location+=FMath::VRand()*Shake*21;
    View.FOV=bTitle?78:89-ZoomIn*22+DashLeft*24-FlipFX*4;
    View.AspectRatio=16.f/9;
    View.AspectRatioAxisConstraint=AspectRatio_MaintainYFOV;
    View.bConstrainAspectRatio=false;
    View.PostProcessBlendWeight=1;
    FPostProcessSettings& PP=View.PostProcessSettings;
    PP.bOverride_AutoExposureMethod=true; PP.AutoExposureMethod=AEM_Manual;
    PP.bOverride_AutoExposureApplyPhysicalCameraExposure=true; PP.AutoExposureApplyPhysicalCameraExposure=false;
    PP.bOverride_AutoExposureBias=true; PP.AutoExposureBias=.04f;
    PP.bOverride_MotionBlurAmount=true; PP.MotionBlurAmount=.08f;
    PP.bOverride_BloomIntensity=true; PP.BloomIntensity=.48f+FlipFX*.9f;
    PP.bOverride_VignetteIntensity=true; PP.VignetteIntensity=.39f+Intro*.19f;
    PP.bOverride_SceneFringeIntensity=true; PP.SceneFringeIntensity=FlipFX*5+Hurt*4;
    PP.bOverride_SceneColorTint=true;
    PP.SceneColorTint=bReverse?FLinearColor(.62f,.99f,1.36f):FLinearColor(1.13f,.975f,.825f);
    PP.bOverride_ColorContrast=true;
    PP.ColorContrast=FVector4(1,1,1,bTitle?1.14:1.047);
    PP.bOverride_ColorSaturation=true;
    PP.ColorSaturation=FVector4(1,1,1,.9);
    if(bTitle)
    {
        const float Arc=FMath::Sin(WorldTick*.157f);
        const FVector Portrait=Hero.P+FVector(0,0,145);
        View.Location=Hero.P+FVector(-177+15*Arc,-149-17*Arc,155);
        View.Rotation=(Portrait-View.Location).Rotation();
        View.Rotation.Yaw-=14.2f;
        View.FOV=53;
        PP.bOverride_DepthOfFieldFocalDistance=true;
        PP.DepthOfFieldFocalDistance=FVector::Dist(Portrait,View.Location)-10;
        PP.bOverride_DepthOfFieldFstop=true;
        PP.DepthOfFieldFstop=1.4f;
    }
    if(bOpening) OpeningCamera(View);
    if(BridgeFilm>0) BridgeShot(View);
    if(EntropySweep>0 && !bTitle)
    {
        const float Cross=FMath::Sin(EntropySweep/.74f*PI);
        View.FOV+=Cross*7.f;
        PP.SceneFringeIntensity+=Cross*2.5f;
        PP.BloomIntensity+=Cross*.41f;
    }
    if(LevelNo==5 && !bRoute) FinaleCamera(View);
    if(bWin && !bDuet) OpeningCamera(View);
}

UMaterialInstanceDynamic* AUndertow::Paint(uint32 RGB,float Glow,int32 Surface)
{
    const uint64 Key=RGB | (uint64(FMath::RoundToInt(Glow*100))<<24) | (uint64(Surface)<<40);
    if(const auto* Old=Paints.Find(Key)) return Old->Get();
    auto* Mat=UMaterialInstanceDynamic::Create(Surfaces[Surface],this);
    Mat->SetVectorParameterValue(TEXT("Tint"),SRGB(RGB));
    Mat->SetScalarParameterValue(TEXT("Glow"),Glow);
    if(Surface==1) WaterMat=Mat;
    Paints.Add(Key,Mat);
    return Mat;
}

void AUndertow::Form(int32 Shape,FVector P,FVector Size,FRotator Rot,uint32 RGB,float Glow,int32 Surface)
{
    if(Shape==0 && (Surface || Glow>.01f || Size.GetAbsMin()<5 || Size.GetAbsMax()>1800)) Shape=3;
    const uint64 Key=RGB | (uint64(FMath::RoundToInt(Glow*100))<<24) | (uint64(Surface)<<40) | (uint64(Shape)<<48);
    auto& Batch=(bBuilding?StaticGroups:LiveGroups).FindOrAdd(Key);
    if(!Batch.Mesh)
    {
        auto* M=NewObject<UInstancedStaticMeshComponent>(this);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCanEverAffectNavigation(false);
        M->SetMobility(EComponentMobility::Movable);
        M->SetStaticMesh(Shapes[Shape]);
        M->SetMaterial(0,Paint(RGB,Glow,Surface));
        M->SetCastShadow(Glow<.35f);
        M->SetReceivesDecals(false);
        M->RegisterComponent();
        Batch.Mesh=M;
    }
    Batch.Forms.Emplace(Rot,P,Size/100.);
}

void AUndertow::Flush()
{
    if(bBuilding) PlaceLayout();
    for(auto& Pair:(bBuilding?StaticGroups:LiveGroups))
    {
        auto& B=Pair.Value;
        const int32 N=B.Forms.Num();
        if(B.Mesh->GetInstanceCount()!=N)
        {
            B.Mesh->ClearInstances();
            if(N) B.Mesh->AddInstances(B.Forms,false,false,false);
        }
        else if(N) B.Mesh->BatchUpdateInstancesTransforms(0,B.Forms,false,true,true);
        B.Forms.Reset();
    }
}

void AUndertow::Drum(FVector Center,float Radius,float Height,uint32 RGB,FRotator Rot,float Glow)
{
    Form(1,Center,FVector(Radius*2,Radius*2,Height),Rot,RGB,Glow);
}
void AUndertow::Box(FVector Center,FVector Size,uint32 RGB,FRotator Rot,float Glow)
{
    Form(0,Center,Size,Rot,RGB,Glow);
}
void AUndertow::Bar(FVector A,FVector B,float Width,uint32 RGB,float Glow)
{
    Box((A+B)*.5,FVector((B-A).Size()+.25,Width,Width),RGB,(B-A).Rotation(),Glow);
}
void AUndertow::Ring(FVector C,float Radius,float Width,uint32 RGB,float Glow,int32 Segments,float Amount,float Spin)
{
    const float Slice=2.f*PI/Segments;
    const int32 End=FMath::CeilToInt(Segments*Amount);
    for(int32 I=0;I<End;++I)
    {
        const float A=Slice*I+Spin;
        Box(C+FVector(FMath::Cos(A),FMath::Sin(A),0)*Radius,FVector(Width,Radius*Slice*1.013f,Width*.48f),
            RGB,FRotator(0,FMath::RadiansToDegrees(A),0),Glow);
    }
}

void AUndertow::DrawWater()
{
    if(WaterMat) WaterMat->SetScalarParameterValue(TEXT("StreamTime"),FlowTime);
    const uint32 Tint=bReverse?IceBlue:AmberUT;
    const FVector Up(0,0,1);
    for(int32 I=0;I<190;++I)
    {
        const float X=FMath::Sin(I*17.55f)*631;
        const float Y=FMath::Fmod(600000.f+I*647.f-FlowTime*(580+I%11*28),6000.f)-3000;
        const float Z=FMath::Cos(I*35.f+FlowTime*5)*5-11;
        Box(FVector(X,Y,Z),FVector(2+I%5,21+I%67,3),0xB7F3F1,FRotator(0,2*FMath::Sin(I*7.f),0),.57f);
    }
    if(bBottle && Hero.P.X>=-1030 && Hero.P.X<650 && Target().X>=-640 && FMath::Abs(Target().Y)<=1390)
    {
        const FVector A=Hero.P+FRotator(0,Hero.Yaw,0).RotateVector(FVector(28,38,136)), B=Target();
        Ring(B+Up*11,88,6,Tint,2,26,.82f,FlowTime*2);
        Ring(B+Up*11,19,6,Tint,2,12);
        for(int32 I=1;I<14;++I)
        {
            const float T=I/14.f;
            Box(FMath::Lerp(A,B,T)+Up*(520*T*(1-T)),FVector(5),Tint,FRotator::ZeroRotator,3);
        }
    }
    for(const auto& Flight:Flights)
    {
        const float T=Flight.Age/.33f;
        const FVector P=FMath::Lerp(Flight.A,Flight.B,T)+Up*(520*T*(1-T));
        ArtPart(TEXT("SuitBottle"),P,FRotator(T*520,0,0),FVector(1.45),Flight.Cold?IceBlue:AmberUT);
    }
    int32 Index=0;
    for(const auto& T:Tiles)
    {
        const float A=T.Age;
        const float Z=-5+.6f*Index++;
        if(T.Cold)
        {
            const float R=269*FMath::Clamp(.44f+A*3.9f,.44f,1.f);
            Form(1,T.P+Up*(Z-16),FVector(R*2,R*2,32),FRotator::ZeroRotator,0x60A6B6,.14f,2);
            Ring(T.P+Up*Z,R,4,A>7?DangerUT:IceBlue,A>7?1.6f:.48f,44);
            for(int32 I=0;I<12;++I)
            {
                const float B=I*PI/6+T.P.X*.033f;
                const FVector Edge=T.P+FVector(FMath::Cos(B),FMath::Sin(B),0)*R;
                ArtPart(TEXT("IceShelf"),Edge+Up*Z,FRotator(11,FMath::RadiansToDegrees(B),5));
            }
        }
        if(A<.85f)
        {
            for(int32 J=0;J<15;++J)
            {
                const float B=J*7.86f;
                const float H=FMath::Fmod(A*3+J*.353f,1.f);
                const FVector P=T.P+FVector(FMath::Cos(B)*73,FMath::Sin(B)*73,H*157);
                if(T.Cold) ArtPart(TEXT("IceSplint"),P,FRotator(26+410*A,49*J,0),FVector(.88f-A));
                else Form(2,P,FVector(19,19,64)*(.88f-A),FRotator(26,49*J,0),AmberUT,2);
            }
        }
    }
}

void AUndertow::DrawScene()
{
    if(bRoute)
    {
        switch(LevelNo)
        {
            case 1: DrawRun(); break;
            case 2: DrawRapids(); break;
            case 3: DrawInfiltration(); break;
            case 4: DrawArchive(); break;
            case 5: DrawRecall(); break;
        }
    }
    else
    {
        if(LevelNo<5) DrawObjectives();
        if(LevelNo==1)
        {
            for(const FVector& RelayUT:Calibrators)
                ArtPart(TEXT("StationRelay"),RelayUT-FVector(0,0,332*FMath::SmoothStep(0.f,.78f,FlashAge)),FRotator::ZeroRotator);
        }
        if(LevelNo==2 || LevelNo==5)
        {
            const float SpinUT=FlowTime*(LevelNo==5?16.f:9.f);
            ArtPart(TEXT("StationImpeller"),FVector(2140,0,490),FRotator(0,0,SpinUT));
            for(int32 S:{-1,1})
                ArtPart(TEXT("StationImpeller"),FVector(1900,S*1820,420),FRotator(0,0,-SpinUT),FVector(.74));
        }
        if(LevelNo==2) DrawWater();
        if(LevelNo==3) DrawSentries();
    }
    if(LevelNo==5 && !bRoute)
    {
        TidalField();
        DrawWarden();
        if(bEcho)
        {
            for(int32 I=History.Num()-1;I>=0;I-=7)
            {
                const auto& Sample=History[I];
                if(Sample.Moving) Box(Sample.P+FVector(0,0,12),FVector(14,14,6),AmberUT,FRotator(0,45,0),2);
            }
        }
        for(const auto& W:Waves)
        {
            Ring(Warden+FVector(0,0,25),W.R,17,DangerUT,3,92);
            Ring(Warden+FVector(0,0,15),W.R-46,5,AmberUT,2,92);
        }
        for(const auto& M:Marks)
        {
            const FVector C=M.P+FVector(0,0,14);
            Ring(C,204,9,DangerUT,4,38);
            Ring(C,205*(1-M.Age/1.05f),13,DangerUT,3,38);
            for(int32 S:{-1,1}) Bar(C+FVector(70,70*S,0),C-FVector(70,70*S,0),7,DangerUT,2);
        }
    }
    if((LevelNo==1 && !bRoute) || (bWin && !bDuet)) DrawDistrict();
    DrawEntropy();
    DrawOperative(0,Hero);
    if(bEcho) DrawOperative(1,Echo);
    else ActorsUT[1]->SetVisibility(false);
    for(auto& S:Sparks)
        Box(S.P,FVector(27,6,6)*(S.Life/S.Max),S.Tint,S.V.Rotation(),3.5f);
    Flush();
}
