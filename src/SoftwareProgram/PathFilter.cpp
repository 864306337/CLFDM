#include "PathFilter.h"
#include "Utility.h"
#include "vtkFastMarchingGeodesicDistance.h"

PathFilter::PathFilter()
{
	isSetZero = false;
	radius = 0.4;
	zeroIdx = 0;
	sliceMode = 0;
	isocontour = vtkContourFilter::New();
	nContour = 0;

	this->contourCollection = vtkPolyDataCollection::New();
	contourCollection->InitTraversal();
}

void PathFilter::Filter(vtkPolyData* input)
{
	this->polyData = input;
	vtkPoints* ps = polyData->GetPoints();
	int num = polyData->GetNumberOfPoints();
	//没有设置零参考点就取模型包围盒的中心点
	if (isSetZero == false)
	{
		double* bound = polyData->GetBounds();
		double center[3];
		center[0] = (bound[1] - bound[0]) / 2;
		center[1] = (bound[3] - bound[2]) / 2;
		center[2] = bound[5];
		vtkIdType zeroIdx = polyData->FindPoint(center);
	}
	else if(isSetZero == true)
	{
		vtkMath* math;
		math->ClampValue((double)zeroIdx,0.0,(double)num);
	}
	
	vtkDoubleArray* distanceArray = vtkDoubleArray::New();
	distanceArray->SetNumberOfTuples(num);
	distanceArray->SetNumberOfComponents(1);
	//选择切片模式(路径规划走向)
	switch (this->sliceMode)
	{
	case 0:
		for (int i = 0; i < num; i++)
		{
			//使用快速匹配法计算测地距离
			vtkFastMarchingGeodesicDistance* geodesicDistance = vtkFastMarchingGeodesicDistance::New();
			geodesicDistance->SetFieldDataName("FMMDist");
			geodesicDistance->SetInputData(this->polyData);
			vtkIdList* list = vtkIdList::New();
			list->InsertNextId(zeroIdx);
			geodesicDistance->SetSeeds(list);
			geodesicDistance->Update();
			vtkDataArray* dataArray;
			dataArray = geodesicDistance->GetOutput()->GetPointData()->GetScalars();
			distanceArray = (vtkDoubleArray*)dataArray;
		}
		break;
	case 1:
		for (int i = 0; i < num; i++)
		{
			//取出每个点的x坐标存入array中
			double * p = ps->GetPoint(i);
			distanceArray->SetTuple1(i, p[0]);
		}
		break;
	case 2:
		for (int i = 0; i < num; i++)
		{
			//取出每个点的x坐标存入array中
			double* p = ps->GetPoint(i);
			distanceArray->SetTuple1(i, p[1]);
		}
		break; 
	case 3:
		for (int i = 0; i < num; i++)
		{
			//取出每个点的x坐标存入array中
			double* p = ps->GetPoint(i);
			distanceArray->SetTuple1(i, p[2]);
		}
		break;
	default:break;
	}
	
	//将各点的测地距离值加入为顶点属性构建测地距离场
	polyData->GetPointData()->SetScalars(distanceArray);
	//测地距离场可视化
	polyData->GetScalarRange(this->scalarRange);
	//等值线可视化
	//TODO:自己实行等值线
	vtkNew<vtkContourFilter> contour;
	contour->SetInputData(polyData);
	contour->ComputeNormalsOn();
	contour->SetComputeScalars(1);
	int i = 0;
	int d = 0;
	while(d<scalarRange[1])
	{
		int idc = i + 1;
		if (idc == 1)
			d = radius+scalarRange[0];
		else
			d = (2 * idc + 1) * radius+scalarRange[0];
		contour->SetValue(i, d);
		i++;
	}
	contour->Update();
	this->isocontour = contour;
	this->nContour = contour->GetNumberOfContours();
	//输出等值线
	this->outputData = contour->GetOutput();
	this->outputPort = contour->GetOutputPort();
}

void PathFilter::Filter(vtkAlgorithmOutput* input)
{
	vtkNew<vtkTriangleFilter> transform;
	transform->SetInputConnection(input);
	this->Filter(transform->GetOutput());
}



//void PathFilter::GeneratePath(vtkPolyData* input)
//{
//	this->polyData = input;
//	vtkPoints* ps = polyData->GetPoints();
//	int num = polyData->GetNumberOfPoints();
//	Utility* utivity = Utility::GetInstance();
//	//没有设置零参考点就取模型包围盒的中心点
//	if (isSetZero == false)
//	{
//		double* bound = polyData->GetBounds();
//		double center[3];
//		center[0] = (bound[1] - bound[0]) / 2;
//		center[1] = (bound[3] - bound[2]) / 2;
//		center[2] = bound[5];
//		vtkIdType zeroIdx = polyData->FindPoint(center);
//	}
//	else if (isSetZero == true)
//	{
//		vtkMath* math;
//		math->ClampValue((double)zeroIdx, 0.0, (double)num);
//	}
//
//	vtkDoubleArray* distanceArray = vtkDoubleArray::New();
//	distanceArray->SetNumberOfTuples(num);
//	distanceArray->SetNumberOfComponents(1);
//	//选择切片模式(路径规划走向)
//	switch (this->sliceMode)
//	{
//	case 0:
//		for (int i = 0; i < num; i++)
//		{
//			//使用快速匹配法计算测地距离
//			vtkFastMarchingGeodesicDistance* geodesicDistance = vtkFastMarchingGeodesicDistance::New();
//			geodesicDistance->SetFieldDataName("FMMDist");
//			geodesicDistance->SetInputData(this->polyData);
//			vtkIdList* list = vtkIdList::New();
//			list->InsertNextId(zeroIdx);
//			geodesicDistance->SetSeeds(list);
//			geodesicDistance->Update();
//			vtkDataArray* dataArray;
//			dataArray = geodesicDistance->GetOutput()->GetPointData()->GetScalars();
//			distanceArray = (vtkDoubleArray*)dataArray;
//		}
//		break;
//	case 1:
//		for (int i = 0; i < num; i++)
//		{
//			//取出每个点的x坐标存入array中
//			double* p = ps->GetPoint(i);
//			distanceArray->SetTuple1(i, p[0]);
//		}
//		break;
//	case 2:
//		for (int i = 0; i < num; i++)
//		{
//			//取出每个点的x坐标存入array中
//			double* p = ps->GetPoint(i);
//			distanceArray->SetTuple1(i, p[1]);
//		}
//		break;
//	case 3:
//		for (int i = 0; i < num; i++)
//		{
//			//取出每个点的x坐标存入array中
//			double* p = ps->GetPoint(i);
//			distanceArray->SetTuple1(i, p[2]);
//		}
//		break;
//	default:break;
//	}
//
//	//将各点的测地距离值加入为顶点属性构建测地距离场
//	polyData->GetPointData()->SetScalars(distanceArray);
//	//测地距离场可视化
//	polyData->GetScalarRange(this->scalarRange);
//	//等值线可视化
//	//TODO:逐条生成等高线后处理顶点，然后逐条保存
//	//创建线缓存，防止遍历重复线
//	for (double d = (this->scalarRange[0] + this->radius); d <= (this->scalarRange[1] - this->radius); d += this->radius)
//	{
//		vtkCellArray *lines = polyData->GetLines();
//		for (int i = 0; i < lines->GetNumberOfCells(); i++)
//		{
//			
//		}
//	}
//
//
//	//int i = 0;
//	//int d = 0;
//	////从低向高层循环生成单条等高线,polyData中保存有测地距离场
//	//while (d < scalarRange[1])
//	//{
//	//	//TODO:自行实现生成一条等高线
//	//	vtkNew<vtkContourFilter> contour;
//	//	contour->SetInputData(polyData);
//	//	int idc = i + 1;
//	//	if (idc == 1)
//	//		d = radius + scalarRange[0];
//	//	else
//	//		d = (2 * idc + 1) * radius + scalarRange[0];
//	//	contour->GenerateValues(1, d, d);
//	//	contour->Update();
//
//	//	//Test自行实现的等高线
//	//	//对顶点排序
//	//	vtkPoints* pts = utivity->GenerateContour(polyData, distanceArray, d);
//	//	if (pts->GetNumberOfPoints() == 0)
//	//	{
//	//		i++;
//	//		continue;
//	//	}
//	//	cout << pts->GetNumberOfPoints() << endl;
//	//	
//	//	vtkIdTypeArray* order = vtkIdTypeArray::New();
//	//	order = utivity->SortPointsByCloestNeighbor(pts);
//	//	//根据顶点顺序给原顶点集插入2D属性
//	//	vtkDoubleArray* property = vtkDoubleArray::New();
//	//	property->SetNumberOfTuples(pts->GetNumberOfPoints());
//	//	property->SetNumberOfComponents(2);
//	//	property->SetName("WeightAndOrder");
//	//	for (int j = 0; j < order->GetNumberOfTuples(); j++)
//	//	{
//	//		//取出顺序中的顶点索引
//	//		vtkIdType pid = order->GetTuple1(j);
//	//		//根据索引找出对应的顶点属性槽位，然后填充2D属性（等高度值，顺序）
//	//		property->SetTuple2(pid, d, j);
//	//	}
//	//	//将2D属性集插入到等高线的数据中
//	//	contour->GetOutput()->GetPointData()->SetScalars(property);
//	//	//将单条等高线数据保存起来
//	//	this->contourCollection->AddItem(contour->GetOutput());
//	//	i++;
//	//}
//
//}

void PathFilter::SetZeroPoint(vtkIdType input)
{
	this->zeroIdx = input;
	this->isSetZero = true;
}

void PathFilter::SetZeroPointToCenter(vtkPolyData* input)
{
	this->polyData = input;
	double* center = input->GetCenter();
	vtkIdType centerId = input->FindPoint(center);
	this->SetZeroPoint(centerId);
}

void PathFilter::SetSliceModeToPoint()
{
	this->sliceMode = 0;
}

void PathFilter::SetSliceModeToXaxis()
{
	this->sliceMode = 1;
}

void PathFilter::SetSliceModeToYaxis()
{
	this->sliceMode = 2;
}

void PathFilter::SetSliceModeToZaxis()
{
	this->sliceMode = 3;
}

//0:point  1:x  2:y  3:z
void PathFilter::SetSliceMode(int m)
{
	this->sliceMode = m;
}

vtkActor* PathFilter::GeodesicDistanceField()
{
	vtkNew<vtkLookupTable> lut;
	lut->Build();
	vtkNew<vtkPolyDataMapper> mapper;
	mapper->SetInputData(polyData);
	mapper->SetLookupTable(lut);
	mapper->SetScalarRange(scalarRange);

	vtkSmartPointer<vtkActor> field = vtkSmartPointer<vtkActor>::New();
	field->SetMapper(mapper);
	
	return field;
}

vtkContourFilter* PathFilter::GetContour()
{
	return this->isocontour;
}

double PathFilter::GetNumberOfContour()
{
	return this->nContour;
}

vtkPolyDataCollection* PathFilter::GetContourCollection()
{
	return this->contourCollection;
}

