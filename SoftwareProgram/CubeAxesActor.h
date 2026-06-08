#pragma once
#include <vtkCubeAxesActor.h>
#include <vtkProperty.h>
#include <vtkCamera.h>
//创建一个坐标盒
class CubeAxesActor
{
public:
	CubeAxesActor();
	void SetCamera(vtkCamera* camera);
	vtkCubeAxesActor* GetCubeAxes();
private:
	vtkCubeAxesActor* axes;
};

