#include "ToolKit.h"

vtkPolyData* ToolKit::Translate(vtkPolyData* polyData, double x, double y, double z)
{
	vtkSmartPointer<vtkTransform> t = vtkSmartPointer<vtkTransform>::New();
	t->Translate(x, y, z);
	t->Update();

	vtkTransformPolyDataFilter* transform = vtkTransformPolyDataFilter::New();
	transform->SetInputData(polyData);
	transform->SetTransform(t);
	transform->Update();

	return transform->GetOutput();
}

vtkPolyData* ToolKit::Rotate(vtkPolyData* polyData, double roll, double pitch, double yaw)
{
	vtkSmartPointer<vtkTransform> t = vtkSmartPointer<vtkTransform>::New();
	t->RotateX(roll);
	t->RotateY(pitch);
	t->RotateZ(yaw);
	t->Update();

	vtkTransformPolyDataFilter* transform = vtkTransformPolyDataFilter::New();
	transform->SetInputData(polyData);
	transform->SetTransform(t);
	transform->Update();

	return transform->GetOutput();
}

vtkPolyData* ToolKit::Scale(vtkPolyData* polyData, double x, double y, double z)
{
	vtkSmartPointer<vtkTransform> t = vtkSmartPointer<vtkTransform>::New();
	t->Scale(x, y, z);
	t->Update();

	vtkTransformPolyDataFilter* transform = vtkTransformPolyDataFilter::New();
	transform->SetInputData(polyData);
	transform->SetTransform(t);
	transform->Update();

	return transform->GetOutput();
}
