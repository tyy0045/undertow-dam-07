#pragma once

// Either contact can be recorded first. The replay meets them in reverse.
struct FEchoPracticeUT
{
    int32 Contacts=0, First=0, Catches=0, Misses=0;
    static constexpr float PulseTime=2.15f;
    static constexpr float Radius=187.f;
    static FVector At(int32 Side) { return FVector(-540,Side?430:-430,0); }
    FVector Target() const { return At(Contacts?1-First:0); }
    static FVector Cover(FVector Shield)
    {
        return Shield+(Shield-FVector(625,0,0)).GetSafeNormal2D()*195;
    }
};
