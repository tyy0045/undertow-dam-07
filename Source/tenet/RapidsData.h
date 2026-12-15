#pragma once

struct FRapidsUT
{
    bool Thawed=false, Upstairs=false, OnFloat=false, Returned=false;
    bool Landed=false, AtPontoon=false;
    bool TestedSprint=false, TestedDash=false;
    int32 LastFalls=0, Pilot=0;
    float WetTime=0, Shutter=0, LiftZ=0, Bridge=0;
};
