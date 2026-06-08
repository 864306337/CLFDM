#pragma once
#include <vtkPoints.h>
#include <vtkPolyData.h>
#include <vtkIdTypeArray.h>
#include <vtkKdTree.h>
#include <vtkIdList.h>
#include <vtkPolyLine.h>
#include <vtkCellArray.h>

class ConnectPointsToLine
{
public:
	ConnectPointsToLine();
	vtkPolyData* Connect(vtkPoints* input);
	vtkPolyData* Connect(vtkPolyData* input);
	vtkPolyData* GetOutputData();

private:
	vtkPoints* pts;
	vtkIdType npts;
	vtkPolyData* polyData;
};

