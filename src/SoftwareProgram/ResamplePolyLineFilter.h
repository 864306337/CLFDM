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
    void Filter(vtkPolyData* input);
    void Filter(vtkAlgorithmOutput* input);
private:

};

