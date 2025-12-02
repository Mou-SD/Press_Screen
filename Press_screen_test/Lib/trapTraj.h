//#include "C:/Program Files/Microsoft Visual Studio/2022/Professional/VC/Tools/MSVC/14.35.32215/include/stdbool.h"
#ifndef _TRAP_TRAJ_H
#define _TRAP_TRAJ_H
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct Step_t {
	double Y;           //S
	double Yd;          //V
	double Ydd;         //A
}Step_t;

typedef struct TrapezoidalTrajectory {
    struct Step_t  step_;
    double Xi_;
    double Xf_;
    double Vi_;

    double Ar_;
    double Vr_;
    double Dr_;

    double Ta_;
    double Tv_;
    double Td_;
    double Tf_;

    double yAccel_;

    double t_;
    bool Done ;
}TrapezoidalTrajectory;

typedef struct RampTrajectory {
    struct Step_t  step_;
    double  Xi_;
    double  Xo_;
    double  Tv_;
    double  RampRate_;
    bool    Done ;
} RampTrajectory;

bool TrapezoidalPlan(struct TrapezoidalTrajectory* pTT, double Xf, double Xi, double Vi,double Vmax, double Amax, double Dmax);
int TrapezoidalEval(struct TrapezoidalTrajectory* pTT, double t);

bool RampPlan(RampTrajectory* pRamp,double Xi, double Xo, double RampRate);
int RampEval(RampTrajectory* pRamp, double t);


#endif
