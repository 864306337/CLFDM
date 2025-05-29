#include "PathPlanningFilter.h"
#include "Logging.h"

PathPlanningFilter::PathPlanningFilter()
{
	paths = vtkActorCollection::New();
	paths->InitTraversal();
}

void PathPlanningFilter::Filter(vtkPolyDataCollection* input)
{
	this->layers = input;
	this->layers->InitTraversal();
	cout << "切片层数： " << layers->GetNumberOfItems() << endl;
	for (int i = 0; i < layers->GetNumberOfItems(); i++)
	{
		vtkPolyData* layer = layers->GetNextItem();
		vtkSmartPointer<vtkPolyData> origin = vtkSmartPointer<vtkPolyData>::New();
		origin->DeepCopy(layer);
		//合法性检查
		if (!Verify(layer)) continue;
		//计算边界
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
			layer = u->RemeshByVCG(layer, remeshParameter);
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
		//A:根据所选的路径模式执行不同的生成方案
		switch (patternMode)
		{
			case MIX_PATTERN:
			{
				if (i != layers->GetNumberOfItems() - 1)  //注意这里的-1,运行只到次顶层
				{
					//实现圆周和轴向的交替
					int mode = i % 3;
					switch (mode)
					{
					case 0: reference = this->SetPathModeToXaxis(layer);  break;
					case 1: reference = this->SetPathModeToYaxis(layer);  break;
					case 2: reference = this->SetPathModeToBoundary(layer);  break;
					default:break;
					}
				}
				else if (i == layers->GetNumberOfItems() - 1)
				{
					reference = this->SetPathModeToBoundary(layer);
				}
				break;
			}
			case BOUNDARY_PATTERN:
			{
				//实现重复圆周路径模式
				reference = this->SetPathModeToBoundary(layer);
				break;
			}
			case AXIES_PATTERN:
			{
				//实现X轴和Y轴方向的交替
				if (i % 2 == 0)
				{
					reference = this->SetPathModeToXaxis(layer);
				}
				else if (i % 2 == 1)
				{
					reference = this->SetPathModeToYaxis(layer);
				}
				break;
			}
			default:
				break;
		}
		
		//计算测地距离场
		GeodeticFieldFilter* geodetic = new GeodeticFieldFilter();
		geodetic->SetComputeModeToVTK();
		if (this->cgalMode)
		{
			geodetic->SetComputeModeToCGAL();
		}
		geodetic->Filter(layer, reference);
	
		//计算等值线
		IsoContourFilter contour;
		contour.SetDiameter(this->pathWidth);
		contour.Filter(geodetic->GetOutputData(), geodetic->getGeodeticField());
		paths->AddItem(contour.GetEdgeActor());
		cout << "完成一层路径规划" << endl;

		//开始按序存储路径节点
		GeneratePathFilter* gpath = new GeneratePathFilter();
		gpath->SetOrigin(origin);
		gpath->SetDiameter(this->pathWidth);
		gpath->isVisualizeThePath(this->isPathVisualize);
		//B:根据不同的路径模式执行路径连接（需要与上面的A保持一致性）
		switch (patternMode)
		{
			case MIX_PATTERN:
			{
				if (i != layers->GetNumberOfItems() - 1)  //注意这里的-1,运行只到次顶层
				{
					cout << "处理第" << i + 1 << "层" << endl;
					int mode = i % 3;
					switch (mode)
					{
					case 0:
						gpath->GenerateConnectedPath(contour.GetContourEdgePolyData(), contour.GetPolyData(), PathType::XAxis);
						this->pathsPolyData.push_back(gpath->GetPrintPathPolyData());  break;
					case 1:
						gpath->GenerateConnectedPath(contour.GetContourEdgePolyData(), contour.GetPolyData(), PathType::YAxis);
						this->pathsPolyData.push_back(gpath->GetPrintPathPolyData());  break;
					case 2:
						gpath->GenerateConnectedPath(contour.GetContourEdgePolyData(), contour.GetPolyData(), PathType::Boundary);
						this->pathsPolyData.push_back(gpath->GetPrintPathPolyData());  break;
					default:
						gpath->GenerateConnectedPath(contour.GetContourEdgePolyData(), contour.GetPolyData(), PathType::Boundary);
						this->pathsPolyData.push_back(gpath->GetPrintPathPolyData());  break;
					}
				}
				else if (i == layers->GetNumberOfItems() - 1)
				{
					gpath->GenerateConnectedPath(contour.GetContourEdgePolyData(), contour.GetPolyData(), PathType::Boundary);
					this->pathsPolyData.push_back(gpath->GetPrintPathPolyData());
				}
				break;
			}
			case BOUNDARY_PATTERN:
			{
				gpath->GenerateConnectedPath(contour.GetContourEdgePolyData(), contour.GetPolyData(), PathType::Boundary);
				this->pathsPolyData.push_back(gpath->GetPrintPathPolyData());
				break;
			}
			case AXIES_PATTERN:
			{
				//实现X轴和Y轴方向的交替
				if (i % 2 == 0)
				{
					gpath->GenerateConnectedPath(contour.GetContourEdgePolyData(), contour.GetPolyData(), PathType::XAxis);
					this->pathsPolyData.push_back(gpath->GetPrintPathPolyData());
				}
				else if (i % 2 == 1)
				{
					gpath->GenerateConnectedPath(contour.GetContourEdgePolyData(), contour.GetPolyData(), PathType::YAxis);
					this->pathsPolyData.push_back(gpath->GetPrintPathPolyData());
				}
				break;
			}
			default:
				break;
		}
		
		cout << "完成该层路径处理" << endl;
		//按顺序存储该层信息
		this->printPaths.push_back(gpath->GetPrintPath());
		string str = "Progressing layer ";
		str += to_string(i + 1);
		LOG(QString::fromStdString(str));
		ProgressBar(double(i) / double(layers->GetNumberOfItems()) * 100);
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
	double center[3] = { 0,0,0 };
	//法向量中心点向X轴方向
	double normal[3] = { 0,1,0 };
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
	double center[3] = { 0,0,0 };
	//法向量为中心点向Y轴方向
	double normal[3] = { 1,0,0 };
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

bool PathPlanningFilter::Verify(vtkPolyData* layer)
{
	//检查数据是否为空
	if (layer == nullptr)
	{
		LOG("the layer data is null");
		return false;
	}
	//检查layer的面片数量或者顶点数量是否为0
	if (layer->GetNumberOfPoints() == 0 || layer->GetNumberOfCells() == 0)
	{
		cout << "layer is missing points or cells" << endl;
		return false;
	}
	//检查边界数量是否不等于1(无边界或者出现孔洞)
	{
		vtkNew<vtkFeatureEdges> feature;
		feature->SetInputData(layer);
		feature->SetBoundaryEdges(true);
		feature->SetFeatureEdges(false);
		feature->SetManifoldEdges(false);
		feature->SetNonManifoldEdges(false);

		vtkNew<vtkPolyDataConnectivityFilter> connectivity;
		connectivity->SetInputConnection(feature->GetOutputPort());
		connectivity->SetExtractionModeToAllRegions();
		connectivity->Update();

		if (connectivity->GetNumberOfExtractedRegions() != 1)
		{
			LOG("layer exist holes, please recover and fill holes");
			return false;
		}
	}
	return true;
}

void PathPlanningFilter::SetRemeshParameter(double param)
{
	this->remeshParameter = param;
}

vector<vector<pathNode>> PathPlanningFilter::GetPrintPaths()
{
	return this->printPaths;
}

vector<vtkPolyData*> PathPlanningFilter::GetPathsPolyData()
{
	return this->pathsPolyData;
}

void PathPlanningFilter::SetPathPatternMode(int mode)
{
	this->patternMode = mode;
}

void PathPlanningFilter::SetCGALMode(bool flag)
{
	this->cgalMode = flag;
}

vtkPolyData* PathPlanningFilter::GetOutputData()
{
	vtkAppendPolyData* append = vtkAppendPolyData::New();
	for (int i = 0; i < pathsPolyData.size(); i++)
	{
		append->AddInputData(pathsPolyData[i]);
	}
	append->Update();
	this->outputData = append->GetOutput();
	return this->outputData;
}

void PathPlanningFilter::SetSettings(Settings* input)
{
	this->SetRemeshOn(input->get<double>("是否Remesh"));
	this->SetSmoothOn(input->get<double>("是否Smooth"));
	this->SetSubdivision(input->get<double>("是否Subdivision"));
	this->SetPathWidth(input->get<double>("路径宽度"));
	this->SetPathPatternMode(input->get<double>("路径样式"));
	this->SetRemeshParameter(input->get<double>("Remesh目标边长"));
	this->SetCGALMode(input->get<double>("是否使用CGAL增强"));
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

void PathPlanningFilter::SetPathWidth(double width)
{
	this->pathWidth = width;
}

vtkPoints* PathPlanningFilter::GetBoundarySourcePoints(vtkPolyData* layer)
{
	Mesh mesh;
	u->vtkPolyDataToSurfaceMesh(layer, mesh);

	set<vertex_descriptor> vertices_intersection;

	for (halfedge_descriptor hd : mesh.halfedges())
	{
		if (mesh.is_border(hd))
		{
			vertices_intersection.insert(mesh.source(hd));
		}
	}

	layer = u->SurfaceMeshToPolyData(mesh);
	vtkPoints* points = vtkPoints::New();
	for (auto iter = vertices_intersection.begin(); iter != vertices_intersection.end(); iter++)
	{
		Point_3 point = mesh.point(*iter);
		double p[3];
		p[0] = point.x();
		p[1] = point.y();
		p[2] = point.z();
		points->InsertNextPoint(p);
	}
	return points;
}

vtkPoints* PathPlanningFilter::GetXAxisSourcePoints(vtkPolyData* layer)
{
	Mesh mesh;
	u->vtkPolyDataToSurfaceMesh(layer, mesh);

	double* bounds = layer->GetBounds();
	vtkNew<vtkPlaneSource> plane;
	plane->SetOrigin(-75, 0, 0);
	plane->SetPoint1(75, 0, 0);
	plane->SetPoint2(-75, 0, 100);
	plane->Update();
	vtkPolyData* planedata = u->RemeshByVCG(plane->GetOutput());
	Mesh refine_plane;
	u->vtkPolyDataToSurfaceMesh(planedata, refine_plane);
	//交线计算
	auto edge_map = mesh.add_property_map<edge_descriptor, bool>
		("e:state", false).first;
	PMP::corefine(mesh,
		refine_plane,
		PMP::parameters::edge_is_constrained_map(edge_map));
	set<vertex_descriptor> vertices_intersection;

	for (auto edge : mesh.edges())
	{
		if (edge_map[edge])
		{
			vertices_intersection.insert(mesh.vertex(edge, 0));
			vertices_intersection.insert(mesh.vertex(edge, 1));
		}
	}

	layer = u->SurfaceMeshToPolyData(mesh);
	vtkPoints* points = vtkPoints::New();
	for (auto iter = vertices_intersection.begin(); iter != vertices_intersection.end(); iter++)
	{
		Point_3 point = mesh.point(*iter);
		double p[3];
		p[0] = point.x();
		p[1] = point.y();
		p[2] = point.z();
		points->InsertNextPoint(p);
	}
	return points;
}

vtkPoints* PathPlanningFilter::GetYAxieSourcePoints(vtkPolyData* layer)
{
	Mesh mesh;
	u->vtkPolyDataToSurfaceMesh(layer, mesh);

	double* bounds = layer->GetBounds();
	vtkNew<vtkPlaneSource> plane;
	plane->SetOrigin(0, -75, 0);
	plane->SetPoint1(0, 75, 0);
	plane->SetPoint2(0, -75, 100);
	plane->Update();
	vtkPolyData* planedata = u->RemeshByVCG(plane->GetOutput());
	Mesh refine_plane;
	u->vtkPolyDataToSurfaceMesh(planedata, refine_plane);
	//交线计算
	auto edge_map = mesh.add_property_map<edge_descriptor, bool>
		("e:state", false).first;
	PMP::corefine(mesh,
		refine_plane,
		PMP::parameters::edge_is_constrained_map(edge_map));
	set<vertex_descriptor> vertices_intersection;

	for (auto edge : mesh.edges())
	{
		if (edge_map[edge])
		{
			vertices_intersection.insert(mesh.vertex(edge, 0));
			vertices_intersection.insert(mesh.vertex(edge, 1));
		}
	}

	layer = u->SurfaceMeshToPolyData(mesh);
	vtkPoints* points = vtkPoints::New();
	for (auto iter = vertices_intersection.begin(); iter != vertices_intersection.end(); iter++)
	{
		Point_3 point = mesh.point(*iter);
		double p[3];
		p[0] = point.x();
		p[1] = point.y();
		p[2] = point.z();
		points->InsertNextPoint(p);
	}
	return points;
}

vtkPoints* PathPlanningFilter::GetGeodesicSourcePoints(vtkPolyData* layer, PathType type)
{
	vtkPoints* result;
	switch (type)
	{
	case PathType::Boundary:
		result = GetBoundarySourcePoints(layer);
		break;
	case PathType::XAxis:
		result = GetXAxisSourcePoints(layer);
		break;
	case PathType::YAxis:
		result = GetYAxieSourcePoints(layer);
		break;
	default:
		result = GetBoundarySourcePoints(layer);
		break;
	}
	return result;
}