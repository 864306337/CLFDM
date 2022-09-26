#pragma once
#include "BaseTool.h"

#include <vtkTransform.h>
#include <vtkTransformPolyDataFilter.h>
#include <vtkPolyData.h>


class RotateTool :
    public BaseTool
{
public:
    RotateTool();
    ~RotateTool();

    void ExecuteTool() override;
    

private:
    vtkTransformPolyDataFilter* transform;
};

