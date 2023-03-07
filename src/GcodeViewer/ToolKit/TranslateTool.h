#pragma once
#include "BaseTool.h"

#include <vtkTransform.h>
#include <vtkTransformPolyDataFilter.h>
#include <vtkPolyData.h>


class TranslateTool :
    public BaseTool
{
public:
    TranslateTool();
    ~TranslateTool();

    bool ExecuteTool() override;


private:
    vtkTransformPolyDataFilter* transform;
};

