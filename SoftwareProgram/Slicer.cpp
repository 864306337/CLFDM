#include "Slicer.h"
#include <vtkPolyDataMapper.h>
#include <vtkPolyDataNormals.h>
#include <vtkProperty.h>
#include <vtkDataArray.h>

#include <vtkCell.h>
#include <vtkCellArray.h>
#include <vtkCellData.h>

#include <vtkPoints.h>
#include <vtkPointSet.h>
#include <vtkPointData.h>
#include <vtkPolyDataConnectivityFilter.h>
#include <vtkFeatureEdges.h>

#include <vtkIdList.h>
#include <vtkIdTypeArray.h>
#include <vtkFillHolesFilter.h>
#include <vtkImplicitPolyDataDistance.h>
#include <vtkClipPolyData.h>

Slicer::Slicer()
{
	polyData = vtkPolyData::New();
	actor = vtkActor::New();

	surfaceData = vtkPolyData::New();
	offsetData = vtkPolyData::New();
	clippedData = vtkPolyData::New();

	thickness = 0.4;
}

Slicer::~Slicer()
{
	polyData->Delete();
	actor->Delete();

	surfaceData->Delete();
	offsetData->Delete();
	clippedData->Delete();
}

void Slicer::ExtractSurface()
{
	vtkNew<vtkPolyDataNormals> normalsFilter;
	normalsFilter->SetInputData(this->polyData);
	normalsFilter->SetComputeCellNormals(1);
	normalsFilter->SetComputePointNormals(1);
	normalsFilter->SetSplitting(0);
	normalsFilter->SetConsistency(0);
	normalsFilter->Update();

	vtkDataArray* cellNormals = normalsFilter->GetOutput()->GetCellData()->GetNormals();
	int nNormals = cellNormals->GetNumberOfTuples();
	int nPoints = this->polyData->GetNumberOfPoints();

	vtkNew<vtkPolyData> surface;

	vtkNew<vtkPoints> points;
	points->Allocate(nPoints);
	points->DeepCopy(polyData->GetPoints());
	for (int i = 0; i < points->GetNumberOfPoints(); i++)
	{
		vtkIdType id = i;
		double zero[3] = { 0,0,0 };
		points->SetPoint(id, zero);
	}

	vtkNew<vtkCellArray> cellArray;
	vtkIdList* pointIdList = vtkIdList::New();
	int cellType;

	for (int i = 0; i < nNormals; i++)
	{
		//提取法向量
		double normal[3];
		cellNormals->GetTuple(i, normal);
		//计算法向量与Z轴的夹角
		double angle = acos(math->Dot(normal, z));
		double theshold = 3.14159 / 2;
		if (angle > theshold)
			continue;
		//提取上表面(面数据+拓扑信息）
		vtkCell* cell;
		vtkIdType cellId;
		cellId = i;
		cell = polyData->GetCell(cellId);
		cellType = cell->GetCellType();
		cellArray->InsertNextCell(cell);
		vtkIdList* pointList = cell->GetPointIds();
		for (int j = 0; j < pointList->GetNumberOfIds(); j++)
		{
			vtkIdType pointId = pointList->GetId(j);
			points->SetPoint(pointId, polyData->GetPoint(pointId));
		}
	}
	//利用提取的点和单元数据构建上表面
	surface->SetPoints(points);
	surface->SetPolys(cellArray);
	//提取最大的连通区域
	vtkNew<vtkPolyDataConnectivityFilter> connectivityFilter;
	connectivityFilter->SetInputData(surface);
	connectivityFilter->SetExtractionModeToLargestRegion();
	connectivityFilter->Update();
	//补洞前先判断是否封闭
	vtkNew<vtkFeatureEdges> featureEdges;
	featureEdges->SetInputConnection(connectivityFilter->GetOutputPort());
	featureEdges->BoundaryEdgesOn();
	featureEdges->FeatureEdgesOff();
	featureEdges->ManifoldEdgesOff();
	featureEdges->NonManifoldEdgesOff();
	featureEdges->Update();
	int nOpenEdges = featureEdges->GetOutput()->GetNumberOfCells();
	if (nOpenEdges)
	{
		this->surfaceData = connectivityFilter->GetOutput();
	}
	else
	{
		//对连通区域填补洞
		vtkNew<vtkFillHolesFilter> holeFilter;
		holeFilter->SetInputConnection(connectivityFilter->GetOutputPort());
		holeFilter->SetHoleSize(2);
		holeFilter->Update();

		this->surfaceData =  holeFilter->GetOutput();
	}
}

void Slicer::OffsetSurface()
{
	//计算提取表面的顶点法向量
	vtkNew<vtkPolyDataNormals> surfaceNormals;
	surfaceNormals->SetInputData(surfaceData);
	surfaceNormals->SetComputePointNormals(1);
	surfaceNormals->SetComputeCellNormals(1);
	surfaceNormals->SetSplitting(0);
	surfaceNormals->SetConsistency(1);
	surfaceNormals->SetAutoOrientNormals(1);
	surfaceNormals->Update();
	//遍历顶点，利用法向量偏置顶点
	vtkPolyData* normalData = surfaceNormals->GetOutput();
	vtkDataArray* pointNormals = normalData->GetPointData()->GetNormals();
	int nPointNormals = pointNormals->GetNumberOfTuples();

	vtkNew<vtkPoints> temp;
	temp->DeepCopy(normalData->GetPoints());
	//提取边界
	vtkNew<vtkFeatureEdges> boundryFilter;
	boundryFilter->SetInputConnection(surfaceNormals->GetOutputPort());
	boundryFilter->BoundaryEdgesOn();
	boundryFilter->FeatureEdgesOff();
	boundryFilter->ManifoldEdgesOff();
	boundryFilter->NonManifoldEdgesOff();
	boundryFilter->Update();

	for (int i = 0; i < nPointNormals; i++)
	{
		//提取每个顶点的坐标和法向量
		double* org;
		org = normalData->GetPoint(i);
		double* nor;
		nor = normalData->GetPointData()->GetNormals()->GetTuple(i);
		//根据顶点法向量偏置顶点坐标
		double tar[3];
		vtkIdType id = boundryFilter->GetOutput()->FindPoint(org);
		bool isBoundry = false;
		/*if (id >= 0)  //边界的处理方法不通用
		{
			double* findPoint = boundryData->GetPoint(id);
			if (findPoint[0] != org[0] || findPoint[1] != org[1] || findPoint[2] != org[2])
				continue;
			else
				isBoundry = true;
		}*/
		if (isBoundry == false)//非边界顶点
		{
			math->MultiplyScalar(nor, thickness);
			math->Subtract(org, nor, tar);
		}
		else if (isBoundry == true) //边界顶点
		{
			double cosin = math->Dot(nor, z);
			double e[3] = { 0,0,-1 };
			math->MultiplyScalar(e, thickness);
			math->MultiplyScalar(e, 1 / cosin);
			math->Subtract(org, e, tar);
		}

		//更新原数据
		temp->SetPoint(i, tar);
	}
	normalData->SetPoints(temp);
	this->offsetData = normalData;
}

void Slicer::ClippedMesh()
{
	vtkImplicitPolyDataDistance* implicitPoly = vtkImplicitPolyDataDistance::New();
	implicitPoly->SetInput(offsetData);
	//implicitPoly->SetTolerance(0.5);

	vtkNew<vtkClipPolyData> clipFilter;
	clipFilter->SetInputData(polyData);
	clipFilter->SetClipFunction(implicitPoly);
	clipFilter->GenerateClippedOutputOn();
	clipFilter->Update();
	this->clippedData = clipFilter->GetOutput();
}

void Slicer::SetPolyData(vtkPolyData* polyData)
{
	this->polyData = polyData;
}

void Slicer::SetThickness(double T)
{
	this->thickness = T;
}

double Slicer::GetThickness()
{
	return this->thickness;
}

vtkActor* Slicer::GetSliceActor()
{
	vtkNew<vtkPolyDataMapper> mapper;
	mapper->SetInputData(clippedData);
	actor->SetMapper(mapper);
	return actor;
}

