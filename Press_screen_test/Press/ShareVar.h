#ifndef __ShareVar_H
#define __ShareVar_H

//typedef struct {
//    float	fVelocity;
//    float	fForce;
//    float   fAngle;
//    float   fMotorTemp;
//    float	fTorqueCurr;
//    float   fTorqueCurr2; //calibration with Inertia
//    float   fTorqueCurr3;
//    float   fSensorForce;
//    double	fServoPos;
//    double  fSensorPos;
//    //float 	fCompensateForce;
//} sRT_Fbk;

typedef struct {
    float   timestamp;
    float   fShift;
    float	fVelocity;
    float	fForce;
} sRT_CurvePoint;


//typedef struct {
//    double	fMinLimit;
//    double  fMaxLimit;
//} sPosSensorDescr;

//typedef struct {
//    double	CalibraGain;
//    double  CalibraOffset;
//} sCalibrationSet;


//extern sCalibrationSet gCraftCalibration;
//extern sRT_Fbk gRtFbk[AxisNum];
extern sRT_CurvePoint gRTCurvePoint;
//extern sPosSensorDescr PosSensorDescr;

#endif
