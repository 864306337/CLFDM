#pragma once
#include "FunctionFilter.h"
#include <vtkPoints.h>
class BottomFilter :
    public FunctionFilter
{
public:
    BottomFilter();
    void SetBottomHeight(float height);
    float GetBottomHeight();
    void Filter(vtkPolyData* input);
    void Filter(vtkAlgorithmOutput* input);
    vtkPoints* GetBottomPoints();
private:
    vtkPoints* bottomPoints;
    float bottomHeight;
};

