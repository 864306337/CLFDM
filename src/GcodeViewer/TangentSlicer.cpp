#include "TangentSlicer.h"
#include <vtkAppendPolyData.h>


TangentSlicer::TangentSlicer()
{
}

void TangentSlicer::Start(vtkSmartPointer<vtkPolyData> brim, vtkSmartPointer<vtkPolyData> boundary, vtkSmartPointer<vtkPolyData> curve)
{
	vtkSmartPointer<vtkAppendPolyData> planeSupport = vtkSmartPointer<vtkAppendPolyData>::New();
	//1.对底座加入到平面支撑模型中
	if (brim != nullptr)
	{
		planeSupport->AddInputData(brim);
	}
	planeSupport->AddInputData(boundary);
	planeSupport->Update();

	//2.先对边界支撑做平面切片和路径规划
	PlaneSlicer* planeSlicer = new PlaneSlicer();
	planeSlicer->Filter(planeSupport->GetOutput());
	planePaths = planeSlicer->GetPlanPaths();

	//3.对曲面做切向路径规划
	Utility* u = Utility::GetInstance();
	Settings* settings = Settings::GetInstance();
	cout << "切向支撑面顶点数量" << curve->GetNumberOfPoints() << endl;
	//auto layer = u->RemeshByVCG(curve, settings->get<double>("Remesh目标边长"));

	vtkSmartPointer<vtkPolyDataNormals> autoOriente = vtkSmartPointer<vtkPolyDataNormals>::New();
	autoOriente->SetInputData(curve);
	autoOriente->ComputePointNormalsOn();
	autoOriente->ComputeCellNormalsOn();
	autoOriente->AutoOrientNormalsOn();
	autoOriente->Update();
	auto layer = autoOriente->GetOutput();

	//生成切向打印

	vtkSmartPointer<vtkPoints> reference = GetBoundarySourcePoints(autoOriente->GetOutput());

	GeodeticFieldFilter* geodesic = new GeodeticFieldFilter();
	geodesic->SetComputeModeToVTK();
	geodesic->Filter(layer, reference);

	double center[3];
	layer->GetCenter(center);


	vector<pathNode> path;
	vtkPolyData* pathPoly;

	int pathPlannerType = settings->get<double>("路径算法类型");
	if (pathPlannerType == 0)
	{
		IsoContourFilter* contour = new IsoContourFilter();
		contour->SetDiameter(settings->GetNozzleDiameter());
		contour->Filter(geodesic->GetOutputData(), geodesic->getGeodeticField());
		cout << "开始曲面路径规划" << endl;
		GeneratePathFilter* gpath = new GeneratePathFilter();
		gpath->SetOrigin(curve);
		gpath->SetDiameter(settings->get<double>("路径宽度"));
		gpath->GenerateConnectedPath(contour->GetContourEdgePolyData(), contour->GetPolyData(), Boundary);
		cout << "完成曲面路径规划" << endl;
		path = gpath->GetPrintPath();
		pathPoly = gpath->GetPrintPathPolyData();
	}
	else if (pathPlannerType == 1)
	{
		VariablePathFilter* gpath = new VariablePathFilter();
		gpath->SetSettings(settings);
		gpath->SetSourceType(SourceType::GeodesicTop);
		gpath->SetPathType(PathType::ParamBoundary);
		gpath->Compute(curve);

		path = gpath->GetPath();
		pathPoly = gpath->GetOutputData();
		//用变宽度做切向打印支撑打印效果不好，用回等宽度(需要对path的厚度赋予等厚度的值)
		//IsoContourFilter* contour = new IsoContourFilter();
		//contour->SetDiameter(settings->GetNozzleDiameter());
		//contour->Filter(geodesic->GetOutputData(), geodesic->getGeodeticField());

		//GeneratePathFilter* gpath = new GeneratePathFilter();
		//gpath->GenerateConnectedPath(contour->GetContourEdgePolyData(), contour->GetPolyData(), Boundary);

		/*path = gpath->GetPrintPath();
		pathPoly = gpath->GetPrintPathPolyData();*/
	}
	cout << "完成了切向支撑的曲面部分" << endl;
	
	cout << "平面切片路径数量:" << path.size() << endl;
	vtkSmartPointer<vtkPolyData> data = vtkSmartPointer<vtkPolyData>::New();
	vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
	vtkSmartPointer<vtkDoubleArray> normals = vtkSmartPointer<vtkDoubleArray>::New();
	normals->SetNumberOfComponents(3);
	normals->SetName("normals");
	//改变了路径顶点的向量
	for (int i = 0; i < path.size(); i++)
	{
		points->InsertNextPoint(path[i].corrdinate);
		double* p = path[i].corrdinate;
		double* n = path[i].normal;
		double v[3];
		//根据与中心的连线形成向量
		vtkMath::Subtract(center, p, v);
		vtkMath::Normalize(v);
		vtkMath::Add(n, v, v);
		double den = vtkMath::Norm(v);
		if (den != 0.0)
		{
			for (int i = 0; i < 3; ++i)
			{
				v[i] /= den;
			}
		}
		normals->InsertNextTuple(v);
		path[i].normal[0] = v[0];
		path[i].normal[1] = v[1];
		path[i].normal[2] = v[2];
		//DEBUG:增加每个点的宽度，使得更粘连
		path[i].width = path[i].width * 1.1;
		cout << path[i].thickness << "+++++" << path[i].width << endl;
	}
	data->SetPoints(points);
	data->GetPointData()->SetNormals(normals);

	//生成Gcode
	curvePaths.push_back(path);

	vtkSmartPointer<vtkAppendPolyData> append = vtkSmartPointer<vtkAppendPolyData>::New();
	append->AddInputData(planeSlicer->GetOutputData());
	append->AddInputData(pathPoly);
	append->Update();

	this->outputData = append->GetOutput();
}

vector<vector<vector<PlaneNode>>> TangentSlicer::GetPlanPaths()
{
	return this->planePaths;
}

Paths TangentSlicer::GetCurvePaths()
{
	return this->curvePaths;
}

vtkPoints* TangentSlicer::GetBoundarySourcePoints(vtkPolyData* layer)
{
	Utility* u = Utility::GetInstance();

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
