#include "VariableSliceFilter.h"
#include <vtkHausdorffDistancePointSetFilter.h>

VariableSliceFilter::VariableSliceFilter()
{
	u = Utility::GetInstance();
	missPoints = vtkSmartPointer<vtkPoints>::New();

}

VariableSliceFilter::~VariableSliceFilter()
{
}

void VariableSliceFilter::Filter(vtkPolyData* input)
{
	//输入数据
	SetInput(input);
	//提取顶面和底面
	ExtractSurfaceFilter* extract = new ExtractSurfaceFilter();
	extract->SetTheshold(topTheshold);
	extract->SetBottomThreshold(bottomTheshold);
	extract->ExtractTopSurface(polyData);
	extract->ExtractBottomSurface(extract->GetPolyData());
	//设置顶面和底面
	SetTopSurface(extract->GetTopSurface());
	SetBottomSurface(extract->GetBottomSurface());
	//执行变层厚分层算法
	Execute();
}

void VariableSliceFilter::SetInput(vtkPolyData* input)
{
	this->polyData = input;
	bounds = polyData->GetBounds();
}

void VariableSliceFilter::SetTopSurface(vtkPolyData* t, double targetLength)
{
	top = u->RemeshByVCG(t, targetLength);
	bounds = top->GetBounds();
	vtkSmartPointer<vtkTextureMapToPlane> mapper = vtkSmartPointer<vtkTextureMapToPlane>::New();
	mapper->SetInputData(top);
	if (bounds)
	{
		mapper->SetOrigin(bounds[0], bounds[2], bounds[4]);
		mapper->SetPoint1(bounds[1], bounds[2], bounds[4]);
		mapper->SetPoint2(bounds[0], bounds[3], bounds[4]);
	}
	mapper->Update();
	top = dynamic_cast<vtkPolyData*>(mapper->GetOutput());
	top->BuildCells();
	vtkSmartPointer<vtkPolyDataNormals> normals = vtkSmartPointer<vtkPolyDataNormals>::New();
	normals->SetInputData(top);
	normals->Update();
	top = normals->GetOutput();
}

void VariableSliceFilter::SetBottomSurface(vtkPolyData* b, double targetLength)
{
	bottom = u->RemeshByVCG(b, targetLength);
	bounds = bottom->GetBounds();
	vtkSmartPointer<vtkTextureMapToPlane> mapper = vtkSmartPointer<vtkTextureMapToPlane>::New();
	mapper->SetInputData(bottom);
	if (bounds)
	{
		mapper->SetOrigin(bounds[0], bounds[2], bounds[4]);
		mapper->SetPoint1(bounds[1], bounds[2], bounds[4]);
		mapper->SetPoint2(bounds[0], bounds[3], bounds[4]);
		
	}
	mapper->Update();
	bottom = dynamic_cast<vtkPolyData*>(mapper->GetOutput());
	bottom->BuildCells();
	vtkSmartPointer<vtkReverseSense> reverse = vtkSmartPointer<vtkReverseSense>::New();
	reverse->SetInputData(bottom);
	reverse->ReverseCellsOn();
	reverse->Update();
	vtkSmartPointer<vtkPolyDataNormals> normals = vtkSmartPointer<vtkPolyDataNormals>::New();
	normals->SetInputConnection(reverse->GetOutputPort());
	normals->Update();
	bottom = normals->GetOutput();
}

void VariableSliceFilter::Execute()
{
	switch (this->method)
	{
	case 0:
		ExcuteByMeshParameterization();
		break;
	case 1:
		ExcuteByTextureMapping();
		break;
	default:
		ExcuteByTextureMapping();
	}
}

void VariableSliceFilter::SetSliceMethodToTextureMapping()
{
	this->method = 1;
}

void VariableSliceFilter::SetSliceMethodToMeshParameterization()
{
	this->method = 0;
}

void VariableSliceFilter::SetNumberOfLayers(int num)
{
	this->numOfLayers = num;
}

vtkSmartPointer<vtkPoints> VariableSliceFilter::GetMapPoints()
{
	return mapPoints;
}

vtkSmartPointer<vtkPolyData> VariableSliceFilter::GetCentralLayer()
{
	layerPoints = vtkSmartPointer<vtkPoints>::New();
	layerPoints->SetNumberOfPoints(mapPoints->GetNumberOfPoints());
	for (int i = 0; i < mapPoints->GetNumberOfPoints(); i++)
	{
		double p[3];
		double q[3];
		top->GetPoint(i, p);
		mapPoints->GetPoint(i, q);
		double c[3];
		vtkMath::Add(p, q, c);
		vtkMath::MultiplyScalar(c, 0.5);
		layerPoints->SetPoint(i, c);
	}
	vtkSmartPointer<vtkPolyData> mapPolyData = vtkSmartPointer<vtkPolyData>::New();
	mapPolyData->SetPoints(layerPoints);
	mapPolyData->SetPolys(top->GetPolys());
	mapPolyData->Modified();
	layer = mapPolyData;
	return layer;
}

vtkSmartPointer<vtkPolyData> VariableSliceFilter::GetConnectLine()
{
	vtkSmartPointer<vtkAppendPolyData> append = vtkSmartPointer<vtkAppendPolyData>::New();
	for (int i = 0; i < layerPoints->GetNumberOfPoints(); i++)
	{
		double p[3];
		double q[3];
		top->GetPoint(i, p);
		mapPoints->GetPoint(i, q);
		vtkSmartPointer<vtkLineSource> line = vtkSmartPointer<vtkLineSource>::New();
		line->SetPoint1(p);
		line->SetPoint2(q);
		append->AddInputConnection(line->GetOutputPort());
	}
	append->Update();
	vtkSmartPointer<vtkPolyData> result = append->GetOutput();
	return result;
}

vtkSmartPointer<vtkPolyData> VariableSliceFilter::GetMapPointPolyData()
{
	vtkSmartPointer<vtkAppendPolyData> append = vtkSmartPointer<vtkAppendPolyData>::New();
	for (int i = 0; i < layerPoints->GetNumberOfPoints(); i++)
	{
		double c[3];
		mapPoints->GetPoint(i, c);
		vtkSmartPointer<vtkSphereSource> sphere = vtkSmartPointer<vtkSphereSource>::New();
		sphere->SetCenter(c);
		sphere->SetRadius(0.1);
		sphere->SetPhiResolution(6);
		sphere->SetThetaResolution(6);
		append->AddInputConnection(sphere->GetOutputPort());
	}
	append->Update();
	vtkSmartPointer<vtkPolyData> result = append->GetOutput();
	return result;
}

vtkSmartPointer<vtkPolyData> VariableSliceFilter::GetMissPoint()
{
	vtkSmartPointer<vtkAppendPolyData> append = vtkSmartPointer<vtkAppendPolyData>::New();
	for (int i = 0; i < missPoints->GetNumberOfPoints(); i++)
	{
		double c[3];
		missPoints->GetPoint(i, c);
		vtkSmartPointer<vtkSphereSource> sphere = vtkSmartPointer<vtkSphereSource>::New();
		sphere->SetCenter(c);
		sphere->SetRadius(0.1);
		sphere->SetPhiResolution(6);
		sphere->SetThetaResolution(6);
		append->AddInputConnection(sphere->GetOutputPort());
	}
	append->Update();
	vtkSmartPointer<vtkPolyData> result = append->GetOutput();
	return result;
}

vtkSmartPointer<vtkPolyData> VariableSliceFilter::GetMapMesh()
{
	return mapMeshPolyData;
}

vtkSmartPointer<vtkPolyDataCollection> VariableSliceFilter::GetMultiLayers()
{
	//layers = vtkSmartPointer<vtkPolyDataCollection>::New();
	//layers->InitTraversal();

	////修正numOfLayers,防止超出范围
	//double maxDist = VTK_DOUBLE_MIN;
	//double minDist = VTK_DOUBLE_MAX;
	//for (int i = 0; i < mapPoints->GetNumberOfPoints(); i++)
	//{
	//	double p[3];
	//	double q[3];
	//	top->GetPoint(i, p);
	//	mapPoints->GetPoint(i, q);
	//	double dist = sqrt(vtkMath::Distance2BetweenPoints(p, q));
	//	maxDist = dist > maxDist ? dist : maxDist;
	//	minDist = dist < minDist ? dist : minDist;
	//}
	//double thinNum = minDist / thicknessRange[0];
	//double boldNum = maxDist / thicknessRange[1];
	//numOfLayers = thinNum < boldNum ? int(thinNum) : int(boldNum);
	////numOfLayers = int((thinNum + boldNum) / 2);
	//cout << "计算层数:" << numOfLayers << endl;

	////开始分层
	//double total = 0;
	//double layerHeight = 1 / double(numOfLayers * 2);		//归一化等分初始层高
	//double step = 1 / double(numOfLayers);					//层高步长
	////计算出所有层的顶点
	//while (total <= 1)
	//{
	//	vtkSmartPointer<vtkPoints> ps = vtkSmartPointer<vtkPoints>::New();
	//	ps->SetNumberOfPoints(mapPoints->GetNumberOfPoints());
	//	for (int i = 0; i < mapPoints->GetNumberOfPoints(); i++)
	//	{
	//		double p[3];
	//		double q[3];
	//		top->GetPoint(i, p);
	//		mapPoints->GetPoint(i, q);
	//		double c[3];
	//		vtkMath::Subtract(p, q, c);
	//		vtkMath::MultiplyScalar(c, total);
	//		double t[3];
	//		vtkMath::Add(q, c, t);
	//		ps->SetPoint(i, t);
	//	}
	//	vtkPolyData* poly = vtkPolyData::New();
	//	poly->SetPolys(top->GetPolys());
	//	poly->SetPoints(ps);
	//	reference.push_back(poly);
	//	total += layerHeight;
	//}

	//int index = 1;
	////计算厚度场
	////用奇数层来算厚度
	//while (index < numOfLayers * 2)
	//{
	//	auto curPoints = reference[index]->GetPoints();
	//	vtkSmartPointer<vtkDoubleArray> thickness = vtkSmartPointer<vtkDoubleArray>::New();
	//	thickness->SetNumberOfComponents(1);
	//	thickness->SetNumberOfTuples(curPoints->GetNumberOfPoints());
	//	thickness->SetName("Thickness");
	//	for (int i = 0; i < curPoints->GetNumberOfPoints(); i++)
	//	{
	//		double p[3], q[3], c[3];
	//		curPoints->GetPoint(i, c);
	//		reference[index - 1]->GetPoint(i, p);
	//		reference[index + 1]->GetPoint(i, q);
	//		double t = sqrt(vtkMath::Distance2BetweenPoints(p, c)) + sqrt(vtkMath::Distance2BetweenPoints(c, q)) / 2;
	//		thickness->SetValue(i, t);
	//	}
	//	reference[index + 1]->GetPointData()->SetScalars(thickness);
	//	layerThicknessFields.push_back(thickness);
	//	index = index + 2;
	//}
	////用偶数层的顶点作为路径点
	//index = 2;
	//while (index <= numOfLayers * 2)
	//{
	//	layers->AddItem(reference[index]);
	//	index = index + 2;
	//}
	layers->InitTraversal();
	return layers;
}

vtkPolyDataCollection* VariableSliceFilter::GetResultLayers()
{
	vtkPolyDataCollection* resultLayers = GetMultiLayers();
	return resultLayers;
}

vtkPolyData* VariableSliceFilter::GetResultLayersData()
{
	vtkAppendPolyData* append = vtkAppendPolyData::New();
	layers->InitTraversal();
	for (int i = 0; i < layers->GetNumberOfItems(); i++)
	{
		append->AddInputData(layers->GetNextItem());
	}
	append->Update();
	return append->GetOutput();
}

void VariableSliceFilter::SetSettings(Settings* input)
{
	numOfLayers = input->get<double>("预计分层数量");
	thicknessRange[0] = input->get<double>("最小可变层厚");
	thicknessRange[1] = input->get<double>("最大可变层厚");
	topTheshold = input->get<double>("上表面提取角度阈值");
	bottomTheshold = input->get<double>("下表面提取角度阈值");
	method = input->get<double>("分层方法");
}

vector<vtkPolyData*> VariableSliceFilter::GetReferenceLayers()
{
	return reference;
}

vector<vtkSmartPointer<vtkDoubleArray>> VariableSliceFilter::GetThicknessFields()
{
	return this->layerThicknessFields;
}

float VariableSliceFilter::Area(double* p1, double* p2, double* p3)
{
	double v1[3];
	double v2[3];
	vtkMath::Subtract(p1, p3, v1);
	vtkMath::Subtract(p2, p3, v2);
	return (v1[0] * v2[1] - v1[1] * v2[0]) / 2.0f;
}

void VariableSliceFilter::ExcuteByTextureMapping()
{
	cout << "制作uv映射网格" << endl;
	//制作uv映射网格
	vtkSmartPointer<vtkPolyData> mapMesh = vtkSmartPointer<vtkPolyData>::New();
	mapMesh->DeepCopy(bottom);
	vtkSmartPointer<vtkDataArray> bottomUVs = bottom->GetPointData()->GetTCoords();
	vtkSmartPointer<vtkPoints> mapMeshPoints = vtkSmartPointer<vtkPoints>::New();
	mapMeshPoints->SetNumberOfPoints(mapMesh->GetNumberOfPoints());
	for (int i = 0; i < mapMesh->GetNumberOfPoints(); i++)
	{
		double t[2];
		bottomUVs->GetTuple(i, t);
		double p[3];
		p[0] = t[0];
		p[1] = t[1];
		p[2] = 0;
		mapMeshPoints->SetPoint(i, p);
	}
	mapMesh->SetPoints(mapMeshPoints);
	mapMesh->Modified();
	mapMeshPolyData = mapMesh;

	cout << "为映射网格创建定位器" << endl;
	//为映射网格创建定位器
	vtkSmartPointer<vtkCellLocator> locator = vtkSmartPointer<vtkCellLocator>::New();
	locator->SetDataSet(mapMesh);
	locator->BuildLocator();
	locator->Update();

	cout << "访问T面的uv坐标，找出在mapMesh上对应的CellId" << endl;
	//访问T面的uv坐标，找出在mapMesh上对应的CellId
	vtkSmartPointer<vtkDataArray> topUVs = top->GetPointData()->GetTCoords();
	vtkSmartPointer<vtkPoints> uvPoints = vtkSmartPointer<vtkPoints>::New();
	uvPoints->SetNumberOfPoints(top->GetNumberOfPoints());
	for (int i = 0; i < topUVs->GetNumberOfTuples(); i++)
	{
		//UV坐标
		double t[2];
		topUVs->GetTuple(i, t);
		//UV坐标包装为空间点
		double p[3];
		p[0] = t[0];
		p[1] = t[1];
		p[2] = 0;
		uvPoints->SetPoint(i, p);
	}
	this->mapPoints = ProjectSurface(bottom, mapMesh, uvPoints);

	//--------------生成层片-------------------
	ComputeSlice();
	
}

void VariableSliceFilter::ExcuteByMeshParameterization()
{
	//---------------底面处理-------------------
	Mesh bm;
	u->vtkPolyDataToSurfaceMesh(bottom, bm);
	//计算底面的参数化边界
	auto bvds = ComputeCorner(bottom);
	//计算参数化的源边界
	halfedge_descriptor bbhd = CGAL::halfedge(vertex_descriptor(bvds[0]), bm);
	//UV值缓存
	UV_map buv_map = bm.add_property_map<vertex_descriptor, Point_2>("h:uv").first;
	//执行底面参数化
	SMP::parameterize(bm, Parameterizer(Border_parameterizer(vertex_descriptor(bvds[0]),
		vertex_descriptor(bvds[1]),
		vertex_descriptor(bvds[2]),
		vertex_descriptor(bvds[3]))), bbhd, buv_map);
	//创建参数化网格
	vtkSmartPointer<vtkPolyData> bottomTexture = CreateTexture(bottom, bm, buv_map);
	mapMeshPolyData = bottomTexture;
	

	//---------------顶面处理-------------------
	Mesh tm;
	u->vtkPolyDataToSurfaceMesh(top, tm);

	auto tvds = ComputeCorner(top);
	halfedge_descriptor tbhd = CGAL::halfedge(vertex_descriptor(tvds[0]), tm);
	UV_map tuv_map = tm.add_property_map<vertex_descriptor, Point_2>("h:uv").first;
	SMP::parameterize(tm, Parameterizer(Border_parameterizer(vertex_descriptor(tvds[0]),
		vertex_descriptor(tvds[1]),
		vertex_descriptor(tvds[2]),
		vertex_descriptor(tvds[3]))), tbhd, tuv_map);
	vtkSmartPointer<vtkPolyData> topTexture = CreateTexture(top, tm, tuv_map);
	
	//--------------顶点映射-------------------
	this->mapPoints = ProjectSurface(bottom, bottomTexture, topTexture);

	//--------------生成层片-------------------
	ComputeSlice();
}

vtkSmartPointer<vtkPolyData> VariableSliceFilter::CreateTexture(vtkPolyData* face, Mesh m, UV_map uv_map)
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

vector<vtkIdType> VariableSliceFilter::ComputeCorner(vtkPolyData* polyData)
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

vtkSmartPointer<vtkPoints> VariableSliceFilter::ProjectSurface(vtkPolyData* bottomSurface, vtkPolyData* bottomTexture, vtkPolyData* topTexture)
{
	vtkSmartPointer<vtkPoints> uvPoints = topTexture->GetPoints();
	return ProjectSurface(bottomSurface, bottomTexture, uvPoints);
}

vtkSmartPointer<vtkPoints> VariableSliceFilter::ProjectSurface(vtkPolyData* bottomSurface, vtkPolyData* bottomTexture, vtkPoints* topUVs)
{
	vtkSmartPointer<vtkPoints> newPoints = vtkSmartPointer<vtkPoints>::New();
	newPoints->SetNumberOfPoints(topUVs->GetNumberOfPoints());
	vtkSmartPointer<vtkCellLocator> locator = vtkSmartPointer<vtkCellLocator>::New();
	locator->SetDataSet(bottomTexture);
	locator->BuildLocator();
	locator->Update();

	//对每个UV点寻找映射空间点存入newPoints中
	for (int i = 0; i < topUVs->GetNumberOfPoints(); i++)
	{
		double p[3];
		topUVs->GetPoint(i, p);
		vtkIdType cellId = locator->FindCell(p);
		bool flag = false;

		if (cellId == -1)
		{
			double c[3];
			int subId;
			double dist2;
			locator->FindClosestPoint(p, c, cellId, subId, dist2);
			if (cellId == -1)		//如果还是找不到对应的cell则，则用顶点定位器再找一次
			{
				vtkSmartPointer<vtkKdTreePointLocator> kdlocator = vtkSmartPointer<vtkKdTreePointLocator>::New();
				kdlocator->SetDataSet(bottomTexture);
				kdlocator->BuildLocator();
				kdlocator->Update();
				vtkSmartPointer<vtkIdList> result = vtkSmartPointer<vtkIdList>::New();
				vtkIdType closestPid = kdlocator->FindClosestPoint(p);
				bottomTexture->GetPointCells(closestPid, result);
				cellId = result->GetId(0);
			}
			//替换顶点
			p[0] = c[0];
			p[1] = c[1];
			p[2] = c[2];
			flag = true;
		}
		vtkSmartPointer<vtkIdList> pointIds = bottomTexture->GetCell(cellId)->GetPointIds();
		//提取三个UV点，计算质心
		double u1[3];
		double u2[3];
		double u3[3];
		bottomTexture->GetPoint(pointIds->GetId(0), u1);
		bottomTexture->GetPoint(pointIds->GetId(1), u2);
		bottomTexture->GetPoint(pointIds->GetId(2), u3);
		float a = Area(u1, u2, u3);
		float a1 = Area(u2, u3, p) / a;
		float a2 = Area(u3, u1, p) / a;
		float a3 = Area(u1, u2, p) / a;
		//取出空间顶点进行插值
		double p1[3];
		double p2[3];
		double p3[3];
		bottomSurface->GetPoint(pointIds->GetId(0), p1);
		bottomSurface->GetPoint(pointIds->GetId(1), p2);
		bottomSurface->GetPoint(pointIds->GetId(2), p3);
		vtkMath::MultiplyScalar(p1, a1);
		vtkMath::MultiplyScalar(p2, a2);
		vtkMath::MultiplyScalar(p3, a3);
		vtkMath::Add(p1, p2, p);
		vtkMath::Add(p, p3, p);
		newPoints->SetPoint(i, p);
		if (flag) missPoints->InsertNextPoint(p);
	}
	return newPoints;
}

void VariableSliceFilter::ComputeSlice()
{
	layers = vtkSmartPointer<vtkPolyDataCollection>::New();
	layers->InitTraversal();

	//利用豪斯多夫距离计算层厚
	vtkSmartPointer<vtkPolyData> bottomMap = vtkSmartPointer<vtkPolyData>::New();
	bottomMap->SetPoints(mapPoints);
	bottomMap->SetPolys(top->GetPolys());

	vtkNew<vtkHausdorffDistancePointSetFilter> hausdorff;
	hausdorff->SetInputData(0, top);
	hausdorff->SetInputData(1, bottomMap);
	hausdorff->SetTargetDistanceMethodToPointToCell();
	hausdorff->Update();

	double distance = static_cast<vtkPointSet*>(hausdorff->GetOutput(0))
		->GetFieldData()
		->GetArray("HausdorffDistance")
		->GetComponent(0, 0);


	//修正numOfLayers,防止超出范围
	double maxDist = VTK_DOUBLE_MIN;
	double sumDist = 0;
	for (int i = 0; i < mapPoints->GetNumberOfPoints(); i++)
	{
		double p[3];
		double q[3];
		top->GetPoint(i, p);
		mapPoints->GetPoint(i, q);
		double dist = sqrt(vtkMath::Distance2BetweenPoints(p, q));
		maxDist = dist > maxDist ? dist : maxDist;
		sumDist += dist;
	}
	sumDist /= mapPoints->GetNumberOfPoints();
	//numOfLayers = ceil(maxDist / thicknessRange[1]);
	//numOfLayers = floor(2 * sumDist / (thicknessRange[0] + thicknessRange[1]));
	//cout << "计算层数:" << numOfLayers << endl;
	numOfLayers = ceil(distance / thicknessRange[1]);
	cout << " 豪斯多夫距离:" << distance << " 计算层数:" << numOfLayers << endl;
	//开始对每条连接线段生成等分点，由底部顶点mapPoints连接上顶部顶点top
	vector<vtkSmartPointer<vtkPolyData>> lines;
	for (int i = 0; i < mapPoints->GetNumberOfPoints(); i++)
	{
		double p[3], q[3];
		mapPoints->GetPoint(i, p);
		top->GetPoint(i, q);
		vtkSmartPointer<vtkLineSource> line = vtkSmartPointer<vtkLineSource>::New();
		line->SetPoint1(p);
		line->SetPoint2(q);
		line->Update();
		ResamplePolyLineFilter* resample = new ResamplePolyLineFilter();
		resample->SetNumberOfSubdivision(numOfLayers);
		resample->Filter(line->GetOutput());
		lines.push_back(resample->GetOutputData());
	}
	cout << "完成重采样" << endl;
	//等分重采样后生成层
	vector<vtkSmartPointer<vtkPoints>> candidates;//存放等分重采样后生成的层
	for (int i = 0; i <= numOfLayers; i++)
	{
		vtkSmartPointer<vtkPoints> pointData = vtkSmartPointer<vtkPoints>::New();
		for (int j = 0; j < lines.size(); j++)
		{
			double p[3];
			lines[j]->GetPoint(i, p);
			pointData->InsertNextPoint(p);
		}
		
		candidates.push_back(pointData);
	}
	cout << "完成重采样层组织" << endl;
	//利用重采样层数据计算厚度值和最终层片顶点
	//结果存入layers
	//存放顶层的坐标点（而非底层或者夹层）
	for (int i = 1; i < candidates.size(); i++)
	{
		vtkSmartPointer<vtkPolyData> layer = vtkSmartPointer<vtkPolyData>::New();
		vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
		vtkSmartPointer<vtkDoubleArray> thickness = vtkSmartPointer<vtkDoubleArray>::New();
		thickness->SetNumberOfComponents(1);
		thickness->SetName("Thickness");
		for (int j = 0; j < top->GetNumberOfPoints(); j++)
		{
			//计算插值点
			double p[3], q[3];
			candidates[i - 1]->GetPoint(j, p);
			candidates[i]->GetPoint(j, q);
			points->InsertNextPoint(q);
			//计算厚度值
			double t = sqrt(vtkMath::Distance2BetweenPoints(p, q));
			t = vtkMath::ClampValue(t, thicknessRange[0], thicknessRange[1]);
			thickness->InsertNextValue(t);
		}
		layer->SetPoints(points);
		layer->GetPointData()->SetScalars(thickness);
		layer->GetPointData()->SetActiveScalars("Thickness");
		layer->SetPolys(top->GetPolys());
		layerThicknessFields.push_back(thickness);
		layers->AddItem(layer);
	}
	cout << "完成坐标点和厚度的计算" << endl;

	layers->InitTraversal();
}

