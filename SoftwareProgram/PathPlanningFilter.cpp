#include "PathPlanningFilter.h"

PathPlanningFilter::PathPlanningFilter()
{
	paths = vtkActorCollection::New();
	paths->InitTraversal();
}

void PathPlanningFilter::Filter(vtkPolyDataCollection* input)
{
	this->layers = input;

	for (int i = 0; i < layers->GetNumberOfItems(); i++)
	{
		//计算边界
		vtkPolyData* layer = layers->GetNextItem();
		vtkSmartPointer<vtkPolyDataNormals> autoOriente = vtkSmartPointer<vtkPolyDataNormals>::New();
		autoOriente->SetInputData(layer);
		autoOriente->ComputePointNormalsOn();
		autoOriente->ComputeCellNormalsOn();
		autoOriente->AutoOrientNormalsOn();
		autoOriente->Update();
		layer = autoOriente->GetOutput();
		//是否Smooth切层
		if (this->isSmoothOn)
		{
			layer = u->SmoothMeshByVCG(layer, 10);
		}

		//计算测地距离场前先做Remesh
#ifdef REMESH_BEFORE_PLANNER
		if(this->isRemeshOn)
			layer = u->RemeshByVCG(layer);
#endif // REMESH_BEFORE_PLANNER

		//是否网格细化
		if (this->isSubdivision)
		{
			vtkButterflySubdivisionFilter* subdivision = vtkButterflySubdivisionFilter::New(); //细化应该也是可选
			subdivision->SetInputData(layer);
			subdivision->SetNumberOfSubdivisions(1);
			subdivision->Update();
			layer = subdivision->GetOutput();
		}

		//reference需要根据当前层号进行修改(0层时必须时边界模式)
		vtkPolyData* reference = vtkPolyData::New();
		if (i != layers->GetNumberOfItems() - 1)  //注意这里的-1,运行只到次顶层
		{
			int mode = i % 3;
			switch (mode)
			{
			case 0: reference = this->SetPathModeToYaxis(layer);  break;
			case 1: reference = this->SetPathModeToXaxis(layer);  break;
			case 2: reference = this->SetPathModeToBoundary(layer);  break;
			default:break;
			}
		}
		else if (i == layers->GetNumberOfItems() - 1)
		{
			reference = this->SetPathModeToBoundary(layer);
		}
		
		//计算测地距离场
		GeodeticFieldFilter geodetic;
		geodetic.SetComputeModeToVTK();
		geodetic.Filter(layer, reference);
		//计算等值线
		IsoContourFilter contour;
		contour.Filter(geodetic.GetOutputData(), geodetic.getGeodeticField());

		paths->AddItem(contour.GetEdgeActor());
		cout << "完成一层路径规划" << endl;

		//开始按序存储路径节点
		GeneratePathFilter gpath;
		gpath.isVisualizeThePath(this->isPathVisualize);

		if (i != layers->GetNumberOfItems() - 1)  //注意这里的-1,运行只到次顶层
		{
			int mode = i % 3;
			switch (mode)
			{
			case 0: this->pathsPolyData.push_back(gpath.GenerateLinkedPath(contour, 1));  break;
			case 1: this->pathsPolyData.push_back(gpath.GenerateLinkedPath(contour, 1));  break;
			case 2: this->pathsPolyData.push_back(gpath.GenerateLinkedPath(contour, 0));  break;
			default:break;
			}
		}
		else if (i == layers->GetNumberOfItems() - 1)
		{
			this->pathsPolyData.push_back(gpath.GenerateLinkedPath(contour, 0));
		}
		cout << "完成该层路径处理" << endl;
		//按顺序存储该层信息
		this->printPaths.push_back(gpath.GetPrintPath());
		this->linkedPaths.push_back(gpath.GetLinkedPaths());
	}
}

vtkActorCollection* PathPlanningFilter::GetPaths()
{
	return this->paths;
}

void PathPlanningFilter::SetSmoothOn(bool flag)
{
	this->isSmoothOn = flag;
}


vtkPolyData* PathPlanningFilter::SetPathModeToBoundary(vtkPolyData* layer)
{
	vtkFeatureEdges* boundary = vtkFeatureEdges::New();
	boundary->SetInputData(layer);
	boundary->SetBoundaryEdges(true);
	boundary->SetFeatureEdges(false);
	boundary->SetManifoldEdges(false);
	boundary->SetNonManifoldEdges(false);
	boundary->Update();

	vtkPolyDataConnectivityFilter* connect = vtkPolyDataConnectivityFilter::New();
	connect->SetInputData(boundary->GetOutput());
	connect->SetExtractionModeToLargestRegion();
	connect->Update();
	return connect->GetOutput();
}

vtkPolyData* PathPlanningFilter::SetPathModeToXaxis(vtkPolyData* layer)
{
	vtkPolyData* tmp = layer;
	//平面的起点
	double *center = tmp->GetCenter();
	//法向量中心点向X轴方向
	double normal[3] = { 0,center[1],0 };
	//创建切割平面
	vtkNew<vtkPlane> plane;
	plane->SetOrigin(center);
	plane->SetNormal(normal);
	//计算模型与平面的交线
	vtkCutter* cutter = vtkCutter::New();
	cutter->SetCutFunction(plane);
	cutter->SetInputData(tmp);
	cutter->Update();
	cout << "完成X轴模式参考点计算" << endl;
	//此处增加使用cutter来改变layer的拓扑结构
	layer = u->ModifyVertices(layer, cutter->GetOutput());
	return cutter->GetOutput();
}

vtkPolyData* PathPlanningFilter::SetPathModeToYaxis(vtkPolyData* layer)
{
	vtkPolyData* tmp = layer;
	//平面的起点
	double* center = tmp->GetCenter();
	//法向量为中心点向Y轴方向
	double normal[3] = { center[0],0,0 };
	//创建切割平面
	vtkNew<vtkPlane> plane;
	plane->SetOrigin(center);
	plane->SetNormal(normal);
	//计算模型与平面的交线
	vtkCutter* cutter = vtkCutter::New();
	cutter->SetCutFunction(plane);
	cutter->SetInputData(tmp);
	cutter->Update();
	cout << "完成Y轴模式参考点计算" << endl;
	//此处增加使用cutter来改变layer的拓扑结构
	layer = u->ModifyVertices(layer, cutter->GetOutput());
	return cutter->GetOutput();
}

vector<vector<pathNode>> PathPlanningFilter::GetPrintPaths()
{
	return this->printPaths;
}

vector<vtkPolyData*> PathPlanningFilter::GetPathsPolyData()
{
	return this->pathsPolyData;
}

void PathPlanningFilter::SetRemeshOn(bool flag)
{
	this->isRemeshOn = flag;
}

void PathPlanningFilter::SetSubdivision(bool flag)
{
	this->isSubdivision = flag;
}

void PathPlanningFilter::isVisualizeThePath(bool flag)
{
	this->isPathVisualize = flag;
}

