#include "PrintPlatform.h"

PrintPlatform::PrintPlatform(int w, int h)
{
	int half_w = w / 2;
	int half_h = h / 2;
	origin = new double[3];
	origin[0] = -half_w;
	origin[1] = -half_h;
	origin[2] = 0;
	point1 = new double[3];
	point1[0] = half_w;
	point1[1] = -half_h;
	point1[2] = 0;
	point2 = new double[3];
	point2[0] = -half_w;
	point2[1] = half_h;
	point2[2] = 0;
	center = new double[3];
	center[0] = 0;
	center[1] = 0;
	center[2] = 0;
	normal = new double[3];
	normal[0] = 0;
	normal[1] = 0;
	normal[2] = 1;
	resolution_x = w / 10;
	resolution_y = h / 10;

	plane = vtkPlaneSource::New();
	plane->SetCenter(this->center);
	plane->SetOrigin(this->origin);
	plane->SetNormal(this->normal);
	plane->SetPoint1(this->point1);
	plane->SetPoint2(this->point2);
	plane->SetResolution(this->resolution_x, this->resolution_y);
	plane->Update();
}

vtkActor* PrintPlatform::getActor()
{
	this->planeActor.SetInput(this->plane->GetOutput());
	this->planeActor.SetWireFrame();
	return this->planeActor.GetActor();
}

vtkPolyData* PrintPlatform::GetData()
{
	return plane->GetOutput();
}
