#include "Utility.h"
#include <vtkCleanPolyData.h>

vtkIdTypeArray* Utility::SortPointsByCloestNeighbor(vtkPoints* input)
{
	vtkPoints* pts = vtkPoints::New();
	pts = input;
	vtkIdType npts = pts->GetNumberOfPoints();
	//构建脏数据位示图和点顺序缓存
	int* flag = new int[npts];
	for (int i = 0; i < npts; i++)
	{
		flag[i] = 0;
	}
	vtkIdTypeArray* order = vtkIdTypeArray::New();
	order->SetNumberOfTuples(npts);
	order->SetNumberOfComponents(1);

	vtkKdTree* kdtree = vtkKdTree::New();
	kdtree->BuildLocatorFromPoints(input);

	//取出起始点
	double* p = pts->GetPoint(0);
	order->Initialize();
	order->InsertNextValue(0);
	//从起始点出发遍历点集获取ID顺序
	vtkIdType index = kdtree->FindPoint(p);
	flag[index] = 1;
	vtkIdType i = 0;
	while (i < npts - 1)
	{
		//找出离当前点p最近的两个点ID 
		vtkIdType k = 10;
		if (input->GetNumberOfPoints() < 10)
		{
			k = input->GetNumberOfPoints()-1;
		}
		vtkIdList* list = vtkIdList::New();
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

		order->InsertNextValue(target);
		flag[target] = 1;
		index = target;
		p = pts->GetPoint(index);
		i++;
	}

    return order;
}

vtkPoints* Utility::GenerateContour(vtkPolyData* input, vtkDoubleArray* field, double value)
{
	//用来存储等高线点集
	vtkPoints* result = vtkPoints::New();
	vtkMath *math;

	//遍历polyData上的边
	vtkNew<vtkExtractEdges> extractEdges;
	extractEdges->SetInputData(input);
	extractEdges->Update();

	vtkCellArray* lines = extractEdges->GetOutput()->GetLines();
	vtkPoints* points = extractEdges->GetOutput()->GetPoints();

	//TODO:判断重复出现的线段，然后跳过处理
	for (vtkIdType i = 0; i < extractEdges->GetOutput()->GetNumberOfCells(); i++)
	{
		auto line = dynamic_cast<vtkLine*>(extractEdges->GetOutput()->GetCell(i));
		//查看线的点的标量值是否满足要求
		vtkIdList* list = line->GetPointIds();
		vtkIdType pid1 = list->GetId(0);
		vtkIdType pid2 = list->GetId(1);
		double p1[3];
		double p2[3];
		input->GetPoint(pid1, p1);
		input->GetPoint(pid2, p2);
		double scalar1 = field->GetTuple1(pid1);
		double scalar2 = field->GetTuple1(pid2);
		if (scalar1 > value && value <= scalar2)
		{
			double factor = (value - scalar2) / (scalar1 - scalar2);
			double p[3];
			math->Subtract(p1, p2, p);
			math->MultiplyScalar(p, factor);
			result->InsertNextPoint(p);
		}
		else if (scalar2 > value && value <= scalar1)
		{
			double factor = (value - scalar1) / (scalar2 - scalar1);
			double p[3];
			math->Subtract(p2, p1, p);
			math->MultiplyScalar(p, factor);
			result->InsertNextPoint(p);
		}
	}

	return result;
}

vtkPolyData* Utility::GenerateNormalsArrow(vtkPolyData* polyData)
{
	vtkArrowSource *arrow = vtkArrowSource::New();
	arrow->Update();

	vtkGlyph3D* glyph = vtkGlyph3D::New();
	glyph->SetInputData(polyData);
	glyph->SetSourceData(arrow->GetOutput());
	glyph->SetScaleFactor(0.1);
	glyph->SetVectorModeToUseNormal();
	glyph->Update();
	return glyph->GetOutput();
}

vtkActor2D* Utility::GeneratePointsIndexLabelActor(vtkPolyData* polyData)
{
	vtkIdFilter* ids = vtkIdFilter::New();
	ids->SetInputData(polyData);
	ids->PointIdsOn();
	ids->CellIdsOff();
	ids->FieldDataOn();
	ids->Update();
	
	vtkLabeledDataMapper* dataMapper = vtkLabeledDataMapper::New();
	dataMapper->SetInputConnection(ids->GetOutputPort());
	dataMapper->SetLabelModeToLabelFieldData();
	dataMapper->Update();
	
	vtkActor2D* labelActor = vtkActor2D::New();
	labelActor->SetMapper(dataMapper);
	
	return labelActor;
}

vtkAxesActor* Utility::GenerateGlobalAxis()
{
	vtkAxesActor* axes = vtkAxesActor::New();
	axes->SetPosition(0, 0, 0);		//坐标系的原点位置
	axes->SetTotalLength(2, 2, 2);	//轴的长度
	axes->SetShaftType(0);	 //旋转轴的类型：圆柱体、线或者自定义(用于显示)
	axes->SetAxisLabels(0);  //是否显示标签
	axes->SetCylinderRadius(0.02);	//设置轴的半径(用于显示)
	
	return axes;
}

void Utility::CorrectModelPosition(vtkPolyData* polyData)
{
	//修正模型位置
	double bounds[6];
	polyData->GetBounds(bounds);
	for (int i = 0; i < polyData->GetNumberOfPoints(); i++)
	{
		double p[3];
		polyData->GetPoint(i, p);
		p[0] -= bounds[0];
		p[1] -= bounds[2];
		p[2] -= bounds[4];
		polyData->GetPoints()->SetPoint(i, p);
		polyData->GetPoints()->Modified();
		polyData->Modified();
	}

}

double* Utility::Normalize(double p[3])
{
	double n = sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
	double pn[3];
	pn[0] = p[0] / n;
	pn[1] = p[1] / n;
	pn[2] = p[2] / n;
	return pn;
}

double* Utility::Normalize(double a, double b, double c)
{
	double n = sqrt(a * a + b * b + c * c);
	double *pn = new double[3];
	pn[0] = a / n;
	pn[1] = b / n;
	pn[2] = c / n;
	return pn;
}

vtkPolyData* Utility::GenerateConnectPath(vtkPolyData* cur, vtkPolyData* pre, bool mode)
{
	double curOri[3];
	double preOri[3];
	vtkIdType e1 = 0;
	vtkIdType e2 = 0;
	//if (mode == false)
	//{

	//	vtkIdType num1 = pre->GetNumberOfPoints();
	//	e1 = pre->GetPointData()->GetScalars()->GetTuple1(num1 - 1);
	//	vtkIdType num2 = cur->GetNumberOfPoints();
	//	e2 = cur->GetPointData()->GetScalars()->GetTuple1(num2 - 1);
	//}
	//else
	//{
	//	e1 = pre->GetPointData()->GetScalars()->GetTuple1(0);
	//	e2 = cur->GetPointData()->GetScalars()->GetTuple1(0);
	//}
	vtkIdType num1 = pre->GetNumberOfPoints();
	e1 = pre->GetPointData()->GetScalars()->GetTuple1(num1 - 1);
	vtkIdType num2 = cur->GetNumberOfPoints();
	e2 = cur->GetPointData()->GetScalars()->GetTuple1(0);
	cur->GetPoint(e2, curOri);
	pre->GetPoint(e1, preOri);
	//创建点集，创建line，创建cell，创新polydata，创建actor，加入场景
	vtkPoints* connectOri = vtkPoints::New();
	connectOri->SetNumberOfPoints(2);
	connectOri->SetPoint(0, preOri);
	connectOri->SetPoint(1, curOri);
	vtkPolyLine* connectLine = vtkPolyLine::New();
	connectLine->GetPointIds()->SetNumberOfIds(2);
	connectLine->GetPointIds()->SetId(0, 0);
	connectLine->GetPointIds()->SetId(1, 1);
	vtkCellArray* connectCell = vtkCellArray::New();
	connectCell->InsertNextCell(connectLine);
	vtkPolyData* connectData = vtkPolyData::New();
	connectData->SetPoints(connectOri);
	connectData->SetLines(connectCell);

	return connectData;
}

vtkPolyData* Utility::UnstructuredGridToPolyData(vtkUnstructuredGrid* ug)
{
	vtkDataSetSurfaceFilter *surfaceFilter =
		vtkDataSetSurfaceFilter::New();
	surfaceFilter->SetInputData(ug);
	surfaceFilter->Update();
	return surfaceFilter->GetOutput();
}

bool Utility::vtkPolyDataToSurfaceMesh(vtkPointSet* polyData, Mesh& mesh)
{
	typedef typename boost::property_map<Mesh, CGAL::vertex_point_t>::type VPMap;
	typedef typename boost::property_map_value<Mesh, CGAL::vertex_point_t>::type Point_3;
	typedef typename boost::graph_traits<Mesh>::vertex_descriptor vertex_descriptor;

	VPMap vpmap = get(CGAL::vertex_point, mesh);
	// get nb of points and cells
	vtkIdType nb_points = polyData->GetNumberOfPoints();
	vtkIdType nb_cells = polyData->GetNumberOfCells();
	//extract points
	std::vector<vertex_descriptor> vertex_map(nb_points);
	for (vtkIdType i = 0; i < nb_points; ++i)
	{
		double coords[3];
		polyData->GetPoint(i, coords);

		vertex_descriptor v = CGAL::add_vertex(mesh);
		put(vpmap, v, Point_3(coords[0], coords[1], coords[2]));
		vertex_map[i] = v;
	}
	for (vtkIdType i = 0; i < nb_cells; ++i)
	{
		if (polyData->GetCellType(i) != 5
			&& polyData->GetCellType(i) != 7
			&& polyData->GetCellType(i) != 9) //only supported cells are triangles, quads and polygons
			continue;
		vtkCell* cell_ptr = polyData->GetCell(i);

		vtkIdType nb_vertices = cell_ptr->GetNumberOfPoints();
		if (nb_vertices < 3)
			return false;
		std::vector<vertex_descriptor> vr(nb_vertices);
		for (vtkIdType k = 0; k < nb_vertices; ++k)
			vr[k] = vertex_map[cell_ptr->GetPointId(k)];

		CGAL::Euler::add_face(vr, mesh);
	}
	return true;
}

vtkUnstructuredGrid* Utility::SurfaceMeshToUnstructuredGrid(const Mesh& mesh)
{
	typedef typename boost::graph_traits<Mesh>::vertex_descriptor   vertex_descriptor;
	typedef typename boost::graph_traits<Mesh>::face_descriptor     face_descriptor;
	typedef typename boost::graph_traits<Mesh>::halfedge_descriptor halfedge_descriptor;

	typedef typename boost::property_map<Mesh, CGAL::vertex_point_t>::const_type VPMap;
	typedef typename boost::property_map_value<Mesh, CGAL::vertex_point_t>::type Point_3;
	VPMap vpmap = get(CGAL::vertex_point, mesh);

	vtkPoints* const vtk_points = vtkPoints::New();
	vtkCellArray* const vtk_cells = vtkCellArray::New();

	vtk_points->Allocate(CGAL::num_vertices(mesh));
	vtk_cells->Allocate(CGAL::num_faces(mesh));

	std::map<vertex_descriptor, vtkIdType> Vids;
	vtkIdType inum = 0;
	for (vertex_descriptor v : CGAL::vertices(mesh))
	{
		const Point_3& p = get(vpmap, v);
		vtk_points->InsertNextPoint(CGAL::to_double(p.x()),
			CGAL::to_double(p.y()),
			CGAL::to_double(p.z()));
		Vids[v] = inum++;
	}
	for (face_descriptor f : CGAL::faces(mesh))
	{
		vtkIdList* cell = vtkIdList::New();
		for (halfedge_descriptor h :
		CGAL::halfedges_around_face(CGAL::halfedge(f, mesh), mesh))
		{
			cell->InsertNextId(Vids[CGAL::target(h, mesh)]);
		}
		vtk_cells->InsertNextCell(cell);
		cell->Delete();
	}

	vtkUnstructuredGrid *usg =
		vtkUnstructuredGrid::New();

	usg->SetPoints(vtk_points);
	vtk_points->Delete();

	usg->SetCells(5, vtk_cells);
	vtk_cells->Delete();
	return usg;
}

vtkPolyData* Utility::SurfaceMeshToPolyData(const Mesh& mesh)
{
	return this->UnstructuredGridToPolyData(this->SurfaceMeshToUnstructuredGrid(mesh));
}

bool Utility::FillHole(Mesh& mesh,double maxHoleDiam, int maxNumHoleEdges)
{
	double max_hole_diam = maxHoleDiam;
	double max_num_hole_edges = maxNumHoleEdges;
	
	math->ClampValue(&max_hole_diam, this->range);
	math->ClampValue(&max_num_hole_edges, this->range);

	unsigned int nb_holes = 0;
	std::vector<halfedge_descriptor> border_cycles;

	// collect one halfedge per boundary cycle
	PMP::extract_boundary_cycles(mesh, std::back_inserter(border_cycles));

	for (halfedge_descriptor h : border_cycles)
	{
		if (max_hole_diam > 0 && max_num_hole_edges > 0 &&
			!is_small_hole(h, mesh, max_hole_diam, static_cast<int>(max_num_hole_edges)))
			continue;
		std::vector<face_descriptor>  patch_facets;
		std::vector<vertex_descriptor> patch_vertices;
		bool success = std::get<0>(PMP::triangulate_refine_and_fair_hole(mesh,
			h,
			std::back_inserter(patch_facets),
			std::back_inserter(patch_vertices)));
		//std::cout << "* Number of facets in constructed patch: " << patch_facets.size() << std::endl;
		//std::cout << "  Number of vertices in constructed patch: " << patch_vertices.size() << std::endl;
		//std::cout << "  Is fairing successful: " << success << std::endl;
		++nb_holes;
	}

	//std::cout << std::endl;
	//std::cout << nb_holes << " holes have been filled" << std::endl;

	return true;
}

//bool Utility::SmoothMesh(Mesh& mesh)
//{
//	std::cout << "Smooth..." << std::endl;
//	typedef boost::property_map<Mesh, CGAL::edge_is_feature_t>::type EIFMap;
//	EIFMap eif = get(CGAL::edge_is_feature, mesh);
//	PMP::detect_sharp_edges(mesh, 60, eif);
//	int sharp_counter = 0;
//	for (edge_descriptor e : edges(mesh))
//		if (get(eif, e))
//			++sharp_counter;
//	// Smooth with both angle and area criteria + Delaunay flips
//	PMP::smooth_mesh(mesh, PMP::parameters::number_of_iterations(3)
//		.use_safety_constraints(false) // authorize all moves
//		.edge_is_constrained_map(eif));
//	std::cout << "Smooth Done!" << std::endl;
//	return true;
//}

vtkPolyData* Utility::SmoothMeshByVCG(vtkPolyData* input, int step)
{
	//利用STL文件进行通信
	char filename[] = "vcgsmooth.stl";
	MyMesh m;
	vtkSTLWriter* stlWriter = vtkSTLWriter::New();
	stlWriter->SetFileName(filename);
	stlWriter->SetInputData(input);
	stlWriter->SetFileTypeToBinary();
	stlWriter->Write();
	vcg::tri::io::Importer<MyMesh>::Open(m, filename);
	//数据前处理
	int dup = vcg::tri::Clean<MyMesh>::RemoveDuplicateVertex(m);
	int unref = vcg::tri::Clean<MyMesh>::RemoveUnreferencedVertex(m);
	vcg::tri::UpdateTopology<MyMesh>::VertexFace(m);
	vcg::tri::UpdateFlags<MyMesh>::FaceBorderFromNone(m);
	//参数设定
	bool selected = false;
	bool cotangentWeight = true;
	//开始计算
	vcg::tri::UpdateNormal<MyMesh>::PerFaceNormalized(m);
	vcg::tri::Smooth<MyMesh>::VertexCoordLaplacian(m,step, selected, cotangentWeight);
	//利用STL文件做转换获得用于输出的数据
	vcg::tri::io::ExporterSTL<MyMesh>::Save(m, filename);
	vtkSTLReader* stlReader = vtkSTLReader::New();
	stlReader->SetFileName(filename);
	stlReader->Update();
	vtkPolyData* output = vtkPolyData::New();
	output->DeepCopy(stlReader->GetOutput());
	stlWriter->Delete();
	stlReader->Delete();
	return output;
}

vtkPoints* Utility::SelfIntersection(Mesh& mesh)
{
	vtkPoints* intersectPoints = vtkPoints::New();
	intersectPoints->Initialize();
	bool intersecting = PMP::does_self_intersect<CGAL::Parallel_if_available_tag>(mesh, CGAL::parameters::vertex_point_map(get(CGAL::vertex_point, mesh)));
	//std::cout << (intersecting ? "There are self-intersections." : "There is no self-intersection.") << std::endl;
#if 1
	if (intersecting)
	{
		//判断相交的三角形
		std::vector<std::pair<face_descriptor, face_descriptor> > intersected_tris;
		PMP::self_intersections(faces(mesh), mesh, std::back_inserter(intersected_tris));
		//std::cout << intersected_tris.size() << " pairs of triangles intersect." << std::endl;
		//消除重复面
		std::set<face_descriptor> s;
		for (std::pair<face_descriptor, face_descriptor>& p : intersected_tris)
		{
			s.insert(p.first);
			s.insert(p.second);
		}
		std::vector<face_descriptor> selfFace;
		selfFace.assign(s.begin(), s.end());
		//遍历自交面
		for (face_descriptor p : selfFace)
		{
			//删除自交三角形
			//CGAL::Euler::remove_face(mesh.halfedge(p), mesh);
			//记录自交面的具体位置
			//取出该面的半边
			halfedge_descriptor e = mesh.halfedge(p);
			//取出该半边的起点和终点
			vertex_descriptor v_source = CGAL::source(e, mesh);
			vertex_descriptor v_target = CGAL::target(e, mesh);
			Point_3 p;
			Point_3 q;
			p = mesh.point(v_source);
			q = mesh.point(v_target);
			double s[3];
			double t[3];
			s[0] = p.x();
			s[1] = p.y();
			s[2] = p.z();
			t[0] = q.x();
			t[1] = q.y();
			t[2] = q.z();
			intersectPoints->InsertNextPoint(s);
			intersectPoints->InsertNextPoint(t);
		}
		//确认是否成功消除自相交？
		//intersecting = PMP::does_self_intersect(mesh, CGAL::parameters::vertex_point_map(get(CGAL::vertex_point, mesh)));
		//std::cout << "After Repaired:" << (intersecting ? "There are self-intersections." : "There is no self-intersection.") << std::endl;
		//补孔
		//this->FillHole(mesh, 10, 10);
	}
#endif
	return intersectPoints;
}

vtkPoints* Utility::NonManifoldPoints(Mesh& mesh)
{
	vtkPoints* nonManifoldPoints = vtkPoints::New();   //自交点坐标值集合
	nonManifoldPoints->Initialize();
	std::vector<halfedge_descriptor> halfedges;  //自交点所在的半边的集合
	PMP::non_manifold_vertices(mesh, std::back_inserter(halfedges));
	if (halfedges.size() == 0)
	{
		return nonManifoldPoints;
	}
	//遍历半边取出自交点
	for (halfedge_descriptor h : halfedges)
	{
		vertex_descriptor v_target = CGAL::target(h, mesh);
		vertex_descriptor v_source = CGAL::target(h, mesh);
		Point_3 p;
		Point_3 q;
		p = mesh.point(v_source);
		q = mesh.point(v_target);
		double s[3];
		double t[3];
		s[0] = p.x();
		s[1] = p.y();
		s[2] = p.z();
		t[0] = q.x();
		t[1] = q.y();
		t[2] = q.z();
		nonManifoldPoints->InsertNextPoint(s);
		nonManifoldPoints->InsertNextPoint(t);
	}

	return nonManifoldPoints;
}

bool Utility::Clip(Mesh& mesh, Mesh& clipper)
{
	return PMP::clip(mesh, clipper);
}

vtkPolyData* Utility::ClipByUsingVTK(vtkPolyData* input, vtkPolyData* clipper)
{
	vtkImplicitPolyDataDistance* implicitPoly = vtkImplicitPolyDataDistance::New();
	implicitPoly->SetInput(clipper);

	vtkClipPolyData* clipFilter = vtkClipPolyData::New();
	clipFilter->SetInputData(input);
	clipFilter->SetClipFunction(implicitPoly);
	clipFilter->GenerateClippedOutputOn();
	clipFilter->Update();
	vtkPolyData* ref;
	vtkPolyData* a = clipFilter->GetClippedOutput();
	vtkPolyData* b = clipFilter->GetOutput();
	vtkNew<vtkCleanPolyData> CleanA;
	CleanA->SetInputData(a);
	CleanA->Update();
	vtkNew<vtkCleanPolyData> CleanB;
	CleanB->SetInputData(b);
	CleanB->Update();
	
	double center_a[3], center_b[3];
	CleanA->GetOutput()->GetCenter(center_a);
	CleanB->GetOutput()->GetCenter(center_b);

	if (center_a[2] < center_b[2])
	{
		ref = a;
	}
	else
	{
		ref = b;
	}
	vtkFillHolesFilter* fill = vtkFillHolesFilter::New();
	fill->SetInputData(ref);
	fill->SetHoleSize(10);
	fill->Update();
	vtkPolyData* output = vtkPolyData::New();
	output->DeepCopy(fill->GetOutput());

	implicitPoly->Delete();
	clipFilter->Delete();
	fill->Delete();

	return output;
}

bool Utility::RepairSelfIntersectionAndNomManifold(Mesh& mesh)
{
	//----------------------------修复自交（检测并删除面）-------------------------
	std::vector< std::pair< face_descriptor, face_descriptor > > intersectedFacePairs;
	PMP::self_intersections(mesh, std::back_inserter(intersectedFacePairs));

	std::unordered_set<face_descriptor, CGAL::Handle_hash_function> intersectedFaceSet;
	for (const auto& p : intersectedFacePairs) {
		intersectedFaceSet.insert(p.first);
		intersectedFaceSet.insert(p.second);
	}
	for (const auto& f : intersectedFaceSet) {
		CGAL::Euler::remove_face(halfedge(f, mesh), mesh);
	}

	//----------------------------修复非流行边（检测并复制非流行点，修复非流行三角形的点索引）------------------
	std::vector< std::vector< vertex_descriptor> > duplicatedVertices;
	int newVerticesNB = PMP::duplicate_non_manifold_vertices(
		mesh, CGAL::parameters::output_iterator(std::back_inserter(duplicatedVertices)));

	//----------------------------缝合边界---------------------------------
	PMP::stitch_borders(mesh);

	//检查修复后Mesh的可用性
	if (CGAL::is_valid_polygon_mesh(mesh))
	{
		return true;
	}
	else 
	{
		return false;
	}
}

bool Utility::RepairNonManifold(Mesh& mesh)
{
	std::vector< std::vector< vertex_descriptor> > duplicatedVertices;
	int newVerticesNB = PMP::duplicate_non_manifold_vertices(
		mesh, CGAL::parameters::output_iterator(std::back_inserter(duplicatedVertices)));
	if (CGAL::is_valid_polygon_mesh(mesh))
	{
		return true;
	}
	else
	{
		return false;
	}
}

//TODO:判断没有相交也要找几个采样点判断当前面是否在模型内部
bool Utility::SurfaceIntersection(vtkPolyData* poly1, vtkPolyData* poly2)
{
	Mesh mesh1;
	Mesh mesh2;
	this->vtkPolyDataToSurfaceMesh(poly1, mesh1);
	this->vtkPolyDataToSurfaceMesh(poly2, mesh2);
	//判断两个模型是否有效用于CGAL的相交测试(没有发生自交)
	bool flag1 = PMP::does_self_intersect(mesh1);
	bool flag2 = PMP::does_self_intersect(mesh2);
	//两者为false表示可以用CGAL的相交测试
	//if (flag1 == false && flag2 == false)
	//改用try catch形式，VTK方法容易报错
	try
	{
		//cout << "using CGAL intersection" << endl;
		std::vector<std::vector<Point_3>> vertexs;  //自交点所在的半边的集合
		PMP::surface_intersection(mesh1, mesh2, std::back_inserter(vertexs));
		if (vertexs.size() > 0)
			return true;
		else
			return false;
	}
	catch(std::exception e)
	{
		cout << "using VTK intersection" << endl;
		vtkBooleanOperationPolyDataFilter* boolean = vtkBooleanOperationPolyDataFilter::New();
		boolean->SetInputData(0, poly1);
		boolean->SetInputData(1, poly2);
		boolean->SetOperationToIntersection();
		boolean->Update();
		int nps = boolean->GetOutput(1)->GetNumberOfPoints();
		if (nps > 0)
			return true;
		else
			return false;
	}
}

//void Utility::Subdivision(Mesh& mesh, int num_of_iterations)
//{
//	CGAL::Subdivision_method_3::CatmullClark_subdivision(mesh, params::number_of_iterations(num_of_iterations));
//}

//vtkPolyData* Utility::Remesh(vtkPolyData* layer, int nps)
//{
//	CGAL::Timer t;
//	cout << "begin remesh" << endl;
//	t.start();
	////remesh方法1——借助CGAL的方法
	//vtkIsotropicRemeshingFilter* remesh = vtkIsotropicRemeshingFilter::New();
	//remesh->SetMainIterations(2);
	//remesh->SetInputData(layer);
	//remesh->Update();
	//remesh方法2——借助ACVD的算法
	/*vtkSurface* surface = vtkSurface::New();
	surface->CreateFromPolyData(layer);
	vtkIsotropicDiscreteRemeshing* remesh =
		vtkIsotropicDiscreteRemeshing::New();
	remesh->SetInput(surface);
	remesh->SetNumberOfClusters(nps);
	remesh->SetForceManifold(1);
	remesh->SetBoundaryFixing(1);
	remesh->Remesh();*/
	//t.stop();
	//vtkTriangleFilter* triangle = vtkTriangleFilter::New();
	//triangle->SetInputData(remesh->GetOutput());
	//triangle->Update();
	//cout << "end remesh" << endl;
	//cout << "remesh cost time: " << t.time() << endl;
	//remesh->Delete();
//	return remesh->GetOutput();
//}

vtkPolyData* Utility::RemeshByVCG(vtkPolyData* layer, double targetLength)
{
	//利用STL文件进行通信
	char filename[] = "vcgremesh.stl";
	MyMesh m, toremesh;

	vtkSTLWriter* stlWriter = vtkSTLWriter::New();
	stlWriter->SetFileName(filename);
	stlWriter->SetInputData(layer);
	stlWriter->SetFileTypeToBinary();
	stlWriter->Write();

	vcg::tri::io::Importer<MyMesh>::Open(m, filename);
	bool isRemeshBorder = false;

	//声明参数
	float targetLenPerc = targetLength;
	int iterNum = 3;
	float creaseAngle = 30.f;
	float maxSurfDistPerc = targetLength;
	//Remesh预处理
	vcg::tri::Clean<MyMesh>::RemoveDuplicateVertex(m);
	vcg::tri::Clean<MyMesh>::RemoveUnreferencedVertex(m);
	vcg::tri::UpdateTopology<MyMesh>::VertexFace(m);
	vcg::tri::Allocator<MyMesh>::CompactEveryVector(m);
	vcg::tri::UpdateNormal<MyMesh>::PerVertexNormalizedPerFaceNormalized(m);
	vcg::tri::UpdateBounding<MyMesh>::Box(m);

	vcg::tri::Append<MyMesh, MyMesh>::MeshCopy(toremesh, m);
	//设置参数
	vcg::tri::IsotropicRemeshing<MyMesh>::Params params;
	params.SetTargetLen(targetLenPerc);
	params.surfDistCheck = true;
	params.maxSurfDist = maxSurfDistPerc;
	params.SetFeatureAngleDeg(creaseAngle);
	params.iter = 3;
	params.selectedOnly = false;
	params.splitFlag = true;
	params.collapseFlag = true;
	params.swapFlag = true;
	params.smoothFlag = true;
	params.projectFlag = true;
	//调用vcg的Remesh功能
	printf(" Input mesh %8i v %8i f\n", toremesh.VN(), toremesh.FN());
	vcg::tri::IsotropicRemeshing<MyMesh>::Do(toremesh, m, params);

	//对边界面片remesh
	if (isRemeshBorder == true)
	{
		vcg::tri::Clean<MyMesh>::RemoveDuplicateVertex(toremesh);
		vcg::tri::Clean<MyMesh>::RemoveUnreferencedVertex(toremesh);
		vcg::tri::UpdateTopology<MyMesh>::VertexFace(toremesh);
		vcg::tri::Allocator<MyMesh>::CompactEveryVector(toremesh);
		vcg::tri::UpdateNormal<MyMesh>::PerVertexNormalizedPerFaceNormalized(toremesh);
		vcg::tri::UpdateBounding<MyMesh>::Box(toremesh);
		//勾选边界
		vcg::tri::UpdateFlags<MyMesh>::FaceBorderFromNone(toremesh);
		vcg::tri::UpdateFlags<MyMesh>::VertexBorderFromFaceBorder(toremesh);
		vcg::tri::UpdateSelection<MyMesh>::FaceFromBorderFlag(toremesh);
		vcg::tri::UpdateSelection<MyMesh>::VertexFromBorderFlag(toremesh);
		vcg::tri::UpdateSelection<MyMesh>::VertexFromFaceLoose(toremesh);
		vcg::tri::UpdateSelection<MyMesh>::FaceFromVertexLoose(toremesh);
		params.SetTargetLen(0.1);
		params.maxSurfDist = 0.1;
		params.selectedOnly = true;
		vcg::tri::IsotropicRemeshing<MyMesh>::Do(toremesh, params);
	}


	vcg::tri::io::ExporterSTL<MyMesh>::Save(toremesh, filename);
	printf("Output mesh %8i v %8i f\n", toremesh.VN(), toremesh.FN());
	//vtk利用STL文件通信取回
	vtkSTLReader* stlReader = vtkSTLReader::New();
	stlReader->SetFileName(filename);
	stlReader->Update();
	vtkPolyData* output = vtkPolyData::New();
	output->DeepCopy(stlReader->GetOutput());

	stlWriter->Delete();
	stlReader->Delete();
	return output;
}

vtkPolyData* Utility::AddVertices(vtkPolyData* input, vtkPolyData* ref)
{
	//1.创建CellLocater用于寻找cell
	input->BuildLinks();
	//2.遍历ref的顶点,寻找最近Cell(能否判断点是否在cell内)
	vtkIdType nps = ref->GetNumberOfPoints();
	cout << "number of reference points: " << nps << endl;

	for (vtkIdType i = 0; i < nps; i++)
	{
		double p[3];
		double closest[3];
		vtkIdType cid;
		int subid;
		double dist2;
		
		ref->GetPoint(i, p);
		vtkIdType pid = input->InsertNextLinkedPoint(p, 1);

		cout << "current number of points:" << input->GetNumberOfPoints() << endl;
		vtkCellLocator* locator = vtkCellLocator::New();
		locator->SetDataSet(input);
		locator->BuildLocator();
		locator->FindClosestPoint(p, closest, cid, subid, dist2);
		cout << "closest cell id: " << cid << endl;
		vtkCell* cell = input->GetCell(cid);
		double pcoords[3];
		double weights[3];
		
		vtkEdge edge;  //记录X轴切面交点所在边
		//3.遍历cell的三条边，找出包含了新顶点的那一条
		vtkIdList* plist = cell->GetPointIds();
		for (int j = 0; j < 3; j++)
		{
			vtkIdType pid1 = plist->GetId(j);
			vtkIdType pid2 = plist->GetId((j + 1) % 3);
			//3.1获取边的两个顶点
			double p1[3];
			double p2[3];
			input->GetPoint(pid1, p1);
			input->GetPoint(pid2, p2);
			//3.2计算两个顶点到p点的向量
			double vec1[3];
			double vec2[3];
			math->Subtract(p, p1, vec1);
			math->Subtract(p, p2, vec2);
			double angle = math->AngleBetweenVectors(vec1, vec2);
			//3.3计算得到的弧度值满足要求的话：记录下这条边
			if (angle > 3.13 && angle < 3.15) 
			{
				edge.cellId = cid;
				edge.point1 = pid1;
				edge.point2 = pid2;
				break;
			}
		}
		//4.利用所在边edge找相连的cell,记录顶点编号
		vtkIdList* cids = vtkIdList::New();
		vtkIdType nei_cid;
		input->GetCellEdgeNeighbors(edge.cellId, edge.point1, edge.point2, cids);
		vtkEdge crossedge;
		if (cids->GetNumberOfIds() == 1)
		{
			//4.1取出相连cell
			nei_cid = cids->GetId(0);
			//4.2取出邻居cell的三个顶点
			vtkCell* nei_cell = input->GetCell(nei_cid);
			vtkIdList* nei_plist = nei_cell->GetPointIds();
			//4.3找出两个Cell中的非edge顶点编号存入crossedge中
			for (int j = 0; j < 3; j++)
			{
				vtkIdType tmp_pid = nei_plist->GetId(j);
				if (tmp_pid != edge.point1 && tmp_pid != edge.point2)
				{
					crossedge.point1 = tmp_pid;
				}
				tmp_pid = plist->GetId(j);
				if (tmp_pid != edge.point1 && tmp_pid != edge.point2)
				{
					crossedge.point2 = tmp_pid;
				}
			}
		}
		else
		{
			continue;
		}

		//TODO:无法实现删除旧cell加入四个新cell——会报错
		//5.插入四个新的cell
		vtkIdType cell_1[3];
		//插入第一个cell
		cell_1[0] = pid;
		cell_1[1] = edge.point1;
		cell_1[2] = crossedge.point2;
		//input->InsertNextLinkedCell(VTK_TRIANGLE, 3, pids);
		
		//插入第二个cell
		vtkIdType cell_2[3];
		cell_2[0] = pid;
		cell_2[1] = edge.point1;
		cell_2[2] = crossedge.point1;
		
		//插入第三个cell
		vtkIdType cell_3[3];
		cell_3[0] = pid;
		cell_3[1] = edge.point2;
		cell_3[2] = crossedge.point1;
		
		//插入第四个cell
		vtkIdType cell_4[3];
		cell_4[0] = pid;
		cell_4[1] = edge.point2;
		cell_4[2] = crossedge.point2;
		
	}
	//6.重新遍历一次outputCells来生成新的Polys，跳过在deleteCids里面的元素
	cout << "finish add cell" << endl;
	return input;
}



vtkPolyData* Utility::ModifyVertices(vtkPolyData* input, vtkPolyData* ref)
{
	vtkPolyData* output = input;
	output->BuildLinks();
	
	vtkKdTreePointLocator* locator = vtkKdTreePointLocator::New();
	locator->SetDataSet(output);
	locator->BuildLocator();

	for (vtkIdType i = 0; i < ref->GetNumberOfPoints(); i++)
	{
		double p[3];
		ref->GetPoint(i, p);
		double a[3];
		vtkIdType id = locator->FindClosestPoint(p);
		output->GetPoints()->SetPoint(id, p);
		output->GetPoints()->Modified();
		output->Modified();
	}
	return output;
}

vtkDoubleArray* Utility::ComputeGeodesicDistanceWithCGAL(vtkPolyData* input, vtkPoints* source)
{
	//输出测地距离场
	vtkDoubleArray* geodesicField = vtkDoubleArray::New();
	geodesicField->SetNumberOfComponents(1);
	//geodesicField->SetNumberOfTuples(input->GetNumberOfPoints());
	geodesicField->SetName("GeodesicDistance");
	
	//将模型转换为CGAL格式
	Mesh mesh;
	this->vtkPolyDataToSurfaceMesh(input, mesh);
	Vertex_distance_map vertex_distance = mesh.add_property_map<vertex_descriptor, double>("v:distance", 0).first;
	Heat_method hm(mesh);
	//加入源点
	for (vtkIdType i = 0; i < source->GetNumberOfPoints(); i++)
	{
		double p[3];
		source->GetPoint(i, p);
		vtkIdType id = input->FindPoint(p);

		vertex_descriptor s = vertex_descriptor(id);
		hm.add_source(s);
	}
	//计算测地距离场，结果存在vertex_distance中
	hm.estimate_geodesic_distances(vertex_distance);
	for (vertex_descriptor vd : vertices(mesh)) {
		double value = get(vertex_distance, vd);
		geodesicField->InsertNextValue(value);
	}

	//将测地距离场插入到源模型中
	input->GetPointData()->SetScalars(geodesicField);
	input->GetPointData()->SetActiveScalars("GeodesicDistance");
	return geodesicField;
}



vtkDoubleArray* Utility::ComputeGeodesicDistanceWithCGAL(vtkPolyData* input, int mode)
{
	//输出测地距离场
	vtkDoubleArray* geodesicField = vtkDoubleArray::New();
	geodesicField->SetNumberOfComponents(1);
	geodesicField->SetNumberOfTuples(input->GetNumberOfPoints());
	geodesicField->SetName("GeodesicDistance");

	//将模型转换为CGAL格式
	Mesh mesh;
	this->vtkPolyDataToSurfaceMesh(input, mesh);
	Vertex_distance_map vertex_distance = mesh.add_property_map<vertex_descriptor, double>("v:distance", 0).first;
	Heat_method hm(mesh);
	
	//加入源点
	switch (mode)
	{
	case 0:
	{
		std::vector<vertex_descriptor> border_of_mesh;
		std::set<vertex_descriptor> source_vertices;
		//方案1:使用CGAL的方法找点
		for (halfedge_descriptor hd : mesh.halfedges())
		{
			if (mesh.is_border(hd))
			{
				halfedge_descriptor next_halfedge = mesh.next(hd);
				border_of_mesh.push_back(mesh.source(hd));
				while (next_halfedge != hd)
				{
					border_of_mesh.push_back(mesh.source(next_halfedge));
					next_halfedge = mesh.next(next_halfedge);
				}
				break;
			}
		}
		Point_3 p1 = mesh.point(border_of_mesh[0]);
		Point_3 p2 = mesh.point(border_of_mesh[size_t(border_of_mesh.size() / 3)]);
		Point_3 p3 = mesh.point(border_of_mesh[size_t(2 * border_of_mesh.size() / 3)]);
		//利用p2和p3创建Vector_3类型的正交平面
		Vector_3 ortho_plane(p2, p3);
		//利用p1和ortho_plane创建测地距离场零参考面，用于找出源点集合
		Plane_3 plane_path_zero(p1, ortho_plane);
		//遍历mesh的每一条边，找出被零参考面相交的边的点作为源点之一
		for (halfedge_descriptor hd : mesh.halfedges())
		{
			if (CGAL::do_intersect(plane_path_zero,
				Segment_3(mesh.point(mesh.source(hd)),
					mesh.point(mesh.target(hd)))))
			{
				//如果边的起点再平面的面向侧的话，就将该点加入到源点集合中，否则将终点加入到源点集合中
				if (plane_path_zero.oriented_side(mesh.point(mesh.source(hd))) != CGAL::ON_NEGATIVE_SIDE)
				{
					source_vertices.insert(mesh.source(hd));
				}
				else {
					source_vertices.insert(mesh.target(hd));
				}
			}
		}
		for (vertex_descriptor vd : border_of_mesh)
		{
			hm.add_source(vd);
		}
		
		break; 
	}
	case 1: 
	{
		auto edge_map = mesh.add_property_map<edge_descriptor, bool>
			("e:state", false).first;
		//TODO:定义一个X面
		/*PMP::corefine(mesh,
						  refine_plane,
						  PMP::parameters::edge_is_constrained_map(edge_map));*/
		std::set<vertex_descriptor> vertices_intersection;
		for (auto edge : mesh.edges())
		{
			if (edge_map[edge])
			{
				vertices_intersection.insert(mesh.vertex(edge, 0));
				vertices_intersection.insert(mesh.vertex(edge, 1));
			}
		}
		for (auto vd : vertices_intersection)
		{
			hm.add_source(vd);
		}
		break;
	}	
	case 2:
		break;
	default:
		throw "mode 请输入0，1或2";
		break;
	}

	//计算测地距离场，结果存在vertex_distance中
	hm.estimate_geodesic_distances(vertex_distance);
	for (vertex_descriptor vd : vertices(mesh)) {
		double value = get(vertex_distance, vd);
		geodesicField->SetValue(vtkIdType(vd), value);
	}
	
	//将测地距离场插入到源模型中
	input->GetPointData()->SetScalars(geodesicField);
	input->GetPointData()->SetActiveScalars("GeodesicDistance");
	return geodesicField;
}

//@param origin和target都是三元素的一维数组double[3]，length决定可视化向量的长度
vtkPolyData* Utility::CreateSingleVectorArrowData(double* origin, double* target, double length)
{
	vtkMath* math;
	math->Subtract(target, origin, target); //计算向量的朝向 target=target-origin

	vtkPoints* points = vtkPoints::New();  //记录起点坐标
	points->InsertNextPoint(origin);

	vtkVertex *vertex = vtkVertex::New();  //建立起点的拓扑(不建立拓扑的话是不行的)
	vertex->GetPointIds()->SetNumberOfIds(points->GetNumberOfPoints());
	for (int i = 0; i < points->GetNumberOfPoints(); i++) {
		vertex->GetPointIds()->SetId(i, i); //setId(拓扑的id, 顶点的id)
	}

	vtkDoubleArray* normals = vtkDoubleArray::New();  //创建法向量属性，存入向量的朝向target
	normals->SetNumberOfComponents(3);
	normals->InsertNextTuple(target);

	vtkDoubleArray* scalars = vtkDoubleArray::New();  //创建标量属性，存入向量的长度length
	scalars->SetNumberOfComponents(1);
	scalars->SetName("scalars");
	scalars->InsertNextTuple1(length);

	vtkSmartPointer<vtkCellArray> vertices =
		vtkSmartPointer<vtkCellArray>::New();
	vertices->InsertNextCell(vertex);	//将建立的拓扑用vtkCellArray封装，用于赋予vtkPolyData

	vtkPolyData *polydata = vtkPolyData::New();  //创建几何实体
	polydata->SetPoints(points);	//赋予起点
	polydata->SetVerts(vertices);	//赋予拓扑
	polydata->GetPointData()->SetNormals(normals);	//赋予向量朝向 
	polydata->GetPointData()->SetScalars(scalars);	//赋予向量长度
	return polydata;
}

vtkPolyData* Utility::RotateVectorAlignZaxis(vtkPolyData* input)
{
	//定义坐标系单位向量
	vtkMath* math;
	double z[3] = { 0,0,1 }; //Z轴向量
	double x[3] = { 1,0,0 }; //X轴向量
	double y[3] = { 0,1,0 }; //Y轴向量

	double p[3];
	double n[3];
	input->GetPoint(0, p);
	input->GetPointData()->GetNormals()->GetTuple(0, n);
	//1.计算A、B方法一（自研计算公式）
	//double* yoz = this->Normalize(0, n[1], n[2]); //法向量的YOZ平面投影向量
	//	//根据顶点法向量计算A轴的旋转角度
	//double A = math->AngleBetweenVectors(yoz, z);
	//if (n[1] < 0)
	//{
	//	A = -A;
	//}
	//A = (A / math->Pi()) * 180; //弧度转换为角度
	////根据A轴的旋转角度建立旋转矩阵
	//vtkNew<vtkTransform> transA;
	//transA->RotateWXYZ(A, x);
	//transA->Update();
	//transA->TransformPoint(n, n); //A轴旋转法向量
	//transA->TransformPoint(p, p); //A轴旋转坐标点

	//double* xoz = this->Normalize(n[0], 0, n[2]); //法向量的XOZ平面投影向量
	//double B = math->AngleBetweenVectors(xoz, z);
	//if (n[0] > 0)
	//{
	//	B = -B;
	//}
	//B = (B / math->Pi()) * 180; //弧度转换为角度
	//vtkNew<vtkTransform> transB;
	//transB->RotateWXYZ(B, y);
	//transB->Update();
	//transB->TransformPoint(n, n); //B轴旋转法向量
	//transB->TransformPoint(p, p); //B轴旋转坐标点

	//2.计算A、B方法二（李良刚计算公式）
	double A = atan(n[1] / n[2]);
	double B = atan(-n[0] / (sqrt(n[1] * n[1] + n[2] * n[2])));
	A = (A / math->Pi()) * 180; //弧度转换为角度
	//根据A轴的旋转角度建立旋转矩阵
	vtkNew<vtkTransform> transA;
	transA->RotateWXYZ(A, x);
	transA->Update();
	transA->TransformPoint(n, n); //A轴旋转法向量
	transA->TransformPoint(p, p); //A轴旋转坐标点

	B = (B / math->Pi()) * 180; //弧度转换为角度
	vtkNew<vtkTransform> transB;
	transB->RotateWXYZ(B, y);
	transB->Update();
	transB->TransformPoint(n, n); //B轴旋转法向量
	transB->TransformPoint(p, p); //B轴旋转坐标点

	cout << "A:" << A << " B:" << B << endl;

	input->GetPoints()->SetPoint(0, p);
	input->GetPoints()->Modified();
	input->GetPointData()->GetNormals()->SetTuple(0, n);
	input->GetPointData()->GetNormals()->Modified();
	input->Modified();
	return input;
}

vtkDoubleArray* Utility::ComputeGeodesicDistanceWithVCG(vtkPolyData* input, vtkPoints* source)
{
	//利用STL文件进行通信
	char filename[] = "vcggeodesic.stl";
	MyMesh mesh;

	vtkSTLWriter* stlWriter = vtkSTLWriter::New();
	stlWriter->SetFileName(filename);
	stlWriter->SetInputData(input);
	stlWriter->SetFileTypeToBinary();
	stlWriter->Write();

	if (vcg::tri::io::Importer<MyMesh>::Open(mesh, filename) != 0)
	{
		cout << "Error reading file" << endl;
		exit(0);
	}


	vector<MyVertex*> seeds;
	//添加种子点
	cout << "添加种子点" << endl;
	for (int i = 0; i < source->GetNumberOfPoints(); i++)
	{
		double p[3];
		source->GetPoint(i, p);
		//遍历mesh的顶点，寻找对应的坐标编号
		for (MyMesh::VertexIterator vi = mesh.vert.begin(); vi != mesh.vert.end(); ++vi)
		{
			if (p[0] == vi->P()[0] &&
				p[1] == vi->P()[1] &&
				p[2] == vi->P()[2])  //找到对应的坐标点
			{
				seeds.push_back(&*vi);
				break;
			}
		}
	}

	
	cout << "计算测地距离" << endl;
	vcg::tri::EuclideanDistance<MyMesh> ed;
	vcg::tri::Clean<MyMesh>::RemoveUnreferencedVertex(mesh);
	vcg::tri::Allocator<MyMesh>::CompactEveryVector(mesh);
	vcg::tri::UpdateTopology<MyMesh>::VertexFace(mesh);
	vcg::tri::UpdateFlags<MyMesh>::FaceBorderFromVF(mesh);
	vcg::tri::UpdateFlags<MyMesh>::VertexBorderFromFaceBorder(mesh);
	vcg::tri::Geodesic<MyMesh>::Compute(mesh, seeds, ed);
	vcg::tri::RequirePerVertexQuality(mesh);
	vcg::tri::io::ExporterPLY<MyMesh>::Save(mesh, "base.ply", vcg::tri::io::Mask::IOM_VERTQUALITY);
	
	cout << "读取信息，判断数据" << endl;
	vtkDoubleArray* scalars = vtkDoubleArray::New();
	scalars->SetNumberOfComponents(1);
	scalars->SetName("GeodesicDistance");
	vtkPLYReader* plyReader = vtkPLYReader::New();
	plyReader->SetFileName("base.ply");
	plyReader->Update();
	input = plyReader->GetOutput();
	auto tmp = input->GetPointData()->GetScalars();
	cout << tmp->GetNumberOfValues() << endl;
	return scalars;
}

bool Utility::is_small_hole(halfedge_descriptor h, Mesh& mesh, double max_hole_diam, int max_num_hole_edges)
{
	int num_hole_edges = 0;
	CGAL::Bbox_3 hole_bbox;
	for (halfedge_descriptor hc : CGAL::halfedges_around_face(h, mesh))
	{
		const Point& p = mesh.point(target(hc, mesh));
		hole_bbox += p.bbox();
		++num_hole_edges;
		// Exit early, to avoid unnecessary traversal of large holes
		if (num_hole_edges > max_num_hole_edges) return false;
		if (hole_bbox.xmax() - hole_bbox.xmin() > max_hole_diam) return false;
		if (hole_bbox.ymax() - hole_bbox.ymin() > max_hole_diam) return false;
		if (hole_bbox.zmax() - hole_bbox.zmin() > max_hole_diam) return false;
	}
	return true;
}


