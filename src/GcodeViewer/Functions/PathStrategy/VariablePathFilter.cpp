#include "VariablePathFilter.h"
#include <vtkKdTree.h>
#include <vtkIdFilter.h>
#include <vtkCellData.h>
#include <vtkPointData.h>
#include <vtkPlaneSource.h>
#include <vtkCellLocator.h>
#include <vtkCylinderSource.h>
#include <vtkCleanPolyData.h>
#include <vtkFeatureEdges.h>
#include <vtkSphereSource.h>
#include <vtkPlane.h>
#include <vtkSphere.h>
#include <vtkCutter.h>
#include <vtkThreshold.h>
#include <vtkKochanekSpline.h>
#include <vtkCardinalSpline.h>
#include <vtkAppendPolyData.h>
#include <vtkPolyDataNormals.h>
#include <vtkParametricSpline.h>
#include <vtkKdTreePointLocator.h>
#include <vtkDataSetSurfaceFilter.h>
#include <vtkIntersectionPolyDataFilter.h>
#include <vtkBandedPolyDataContourFilter.h>
#include <vtkPolyDataConnectivityFilter.h>
#include <vtkParametricFunctionSource.h>
#include <vtkDijkstraGraphGeodesicPath.h>
#include "vtkFastMarchingGeodesicDistance.h"
#include "ResamplePolyLineFilter.h"

//test
#include <vtkLinearExtrusionFilter.h>
#include <vtkPolyDataNormals.h>
typedef Surface_mesh_shortest_path::Face_location Face_location;

VariablePathFilter::VariablePathFilter()
{
	u = Utility::GetInstance();
}

VariablePathFilter::~VariablePathFilter()
{
}

void VariablePathFilter::SetNumberOfSubPath(int n)
{
	numOfSub = n;
}

void VariablePathFilter::SetWidthRange(double range[2])
{
	this->SetWidthRange(range[0], range[1]);
}

void VariablePathFilter::SetWidthRange(double min, double max)
{
	this->range[0] = min;
	this->range[1] = max;
}

void VariablePathFilter::SetSourceType(SourceType type)
{
	sourceType = type;
}

void VariablePathFilter::SetPathType(PathType type)
{
	pathType = type;
}

void VariablePathFilter::Compute(vtkPolyData* input)
{
	polyData = input;
	if (polyData == nullptr)
		return;

	//选取源点
	source = GetSourcePointId(sourceType);
	if (source == -1)
		return;

	//计算路径
	if (!ComputePath(pathType))
		return;

	//整理路径点数据
	if (!ProcessPathPoints(pathType))
		return;

}

Path VariablePathFilter::GetPath()
{
	return this->path;
}

void VariablePathFilter::SetGenerateWidthColorMap(bool flag)
{
	isColorMap = flag;
}

void VariablePathFilter::SetResamplePathNode(bool flag)
{
	this->isResamplePathNode = flag;
}

vtkSmartPointer<vtkPolyData> VariablePathFilter::GetWidthColorMap()
{
	if (isColorMap == false)
		return nullptr;
	return colorData;
}


vtkIdType VariablePathFilter::GetSourcePointId(SourceType type)
{
	switch (type)
	{
	case SourceType::Top:
		return GetSourcePointIdByTop();
	case SourceType::Center:
		return GetSourcePointIdByCenter();
	case SourceType::GeodesicTop:
		return GetSourcePointIdByGeodesicTop();
	default:
		return GetSourcePointIdByTop();
	}
	return -1;
}

vtkIdType VariablePathFilter::GetSourcePointIdByTop()
{
	vtkIdType id = -1;
	double z = VTK_DOUBLE_MIN;
	for (int i = 0; i < polyData->GetNumberOfPoints(); i++)
	{
		double p[3];
		polyData->GetPoint(i, p);
		if (p[2] > z)
		{
			id = i;
			z = p[2];
		}
	}
	return id;
}

vtkIdType VariablePathFilter::GetSourcePointIdByCenter()
{
	vtkIdType id = -1;
	double* center = polyData->GetCenter();
	vtkNew<vtkCellLocator> locator;
	locator->SetDataSet(polyData);
	locator->Update();
	double rayStart[3];				//光线起点坐标：设置为摄像机位置
	double rayDirection[3];			//光线方向向量：设置为框选数据包围盒的中心
	rayStart[0] = center[0];
	rayStart[1] = center[1];
	rayStart[2] = center[2] - 100;
	rayDirection[0] = center[0];
	rayDirection[1] = center[1];
	rayDirection[2] = center[2] + 100;
	double xyz[3];
	double t;
	double pcoords[3];
	int subId;
	vtkIdType cellId = -1;			//记录光线击中的面片Id号
	locator->IntersectWithLine(rayStart, rayDirection, 0.0001, t, xyz, pcoords, subId, cellId);
	cout << cellId << endl;
	if (cellId == -1)
		return id;
	vtkNew<vtkIdList> ids;
	polyData->GetCellPoints(cellId, ids);
	id = ids->GetId(0);
	return id;
}

vtkIdType VariablePathFilter::GetSourcePointIdByGeodesicTop()
{
	vtkIdType id = -1;

	vtkNew<vtkIdFilter> idFilter;
	idFilter->SetInputData(polyData);
	idFilter->PointIdsOn();
	idFilter->SetPointIdsArrayName("PointIds");

	vtkNew<vtkFeatureEdges> features;
	features->SetInputConnection(idFilter->GetOutputPort());
	features->SetBoundaryEdges(true);
	features->SetFeatureEdges(false);
	features->SetManifoldEdges(false);
	features->SetNonManifoldEdges(false);
	features->Update();

	auto pids = features->GetOutput()->GetPointData()->GetArray("PointIds");
	vtkNew<vtkIdList> ids;
	for (int j = 0; j < pids->GetNumberOfTuples(); j++)
	{
		ids->InsertNextId(pids->GetTuple1(j));
	}

	vtkSmartPointer<vtkFastMarchingGeodesicDistance> fastMarching = vtkSmartPointer<vtkFastMarchingGeodesicDistance>::New();
	fastMarching->SetInputData(polyData);
	fastMarching->SetSeeds(ids);
	fastMarching->SetFieldDataName("FMMDist");
	fastMarching->Update();

	auto field = fastMarching->GetOutput()->GetPointData()->GetArray("FMMDist");
	double maxmium = VTK_DOUBLE_MIN;
	for (int j = 0; j < field->GetNumberOfTuples(); j++)
	{
		if (field->GetTuple1(j) > maxmium)
		{
			id = j;
			maxmium = field->GetTuple1(j);
		}
	}
	return id;
}

bool VariablePathFilter::ComputePath(PathType type)
{
	switch (type)
	{
	case PathType::Boundary:
		return ComputePathByBoundary();
	case PathType::XAxis:
		return ComputePathByXAxis();
	case PathType::YAxis:
		return ComputePathByYAxis();
	case PathType::Round:
		return ComputePathByRound();
	case PathType::ParamBoundary:
		return ComputePathByParameterBoundary();
	case PathType::ParamRound:
		return ComputePathByParameterRound();
	case PathType::ParamXAxis:
		return ComputePathByParameterAxis();
	case PathType::ParamYAxis:
		return ComputePathByParameterAxis();

	default:
		return ComputePathByBoundary();
	}
	return false;
}

bool VariablePathFilter::ComputePathByBoundary()
{
	//=========================找出所有边界点坐标作为连接点==========================
	vtkNew<vtkIdFilter> idFilter;
	idFilter->SetInputData(polyData);
	idFilter->PointIdsOn();
	idFilter->SetPointIdsArrayName("PointIds");

	vtkNew<vtkFeatureEdges> features;
	features->SetInputConnection(idFilter->GetOutputPort());
	features->SetBoundaryEdges(true);
	features->SetFeatureEdges(false);
	features->SetManifoldEdges(false);
	features->SetNonManifoldEdges(false);
	features->Update();

	auto ids = features->GetOutput()->GetPointData()->GetArray("PointIds");
	auto boundaryPoints = features->GetOutput()->GetPoints();
	//对边界顶点ids排序
	vtkIdList* orderedIds = SortBoundaryPoints(boundaryPoints, ids);

	//======================使用CGAL的最短路径计算连接线==============================
	Mesh mesh;
	u->vtkPolyDataToSurfaceMesh(polyData, mesh);
	Surface_mesh_shortest_path shortest_paths(mesh);
	shortest_paths.add_source_point(vertex_descriptor(source));
	vector<vector<Point_3>> paths;
	for (int i = 0; i < orderedIds->GetNumberOfIds(); i++)
	{
		vector<Point_3> points;
		shortest_paths.shortest_path_points_to_source_points(vertex_descriptor(orderedIds->GetId(i)), std::back_inserter(points));
		paths.push_back(points);
	}

	//=============================计算等分点数量==================================
	double maxLength = -1;
	double minLength = VTK_DOUBLE_MAX;
	for (int i = 0; i < paths.size(); i++)
	{
		double length = 0;
		for (int j = 1; j < paths[i].size(); j++)
		{
			double p[3], q[3];
			p[0] = paths[i][j].x();
			p[1] = paths[i][j].y();
			p[2] = paths[i][j].z();
			q[0] = paths[i][j - 1].x();
			q[1] = paths[i][j - 1].y();
			q[2] = paths[i][j - 1].z();
			double dist = sqrt(vtkMath::Distance2BetweenPoints(p, q));
			length += dist;
		}
		if (maxLength < length)
		{
			maxLength = length;
		}
		if (minLength > length)
		{
			minLength = length;
		}
	}
	double shortNum = floor(minLength / range[0]);
	double longNum = ceil(maxLength / range[1]);
	if (shortNum < longNum)
	{
		cout << "当前宽度范围无法满足该路径汇集点进行路径规划" << endl;
		return false;
	}
	//取中间值作为子路径数量
	numOfSub = (shortNum + longNum) / 2;

	//==========================对连接线以等分形式重采样============================
	vector<vtkPoints*> resamples;
	for (int i = 0; i < paths.size(); i++)
	{
		vtkNew<vtkLineSource> line;
		vector<Point_3> points = paths[i];
		vtkNew<vtkPoints> ps;
		for (int j = 0; j < points.size(); j++)
		{
			Point_3 p = points[j];
			ps->InsertNextPoint(p.x(), p.y(), p.z());
		}
		line->SetPoints(ps);
		line->Update();

		ResamplePolyLineFilter* resample = new ResamplePolyLineFilter();
		resample->SetNumberOfSubdivision(numOfSub * 2);		//numOfSub * 2: 生成双倍数量的路径点，使得产生真实路径点，相当于细分等分
		resample->Filter(line->GetOutput());
		resamples.push_back(resample->GetOutputData()->GetPoints());
	}
	//========================计算每个等分点的厚度参照数据========================
	for (int i = 0; i < resamples.size(); i++)
	{
		double p[3], q[3];
		int num = resamples[i]->GetNumberOfPoints();
		vtkIdType index = num / 2;
		resamples[i]->GetPoint(index, p);
		resamples[i]->GetPoint(index + 1, q);
		double w = 2 * sqrt(vtkMath::Distance2BetweenPoints(p, q));
		widths.push_back(w);
	}

	//========================连接等分点并将连接线合并============================
	vtkSmartPointer<vtkAppendPolyData> append = vtkSmartPointer<vtkAppendPolyData>::New();
	//因为细分等分的缘故，所以从夹心点出发遍历，夹心点即真实路径点
	//i = 3 开始：去掉第一条路径(因为离得太近)
	for (int i = 3; i < numOfSub * 2; i += 2)
	{
		vector<double> pointWidth;
		vtkSmartPointer<vtkPoints> ps = vtkSmartPointer<vtkPoints>::New();
		vtkSmartPointer<vtkLineSource> line = vtkSmartPointer<vtkLineSource>::New();
		double theshold = range[1] - (double(i) / double(numOfSub * 2)) * (range[1] - range[0]);
		int j1 = 0, j2 = 1;
		while (j2 < resamples.size())
		{
			double q[3], s[3];
			resamples[j1]->GetPoint(i, q);
			resamples[j2]->GetPoint(i, s);
			if (theshold <= sqrt(vtkMath::Distance2BetweenPoints(q, s)))
			{
				ps->InsertNextPoint(q);
				pointWidth.push_back(widths[j1]);		//记录当前路径点的厚度
				j1 = j2;
			}
			else
			{
				j2++;
			}

		}
		if (ps->GetNumberOfPoints() < 3)
			continue;
		pointWidths.push_back(pointWidth);			//记录当前路径的厚度数据
		pointCoords.push_back(ps);					//记录当前路径的坐标数据
		//line->SetPoints(ps);
		//line->Update();

		//曲线样条拟合
		vtkNew<vtkKochanekSpline> xSpline;
		vtkNew<vtkKochanekSpline> ySpline;
		vtkNew<vtkKochanekSpline> zSpline;

		vtkNew<vtkParametricSpline> spline;
		spline->SetXSpline(xSpline);
		spline->SetYSpline(ySpline);
		spline->SetZSpline(zSpline);
		spline->SetPoints(ps);
		spline->ClosedOn();

		vtkSmartPointer<vtkParametricFunctionSource> functionSource = vtkSmartPointer<vtkParametricFunctionSource>::New();
		functionSource->SetParametricFunction(spline);
		functionSource->SetUResolution(5 * ps->GetNumberOfPoints());
		functionSource->SetVResolution(5 * ps->GetNumberOfPoints());
		functionSource->SetWResolution(5 * ps->GetNumberOfPoints());
		functionSource->Update();

		append->AddInputData(functionSource->GetOutput());
	}
	append->Update();

	outputData = append->GetOutput();

	return true;
}

bool VariablePathFilter::ComputePathByXAxis()
{
	vtkSmartPointer<vtkIdList> sourceIds = vtkSmartPointer<vtkIdList>::New();
	AddReferencePoints(PathType::XAxis, sourceIds);


	//===========================提取边界顶点后排序====================================
	vtkNew<vtkIdFilter> idFilter;
	idFilter->SetInputData(polyData);
	idFilter->PointIdsOn();
	idFilter->SetPointIdsArrayName("PointIds");

	vtkNew<vtkFeatureEdges> features;
	features->SetInputConnection(idFilter->GetOutputPort());
	features->SetBoundaryEdges(true);
	features->SetFeatureEdges(false);
	features->SetManifoldEdges(false);
	features->SetNonManifoldEdges(false);
	features->Update();

	auto ids = features->GetOutput()->GetPointData()->GetArray("PointIds");
	auto boundaryPoints = features->GetOutput()->GetPoints();
	//对边界顶点ids排序
	vtkIdList* orderedIds = SortBoundaryPoints(boundaryPoints, ids);
	//=======================使用CGAL的最短路径计算连接线===============================
	Mesh mesh;
	u->vtkPolyDataToSurfaceMesh(polyData, mesh);
	Surface_mesh_shortest_path shortest_paths(mesh);
	//将参考点加入源点中
	set<face_descriptor> sourceFaces;
	shortTraits::Barycentric_coordinates face_location = { {0.25, 0.5, 0.25} };
	for (int i = 0; i < sourceIds->GetNumberOfIds(); i++)
	{
		vertex_descriptor v = static_cast<vertex_descriptor>(sourceIds->GetId(i));
		if (v > mesh.number_of_vertices())
			continue;
		halfedge_descriptor h = mesh.halfedge(v);
		face_descriptor f = mesh.face(h);
		if (sourceFaces.count(f) > 0 || f > mesh.number_of_faces())
			continue;
		sourceFaces.insert(f);
		shortest_paths.add_source_point(v);
	}

	//计算所有边界顶点到源点的最短路径
	vector<vector<Point_3>> paths;
	for (int i = 0; i < orderedIds->GetNumberOfIds(); i++)
	{
		//跳过即是源点又是边界点的顶点
		if (sourceIds->FindIdLocation(orderedIds->GetId(i)) != -1)
			continue;
		vector<Point_3> points;
		shortest_paths.shortest_path_points_to_source_points(vertex_descriptor(orderedIds->GetId(i)), std::back_inserter(points));
		paths.push_back(points);
	}

	//-------------------最短连接线形成打印路径-----------------------
	//this->outputData = ResampleShortestLine(paths);
	return true;
}

bool VariablePathFilter::ComputePathByYAxis()
{
	//sourceIds存储源点ID
	vtkSmartPointer<vtkIdList> pids = vtkSmartPointer<vtkIdList>::New();
	AddReferencePointsByAxisCurve(PathType::XAxis, pids);
	vtkSmartPointer<vtkPoints> sourcePoints = vtkSmartPointer<vtkPoints>::New();
	for (int i = 0; i < pids->GetNumberOfIds(); i++)
	{
		double p[3];
		polyData->GetPoint(pids->GetId(i), p);
		sourcePoints->InsertNextPoint(p);
	}

	//根据中轴线作为源点计算测地距离场
	vtkSmartPointer<vtkFastMarchingGeodesicDistance> fastMarching = vtkSmartPointer<vtkFastMarchingGeodesicDistance>::New();
	fastMarching->SetInputData(polyData);
	fastMarching->SetSeeds(pids);
	fastMarching->SetFieldDataName("FMMDist");
	fastMarching->Update();
	fastMarching->GetOutput()->GetPointData()->SetActiveScalars("FMMDist");
	auto field = fastMarching->GetOutput()->GetPointData()->GetScalars("FMMDist");
	polyData = fastMarching->GetOutput();

	//生成等宽度轮廓线
	vtkSmartPointer<vtkBandedPolyDataContourFilter> contour = vtkSmartPointer<vtkBandedPolyDataContourFilter>::New();
	contour->SetInputData(polyData);
	contour->SetScalarModeToIndex();
	contour->SetClipping(true);
	contour->GenerateContourEdgesOn();
	int index = 0;
	double value = field->GetRange()[0];
	while (value < field->GetRange()[1])
	{
		contour->SetValue(index++, value++);
	}
	contour->Update();
	this->outputData = contour->GetContourEdgesOutput();
	return true;
	//遍历处理轮廓线
	vtkSmartPointer<vtkPolyDataConnectivityFilter> connectivityFilter = vtkSmartPointer<vtkPolyDataConnectivityFilter>::New();
	connectivityFilter->SetInputData(contour->GetContourEdgesOutput());
	connectivityFilter->SetExtractionModeToAllRegions();
	connectivityFilter->Update();
	int num = connectivityFilter->GetNumberOfExtractedRegions();
	vtkSmartPointer<vtkAppendPolyData> append = vtkSmartPointer<vtkAppendPolyData>::New();
	vector<vtkSmartPointer<vtkPoints>> resamples;
	for (int i = 0; i < num; i++)
	{
		vtkSmartPointer<vtkPolyDataConnectivityFilter> sub = vtkSmartPointer<vtkPolyDataConnectivityFilter>::New();
		sub->SetInputData(contour->GetContourEdgesOutput());
		sub->SetExtractionModeToSpecifiedRegions();
		sub->AddSpecifiedRegion(i);
		sub->Update();
		vtkSmartPointer<vtkCleanPolyData> clean = vtkSmartPointer<vtkCleanPolyData>::New();
		clean->SetInputConnection(sub->GetOutputPort());
		clean->Update();
		vtkSmartPointer<vtkPolyData> subData = clean->GetOutput();
		if (subData->GetNumberOfPoints() < 20)
			continue;
		//顶点排序
		vector<vector<double>> sortedPoints;
		for (int j = 0; j < subData->GetNumberOfPoints(); j++)
		{
			double p[3];
			subData->GetPoint(j, p);
			sortedPoints.push_back(vector<double>(p, p + 3));
		}
		std::sort(sortedPoints.begin(), sortedPoints.end(), [](const auto& a, const auto& b) {return a[0] < b[0]; });
		vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
		for (auto iter = sortedPoints.begin(); iter != sortedPoints.end(); iter++)
		{
			points->InsertNextPoint((*iter)[0], (*iter)[1], (*iter)[2]);
		}
		vtkSmartPointer<vtkLineSource> line = vtkSmartPointer<vtkLineSource>::New();
		line->SetPoints(points);
		line->Update();
		//对轮廓线做等分
		vtkSmartPointer<vtkSplineFilter> splineFilter = vtkSmartPointer<vtkSplineFilter>::New();
		splineFilter->SetInputData(line->GetOutput());
		splineFilter->SetNumberOfSubdivisions(50);
		splineFilter->Update();
		vtkSmartPointer<vtkTriangleFilter> spline = vtkSmartPointer<vtkTriangleFilter>::New();
		spline->SetInputConnection(splineFilter->GetOutputPort());
		spline->Update();
		//将等分后的顶点集存起来
		resamples.push_back(spline->GetOutput()->GetPoints());
	}
	//遍历并连接等分点

	for (int i = 0; i < 50; i++)
	{
		vector<vector<double>> resamplePoints;
		for (int j = 0; j < resamples.size(); j++)
		{
			double p[3];
			resamples[j]->GetPoint(i, p);	//遍历同一层的所有线段等分点
			resamplePoints.push_back(vector<double>(p, p + 3));
		}
		//等分点排序
		sort(resamplePoints.begin(), resamplePoints.end(), [](const auto& a, const auto& b) {return a[1] < b[1]; });
		//将等分点连接成线
		vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
		for (auto iter = resamplePoints.begin(); iter != resamplePoints.end(); iter++)
		{
			points->InsertNextPoint((*iter)[0], (*iter)[1], (*iter)[2]);
		}
		vtkNew<vtkKochanekSpline> xSpline;
		vtkNew<vtkKochanekSpline> ySpline;
		vtkNew<vtkKochanekSpline> zSpline;

		vtkNew<vtkParametricSpline> spline;
		spline->SetXSpline(xSpline);
		spline->SetYSpline(ySpline);
		spline->SetZSpline(zSpline);
		spline->SetPoints(points);
		spline->ClosedOff();

		vtkSmartPointer<vtkParametricFunctionSource> functionSource = vtkSmartPointer<vtkParametricFunctionSource>::New();
		functionSource->SetParametricFunction(spline);
		functionSource->SetUResolution(5 * points->GetNumberOfPoints());
		functionSource->SetVResolution(5 * points->GetNumberOfPoints());
		functionSource->SetWResolution(5 * points->GetNumberOfPoints());
		functionSource->Update();

		append->AddInputData(functionSource->GetOutput());
	}
	append->Update();
	this->outputData = append->GetOutput();
	return true;
}

bool VariablePathFilter::ComputePathByRound()
{
	vtkSmartPointer<vtkIdList> sourceIds = vtkSmartPointer<vtkIdList>::New();
	AddReferencePoints(PathType::Round, sourceIds);

	//===========================提取边界顶点后排序====================================
	vtkNew<vtkIdFilter> idFilter;
	idFilter->SetInputData(polyData);
	idFilter->PointIdsOn();
	idFilter->SetPointIdsArrayName("PointIds");

	vtkNew<vtkFeatureEdges> features;
	features->SetInputConnection(idFilter->GetOutputPort());
	features->SetBoundaryEdges(true);
	features->SetFeatureEdges(false);
	features->SetManifoldEdges(false);
	features->SetNonManifoldEdges(false);
	features->Update();

	auto ids = features->GetOutput()->GetPointData()->GetArray("PointIds");
	auto boundaryPoints = features->GetOutput()->GetPoints();
	//对边界顶点ids排序
	vtkIdList* orderedIds = SortBoundaryPoints(boundaryPoints, ids);
	//=======================使用CGAL的最短路径计算连接线===============================
	Mesh mesh;
	u->vtkPolyDataToSurfaceMesh(polyData, mesh);
	Surface_mesh_shortest_path shortest_paths(mesh);
	//将参考点加入源点中
	set<face_descriptor> sourceFaces;
	shortTraits::Barycentric_coordinates face_location = { {0.25, 0.5, 0.25} };
	for (int i = 0; i < sourceIds->GetNumberOfIds(); i++)
	{
		vertex_descriptor v = static_cast<vertex_descriptor>(sourceIds->GetId(i));
		if (v > mesh.number_of_vertices())
			continue;
		halfedge_descriptor h = mesh.halfedge(v);
		face_descriptor f = mesh.face(h);
		if (sourceFaces.count(f) > 0 || f > mesh.number_of_faces())
			continue;
		sourceFaces.insert(f);
		shortest_paths.add_source_point(v);							//顶点作为源点方式
	}

	//计算所有边界顶点到源点的最短路径
	vector<vector<Point_3>> paths;
	for (int i = 0; i < orderedIds->GetNumberOfIds(); i++)
	{
		vector<Point_3> points;
		shortest_paths.shortest_path_points_to_source_points(vertex_descriptor(orderedIds->GetId(i)), std::back_inserter(points));
		paths.push_back(points);
	}

	//-------------------最短连接线形成打印路径-----------------------
	//this->outputData = ResampleShortestLine(paths);

	return true;
}

bool VariablePathFilter::ComputePathByParameterBoundary()
{
	//--------------处理曲面朝向-----------------
	vtkSmartPointer<vtkPolyDataNormals> normals = vtkSmartPointer<vtkPolyDataNormals>::New();
	normals->SetInputData(polyData);
	normals->ComputeCellNormalsOn();
	normals->ComputePointNormalsOn();
	normals->AutoOrientNormalsOn();
	normals->Update();
	//normals->FlipNormalsOn();
	//normals->Update();
	polyData = normals->GetOutput();
	//============================创建参数化平面===================================
	Mesh mesh;
	u->vtkPolyDataToSurfaceMesh(polyData, mesh);
	//计算底面的参数化边界
	auto bvds = ComputeCorner(polyData);
	//计算参数化的源边界
	halfedge_descriptor bhd = CGAL::halfedge(vertex_descriptor(bvds[0]), mesh);
	UV_map uv_map = mesh.add_property_map<vertex_descriptor, Point_2>("v:uv").first;
	//执行底面参数化——LSCM方法
	SMP::LSCM_parameterizer_3<Mesh> parameterizer;
	SMP::Error_code err = SMP::parameterize(mesh, Circular_Parameterizer(), bhd, uv_map);
	if (err != SMP::OK)
	{
		cout << "Error:" << SMP::get_error_message(err) << endl;
		return EXIT_FAILURE;
	}
	//创建参数化网格
	vtkSmartPointer<vtkPolyData> texture = CreateTexture(polyData, mesh, uv_map);

	//=========================找出参数化网格所有边界点坐标作为连接点==========================
	vtkNew<vtkIdFilter> idFilter;
	idFilter->SetInputData(texture);
	idFilter->PointIdsOn();
	idFilter->SetPointIdsArrayName("PointIds");

	vtkNew<vtkFeatureEdges> features;
	features->SetInputConnection(idFilter->GetOutputPort());
	features->SetBoundaryEdges(true);
	features->SetFeatureEdges(false);
	features->SetManifoldEdges(false);
	features->SetNonManifoldEdges(false);
	features->Update();

	auto ids = features->GetOutput()->GetPointData()->GetArray("PointIds");
	auto boundaryPoints = features->GetOutput()->GetPoints();
	//对边界顶点ids排序
	vtkIdList* orderedIds = SortBoundaryPoints(boundaryPoints, ids);

	Mesh m;
	u->vtkPolyDataToSurfaceMesh(texture, m);
	Surface_mesh_shortest_path shortest_paths(m);
	shortest_paths.add_source_point(vertex_descriptor(source));
	//points:存储每条连接线的每一个顶点。
	vector<vector<Point_3>> paths;
	for (int i = 0; i < orderedIds->GetNumberOfIds(); i++)
	{
		vector<Point_3> points;
		shortest_paths.shortest_path_points_to_source_points(vertex_descriptor(orderedIds->GetId(i)), std::back_inserter(points));
		paths.push_back(points);
	}

	//计算子路径数量
	if (!ComputwNumberOfSubPath(texture, paths))
		return false;
	//计算等分采样点
	auto lines = ResampleShortestLine(paths);

	//等分采样点形成参数化路径映射到空间中
	this->outputData = Projection(texture, lines);
	return true;

}

bool VariablePathFilter::ComputePathByParameterAxis()
{
	//==============================实现参数化曲面后投影=================================
	//--------------处理曲面朝向-----------------
	vtkSmartPointer<vtkPolyDataNormals> normals = vtkSmartPointer<vtkPolyDataNormals>::New();
	normals->SetInputData(polyData);
	normals->ComputeCellNormalsOn();
	normals->ComputePointNormalsOn();
	normals->AutoOrientNormalsOn();
	normals->Update();
	polyData = normals->GetOutput();
	//--------------创建参数化平面---------------
	Mesh mesh;
	u->vtkPolyDataToSurfaceMesh(polyData, mesh);
	//计算底面的参数化边界
	auto bvds = ComputeCorner(polyData);
	//计算参数化的源边界
	halfedge_descriptor bhd = CGAL::halfedge(vertex_descriptor(bvds[0]), mesh);
	UV_map uv_map = mesh.add_property_map<vertex_descriptor, Point_2>("v:uv").first;
	//执行底面参数化——LSCM方法
	SMP::LSCM_parameterizer_3<Mesh> parameterizer;
	SMP::Error_code err = SMP::parameterize(mesh, Square_Parameterizer(Square_parameterizer(vertex_descriptor(bvds[0]),
		vertex_descriptor(bvds[1]),
		vertex_descriptor(bvds[2]),
		vertex_descriptor(bvds[3]))), bhd, uv_map);
	if (err != SMP::OK)
	{
		cout << "Error:" << SMP::get_error_message(err) << endl;
		return EXIT_FAILURE;
	}
	//创建参数化网格
	vtkSmartPointer<vtkPolyData> texture = CreateTexture(polyData, mesh, uv_map);
	//创建网格对应的属性，用于在网格上实现等高线
	vtkSmartPointer<vtkDoubleArray> fields = vtkSmartPointer<vtkDoubleArray>::New();
	fields->SetName("X");
	fields->SetNumberOfTuples(texture->GetNumberOfPoints());
	fields->SetNumberOfComponents(1);
	//轴向路径生成
	//计算路径数量
	numOfSub = ComputeNumberOfSubPaths(polyData);
	cout << "路径数量：" << numOfSub << endl;
	double* bounds = polyData->GetBounds();
	for (int i = 0; i < fields->GetNumberOfTuples(); i++)
	{
		double p[3];
		texture->GetPoint(i, p);
		if (pathType == PathType::ParamXAxis)		//X轴向，即生成Y值的等值线，属性值应该填入Y值
		{
			fields->SetTuple1(i, p[1]);
		}
		else if (pathType == PathType::ParamYAxis)	//Y轴向，即生成X值的等值线，属性值应该填入Y值
		{
			fields->SetTuple1(i, p[0]);
		}
	}

	texture->GetPointData()->SetScalars(fields);
	texture->GetPointData()->SetActiveScalars("X");
	//根据属性创建等值线
	vtkSmartPointer<vtkBandedPolyDataContourFilter> contour = vtkSmartPointer<vtkBandedPolyDataContourFilter>::New();
	contour->SetInputData(texture);
	contour->SetScalarModeToValue();
	contour->SetClipping(true);
	contour->GenerateContourEdgesOn();
	int index = 0;
	//确定步长和起始值
	vector<double> valueBuffer;
	double value = 0;
	for (int i = 0; i <= numOfSub; i++)
	{
		value = fields->GetRange()[0] + double(i) / double(numOfSub) * (fields->GetRange()[1] - fields->GetRange()[0]);
		contour->SetValue(index++, value);
		valueBuffer.push_back(value);
	}
	contour->Update();
	contour->GetOutput(1)->GetPointData()->SetScalars(contour->GetOutput()->GetPointData()->GetScalars());
	//----------------对轴向线进行顶点排序并采样------------
	vector<vtkSmartPointer<vtkPolyData>> projectionCoords;	//投影点坐标数据
	vector<vector<double>> projectionWidthFields;			//投影点宽度场
	vector<vector<Point_3>> paths;
	for (int i = 0; i < index; i++)
	{
		//取出单条等高线
		value = valueBuffer[i];
		vtkSmartPointer<vtkThreshold> threshold = vtkSmartPointer<vtkThreshold>::New();
		threshold->SetAllScalars(true);
		threshold->SetLowerThreshold(value);
		threshold->SetUpperThreshold(value);
		threshold->SetInputArrayToProcess(0, 0, 0,
			vtkDataObject::FIELD_ASSOCIATION_POINTS_THEN_CELLS,
			vtkDataSetAttributes::SCALARS);
		threshold->SetInputData(contour->GetContourEdgesOutput());
		threshold->Update();
		vtkSmartPointer<vtkDataSetSurfaceFilter> singlePath = vtkSmartPointer<vtkDataSetSurfaceFilter>::New();
		singlePath->SetInputConnection(threshold->GetOutputPort());
		singlePath->Update();
		vector<Point_3> singlePathPoints;
		for (int i = 0; i < singlePath->GetOutput()->GetNumberOfPoints(); i++)
		{
			double p[3];
			singlePath->GetOutput()->GetPoint(i, p);
			singlePathPoints.push_back(Point_3(p[0], p[1], p[2]));
		}
		//根据轴向样式进行排序
		if (pathType == PathType::ParamXAxis)
		{
			sort(singlePathPoints.begin(), singlePathPoints.end(), [](Point_3 a, Point_3 b) {return a.x() < b.x(); });
		}
		else if (pathType == PathType::ParamYAxis)
		{
			sort(singlePathPoints.begin(), singlePathPoints.end(), [](Point_3 a, Point_3 b) {return a.y() < b.y(); });
		}
		//重新采样后存储
		vector<Point_3> path;
		for (int j = 0; j < singlePathPoints.size(); j++)
		{
			path.push_back(Point_3(singlePathPoints[j][0], singlePathPoints[j][1], singlePathPoints[j][2]));
		}
		paths.push_back(path);
	}
	projectionCoords = ResampleShortestLine(paths);

	//----------------参数化路径映射到空间中----------------
	//计算重新采样数
	vtkNew<vtkCellLocator> locator;
	texture->BuildLinks();
	locator->SetDataSet(texture);
	locator->BuildLocator();
	for (int i = 0; i < projectionCoords.size(); i++)
	{
		vtkSmartPointer<vtkPoints> ps = vtkSmartPointer<vtkPoints>::New();
		for (int j = 0; j < projectionCoords[i]->GetNumberOfPoints(); j++)
		{
			double p[3];
			projectionCoords[i]->GetPoint(j, p);
			vtkIdType cellId;
			cellId = locator->FindCell(p);
			if (cellId == -1)
			{
				double c[3];
				int subId;
				double dist2;
				locator->FindClosestPoint(p, c, cellId, subId, dist2);
			}
			vtkSmartPointer<vtkIdList> pointIds = texture->GetCell(cellId)->GetPointIds();
			//提取三个UV点，计算质心
			double u1[3];
			double u2[3];
			double u3[3];
			texture->GetPoint(pointIds->GetId(0), u1);
			texture->GetPoint(pointIds->GetId(1), u2);
			texture->GetPoint(pointIds->GetId(2), u3);
			float a = Area(u1, u2, u3);
			float a1 = Area(u2, u3, p) / a;
			float a2 = Area(u3, u1, p) / a;
			float a3 = Area(u1, u2, p) / a;
			//取出空间顶点进行插值
			double p1[3];
			double p2[3];
			double p3[3];
			polyData->GetPoint(pointIds->GetId(0), p1);
			polyData->GetPoint(pointIds->GetId(1), p2);
			polyData->GetPoint(pointIds->GetId(2), p3);
			vtkMath::MultiplyScalar(p1, a1);
			vtkMath::MultiplyScalar(p2, a2);
			vtkMath::MultiplyScalar(p3, a3);
			vtkMath::Add(p1, p2, p);
			vtkMath::Add(p, p3, p);
			ps->InsertNextPoint(p);
		}
		projectionCoords[i]->SetPoints(ps);
		projectionCoords[i]->Modified();
	}
	cout << "计算投影点坐标值完成" << endl;
	//--------------对投影后顶点计算宽度值-----------------------
	//取中间插值点作为路径顶点并计算宽度值
	vtkSmartPointer<vtkPoints> tempPoints = vtkSmartPointer<vtkPoints>::New();	//用于按顺序存储所有路径顶点
	bool tik = 0;	//用于控制路径遍历方向
	for (int i = 1; i < index; i++)
	{
		vtkSmartPointer<vtkPoints> ps = vtkSmartPointer<vtkPoints>::New();	//记录单条路径的顶点坐标
		vector<double> ws;													//记录单条路径的宽度值
		//当前遍历方向判断
		int begin = 0;
		int end = 0;
		int step = 0;
		if (tik == 0)
		{
			tik = 1;
			begin = 0;
			end = projectionCoords[i]->GetNumberOfPoints();
			step = 1;
		}
		else if (tik == 1)
		{
			tik = 0;
			begin = projectionCoords[i]->GetNumberOfPoints() - 1;
			end = -1;
			step = -1;
		}
		while (begin != end)
		{
			double p[3], q[3], pq[3], t[3];
			projectionCoords[i - 1]->GetPoint(begin, p);
			projectionCoords[i]->GetPoint(begin, q);
			vtkMath::Subtract(q, p, pq);
			vtkMath::MultiplyScalar(pq, 0.5);
			vtkMath::Add(p, pq, t);
			double w = sqrt(vtkMath::Distance2BetweenPoints(p, q));
			ps->InsertNextPoint(t);
			tempPoints->InsertNextPoint(t);
			ws.push_back(w);
			begin = begin + step;
		}

		pointCoords.push_back(ps);
		pointWidths.push_back(ws);
	}
	cout << "连接打印路径完成" << endl;
	vtkSmartPointer<vtkLineSource> pathModel = vtkSmartPointer<vtkLineSource>::New();
	pathModel->SetPoints(tempPoints);
	pathModel->Update();
	this->outputData = pathModel->GetOutput();

	//计算厚度图
	if (isColorMap)
	{
		ComputeWidthColorMap(pointCoords, pointWidths);
	}

	return true;
}

bool VariablePathFilter::ComputePathByParameterRound()
{
	//--------------处理曲面朝向-----------------
	vtkSmartPointer<vtkPolyDataNormals> normals = vtkSmartPointer<vtkPolyDataNormals>::New();
	normals->SetInputData(polyData);
	normals->ComputeCellNormalsOn();
	normals->ComputePointNormalsOn();
	normals->AutoOrientNormalsOn();
	normals->Update();
	normals->FlipNormalsOn();
	normals->Update();
	polyData = normals->GetOutput();
	//--------------加入圆环进入原始模型中---------------
	vtkSmartPointer<vtkIdList> sourceIds = vtkSmartPointer<vtkIdList>::New();
	AddReferencePoints(PathType::Round, sourceIds);
	//--------------创建参数化平面------------------
	Mesh mesh;
	u->vtkPolyDataToSurfaceMesh(polyData, mesh);
	//计算底面的参数化边界
	auto bvds = ComputeCorner(polyData);
	//计算参数化的源边界
	halfedge_descriptor bhd = CGAL::halfedge(vertex_descriptor(bvds[0]), mesh);
	UV_map uv_map = mesh.add_property_map<vertex_descriptor, Point_2>("v:uv").first;
	//执行底面参数化——LSCM方法
	SMP::LSCM_parameterizer_3<Mesh> parameterizer;
	SMP::Error_code err = SMP::parameterize(mesh, Circular_Parameterizer(), bhd, uv_map);
	if (err != SMP::OK)
	{
		cout << "Error:" << SMP::get_error_message(err) << endl;
		return EXIT_FAILURE;
	}
	//---------------生成参数化路径------------------
	//创建参数化网格
	vtkSmartPointer<vtkPolyData> texture = CreateTexture(polyData, mesh, uv_map);
	//提取边界
	vtkNew<vtkIdFilter> idFilter;
	idFilter->SetInputData(texture);
	idFilter->PointIdsOn();
	idFilter->SetPointIdsArrayName("PointIds");

	vtkNew<vtkFeatureEdges> features;
	features->SetInputConnection(idFilter->GetOutputPort());
	features->SetBoundaryEdges(true);
	features->SetFeatureEdges(false);
	features->SetManifoldEdges(false);
	features->SetNonManifoldEdges(false);
	features->Update();

	auto ids = features->GetOutput()->GetPointData()->GetArray("PointIds");
	auto boundaryPoints = features->GetOutput()->GetPoints();
	//对边界顶点ids排序
	vtkIdList* orderedIds = SortBoundaryPoints(boundaryPoints, ids);

	//生成圆环到边界的最短路径连接线
	Mesh m;
	u->vtkPolyDataToSurfaceMesh(texture, m);
	Surface_mesh_shortest_path shortest_paths(m);
	//将参考点加入源点中
	set<face_descriptor> sourceFaces;
	shortTraits::Barycentric_coordinates face_location = { {0.25, 0.5, 0.25} };
	for (int i = 0; i < sourceIds->GetNumberOfIds(); i++)
	{
		vertex_descriptor v = static_cast<vertex_descriptor>(sourceIds->GetId(i));
		if (v > m.number_of_vertices())
			continue;
		halfedge_descriptor h = m.halfedge(v);
		face_descriptor f = m.face(h);
		if (sourceFaces.count(f) > 0 || f > m.number_of_faces())
			continue;
		sourceFaces.insert(f);
		shortest_paths.add_source_point(v);							//顶点作为源点方式
	}
	vector<vector<Point_3>> paths;
	for (int i = 0; i < orderedIds->GetNumberOfIds(); i++)
	{
		vector<Point_3> points;
		shortest_paths.shortest_path_points_to_source_points(vertex_descriptor(orderedIds->GetId(i)), std::back_inserter(points));
		paths.push_back(points);
	}
	//计算子路径数量
	if (!ComputwNumberOfSubPath(texture, paths))
		return false;
	//计算等分采样点
	auto lines = ResampleShortestLine(paths);
	//等分采样点形成参数化路径映射到空间中
	this->outputData = Projection(texture, lines);
	return true;
}

vtkIdList* VariablePathFilter::SortBoundaryPoints(vtkPoints* pts, vtkDataArray* ids)
{
	int npts = pts->GetNumberOfPoints();
	//初始化脏数据位示图和点顺序缓存
	int* flag = new int[npts];
	for (int i = 0; i < npts; i++)
	{
		flag[i] = 0;
	}

	vtkNew<vtkIdList> order;

	vtkNew<vtkKdTree> kdtree;
	kdtree->BuildLocatorFromPoints(pts);

	//从初始点出发遍历点集获取ID顺序
	double p[3];
	pts->GetPoint(0, p);
	order->InsertNextId(0);
	vtkIdType curIndex = kdtree->FindPoint(p);		//获取顶点的相对ID
	flag[curIndex] = 1;
	vtkIdType i = 0;
	while (i < npts - 1)
	{
		//找出离当前点p最近的两个点ID 
		vtkIdType k = 20;
		if (k > npts)
		{
			k = npts - 1;
		}
		vtkNew<vtkIdList> list;
		kdtree->FindClosestNPoints(k, p, list);
		//检查list中的ID是否脏数据
		vtkIdType target = 0;
		for (int j = 0; j < k; j++)
		{
			if (flag[list->GetId(j)] == 0)
			{
				target = list->GetId(j);
				break;
			}
			if (j == k)
			{
				target = list->GetId(0);
				break;
			}
		}
		order->InsertNextId(target);
		flag[target] = 1;
		curIndex = target;
		pts->GetPoint(curIndex, p);
		i++;
	}
	//遍历order缓存找出顶点绝对ID，按顺序保存后输出
	vtkIdList* output = vtkIdList::New();
	for (int id = 0; id < order->GetNumberOfIds(); id++)
	{
		output->InsertNextId(ids->GetTuple1(order->GetId(id)));
	}

	return output;
}

void VariablePathFilter::PrintWidthMessage(vector<vtkPoints*> resample)
{
	double minWidth = VTK_DOUBLE_MAX;
	double maxWidth = VTK_DOUBLE_MIN;
	for (int i = 0; i < resample.size(); i++)
	{
		auto ps = resample[i];
		for (int j = 1; j < ps->GetNumberOfPoints(); j++)
		{
			double p[3], q[3];
			ps->GetPoint(j, p);
			ps->GetPoint(j - 1, q);
			double dist = sqrt(vtkMath::Distance2BetweenPoints(p, q));
			if (dist > maxWidth)
				maxWidth = dist;
			if (dist < minWidth)
				minWidth = dist;
		}
	}
	cout << "子路径数量：" << numOfSub << "  最小宽度：" << minWidth << "  最大宽度：" << maxWidth << endl;
}

bool VariablePathFilter::ProcessPathPoints(PathType type)
{
	cout << " 处理路径" << endl;
	switch (type)
	{
	case PathType::Boundary:
		return ProcessPathPointsForBoundary();
	case PathType::XAxis:
		return ProcessPathPointsForXAxis();
	case PathType::YAxis:
		return ProcessPathPointsForYAxis();
	case PathType::ParamBoundary:
		return ProcessPathPointsForParameterPattern();
	case PathType::ParamRound:
		return ProcessPathPointsForParameterPattern();
	case PathType::ParamXAxis:
		return ProcessPathPointsForParameterPattern();
	case PathType::ParamYAxis:
		return ProcessPathPointsForParameterPattern();
	default:
		return false;
	}
}

bool VariablePathFilter::ProcessPathPointsForBoundary()
{
	//已有pointCoords和pointWidths作为输入数据
	vtkNew<vtkPolyDataNormals> polyDataNormals;
	polyDataNormals->SetInputData(polyData);
	polyDataNormals->ComputePointNormalsOn();
	polyDataNormals->ComputeCellNormalsOn();
	polyDataNormals->SetAutoOrientNormals(true);
	polyDataNormals->Update();
	//获取顶点法向量数据
	auto pnormals = polyDataNormals->GetOutput()->GetPointData()->GetNormals();
	auto cnormals = polyDataNormals->GetOutput()->GetCellData()->GetNormals();

	//处理每条路径的顶点坐标插值
	for (int i = 0; i < pointCoords.size(); i++)
	{
		vtkIdType index = pointCoords[i]->GetNumberOfPoints() - 1;
		double start[3], end[3];
		pointCoords[i]->GetPoint(0, start);
		pointCoords[i]->GetPoint(index, end);
		double t = widths[0] / 2;
		double dist = sqrt(vtkMath::Distance2BetweenPoints(start, end));
		if (dist > t)	//坐标点插值判断条件
		{
			double alpha = (dist - t) / dist;
			double interpolate[3];
			interpolate[0] = end[0] + alpha * (start[0] - end[0]);
			interpolate[1] = end[1] + alpha * (start[1] - end[1]);
			interpolate[2] = end[2] + alpha * (start[2] - end[2]);
			double w = widths[0] * alpha + widths[index] * (1 - alpha);
			//分别将厚度和坐标点存入数据集中
			pointCoords[i]->InsertNextPoint(interpolate);
			pointWidths[i].push_back(w);
		}
	}

	

	//计算顶点的法向量
	polyData->BuildLinks();
	vtkNew<vtkCellLocator> cellLocator;
	cellLocator->SetDataSet(polyData);
	cellLocator->BuildLocator();
	vtkNew<vtkKdTreePointLocator> pointLocator;
	pointLocator->SetDataSet(polyData);
	pointLocator->BuildLocator();
	//遍历每条路径的每个顶点，插值法向量
	int k = 0;
	for (int i = 0; i < pointCoords.size(); i++)
	{
		auto ps = vtkSmartPointer<vtkPoints>::New();
		for (int id = 0; id < pointCoords[i]->GetNumberOfPoints(); id++)
		{
			double p[3];
			pointCoords[i]->GetPoint(id, p);
			vtkIdType closestPID = pointLocator->FindClosestPoint(p);
			double closestPoint[3];
			polyData->GetPoint(closestPID, closestPoint);
			vtkIdType cellID = cellLocator->FindCell(closestPoint);
			if (cellID == -1)
			{
				double* n = pnormals->GetTuple3(closestPID);
				ps->InsertNextPoint(n);
				continue;
			}
			vtkNew<vtkIdList> pids;
			polyData->GetCellPoints(cellID, pids);
			vtkNew<vtkIdList> neicids;
			polyData->GetCellNeighbors(cellID, pids, neicids);
			double* n = cnormals->GetTuple3(cellID);
			for (int j = 0; j < neicids->GetNumberOfIds(); j++)
			{
				vtkIdType neicid = neicids->GetId(j);
				double neinormal[3];
				cnormals->GetTuple(neicid, neinormal);
				vtkMath::Add(n, neinormal, n);
			}
			vtkMath::MultiplyScalar(n, 1 / (neicids->GetNumberOfIds() + 1));
			ps->InsertNextPoint(n);
		}
		pointNormals.push_back(ps);
	}

	//组织数据，将路径数据存入Path数据结构中
	vtkIdType index = 0;
	for (int i = 0; i < pointCoords.size(); i++)
	{
		for (int j = 0; j < pointCoords[i]->GetNumberOfPoints(); j++)
		{
			pathNode node;
			node.id = index++;
			double p[3];
			pointCoords[i]->GetPoint(j, p);
			node.corrdinate[0] = p[0];
			node.corrdinate[1] = p[1];
			node.corrdinate[2] = p[2];
			double n[3];
			pointNormals[i]->GetPoint(j, n);
			node.normal[0] = n[0];
			node.normal[1] = n[1];
			node.normal[2] = n[2];
			node.scalar = 0;
			node.width = pointWidths[i][j];
			path.push_back(node);
		}
	}
	auto line = vtkSmartPointer<vtkLineSource>::New();
	vtkNew<vtkPoints> ps;
	vtkNew<vtkDoubleArray> pn;
	pn->SetNumberOfComponents(3);
	pn->SetName("Normals");
	vtkNew<vtkDoubleArray> pw;
	pw->SetNumberOfComponents(1);
	pw->SetName("Widths");
	for (int i = 0; i < path.size(); i++)
	{
		ps->InsertNextPoint(path[i].corrdinate);
		pn->InsertNextTuple(path[i].normal);
		pw->InsertNextTuple1(path[i].scalar);
	}
	line->SetPoints(ps);
	line->Update();
	this->outputData = line->GetOutput();
	this->outputData->GetPointData()->SetNormals(pn);
	this->outputData->GetPointData()->SetScalars(pw);
	this->outputData->GetPointData()->SetActiveScalars("Widths");
	return true;
}

bool VariablePathFilter::ProcessPathPointsForXAxis()
{
	this->outputData = this->polyData;
	return true;
}

bool VariablePathFilter::ProcessPathPointsForYAxis()
{
	this->outputData = this->polyData;
	return true;
}

bool VariablePathFilter::ProcessPathPointsForParameterPattern()
{
	//路径点数据需要法向量、厚度、宽度
	//在切片中提取出法向量和厚度数据，用于对路径点插值
	auto normals = polyData->GetPointData()->GetNormals();
	auto thickness = polyData->GetPointData()->GetScalars("Thickness");
	//遍历所有路径点，整理数据形成打印路径点数据结构
	polyData->BuildLinks();
	vtkNew<vtkCellLocator> locator;
	locator->SetDataSet(polyData);
	locator->Update();

	//是否重采样路径顶点
	if (isResamplePathNode)
	{
		cout << "变宽度路径点重采样" << endl;

		//重采样并插值顶点坐标和宽度
		for (int i = 0; i < pointCoords.size(); i++)
		{
			auto ps = pointCoords[i];
			cout << "重采样前顶点数:" << ps->GetNumberOfPoints() << endl;
			//计算单条路径的长度
			double sum = 0;
			for (int j = 1; j < ps->GetNumberOfPoints(); j++)
			{
				double p[3], q[3];
				ps->GetPoint(j, p);
				ps->GetPoint(j - 1, q);
				sum += sqrt(vtkMath::Distance2BetweenPoints(p, q));
			}
			//组织属性数据
			vtkSmartPointer<vtkDoubleArray> field = vtkSmartPointer<vtkDoubleArray>::New();
			field->SetNumberOfComponents(1);
			field->SetName("Width");
			for (int j = 0; j < pointWidths[i].size(); j++)
			{
				field->InsertNextTuple1(pointWidths[i][j]);
			}

			//执行重采样
			vtkSmartPointer<vtkLineSource> line = vtkSmartPointer<vtkLineSource>::New();
			line->SetPoints(ps);
			line->Update();
			ResamplePolyLineFilter* resample = new ResamplePolyLineFilter();
			resample->SetNumberOfSubdivision(sum * 2 > 10 ? sum * 2 : 10);
			resample->Compute(line->GetOutput(), field);

			//重新存入顶点
			pointCoords[i] = resample->GetOutputData()->GetPoints();
			cout << "重采样后顶点数:" << pointCoords[i]->GetNumberOfPoints() << endl;
			//重新存入宽度值
			auto interpolateWidths = resample->GetInterpolateAttrib();
			vector<double> newWidths;
			for (int j = 0; j < interpolateWidths->GetNumberOfTuples(); j++)
			{
				newWidths.push_back(interpolateWidths->GetTuple1(j));
			}
			pointWidths[i] = newWidths;
		}
	}

	int id = 0;
	vtkSmartPointer<vtkAppendPolyData> append = vtkSmartPointer<vtkAppendPolyData>::New();
	
	for (int i = 0; i < pointCoords.size(); i++)
	{
		auto ps = pointCoords[i];
		vtkSmartPointer<vtkLineSource> line = vtkSmartPointer<vtkLineSource>::New();
		line->SetPoints(ps);
		line->Update();
		append->AddInputData(line->GetOutput());
		for (int j = 0; j < ps->GetNumberOfPoints(); j++)
		{
			double p[3];
			ps->GetPoint(j, p);
			auto cellID = locator->FindCell(p);
			if (cellID == -1)
			{
				double c[3];
				int subId;
				double dist2;
				locator->FindClosestPoint(p, c, cellID, subId, dist2);
			}
			vtkSmartPointer<vtkIdList> ids = polyData->GetCell(cellID)->GetPointIds();
			//获取邻居法向量
			double n1[3], n2[3], n3[3];
			normals->GetTuple(ids->GetId(0), n1);
			normals->GetTuple(ids->GetId(1), n2);
			normals->GetTuple(ids->GetId(2), n3);

			//获取邻居厚度值
			double t1, t2, t3;
			t1 = thickness->GetTuple1(ids->GetId(0));
			t2 = thickness->GetTuple1(ids->GetId(1));
			t3 = thickness->GetTuple1(ids->GetId(2));
			//执行法向量插值
			double n[3] = { 0, 0 ,0 };
			vtkMath::Add(n1, n2, n);
			vtkMath::Add(n, n3, n);

			//执行厚度插值
			double t = 0;
			t = (t1 + t2 + t3) / 3;
			//形成路径点插入打印路径数据中
			pathNode node;
			node.corrdinate[0] = p[0];
			node.corrdinate[1] = p[1];
			node.corrdinate[2] = p[2];
			node.normal[0] = n[0] / 3.0f;
			node.normal[1] = n[1] / 3.0f;
			node.normal[2] = n[2] / 3.0f;
			node.id = id++;
			node.scalar = i;
			node.thickness = t;
			node.width = vtkMath::ClampValue(pointWidths[i][j], range[0], range[1]);
			path.emplace_back(node);
		}
	}
	append->Update();
	this->outputData = append->GetOutput();
	return true;
}


bool VariablePathFilter::AddReferencePoints(PathType type, vtkIdList* pids)
{
	switch (type)
	{
	case PathType::XAxis:
	case PathType::YAxis:
		return AddReferencePointsByAxis(type, pids);
	case PathType::Round:
		return AddReferencePointsByRound(pids);
	default:
		return false;
	}

	return true;
}

bool VariablePathFilter::AddReferencePointsByAxisCurve(PathType type, vtkIdList* pids)
{
	double* bounds = polyData->GetBounds();
	//取出范围
	double range[2];
	if (type == PathType::XAxis)
	{
		range[0] = bounds[0];
		range[1] = bounds[1];
	}
	else if (type == PathType::YAxis)
	{
		range[0] = bounds[2];
		range[1] = bounds[3];
	}
	double step = 5;
	double value = range[0] + 0.1;

	vtkSmartPointer<vtkPoints> midPoints = vtkSmartPointer<vtkPoints>::New();
	while (value < range[1])
	{
		vtkNew<vtkPlaneSource> plane;
		if (type == PathType::XAxis)
		{
			plane->SetOrigin(value, bounds[2], bounds[4]);
			plane->SetPoint1(value, bounds[3], bounds[4]);
			plane->SetPoint2(value, bounds[2], bounds[5]);
		}
		else if (type == PathType::YAxis)
		{
			plane->SetOrigin(bounds[0], value, bounds[4]);
			plane->SetPoint1(bounds[1], value, bounds[4]);
			plane->SetPoint2(bounds[0], value, bounds[5]);
		}
		plane->Update();

		vtkPolyData* planeData = u->RemeshByVCG(plane->GetOutput(), 1);

		vtkSmartPointer<vtkIntersectionPolyDataFilter> intersection = vtkSmartPointer<vtkIntersectionPolyDataFilter>::New();
		intersection->SetInputData(0, polyData);
		intersection->SetInputData(1, planeData);
		intersection->Update();

		vtkPolyData* intersectData = intersection->GetOutput();
		//跳过过少顶点的线段
		if (intersectData->GetNumberOfPoints() < 2)
		{
			value += step;
			continue;
		}

		double midPoint[3];
		this->ExtractCenterOfLine(intersectData, midPoint);
		midPoints->InsertNextPoint(midPoint);
		value += step;
	}

	vtkNew<vtkCardinalSpline> xSpline;
	vtkNew<vtkCardinalSpline> ySpline;
	vtkNew<vtkCardinalSpline> zSpline;

	vtkNew<vtkParametricSpline> spline;
	spline->SetXSpline(xSpline);
	spline->SetYSpline(ySpline);
	spline->SetZSpline(zSpline);
	spline->SetPoints(midPoints);
	spline->ClosedOff();

	vtkSmartPointer<vtkParametricFunctionSource> functionSource = vtkSmartPointer<vtkParametricFunctionSource>::New();
	functionSource->SetParametricFunction(spline);
	functionSource->SetUResolution(10 * midPoints->GetNumberOfPoints());
	functionSource->SetVResolution(10 * midPoints->GetNumberOfPoints());
	functionSource->SetWResolution(10 * midPoints->GetNumberOfPoints());
	functionSource->Update();

	vtkSmartPointer<vtkPoints> projectedPoints = vtkSmartPointer<vtkPoints>::New();
	for (int i = 0; i < functionSource->GetOutput()->GetNumberOfPoints(); i++)
	{
		double p[3];
		functionSource->GetOutput()->GetPoint(i, p);
		p[2] = bounds[4] - 5;
		projectedPoints->InsertNextPoint(p);
	}
	//插入头尾各两个点
	double head_p[3], head_q[3], tail_p[3], tail_q[3];
	projectedPoints->GetPoint(0, head_p);
	projectedPoints->GetPoint(1, head_q);
	projectedPoints->GetPoint(projectedPoints->GetNumberOfPoints() - 1, tail_q);
	projectedPoints->GetPoint(projectedPoints->GetNumberOfPoints() - 2, tail_p);
	double head[3], tail[3];
	vtkMath::Subtract(head_p, head_q, head);
	vtkMath::MultiplyScalar(head, 10);
	vtkMath::Add(head_p, head, head);
	vtkMath::Subtract(tail_q, tail_p, tail);
	vtkMath::MultiplyScalar(tail, 10);
	vtkMath::Add(tail_q, tail, tail);
	projectedPoints->InsertPoint(0, head);
	projectedPoints->InsertPoint(projectedPoints->GetNumberOfPoints() - 1, tail);

	vtkSmartPointer<vtkLineSource> projectLine = vtkSmartPointer<vtkLineSource>::New();
	projectLine->SetPoints(projectedPoints);
	projectLine->Update();

	vtkSmartPointer<vtkLinearExtrusionFilter> extrusion = vtkSmartPointer<vtkLinearExtrusionFilter>::New();
	extrusion->SetInputConnection(projectLine->GetOutputPort());
	extrusion->SetVector(0, 0, 1);
	extrusion->SetScaleFactor(bounds[5] - bounds[4] + 10);
	extrusion->Update();
	vtkPolyData* sourceData = u->RemeshByVCG(extrusion->GetOutput(), 1);

	//求交获得源点
	vtkSmartPointer<vtkIntersectionPolyDataFilter> intersection = vtkSmartPointer<vtkIntersectionPolyDataFilter>::New();
	intersection->SetInputData(0, polyData);
	intersection->SetInputData(1, sourceData);
	intersection->SetSplitFirstOutput(true);
	intersection->SetComputeIntersectionPointArray(true);
	intersection->Update();

	//sourceIds存储源点ID
	auto arr = intersection->GetOutput(1)->GetPointData()->GetArray(0);

	for (int i = 0; i < arr->GetNumberOfTuples(); i++)
	{
		if (arr->GetTuple1(i))
			pids->InsertNextId(i);
	}

	//提取模型边界并记录边界顶点
	vtkNew<vtkIdFilter> idFilter;
	idFilter->SetInputData(intersection->GetOutput(1));
	idFilter->PointIdsOn();
	idFilter->SetPointIdsArrayName("PointIds");

	vtkNew<vtkFeatureEdges> features;
	features->SetInputConnection(idFilter->GetOutputPort());
	features->SetBoundaryEdges(true);
	features->SetFeatureEdges(false);
	features->SetManifoldEdges(false);
	features->SetNonManifoldEdges(false);
	features->Update();

	auto ids = features->GetOutput()->GetPointData()->GetArray("PointIds");
	set<vtkIdType> boundary;
	for (int i = 0; i < ids->GetNumberOfTuples(); i++)
	{
		boundary.insert(ids->GetTuple1(i));
	}

	////遍历处理端点只有一个cell的顶点,求出其所在模型的邻居边界点,并加入到源点中
	//auto tmpData = intersection->GetOutput();
	//intersection->GetOutput()->BuildLinks();
	//intersection->GetOutput()->BuildCells();
	//vtkNew<vtkKdTreePointLocator> locator;
	//locator->SetDataSet(intersection->GetOutput(1));
	//locator->BuildLocator();
	//for (int i = 0; i < tmpData->GetNumberOfPoints(); i++)
	//{
	//	vtkNew<vtkIdList> cells;
	//	tmpData->GetPointCells(i, cells);
	//	if (cells->GetNumberOfIds() == 1)
	//	{
	//		double p[3];
	//		tmpData->GetPoint(i, p);
	//		//double radius = (bounds[1] - bounds[0]) < (bounds[3] - bounds[2]) ? ((bounds[1] - bounds[0]) / 2) : ((bounds[3] - bounds[2]) / 2);
	//		double radius = 4;
	//		vtkNew<vtkIdList> result;
	//		locator->FindPointsWithinRadius(radius, p, result);
	//		int minDist = VTK_DOUBLE_MAX;
	//		vtkIdType minIdType = -1;
	//		for (int j = 0; j < result->GetNumberOfIds(); j++)
	//		{
	//			if (boundary.count(result->GetId(j)))
	//			{
	//				double q[3];
	//				tmpData->GetPoint(result->GetId(j), q);
	//				double dist = sqrt(vtkMath::Distance2BetweenPoints(p, q));
	//				if (dist < minDist)
	//				{
	//					minDist = dist;
	//					minIdType = result->GetId(j);
	//				}
	//				//pids->InsertNextId(result->GetId(j));
	//			}
	//		}
	//		if (minIdType != -1)
	//		{
	//			pids->InsertNextId(minIdType);
	//		}

	//	}
	//}

	polyData = intersection->GetOutput(1);

	return true;
}

bool VariablePathFilter::AddReferencePointsByRound(vtkIdList* pids)
{
	vtkSmartPointer<vtkPolyData> sourceData;
	vtkSmartPointer<vtkSphereSource> sphere = vtkSmartPointer<vtkSphereSource>::New();
	double center[3];
	polyData->GetPoint(source, center);
	sphere->SetCenter(center);
	sphere->SetRadius(0.4);
	sphere->SetPhiResolution(64);
	sphere->SetThetaResolution(64);
	sphere->Update();
	sourceData = sphere->GetOutput();

	vtkSmartPointer<vtkIntersectionPolyDataFilter> intersection = vtkSmartPointer<vtkIntersectionPolyDataFilter>::New();
	intersection->SetInputData(0, polyData);
	intersection->SetInputData(1, sourceData);
	intersection->SetSplitFirstOutput(true);
	intersection->SetComputeIntersectionPointArray(true);
	intersection->Update();

	//sourceIds存储源点ID
	auto arr = intersection->GetOutput(1)->GetPointData()->GetArray(0);

	for (int i = 0; i < arr->GetNumberOfTuples(); i++)
	{
		if (arr->GetTuple1(i))
			pids->InsertNextId(i);
	}

	polyData = intersection->GetOutput(1);
	return true;
}

double VariablePathFilter::GetLength(vtkSmartPointer<vtkPolyData> data)
{
	double sum = 0;
	cout << data->GetNumberOfCells() << endl;
	for (int i = 0; i < data->GetNumberOfCells(); i++)
	{
		double p[3], q[3];
		vtkSmartPointer<vtkIdList> ids = vtkSmartPointer<vtkIdList>::New();
		data->GetCellPoints(i, ids);
		double pid = ids->GetId(0);
		double qid = ids->GetId(1);
		data->GetPoint(pid, p);
		data->GetPoint(qid, q);
		sum += sqrt(vtkMath::Distance2BetweenPoints(p, q));
	}
	return sum;
}

void VariablePathFilter::ExtractCenterOfLine(vtkPolyData* line, double center[3])
{
	vtkSmartPointer<vtkCleanPolyData> clean = vtkSmartPointer<vtkCleanPolyData>::New();
	clean->SetInputData(line);
	clean->Update();
	line = clean->GetOutput();
	line->BuildLinks();
	line->BuildCells();
	vtkNew<vtkKdTreePointLocator> locator;
	locator->SetDataSet(line);
	locator->BuildLocator();

	double length = GetLength(line);
	double midValue = length / 2;
	//寻找端点
	vtkIdType curPoint = -1;
	for (int i = 0; i < line->GetNumberOfPoints(); i++)
	{
		vtkNew<vtkIdList> cells;
		line->GetPointCells(i, cells);
		if (cells->GetNumberOfIds() == 1)
		{
			curPoint = i;
			break;
		}
	}
	if (curPoint == -1)
		return;

	//从端点遍历
	set<vtkIdType> visited;		//访问过的cellId
	double sum = 0;
	while (visited.size() < line->GetNumberOfCells())
	{
		//找出相连的未访问的线段
		vtkNew<vtkIdList> cells;
		line->GetPointCells(curPoint, cells);
		vtkIdType curCell = -1;
		for (int i = 0; i < cells->GetNumberOfIds(); i++)
		{
			if (visited.count(cells->GetId(i)) > 0)
				continue;
			curCell = cells->GetId(i);
			visited.insert(curCell);
		}
		if (curCell == -1)
			return;

		//选择好该线段的起点和终点，起点选择为当前顶点
		vtkNew<vtkIdList> points;
		double origin[3], target[3];
		line->GetCellPoints(curCell, points);
		if (points->GetId(0) == curPoint)
		{
			line->GetPoint(points->GetId(0), origin);
			line->GetPoint(points->GetId(1), target);
		}
		else
		{
			line->GetPoint(points->GetId(0), target);
			line->GetPoint(points->GetId(1), origin);
		}

		//计算累计长度，与中间值比较
		double dist = sqrt(vtkMath::Distance2BetweenPoints(origin, target));
		sum += dist;
		if (sum < midValue)	//前进一个cell
		{
			curPoint = line->FindPoint(target);
		}
		else if (sum == midValue)
		{
			center[0] = target[0];
			center[1] = target[1];
			center[2] = target[2];
			return;
		}
		else if (sum > midValue)
		{
			double alpha = 1 - (sum - midValue) / dist;
			double vec[3];
			vtkMath::Subtract(target, origin, vec);
			vtkMath::MultiplyScalar(vec, alpha);
			vtkMath::Add(origin, vec, center);
			return;
		}
	}
	return;
}

vtkSmartPointer<vtkPolyData> VariablePathFilter::CreateTexture(vtkPolyData* face, Mesh m, UV_map uv_map)
{
	vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
	vtkSmartPointer<vtkPolyData> texture = vtkSmartPointer<vtkPolyData>::New();
	points->SetNumberOfPoints(face->GetNumberOfPoints());
	int index = 0;
	for (vertex_descriptor v : m.vertices())
	{
		double x = uv_map[v].x();
		double y = uv_map[v].y();
		double z = 0;
		double p[3] = { x,y,z };
		points->SetPoint(index++, p);
	}
	texture->SetPoints(points);
	texture->SetPolys(face->GetPolys());
	texture->Modified();
	return texture;
}

vector<vtkIdType> VariablePathFilter::ComputeCorner(vtkPolyData* polyData)
{
	double* bounds = polyData->GetBounds();
	vtkSmartPointer<vtkIdFilter> idFilter = vtkSmartPointer<vtkIdFilter>::New();
	idFilter->SetInputData(polyData);
	idFilter->PointIdsOn();
	idFilter->SetPointIdsArrayName("PointIds");
	idFilter->Update();

	vtkSmartPointer<vtkFeatureEdges> boundary = vtkSmartPointer<vtkFeatureEdges>::New();
	boundary->SetInputData(idFilter->GetOutput());
	boundary->SetBoundaryEdges(1);
	boundary->Update();

	vtkSmartPointer<vtkKdTreePointLocator> locator = vtkSmartPointer<vtkKdTreePointLocator>::New();
	locator->SetDataSet(boundary->GetOutput());
	locator->BuildLocator();
	locator->Update();

	double left_down[3] = { bounds[0], bounds[2], bounds[4] };
	double left_top[3] = { bounds[0], bounds[3], bounds[4] };
	double right_top[3] = { bounds[1], bounds[3],bounds[4] };
	double right_down[3] = { bounds[1], bounds[2], bounds[4] };

	vtkIdType left_down_id = locator->FindClosestPoint(left_down);
	vtkIdType left_top_id = locator->FindClosestPoint(left_top);
	vtkIdType right_top_id = locator->FindClosestPoint(right_top);
	vtkIdType right_down_id = locator->FindClosestPoint(right_down);

	vector<vtkIdType> vds;
	auto ids = boundary->GetOutput()->GetPointData()->GetArray("PointIds");
	vds.push_back(ids->GetTuple1(left_down_id));
	vds.push_back(ids->GetTuple1(left_top_id));
	vds.push_back(ids->GetTuple1(right_top_id));
	vds.push_back(ids->GetTuple1(right_down_id));
	return vds;
}

vector<vtkIdType> VariablePathFilter::ComputeAxisCorner(vtkPolyData* polyData)
{
	double* bounds = polyData->GetBounds();
	vtkSmartPointer<vtkIdFilter> idFilter = vtkSmartPointer<vtkIdFilter>::New();
	idFilter->SetInputData(polyData);
	idFilter->PointIdsOn();
	idFilter->SetPointIdsArrayName("PointIds");
	idFilter->Update();

	vtkSmartPointer<vtkFeatureEdges> boundary = vtkSmartPointer<vtkFeatureEdges>::New();
	boundary->SetInputData(idFilter->GetOutput());
	boundary->SetBoundaryEdges(1);
	boundary->Update();

	vtkSmartPointer<vtkKdTreePointLocator> locator = vtkSmartPointer<vtkKdTreePointLocator>::New();
	locator->SetDataSet(boundary->GetOutput());
	locator->BuildLocator();
	locator->Update();

	double H[3] = { (bounds[0] + bounds[1]) / 2, bounds[3], bounds[4] };
	double V[3] = { bounds[0], (bounds[2] + bounds[3]) / 2, bounds[4] };

	vtkIdType h = locator->FindClosestPoint(H);
	vtkIdType v = locator->FindClosestPoint(V);

	vector<vtkIdType> vds;
	auto ids = boundary->GetOutput()->GetPointData()->GetArray("PointIds");
	vds.push_back(ids->GetTuple1(h));
	vds.push_back(ids->GetTuple1(v));
	return vds;
}

float VariablePathFilter::Area(double* p1, double* p2, double* p3)
{
	double v1[3];
	double v2[3];
	vtkMath::Subtract(p1, p3, v1);
	vtkMath::Subtract(p2, p3, v2);
	return (v1[0] * v2[1] - v1[1] * v2[0]) / 2.0f;
}

vtkSmartPointer<vtkPolyData> VariablePathFilter::Projection(vtkSmartPointer<vtkPolyData> texture, vector<vtkSmartPointer<vtkPolyData>> lines)
{
	vtkNew<vtkCellLocator> locator;
	texture->BuildLinks();
	locator->SetDataSet(texture);
	locator->BuildLocator();
	//计算参数化路径的空间点及宽度
	vector<vtkSmartPointer<vtkPolyData>> projectionCoords;	//投影点坐标数据
	vector<vector<double>> projectionWidthFields;			//投影点宽度场
	//计算投影点坐标数据
	for (int i = 0; i < lines.size(); i++)
	{
		auto data = lines[i];
		vtkSmartPointer<vtkPoints> newPoints = vtkSmartPointer<vtkPoints>::New();
		newPoints->SetNumberOfPoints(data->GetNumberOfPoints());
		for (int j = 0; j < data->GetNumberOfPoints(); j++)
		{
			double p[3];
			data->GetPoint(j, p);
			vtkIdType cellId;
			cellId = locator->FindCell(p);
			if (cellId == -1)
			{
				double c[3];
				int subId;
				double dist2;
				locator->FindClosestPoint(p, c, cellId, subId, dist2);
			}
			vtkSmartPointer<vtkIdList> pointIds = texture->GetCell(cellId)->GetPointIds();
			//提取三个UV点，计算质心
			double u1[3];
			double u2[3];
			double u3[3];
			texture->GetPoint(pointIds->GetId(0), u1);
			texture->GetPoint(pointIds->GetId(1), u2);
			texture->GetPoint(pointIds->GetId(2), u3);
			float a = Area(u1, u2, u3);
			float a1 = Area(u2, u3, p) / a;
			float a2 = Area(u3, u1, p) / a;
			float a3 = Area(u1, u2, p) / a;
			//取出空间顶点进行插值
			double p1[3];
			double p2[3];
			double p3[3];
			polyData->GetPoint(pointIds->GetId(0), p1);
			polyData->GetPoint(pointIds->GetId(1), p2);
			polyData->GetPoint(pointIds->GetId(2), p3);
			vtkMath::MultiplyScalar(p1, a1);
			vtkMath::MultiplyScalar(p2, a2);
			vtkMath::MultiplyScalar(p3, a3);
			vtkMath::Add(p1, p2, p);
			vtkMath::Add(p, p3, p);
			newPoints->SetPoint(j, p);
		}
		data->SetPoints(newPoints);
		data->Modified();
		projectionCoords.push_back(data);
	}

	//计算投影点宽度数据与形成路径连接点

	for (int i = 0; i < projectionCoords.size(); i++)
	{
		auto ps = projectionCoords[i]->GetPoints();
		vtkSmartPointer<vtkPoints> candidates = vtkSmartPointer<vtkPoints>::New();
		vector<double> projectionWidth;
		for (int j = 1; j < ps->GetNumberOfPoints(); j++)
		{
			double p[3], q[3];
			ps->GetPoint(j - 1, p);
			ps->GetPoint(j, q);
			double pq[3];
			double t[3];
			vtkMath::Subtract(q, p, pq);
			vtkMath::MultiplyScalar(pq, 0.5);
			vtkMath::Add(p, pq, t);

			double w = sqrt(vtkMath::Distance2BetweenPoints(p, q));
			candidates->InsertNextPoint(t);
			projectionWidth.push_back(w);
		}
		vtkSmartPointer<vtkLineSource> candidateData = vtkSmartPointer<vtkLineSource>::New();
		candidateData->SetPoints(candidates);
		candidateData->Update();
		projectionCoords[i] = candidateData->GetOutput();
		projectionWidthFields.push_back(projectionWidth);
	}

	////连接形成路径并更新宽度场
	vtkSmartPointer<vtkPoints> tempPoints = vtkSmartPointer<vtkPoints>::New();

	for (int i = 0; i < numOfSub; i++)
	{
		vtkSmartPointer<vtkPoints> ps = vtkSmartPointer<vtkPoints>::New();
		vector<double> ws;
		//按圈顺序存入ps
		for (int j = 0; j < projectionCoords.size(); j++)
		{
			double q[3];
			projectionCoords[j]->GetPoint(i, q);
			ps->InsertNextPoint(q);
			tempPoints->InsertNextPoint(q);
			ws.push_back(projectionWidthFields[j][i]);
		}
		//末尾插值
		double front[3], back[3];
		ps->GetPoint(0, front);
		ps->GetPoint(ps->GetNumberOfPoints() - 1, back);
		double dist = sqrt(vtkMath::Distance2BetweenPoints(front, back));
		if (dist > range[1])
		{
			double alpha = (dist - this->range[1] / 2) / dist;
			double interpolate[3];
			interpolate[0] = back[0] + alpha * (front[0] - back[0]);
			interpolate[1] = back[1] + alpha * (front[1] - back[1]);
			interpolate[2] = back[2] + alpha * (front[2] - back[2]);
			ps->InsertNextPoint(interpolate);
			tempPoints->InsertNextPoint(interpolate);
			double fw = ws[0];
			double bw = ws[ws.size() - 1];
			ws.push_back(bw + alpha * (fw - bw));
		}

		pointWidths.push_back(ws);									//记录当前路径的厚度数据
		pointCoords.push_back(ps);									//记录当前路径的坐标数据
	}

	vtkSmartPointer<vtkLineSource> pathModel = vtkSmartPointer<vtkLineSource>::New();
	pathModel->SetPoints(tempPoints);
	pathModel->Update();

	//计算厚度图
	if (isColorMap)
	{
		ComputeWidthColorMap(pointCoords, pointWidths);
	}

	return pathModel->GetOutput();
}

vector<vtkSmartPointer<vtkPolyData>> VariablePathFilter::ResampleShortestLine(vector<vector<Point_3>> paths)
{
	//对连接线重采样形成等分路径点
	vector<vtkPoints*> resamples;
	vector<vtkSmartPointer<vtkPolyData>> lines;
	for (int i = 0; i < paths.size(); i++)
	{
		vtkNew<vtkLineSource> line;
		vector<Point_3> points = paths[i];
		vtkNew<vtkPoints> ps;
		for (int j = 0; j < points.size(); j++)
		{
			Point_3 p = points[j];
			ps->InsertNextPoint(p.x(), p.y(), p.z());
		}
		line->SetPoints(ps);
		line->Update();
		ResamplePolyLineFilter* resample = new ResamplePolyLineFilter();

		if (pathType == PathType::ParamXAxis || pathType == PathType::ParamYAxis)
		{
			resample->SetNumberOfSubdivision(numOfSub / 2);
		}
		else
		{
			resample->SetNumberOfSubdivision(numOfSub);		//numOfSub * 2: 生成双倍数量的路径点，使得产生真实路径点，相当于细分等分
		}
		resample->Filter(line->GetOutput());
		resamples.push_back(resample->GetOutputData()->GetPoints());
		lines.push_back(resample->GetOutputData());
	}

	return lines;
}

bool VariablePathFilter::ComputwNumberOfSubPath(vtkSmartPointer<vtkPolyData> texture, vector<vector<Point_3>> paths)
{
	//定位器对等分路径点重新投影到原始曲面
	vtkNew<vtkCellLocator> locator;
	texture->BuildLinks();
	locator->SetDataSet(texture);
	locator->BuildLocator();

	//记录最大及最短路径，用于计算等分数量
	double maxLength = -1;
	double minLength = VTK_DOUBLE_MAX;

	for (int i = 0; i < paths.size(); i++)
	{

		vector<Point_3> points = paths[i];
		vtkSmartPointer<vtkPoints> ps = vtkSmartPointer<vtkPoints>::New();
		for (int j = 0; j < points.size(); j++)
		{
			//对参数化顶点映射到曲面空间中
			double p[3] = { points[j].x(),points[j].y(),points[j].z() };
			vtkIdType cellId;
			cellId = locator->FindCell(p);
			if (cellId == -1)
			{
				double c[3];
				int subId;
				double dist2;
				locator->FindClosestPoint(p, c, cellId, subId, dist2);
			}
			vtkSmartPointer<vtkIdList> pointIds = texture->GetCell(cellId)->GetPointIds();

			//提取三个UV点，计算质心
			double u1[3];
			double u2[3];
			double u3[3];
			texture->GetPoint(pointIds->GetId(0), u1);
			texture->GetPoint(pointIds->GetId(1), u2);
			texture->GetPoint(pointIds->GetId(2), u3);
			float a = Area(u1, u2, u3);
			float a1 = Area(u2, u3, p) / a;
			float a2 = Area(u3, u1, p) / a;
			float a3 = Area(u1, u2, p) / a;

			//取出空间顶点进行插值
			double p1[3];
			double p2[3];
			double p3[3];
			polyData->GetPoint(pointIds->GetId(0), p1);
			polyData->GetPoint(pointIds->GetId(1), p2);
			polyData->GetPoint(pointIds->GetId(2), p3);
			vtkMath::MultiplyScalar(p1, a1);
			vtkMath::MultiplyScalar(p2, a2);
			vtkMath::MultiplyScalar(p3, a3);
			vtkMath::Add(p1, p2, p);
			vtkMath::Add(p, p3, p);
			ps->InsertNextPoint(p);
		}
		double length = 0;
		//计算长度用于计算路径数量
		for (int j = 1; j < ps->GetNumberOfPoints(); j++)
		{
			double p[3], q[3];
			ps->GetPoint(j, p);
			ps->GetPoint(j - 1, q);
			length += sqrt(vtkMath::Distance2BetweenPoints(p, q));
		}

		maxLength = maxLength < length ? length : maxLength;
		minLength = minLength > length ? length : minLength;
	}
	double shortNum = floor(minLength / range[0]);
	double longNum = ceil(maxLength / range[1]);
	//if (shortNum < longNum)
	//{
	//	cout << "当前宽度范围无法满足该路径汇集点进行路径规划" << endl;
	//	return false;
	//}
	////取中间值作为子路径数量
	//numOfSub = (shortNum + longNum) / 2;
	numOfSub = shortNum < longNum ? shortNum : longNum;
	//TEST:
	numOfSub = ceil(maxLength / ((range[0] + range[1]) / 2));
	cout << "路径数量:" << numOfSub << endl;

	return true;
}

void VariablePathFilter::ComputeWidthColorMap(vector<vtkSmartPointer<vtkPoints>>coords, vector<vector<double>> widthFields)
{
	//将顶点坐标和宽度都存储到标准数据结构中
	vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
	vtkSmartPointer<vtkDoubleArray> widths = vtkSmartPointer<vtkDoubleArray>::New();
	widths->SetNumberOfComponents(1);
	widths->SetName("width");

	for (int i = 0; i < coords.size(); i++)
	{
		for (int j = 0; j < coords[i]->GetNumberOfPoints(); j++)
		{
			double p[3];
			coords[i]->GetPoint(j, p);
			double w = widthFields[i][j];
			points->InsertNextPoint(p);
			widths->InsertNextTuple1(w);
		}
	}

	//点云表示
	double w_min = widths->GetRange()[0];
	double w_max = widths->GetRange()[1];
	vtkSmartPointer<vtkPolyData> poly = vtkSmartPointer<vtkPolyData>::New();
	poly->SetPoints(points);

	vtkSmartPointer<vtkVertexGlyphFilter> glyph = vtkSmartPointer<vtkVertexGlyphFilter>::New();
	glyph->SetInputData(poly);
	glyph->Update();
	glyph->GetOutput()->GetPointData()->SetScalars(widths);
	glyph->GetOutput()->GetPointData()->SetActiveScalars("width");

	colorData = glyph->GetOutput();
}

int VariablePathFilter::ComputeNumberOfSubPaths(vtkSmartPointer<vtkPolyData> layer)
{
	vtkNew<vtkFeatureEdges> boundary;
	boundary->SetInputData(layer);
	boundary->BoundaryEdgesOn();
	boundary->Update();

	auto b = boundary->GetOutput();
	std::pair<vtkIdType, double> x_max(-1, VTK_DOUBLE_MIN);
	std::pair<vtkIdType, double> x_min(-1, VTK_DOUBLE_MAX);
	std::pair<vtkIdType, double> y_max(-1, VTK_DOUBLE_MIN);
	std::pair<vtkIdType, double> y_min(-1, VTK_DOUBLE_MAX);

	for (vtkIdType i = 0; i < b->GetNumberOfPoints(); i++)
	{
		double p[3];
		b->GetPoint(i, p);
		if (p[0] > x_max.second)
		{
			x_max.first = i;
			x_max.second = p[0];
		}
		if (p[0] < x_min.second)
		{
			x_min.first = i;
			x_min.second = p[0];
		}
		if (p[1] > y_max.second)
		{
			y_max.first = i;
			y_max.second = p[1];
		}
		if (p[1] < y_min.second)
		{
			y_min.first = i;
			y_min.second = p[1];
		}
	}
	double x_range = x_max.second - x_min.second;
	double y_range = y_max.second - y_min.second;
	double origin[3], point1[3], point2[3], normal[3], v1[3], v2[3];
	if (this->pathType == PathType::ParamYAxis)
	{
		b->GetPoint(y_min.first, origin);
		b->GetPoint(y_max.first, point1);
		b->GetPoint(y_min.first, point2);
	}
	else if(this->pathType == PathType::ParamXAxis)
	{
		b->GetPoint(x_min.first, origin);
		b->GetPoint(x_max.first, point1);
		b->GetPoint(x_min.first, point2);
	}

	point2[2] += 10;
	vtkMath::Subtract(point1, origin, v1);
	vtkMath::Subtract(point2, origin, v2);
	vtkMath::Normalize(v1);
	vtkMath::Normalize(v2);
	vtkMath::Cross(v1, v2, normal);

	vtkNew<vtkPlane> plane;
	plane->SetOrigin(origin);
	plane->SetNormal(normal);

	vtkSmartPointer<vtkCutter> cutter = vtkSmartPointer<vtkCutter>::New();
	cutter->SetInputData(layer);
	cutter->SetCutFunction(plane);
	cutter->Update();

	auto line = cutter->GetOutput();
	double len = 0;
	if (line->GetNumberOfPoints() == 0)
	{
		if (this->pathType == PathType::ParamYAxis)
			len = y_range;
		else if (this->pathType == PathType::ParamXAxis)
			len = x_range;
	}
	else
	{
		len = GetLength(line);
	}
	int num = 0;

	num = ceil(len / (range[1] + range[0]) * 2);
	
	return num;

}

bool VariablePathFilter::AddReferencePointsByAxis(PathType type, vtkIdList* pids)
{
	Mesh mesh;
	u->vtkPolyDataToSurfaceMesh(polyData, mesh);

	Vertex_distance_map vertex_distance = mesh.add_property_map
		<vertex_descriptor, double>("v:distance", 0).first;

	double* bounds = polyData->GetBounds();
	vtkNew<vtkPlaneSource> plane;
	vtkNew<vtkSphereSource> sphere;
	switch (type)
	{
	case PathType::Boundary:
		return false;
	case PathType::XAxis:
		plane->SetOrigin(bounds[0] - 10, bounds[2] + (bounds[3] - bounds[2]) / 2, bounds[4] - 10);
		plane->SetPoint1(bounds[1] + 10, bounds[2] + (bounds[3] - bounds[2]) / 2, bounds[4] - 10);
		plane->SetPoint2(bounds[0] - 10, bounds[2] + (bounds[3] - bounds[2]) / 2, bounds[5] + 10);
		plane->Update();
		break;
	case PathType::YAxis:
		plane->SetOrigin(bounds[0] + (bounds[1] - bounds[0]) / 2, bounds[2] - 10, bounds[4] - 10);
		plane->SetPoint1(bounds[0] + (bounds[1] - bounds[0]) / 2, bounds[3] + 10, bounds[4] - 10);
		plane->SetPoint2(bounds[0] + (bounds[1] - bounds[0]) / 2, bounds[2] - 10, bounds[5] + 10);
		plane->Update();
		break;
	case PathType::Round:
		double center[3];
		polyData->GetPoint(source, center);
		sphere->SetCenter(center);
		sphere->SetRadius(0.4);
		sphere->SetPhiResolution(32);
		sphere->SetThetaResolution(32);
		sphere->Update();

	default:
		return false;
	}
	vtkPolyData* planedata;
	if (type == Round)
	{
		planedata = u->RemeshByVCG(sphere->GetOutput(), 0.5);
	}
	else
	{
		planedata = u->RemeshByVCG(plane->GetOutput(), 0.5);
	}
	cout << "planedata:" << planedata->GetNumberOfPoints() << endl;
	Mesh refine_plane;
	u->vtkPolyDataToSurfaceMesh(planedata, refine_plane);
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
	//将找到的坐标顶点存储用于找真实参考点
	vtkNew<vtkPoints> points;
	for (auto iter = vertices_intersection.begin(); iter != vertices_intersection.end(); iter++)
	{
		Point_3 point = mesh.point(*iter);
		double p[3];
		p[0] = point.x();
		p[1] = point.y();
		p[2] = point.z();
		points->InsertNextPoint(p);
	}

	//根据坐标找到对应的顶点返回id
	polyData = u->SurfaceMeshToPolyData(mesh);
	for (int i = 0; i < points->GetNumberOfPoints(); i++)
	{
		double p[3];
		points->GetPoint(i, p);
		vtkIdType id = polyData->FindPoint(p);
		if (id == -1)
			continue;
		pids->InsertNextId(id);
	}

	planedata->Delete();
	return true;
}

void VariablePathFilter::SetSettings(Settings* input)
{
	this->SetWidthRange(input->get<double>("最小路径宽度"), input->get<double>("最大路径宽度"));
	this->SetPathType(PathType(input->get<double>("路径样式")));
}

