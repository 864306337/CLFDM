#include "SurfaceReconstructionFilter.h"

SurfaceReconstructionFilter::SurfaceReconstructionFilter()
{
	recontrustionLevel = 2;
	subdivisionLevel = 1;
}


void SurfaceReconstructionFilter::Filter(vtkPolyData* input)
{
	this->polyData = input;
	for (vtkIdType i = 0; i < polyData->GetNumberOfPoints(); i++)
	{
		double p[3];
		polyData->GetPoint(i, p);
		p[2] = 0;
		polyData->GetPoints()->SetPoint(i, p);
		polyData->GetPoints()->Modified();
		polyData->Modified();
	}
	double* bounds = new double[6];
	polyData->GetBounds(bounds);
	bounds[0] *= 1.5;
	bounds[1] *= 1.5;
	bounds[2] *= 1.5;
	bounds[3] *= 1.5;

	vtkSmartPointer<vtkBoundedPointSource> randomPoint = vtkSmartPointer<vtkBoundedPointSource>::New();
	randomPoint->SetBounds(bounds);
	randomPoint->SetNumberOfPoints(polyData->GetNumberOfPoints() * this->recontrustionLevel);
	randomPoint->SetProduceCellOutput(true);
	randomPoint->Update();

	for (int i = 0; i < polyData->GetNumberOfPoints(); i++)
	{
		double p[3];
		polyData->GetPoint(i, p);
		randomPoint->GetOutput()->GetPoints()->InsertNextPoint(p);
		randomPoint->Modified();
	}

	vtkSmartPointer<vtkDelaunay2D> delaunay = vtkSmartPointer<vtkDelaunay2D>::New();
	delaunay->SetInputData(randomPoint->GetOutput());
	delaunay->Update();
	//选出边界内顶点
	vtkSmartPointer<vtkSelectPolyData> select = vtkSmartPointer<vtkSelectPolyData>::New();
	select->SetInputData(delaunay->GetOutput());
	select->SetLoop(polyData->GetPoints());
	select->SetSelectionModeToSmallestRegion();
	select->Update();

	this->outputData->DeepCopy(select->GetOutput());
}

void SurfaceReconstructionFilter::Filter(vtkPolyData* input, double* normalDirection)
{
	this->polyData = input;

	double* n1 = normalDirection;
	n1[0] = n1[0] * (-1);
	n1[1] = n1[1] * (-1);
	n1[2] = n1[2] * (-1);
	double n2[3] = { 0,0,1 };
	vtkMath* math;
	double* rotateVector = new double[3];
	math->Cross(n1, n2, rotateVector);
	double rotateAngle = math->AngleBetweenVectors(n1, n2);
	vtkPoints* cps = this->polyData->GetPoints();
	//旋转变换投影面到XoY平面，准备三角剖分
	vtkTransform* transform = vtkTransform::New();
	transform->RotateWXYZ(rotateAngle, rotateVector);
	vtkTransformPolyDataFilter* transformFilter = vtkTransformPolyDataFilter::New();
	transformFilter->SetInputData(this->polyData);
	transformFilter->SetTransform(transform);
	transformFilter->Update();
	//将旋转后的轮廓摘取Z值，并保存Z均值用于复原高度。
	double avg = 0;
	vtkPoints* transp = transformFilter->GetOutput()->GetPoints();
	for (int i = 0; i < transp->GetNumberOfPoints(); i++)
	{
		double* p = transp->GetPoint(i);
		avg += p[2];
		p[2] = 0;
		transp->SetPoint(i, p);
		transp->Modified();
	}
	avg = avg / transp->GetNumberOfPoints();
	transformFilter->GetOutput()->SetPoints(transp);
	transformFilter->Modified();
	//在边界点内部生成点集
	double* bounds = new double[6];
	transformFilter->GetOutput()->GetBounds(bounds);
	bounds[0] *= 1.5;
	bounds[1] *= 1.5;
	bounds[2] *= 1.5;
	bounds[3] *= 1.5;
	vtkBoundedPointSource* randomPoint = vtkBoundedPointSource::New();
	randomPoint->SetBounds(bounds);
	randomPoint->SetNumberOfPoints(transp->GetNumberOfPoints() * this->recontrustionLevel);
	randomPoint->SetProduceCellOutput(true);
	randomPoint->Update();
	//三角剖分
	vtkPoints* tmp1 = transformFilter->GetOutput()->GetPoints();
	for (int i = 0; i < tmp1->GetNumberOfPoints(); i++)
	{
		double* p = tmp1->GetPoint(i);
		randomPoint->GetOutput()->GetPoints()->InsertNextPoint(p);
		randomPoint->Modified();
	}
	vtkDelaunay2D* delaunay = vtkDelaunay2D::New();
	delaunay->SetInputData(randomPoint->GetOutput());
	delaunay->Update();
	//选出边界内顶点
	vtkSelectPolyData* select = vtkSelectPolyData::New();
	select->SetInputData(delaunay->GetOutput());
	select->SetLoop(transp);
	select->SetSelectionModeToSmallestRegion();
	select->Update();
	//remesh表面（或者细分）
	/*vtkLinearSubdivisionFilter* subdivision = vtkLinearSubdivisionFilter::New();
	subdivision->SetInputData(select->GetOutput());
	subdivision->SetNumberOfSubdivisions(this->subdivisionLevel);
	subdivision->Update();*/
	//所有点加上Z均值后反旋转变换还原（意味着重建表面完成）
	vtkPoints* recover = select->GetOutput()->GetPoints();
	for (int i = 0; i < recover->GetNumberOfPoints(); i++)
	{
		double* p = recover->GetPoint(i);
		p[2] += avg;
		recover->SetPoint(i, p);
		recover->Modified();
	}
	select->GetOutput()->SetPoints(recover);
	select->Modified();
	rotateVector[0] *= -1;
	rotateVector[1] *= -1;
	rotateVector[2] *= -1;
	vtkTransform* recoverTransform = vtkTransform::New();
	recoverTransform->RotateWXYZ(rotateAngle, rotateVector);
	vtkTransformPolyDataFilter* recoverFilter = vtkTransformPolyDataFilter::New();
	recoverFilter->SetInputConnection(select->GetOutputPort());
	recoverFilter->SetTransform(recoverTransform);
	recoverFilter->Update();

	this->outputData = recoverFilter->GetOutput();
	this->outputPort = recoverFilter->GetOutputPort();
}

void SurfaceReconstructionFilter::Filter(vtkAlgorithmOutput* input, double* normalDirection)
{
	vtkTriangleFilter* tri = vtkTriangleFilter::New();
	tri->SetInputConnection(input);
	tri->Update();
	this->Filter(tri->GetOutput(), normalDirection);
}

void SurfaceReconstructionFilter::SetRecontrustionLevel(int level)
{
	this->recontrustionLevel = level;
}

void SurfaceReconstructionFilter::SetSubdivisionLevel(int level)
{
	this->subdivisionLevel = level;
}
