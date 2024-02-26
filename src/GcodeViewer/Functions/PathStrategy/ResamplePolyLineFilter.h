#pragma once
#include "FunctionFilter.h"
#include <vtkCardinalSpline.h>
#include <vtkSplineFilter.h>
#include <vtkTriangleFilter.h>

class ResamplePolyLineFilter :
    public FunctionFilter
{
public:
    ResamplePolyLineFilter();
    //指向等分
    void Filter(vtkPolyData* input);
    //设置细分数量
    void SetNumberOfSubdivision(int num);
private:
    int numOfSub = -1;              //细分数量
};

