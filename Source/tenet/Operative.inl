// Visuals for both copies of the operator. Playback samples the same skeletal
// pose at the recorded gait time, even while the replay clock runs backwards.
void AUndertow::DrawOperative(int32 Id,const FTimePose& Pose)
{
    auto* Skel=ActorsUT[Id].Get();
    // Only the animation pose and sockets are sampled from the reference
    // component. Enable the debug body for manual fitting comparisons only.
    constexpr bool DebugBody=false;
    Skel->SetVisibility(DebugBody);
    const FVector P=Pose.P;
    const FRotator MeshFacing(0,Pose.Yaw,0);
    const FVector Up(0,0,1);
    const FVector Motion=MeshFacing.UnrotateVector(Pose.Direction);
    const bool Stance=Pose.Guard || (!bRiverScene && (Pose.Focus || Pose.Braced));
    int32 Stride=0;
    if(Pose.Moving)
    {
        if(FMath::Abs(Motion.X)>=FMath::Abs(Motion.Y)) Stride=Motion.X<0?2:1;
        else Stride=Motion.Y<0?3:4;
    }
    int32 Clip=Stride+(Stance?5:0);
    if(AirZ>0 && bRoute && (LevelNo==1 || LevelNo==3)) Clip=JumpSpeed>0?10:11;
    if(!Moves.IsValidIndex(Clip) || !Moves[Clip]) Clip=Stride;
    if(!Moves.IsValidIndex(Clip) || !Moves[Clip]) Clip=0;
    const float Low=Id?0:Duck;
    Skel->SetWorldScale3D(FVector(1.12,1.12,1.12-.235*Low));
    Skel->SetWorldLocationAndRotation(P,FRotator(0,Pose.Yaw-90,Low*14));
    if(Moves.IsValidIndex(Clip) && Moves[Clip])
    {
        // Never sample last frame's wrist while the current frame's beam is on.
        if(LastMove[Id]<0)
        {
            Skel->SetComponentTickEnabled(false);
            Skel->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        }
        if(LastMove[Id]!=Clip)
        {
            Skel->SetAnimation(Moves[Clip]);
            LastMove[Id]=Clip;
        }
        const float Length=FMath::Max(.001f,Moves[Clip]->GetPlayLength());
        Skel->SetPosition(Clip==10?Length*(1-JumpSpeed/560.f):FMath::Fmod(Pose.Step,Length),false);
        Skel->TickAnimation(0,false);
        Skel->RefreshBoneTransforms();
    }

    constexpr uint32 Shell=0x263A48;
    const uint32 Hue=Id || !bReverse?AmberUT:IceBlue;
    const uint32 Hard=Id?0x68381E:Shell;
    const uint32 Dye=Hue|(Id?0x01000000u:0u);
    const float Beam=Id?EchoBeam:PlayerBeam;
    if(Id || Pose.Guard)
        Ring(P+Up*4,66,3,Hue,1.6f,28,.83f,Pose.Yaw*PI/180+.54f);

    // All shell parts follow the sampled skeleton, including when playing
    // a previous recording. Never integrate rotations from live inputs here.
    auto Fit=[&](const TCHAR* Name,FVector At,FRotator Angle,FVector Size=FVector(1))
    {
        return ArtPart(FName(Name),At,Angle,Size,Dye);
    };
    const FTransform Chest=Skel->GetSocketTransform(TEXT("spine_04"));
    const FVector F=Chest.GetUnitAxis(EAxis::Y), R=Chest.GetUnitAxis(EAxis::Z), U=Chest.GetUnitAxis(EAxis::X);
    const FVector Pack=Chest.GetLocation()+U*5-F*16;
    const FRotator BodyAngle=FRotationMatrix::MakeFromXY(F,R).Rotator();
    const FTransform Skull=Skel->GetSocketTransform(TEXT("head"));
    const FVector HF=Skull.GetUnitAxis(EAxis::Y), HR=Skull.GetUnitAxis(EAxis::Z), HU=Skull.GetUnitAxis(EAxis::X);
    const FVector Dome=Skull.GetLocation()+HU*3.4+HF*.7;
    const FRotator Cap=FRotationMatrix::MakeFromXY(HF,HR).Rotator();
    if(!Fit(TEXT("SuitDome"),Dome,Cap))
        Form(2,Dome,FVector(27,23,30),Cap,Hard,0);
    if(Fit(TEXT("SuitPack"),Pack,BodyAngle))
    {
        const float Sweep=Id?-Pose.Step*125:FlowTime*125;
        Fit(TEXT("SuitRotor"),Pack-14.61*F+3.9*U,(FQuat(F,FMath::DegreesToRadians(Sweep))*BodyAngle.Quaternion()).Rotator());
    }
    else Box(Pack,FVector(20,35,39),Hard,BodyAngle);
    Fit(TEXT("SuitVest"),Chest.GetLocation()+U*5,BodyAngle,FVector(1,1,1-.18*Low));
    const FVector Heading=MeshFacing.Vector();
    auto Bone=[&](const TCHAR* Name){return Skel->GetSocketLocation(FName(Name));};
    const FVector HipL=Bone(TEXT("thigh_l")), HipR=Bone(TEXT("thigh_r"));
    const FRotator BeltAngle=FRotationMatrix::MakeFromZY(Up,HipR-HipL).Rotator();
    Fit(TEXT("SuitBelt"),(HipL+HipR)*.5+Up*9,BeltAngle);
    // The coveralls span the *current* distances between sockets. The
    // accordion sections at bends overlap both runs, even in a high step.
    auto Weave=[&](const TCHAR* Name,FVector A,FVector B,double LengthCM,double Width=1.)
    {
        const FVector Axis=(B-A).GetSafeNormal();
        if(Axis.IsNearlyZero()) return;
        const FVector Reference=FMath::Abs(Axis|Heading)>.91?Up:Heading;
        const FRotator RunRot=FRotationMatrix::MakeFromZX(Axis,Reference).Rotator();
        Fit(Name,A,RunRot,FVector(Width,Width,FVector::Dist(A,B)/LengthCM));
    };
    auto Bellows=[&](FVector A,FVector At,FVector B,double Radius)
    {
        FVector Bisector=(A-At).GetSafeNormal()+(At-B).GetSafeNormal();
        if(Bisector.IsNearlyZero()) Bisector=A-At;
        const FRotator JointRot=FRotationMatrix::MakeFromZ(Bisector).Rotator();
        Fit(TEXT("SuitLinerBellows"),At,JointRot,FVector(Radius*.1));
    };
    const FVector Hips=(HipL+HipR)*.5;
    const FVector Ribcage=Chest.GetLocation();
    const FVector Yoke=Ribcage+U*(13-3*Low);
    if constexpr(!DebugBody)
    {
        Fit(TEXT("SuitLinerSeat"),Hips,BeltAngle,FVector(1,1,1-.13*Low));
        Weave(TEXT("SuitLinerSpine"),Hips,Ribcage,34);
        Weave(TEXT("SuitLinerCowl"),Yoke,Dome,22);
    }
    auto Sleeve=[&](const TCHAR* Name,FVector Proximal,FVector Distal,double Size)
    {
        const FVector LocalZ=(Proximal-Distal).GetSafeNormal();
        const FRotator Angle=FMath::Abs(LocalZ|Heading)<.9?
            FRotationMatrix::MakeFromZX(LocalZ,Heading).Rotator():
            FRotationMatrix::MakeFromZY(LocalZ,Up^Heading).Rotator();
        Fit(Name,Proximal,Angle,FVector(1,1,FVector::Dist(Proximal,Distal)/Size));
    };
    for(bool RightSide:{false,true})
    {
        const FVector Shoulder=Bone(RightSide?TEXT("upperarm_r"):TEXT("upperarm_l"));
        const FVector Elbow=Bone(RightSide?TEXT("lowerarm_r"):TEXT("lowerarm_l"));
        const FVector Wrist=Bone(RightSide?TEXT("hand_r"):TEXT("hand_l"));
        const FVector Knee=Bone(RightSide?TEXT("calf_r"):TEXT("calf_l"));
        const FVector Ankle=Bone(RightSide?TEXT("foot_r"):TEXT("foot_l"));
        const FVector Toe=Bone(RightSide?TEXT("ball_r"):TEXT("ball_l"));
        const FVector Fingers=Bone(RightSide?TEXT("middle_01_r"):TEXT("middle_01_l"));
        const FVector Hip=RightSide?HipR:HipL;
        if constexpr(!DebugBody)
        {
            Weave(TEXT("SuitLinerShoulder"),Yoke,Shoulder,22);
            Weave(TEXT("SuitLinerSleeve"),Elbow,Shoulder,40,.82);
            Weave(TEXT("SuitLinerSleeve"),Wrist,Elbow,40,.69);
            Weave(TEXT("SuitLinerSleeve"),Knee,Hip,40,1.06);
            Weave(TEXT("SuitLinerSleeve"),Ankle,Knee,40,.78);
            Bellows(Yoke,Shoulder,Elbow,8.55);
            Bellows(Shoulder,Elbow,Wrist,6.86);
            Bellows(Elbow,Wrist,Fingers,5.11);
            Bellows(Ribcage,Hip,Knee,10.38);
            Bellows(Hip,Knee,Ankle,8.19);
            Bellows(Knee,Ankle,Toe,6.73);
        }
        Sleeve(TEXT("SuitArm"),Shoulder,Elbow,34);
        Sleeve(TEXT("SuitCuff"),Elbow,Wrist,29);
        Sleeve(RightSide?TEXT("SuitGloveR"):TEXT("SuitGloveL"),Wrist,Fingers,9.6);
        Sleeve(TEXT("SuitLeg"),Hip,Knee,44);
        Sleeve(TEXT("SuitShin"),Knee,Ankle,44);
        const FVector Sole=Toe-Ankle+Up*6;
        const FRotator BootAngle=FRotationMatrix::MakeFromXZ(Sole.GetSafeNormal(),Up).Rotator();
        Fit(TEXT("SuitBoot"),Ankle-Up*3,BootAngle);
    }
    // Mount the portable phase clock to the actual animated palm. Its
    // floating ring provides the origin for both the live and echo rays.
    const FVector Hand=Bone(TEXT("hand_r"));
    const FVector Palm=Bone(TEXT("middle_01_r"));
    const FVector Grip=FMath::Lerp(Hand,Palm,.82);
    // Deployment is visual only. The recorded guard and cover still start
    // on the button frame, so early blocks and short recordings remain valid.
    if(Id==0 && !bEcho) WallOpen[1]=0;
    float& Opening=WallOpen[Id];
    if(!bPausedUT && !bWin && !bDead)
    {
        if(LevelNo<4) Opening=0;
        else Opening=FMath::Clamp(Opening+FMath::Min(.1f,GetWorld()->GetDeltaSeconds())*
            (Pose.Guard?2.8f:-5.4f),0.f,1.f);
    }
    const float Unfold=FMath::SmoothStep(0.f,.45f,Opening);
    if(bRiverScene && bBottle)
    {
        const FVector Vessel=Grip+MeshFacing.RotateVector(FVector(2,3,-13));
        if(!Fit(TEXT("SuitBottle"),Vessel,MeshFacing))
            Drum(Vessel,6.6f,19,0x173442);
        Form(2,Vessel+Up*22,FVector(4,4,9+2*FMath::Sin(WorldTick*16)),FRotator::ZeroRotator,Hue,3);
    }
    else
    {
        const FRotator Readout=Beam>0?(Pose.Aim-Grip).Rotation():
            Stance?FRotator(Pose.Pitch,Pose.Yaw,0):
            FRotator(-55+10*FMath::Sin(Pose.Step*6),Pose.Yaw+12,-10);
        const FVector ToolCentre=Grip+(Up^Heading)*2.6;
        const bool Worn=Fit(TEXT("SuitProjector"),ToolCentre,Readout);
        if(Opening>0)
        {
            for(int32 Side:{-1,1})
            {
                const FVector Hinge=ToolCentre+Readout.RotateVector(FVector(16,Side*9,7));
                const FRotator Angle=(Readout.Quaternion()*FRotator(0,Side*(113-76*Unfold),0).Quaternion()).Rotator();
                Fit(TEXT("SuitWallWing"),Hinge,Angle,FVector(.72));
            }
        }
        if(Beam>0)
        {
            const FVector Start=Worn?ToolCentre+Readout.RotateVector(FVector(34,0,8)):Hand+(Pose.Aim-Hand).GetSafeNormal()*15;
            const float Power=FMath::Clamp(Beam*10,.2f,1.f);
            Bar(Start,Pose.Aim,3.3f*Power,Hue,4);
            Bar(Start,Pose.Aim,1.35f*Power,0xF5FFFF,6);
            Form(2,Start,FVector(11,11,11)*Power,FRotator::ZeroRotator,Hue,4);
            Form(2,Pose.Aim,FVector(15,15,15)*Power,FRotator::ZeroRotator,Hue,4);
        }
    }

    if(Opening<=.025f) return;
    // An optical field spans two outrigger trucks. Each rail slides inside
    // the previous shoe in depth. Only the moving light field uses lines.
    const FVector N=bRoute?FVector::ForwardVector:(Warden-P).GetSafeNormal2D();
    const FVector T=Up^N;
    const float E1=FMath::SmoothStep(.04f,.53f,Opening);
    const float E2=FMath::SmoothStep(.26f,.77f,Opening);
    const float E3=FMath::SmoothStep(.48f,1.f,Opening);
    const float Carriage[]={0.f,E1,E1+E2,E1+E2+E3};
    const float Half=76.f+44.f*Carriage[3];
    const FVector C=P+N*(69+35*Unfold)+Up*95;
    const uint32 Tint=BlockFX>0?0xFFFAE7:AmberUT;
    auto V=[&](double X,double Y){ return C+T*X+Up*Y; };
    const float Snap=FMath::SmoothStep(0.f,.25f,Opening);
    const FVector LiftScale(1,1,.32+.68*Snap);
    const float Height=85.f*LiftScale.Z;
    for(int32 S:{-1,1})
    {
        const FRotator SideRot(0,N.Rotation().Yaw,S>0?0:180);
        const FVector Corner=V(S*Half,0);
        ArtPart(TEXT("SuitWall"),Corner,SideRot,LiftScale,Tint);
        const FRotator RotorRot(0,N.Rotation().Yaw,S*(FlowTime*102+Unfold*168+BlockFX*238));
        ArtPart(TEXT("SuitWallHalo"),Corner-N*15.3,RotorRot,FVector(.6+.4*Snap),Tint);
        for(int32 J:{-1,1})
            for(int32 I=0;I<4;++I)
                ArtPart(TEXT("SuitWallBeam"),V(S*44*Carriage[I],J*Height)-N*(4.3*I),SideRot,FVector(1),Tint);
        if(Opening>.88f)
            Bar(V(S*Half,-Height-4),V(S*Half,-Height-4)-N*620,3,AmberUT,1.4f);
        for(int32 I=-2;I<=2;++I)
            Bar(V(S*(Half-45),I*24*Snap),V(S*(Half-9),I*24*Snap),1.1f,Tint,1.5f);
    }
    if(Opening<.22f) return;
    const float Extent=Half-14;
    for(int32 I=-6;I<=6;++I)
    {
        const float X=I*Extent/7;
        Bar(V(X,-Height+4),V(X,-27),1.f,Tint,1.23f);
        if(FMath::Abs(I)>3 || BlockFX>.28f) Bar(V(X,-27),V(X,Height-4),1.f,Tint,1.23f);
    }
    for(int32 I=0;I<2;++I)
        Bar(V(-Extent,-27-I*27),V(Extent,-27-I*27),1.1f,Tint,1.39f);
}
