#include "TangentSlicer.h"
#include <vtkAppendPolyData.h>

TangentSlicer::TangentSlicer()
{
}

void TangentSlicer::Start(vtkSmartPointer<vtkPolyData> boundary, vtkSmartPointer<vtkPolyData> curve)
{
	//1.先对边界支撑做平面切片和路径规划
	PlaneSlicer* planeSlicer = new PlaneSlicer();
	planeSlicer->Filter(boundary);
	planePaths = planeSlicer->GetPlanPaths();

	//2.对曲面做切向路径规划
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
	//auto field = geodesic->getGeodeticField();
	//double id = -1;
	//double maxmium = VTK_DOUBLE_MIN;
	//for (int j = 0; j < field->GetNumberOfTuples(); j++)
	//{
	//	if (field->GetTuple1(j) > maxmium)
	//	{
	//		id = j;
	//		maxmium = field->GetTuple1(j);
	//	}
	//}
	//geodesic->GetOutputData()->GetPoint(id, center);

	IsoContourFilter* contour = new IsoContourFilter();
	contour->SetDiameter(0.4);
	contour->Filter(geodesic->GetOutputData(), geodesic->getGeodeticField());

	GeneratePathFilter* gpath = new GeneratePathFilter();
	gpath->GenerateConnectedPath(contour->GetContourEdgePolyData(), contour->GetPolyData(), Boundary);

	auto path = gpath->GetPrintPath();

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
	}
	data->SetPoints(points);
	data->GetPointData()->SetNormals(normals);

	//生成Gcode
	curvePaths.push_back(path);

	vtkSmartPointer<vtkAppendPolyData> append = vtkSmartPointer<vtkAppendPolyData>::New();
	append->AddInputData(planeSlicer->GetOutputData());
	append->AddInputData(gpath->GetPrintPathPolyData());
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
