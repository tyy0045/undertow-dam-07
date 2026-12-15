#pragma once

// 0 arrival, 1 recorded cover, 2 ground fault, 3 the crown,
// 4 temporal pincer, 5 collapse. Time advances in fixed simulation ticks.
struct FFinaleUT
{
    int32 Act=0, Fault=0, Petal=0, Hits=0;
    float LostWingAt[2]={-100.f,-100.f};
    float Time=0, Charge=0, Bloom=0, Flash=0, Strain=0;
    float Survey=0, Rest=0;
    static constexpr int32 Hold=1;
    static constexpr float Reveal=1.82f;
    FVector FaultPoint=FVector::ZeroVector;
    bool Warned=false;
    static constexpr int32 FaultCount=4, PetalCount=6;
    static constexpr float Arrival=4.4f, Collapse=4.7f;
    static constexpr float Windup=1.2f, BloomTime=2.34f;
    bool Cinema() const { return Act==0 || Act==5; }
    FVector Well(int32 I) const
    {
        const FVector Wells[FaultCount]={
            FVector(-930,495,0),FVector(340,-1020,0),
            FVector(230,1050,0),FVector(-870,-690,0)};
        return Wells[FMath::Clamp(I,0,FaultCount-1)];
    }
    bool Cold() const { return Petal%2==0; }
    FVector Halo(int32 I) const
    {
        // The crown tracks around the iris with an oscillation that
        // never drops a target below deck or hides it behind the motor.
        const float Arc=FMath::DegreesToRadians(17.f+I*29.2f+11.f*FMath::Sin(Time*.92f));
        return FVector(509,693*FMath::Cos(Arc),205+576*FMath::Sin(Arc));
    }
    int32 Index() const { return IndexAt(Petal); }
    int32 IndexAt(int32 Number) const
    {
        constexpr int32 Order[PetalCount]={4,1,5,2,0,3};
        return Order[FMath::Clamp(Number,0,PetalCount-1)];
    }
    FVector Heart(bool Reversed) const
    {
        const float S=(CoreSide()?1.f:-1.f)*(Reversed?-1.f:1.f);
        return FVector(365,S*379,352);
    }
    bool CoreSide() const { return Hits>=9; }
};
