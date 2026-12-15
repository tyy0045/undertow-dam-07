        const auto& F=G->Finale;
        const bool Arriving=F.Act==0;
        const float Letterbox=Arriving?1.f-FMath::SmoothStep(3.32f,FFinaleUT::Arrival,F.Time):FMath::SmoothStep(0.f,.45f,F.Time);
        const float BarHeight=H*.099f*Letterbox;
        Panel(0,0,W,BarHeight,Ink);
        Panel(0,H-BarHeight,W,BarHeight,Ink);
        if(Arriving && F.Time<3.75f)
        {
            TextUT(TEXT("涡轮大厅    /    双翼闭锁"),W*.069f,H-BarHeight-151,15,Gold,false,true);
            TextUT(TEXT("守 闸 者"),W*.068f,H-BarHeight-91,57,Paper,false,true);
            Rule(W*.069f,H-BarHeight-42,W*.069f+76,H-BarHeight-42,3,Gold);
            Rule(W*.069f+81,H-BarHeight-42,W*.069f+230,H-BarHeight-42,2,Blue);
            TextUT(TEXT("ENTER    跳过"),W-163,H-40,16,Ash);
        }
        else if(!Arriving && F.Time>2.25f)
        {
            TextUT(TEXT("回声频道    /    “现在，轮到你接住我了。”"),C,H-BarHeight*.51f,21,Paper,true);
            Panel(0,0,W,H,Ink,FMath::SmoothStep(4.f,FFinaleUT::Collapse,F.Time));
        }
