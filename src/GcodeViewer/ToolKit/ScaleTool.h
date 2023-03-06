#pragma once
#include "BaseTool.h"

#include <vtkTransform.h>
#include <vtkTransformPolyDataFilter.h>
#include <vtkPolyData.h>


class ScaleTool :
    public BaseTool
{
public:
    ScaleTool();
    ~ScaleTool();

    bool ExecuteTool() override;


private:
    vtkTransformPolyDataFilter* transform;
};

