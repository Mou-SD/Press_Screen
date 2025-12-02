#ifndef __CALC_UTILITY_H
#define __CALC_UTILITY_H
/// <summary>
/// 
/// </summary>
/// <param name="Sensitivity. eg:1.000m/V, Sensitivity=1.000"></param>
/// <param name="normalRange. eg: Normal toque is 10Nm, normalRange=10.0"></param>
/// <param name="AD_Resolution. eg: 24bit Ad chip, AD_Resolution=24"></param>
/// <returns></returns>
double CalcTrqSensorGainBySensitivity(double Sensitivity, double normalRange, int AD_Resolution);

#endif