#pragma once
#include <vtkPolyData.h>
#include <vtkActor.h>
#include <vtkMath.h>

class Slicer
{
public:
	Slicer();
	~Slicer();
	void ExtractSurface();
	void OffsetSurface();
	void ClippedMesh();
	void SetPolyData(vtkPolyData* polyData);
	void SetThickness(double T);
	double GetThickness();
	vtkActor* GetSliceActor();
private:
	vtkPolyData* polyData;
	vtkPolyData* surfaceData;
	vtkPolyData* offsetData;
	vtkPolyData* clippedData;
	vtkActor* actor;

	static vtkMath* math;
	const double z[3] = { 0,0,1 };

	double thickness;

};

