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

    void ExecuteTool() override;


private:
    vtkTransformPolyDataFilter* transform;
};

