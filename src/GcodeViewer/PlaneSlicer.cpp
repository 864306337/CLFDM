#include "PlaneSlicer.h"
#include "Logging.h"
#include "Utility.h"
#include "ExtractSurfaceFilter.h"
#include <vtkDelaunay2D.h>
#include <vtkTriangleFilter.h>
#include <vtkCleanPolyData.h>
#include <vtkLinearExtrusionFilter.h>


PlaneSlicer::PlaneSlicer()
{
}

void PlaneSlicer::Filter(vtkPolyData* input)
{
	this->polyData = input;
	//赋予高度属性值
	vtkSmartPointer<vtkDoubleArray> scalars = vtkSmartPointer<vtkDoubleArray>::New();
	scalars->SetNumberOfComponents(1);
	for (vtkIdType i = 0; i < polyData->GetNumberOfPoints(); i++)
	{
		double p[3];
		polyData->GetPoint(i, p);
		scalars->InsertNextValue(p[2]);
	}
	
	//---------------------------------------------平面切片--------------------------------------------
	if (mode == ContourMode)
	{
		
		polyData->GetPointData()->SetScalars(scalars);
		//根据高度做等值线切片
		vtkBandedPolyDataContourFilter* contour = vtkBandedPolyDataContourFilter::New();
		contour->SetInputData(polyData);
		contour->SetScalarModeToValue();
		contour->SetClipping(true);
		contour->GenerateContourEdgesOn();
		double* range = scalars->GetRange();
		vtkIdType index = 0;
		double value = range[0] + this->thickness;
		while (value < range[1])
		{
			contour->SetValue(index++, value);
			value += thickness;
		}
		contour->Update();
		contour->GetOutput(1)->GetPointData()->SetScalars(contour->GetOutput()->GetPointData()->GetScalars());
		outputData = contour->GetOutput(1);					//outputData保存整体结果
		
		Utility* u = Utility::GetInstance();
		value = range[0] + this->thickness;
		while (value < range[1])
		{
			vtkThreshold* threshold = vtkThreshold::New();
			threshold->SetInputData(contour->GetOutput(1));
			threshold->SetUpperThreshold(value);
			threshold->SetLowerThreshold(value);
			threshold->Update();
			auto l = u->UnstructuredGridToPolyData(threshold->GetOutput());
			layers.push_back(l);
			value += thickness;
		}
	}
	else if (mode == CutterMode)
	{
		//提取高度范围
		double* range = scalars->GetRange();
		double value = range[0] + this->thickness;
		int index = 0;
		//遍历高度做裁剪切片
		vtkAppendPolyData* append = vtkAppendPolyData::New();
		while (value < range[1])
		{
			//创建裁剪器
			vtkSmartPointer<vtkPlane> cutFunction = vtkSmartPointer<vtkPlane>::New();
			cutFunction->SetOrigin(0, 0, value);
			cutFunction->SetNormal(0, 0, 1);
			//裁剪切片
			vtkCutter* cutter = vtkCutter::New();
			cutter->SetInputData(polyData);
			cutter->SetCutFunction(cutFunction);
			cutter->SetGenerateCutScalars(true);
			cutter->SetSortByToSortByCell();
			cutter->Update();
			auto l = cutter->GetOutput();
			//存储当前层切片
			layers.push_back(l);			//layers按数组保存各层结果
			append->AddInputData(cutter->GetOutput());
			value += thickness;
		}
		append->Update();
		outputData = append->GetOutput();					//outputData保存整体结果
	}




	//------------------------------------------------路径点顺序处理-----------------------------------
	for (int i = 0; i < layers.size(); i++)														//逐层处理切片路径
	{
		vtkPolyData* layer = layers[i];
		if (layer->GetNumberOfPoints() == 0) {continue; }											//跳过无顶点层
		auto path = this->SortLayerPoints(layer);
		vector<vector<PlaneNode>> layerPoints;
		for (auto iter = path.begin(); iter != path.end(); iter++)								//遍历每一条路径
		{
			vector<PlaneNode> pathPoints;
			for (auto sub_iter = (*iter).begin(); sub_iter != (*iter).end(); sub_iter++)		//遍历每一个顶点
			{
				PlaneNode node;
				layer->GetPoint((*sub_iter), node.p);											//提取顶点信息
				pathPoints.push_back(node);														//存储顶点信息
			}
			layerPoints.push_back(pathPoints);													//存储单条路径
		}
		this->planPaths.push_back(layerPoints);													//存储单层路径
	}
	
}

void PlaneSlicer::SetSliceModeToContour()
{
	this->mode = ContourMode;
}

void PlaneSlicer::SetSliceModeToCutter()
{
	this->mode = CutterMode;
}


void PlaneSlicer::SetLayerHeight(double input)
{
	this->thickness = input;
}

int PlaneSlicer::GetNumberOfLayers()
{
	return this->numOfLayers;
}

vector<vtkPolyData*> PlaneSlicer::GetLayers()
{
	return this->layers;
}

vector<vector<vector<PlaneNode>>> PlaneSlicer::GetPlanPaths()
{
	return this->planPaths;
}

vtkPolyData* PlaneSlicer::GetWholeSlicePolyData(vector<vtkPolyData*> curves, double step)
{
	vtkAppendPolyData* append1 = vtkAppendPolyData::New();
	for (int i = 0; i < curves.size(); i++)
	{
		append1->AddInputData(curves[i]);
	}
	append1->Update();
	vtkSmartPointer<vtkTransform> t = vtkSmartPointer<vtkTransform>::New();
	t->Translate(0, 0, step);
	t->Update();
	vtkTransformPolyDataFilter* transform = vtkTransformPolyDataFilter::New();
	transform->SetInputData(append1->GetOutput());
	transform->SetTransform(t);
	transform->Update();
	vtkAppendPolyData* append2 = vtkAppendPolyData::New();
	append2->AddInputData(transform->GetOutput());
	append2->AddInputData(this->outputData);
	append2->Update();
	return append2->GetOutput();
}

void PlaneSlicer::SetSettings(Settings* input)
{
	SetLayerHeight(input->get<double>("平面层厚"));
}

vtkPolyDataCollection* PlaneSlicer::GetResultLayers()
{
	//------------------------------------------------生成切片平面------------------------------------
	this->resultLayers = vtkSmartPointer<vtkPolyDataCollection>::New();
	Utility* u = Utility::GetInstance();
	for (int i = 0; i < layers.size(); i++)
	{
		auto l = layers[i];

		vtkSmartPointer<vtkLinearExtrusionFilter> extrusion = vtkSmartPointer<vtkLinearExtrusionFilter>::New();
		extrusion->SetInputData(l);
		extrusion->SetExtrusionTypeToVectorExtrusion();
		extrusion->SetVector(0, 0, -1);
		extrusion->SetScaleFactor(5);
		extrusion->Update();

		vtkSmartPointer<vtkFillHolesFilter> fill = vtkSmartPointer<vtkFillHolesFilter>::New();
		fill->SetInputData(extrusion->GetOutput());
		fill->SetHoleSize(150);
		fill->Update();

		ExtractSurfaceFilter* extract = new ExtractSurfaceFilter();
		extract->ExtractTopSurface(u->RemeshByVCG(fill->GetOutput(), 2.0));
		vtkSmartPointer<vtkCleanPolyData> clean = vtkSmartPointer<vtkCleanPolyData>::New();
		clean->SetInputData(extract->GetTopSurface());
		clean->Update();
		l = u->RemeshByVCG(clean->GetOutput(), 2.0);

		vtkSmartPointer<vtkDoubleArray> ts = vtkSmartPointer<vtkDoubleArray>::New();
		ts->SetNumberOfComponents(1);
		ts->SetName("Thickness");
		ts->SetNumberOfTuples(l->GetNumberOfPoints());
		ts->Fill(this->thickness);
		l->GetPointData()->SetScalars(ts);
		l->GetPointData()->SetActiveScalars("Thickness");

		resultLayers->AddItem(l);
	}
	resultLayers->InitTraversal();
	return resultLayers;
}

vtkPolyData* PlaneSlicer::GetResultLayersData()
{
	vtkAppendPolyData* append = vtkAppendPolyData::New();
	for (int i = 0; i <layers.size(); i++)
	{
		append->AddInputData(layers[i]);
	}
	append->Update();
	return append->GetOutput();
}

int PlaneSlicer::GetNeibourPointId(vtkIdType& pid, vtkIdType& cid, vtkPolyData* data)
{
	vtkIdList* inpts = vtkIdList::New();
	inpts->InsertNextId(pid);
	vtkIdList* cids = vtkIdList::New();
	data->GetCellNeighbors(cid, inpts, cids);

	if (cids->GetNumberOfIds() == 0)
		return 0;

	vtkIdList* neipts = vtkIdList::New();
	vtkIdType tmpcid = cid;
	for (int i = 0; i < cids->GetNumberOfIds(); i++)
	{
		if (cids->GetId(i) != cid)
		{
			cid = cids->GetId(i);
			break;
		}
	}

	if (cid == tmpcid)
		return 0;

	vtkCell* cell = data->GetCell(cid);
	neipts = cell->GetPointIds();
	vtkIdType tmppid = pid;
	for (int i = 0; i < neipts->GetNumberOfIds(); i++)
	{
		if (pid != neipts->GetId(i))
		{
			pid = neipts->GetId(i);
			break;
		}
	}

	if (pid == tmppid)
		return 0;

	return cids->GetNumberOfIds();
}

vector<list<vtkIdType>> PlaneSlicer::SortLayerPoints(vtkPolyData* input)
{
	input->BuildLinks();
	vector<list<vtkIdType>> paths;		//顶点顺序

	vtkSmartPointer<vtkKdTreePointLocator> plocator = vtkSmartPointer<vtkKdTreePointLocator>::New();
	plocator->SetDataSet(input);
	plocator->BuildLocator();

	vtkSmartPointer<vtkCellLocator> clocator = vtkSmartPointer<vtkCellLocator>::New();
	clocator->SetDataSet(input);
	clocator->BuildLocator();

	set<vtkIdType> visited_point;		//脏数据顶点
	set<vtkIdType> visited_cell;		//脏数据单元
	set<vtkIdType> visiting_cell;		//未访问单元
	
	for (vtkIdType i = 0; i < input->GetNumberOfCells(); i++) { visiting_cell.insert(i); }
	
	vtkIdType seedCID;					//初始种子单元 
	while (visiting_cell.size() > 0)	//循环直至所有cell访问完毕
	{
		seedCID = *(visiting_cell.begin());
		visiting_cell.erase(seedCID);
		vtkIdType curCID = seedCID;
		list<vtkIdType> curPath;

		vtkIdList* pts = vtkIdList::New();
		input->GetCellPoints(curCID, pts);

		vtkIdType left = pts->GetId(0);
		vtkIdType right = pts->GetId(1);
		//TODO:寻找陷入死循环的地方
		int ncs = 1;
		while (ncs > 0)					//从左向沿拓扑遍历
		{
			if (visited_point.count(left) == 0)
			{
				curPath.push_front(left);

				visited_point.insert(left);
				visiting_cell.erase(curCID);

				ncs = GetNeibourPointId(left, curCID, input);
			}
			else
			{
				ncs = 0;
			}
		}
		curCID = seedCID;
		ncs = 1;
		while (ncs > 0)					//从右向沿拓扑遍历
		{
			if (visited_point.count(right) == 0)
			{
				curPath.push_back(right);

				visited_point.insert(right);
				visiting_cell.erase(curCID);

				ncs = GetNeibourPointId(right, curCID, input);

			}
			else
			{
				ncs = 0;
			}
		}
		if (curPath.size() > 0)
		{
			paths.push_back(curPath);
		}
	}
	return paths;
}

