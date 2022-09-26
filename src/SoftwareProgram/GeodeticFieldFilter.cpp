#include "GeodeticFieldFilter.h"


GeodeticFieldFilter::GeodeticFieldFilter()
{
	this->field = vtkDoubleArray::New();
	this->idList = vtkIdList::New();
}

void GeodeticFieldFilter::Filter(vtkPolyData* input, vtkPoints* points)
{
	this->polyData = input;
	cout << "1" << endl;
	//0.1 初始化测地距离场大小
	this->field->SetNumberOfTuples(this->polyData->GetNumberOfPoints());
	this->field->SetNumberOfComponents(1);
	//0.2.获取模型和边界的点数
	int nPolyPoints = this->polyData->GetNumberOfPoints();
	cout << "2" << endl;
	int nBoundryPoints = points->GetNumberOfPoints();
	//1.根据点集生成种子集IdList
	std::set<vtkIdType> seeds;
	for (int i = 0; i < nBoundryPoints; i++)
	{
		double p[3];
		points->GetPoint(i, p);
		vtkIdType id = this->polyData->FindPoint(p);
		seeds.insert(id);
	}
	for (std::set<vtkIdType>::iterator it = seeds.begin(); it != seeds.end(); it++)
	{
		this->idList->InsertNextId(*it);
	}
	cout << "3" << endl;
	//2.利用IdList计算测地距离场
	//TODO:field 作为类的成员变量或者提取出所需要的信息作为成员变量
	vtkSmartPointer<vtkFastMarchingGeodesicDistance> geodesicField = vtkSmartPointer<vtkFastMarchingGeodesicDistance>::New();
	geodesicField->SetFieldDataName("FMMDist");
	geodesicField->SetInputData(this->polyData);
	geodesicField->SetSeeds(this->idList);
	geodesicField->Update();

	cout << "4" << endl;
	//3.提取测地距离场的数据加入到outputData中
	this->outputData = geodesicField->GetOutput();
	this->outputData->GetPointData()->SetActiveScalars("FMMDist");
	this->outputPort = geodesicField->GetOutputPort();
	this->field = this->outputData->GetPointData()->GetScalars();
	cout << "5" << endl;
}

void GeodeticFieldFilter::Filter(vtkPolyData* input, vtkPolyData* boundry)
{
	if (this->computeMode == 1)
	{
		this->Filter(input, boundry->GetPoints());
	}
	else if (this->computeMode == 2)
	{
		Utility* u = Utility::GetInstance();
		this->field = u->ComputeGeodesicDistanceWithCGAL(input, boundry->GetPoints());
		this->outputData = input;
	}
}

void GeodeticFieldFilter::Filter(vtkPolyData* input)
{
	this->polyData = input;
	this->field->SetNumberOfTuples(this->polyData->GetNumberOfPoints());
	this->field->SetNumberOfComponents(1);
	//find the point with max z value
	int num = polyData->GetNumberOfPoints();
	vtkIdType tag = 0;
	double maxValue[3] = { 0,0,0 };
	for (int i = 0; i < num; i++)
	{
		double* temp = polyData->GetPoint(i);
		if (maxValue[2] < temp[2])
		{
			maxValue[0] = temp[0];
			maxValue[1] = temp[1];
			maxValue[2] = temp[2];
			tag = i;
		}
	}
	//make the point with max z value as the source point of geodetic field
	//compute geodetic field of each point and save in array
	vtkIdList* list = vtkIdList::New();
	list->InsertNextId(tag);
	//compute the path
	vtkSmartPointer<vtkFastMarchingGeodesicDistance> geodesicField = vtkSmartPointer<vtkFastMarchingGeodesicDistance>::New();
	geodesicField->SetFieldDataName("FMMDist");
	geodesicField->SetInputData(this->polyData);
	geodesicField->SetSeeds(list);
	geodesicField->Update();
	
	this->outputData = geodesicField->GetOutput();
	this->outputData->GetPointData()->SetActiveScalars("FMMDist");
	this->outputPort = geodesicField->GetOutputPort();
	this->field = this->outputData->GetPointData()->GetScalars("FMMDist");
}

vtkDoubleArray* GeodeticFieldFilter::getGeodeticField()
{
	return (vtkDoubleArray*)this->field;
}

void GeodeticFieldFilter::SetComputeMode(int mode)
{
	if (mode == 1 || mode == 2)
	{
		this->computeMode = mode;
	}
	else
	{
		this->SetComputeModeToVTK();
	}
}

void GeodeticFieldFilter::SetComputeModeToVTK()
{
	this->computeMode = 1;
}

void GeodeticFieldFilter::SetComputeModeToCGAL()
{
	this->computeMode = 2;
}

