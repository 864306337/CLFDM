#include "UniformSliceFilter.h"
#include <vtkPolyDataNormals.h>
#include <vtkReverseSense.h>
#include <vtkLinearExtrusionFilter.h>
#include <vtkCleanPolyData.h>
#include <vtkCellLocator.h>
#include <vtkCellData.h>
#include <vtkInformation.h>
#include <vtkSelectionNode.h>
#include <vtkSelection.h>
#include <vtkExtractSelection.h>
#include <vtkAppendPolyData.h>
#include <vtkFeatureEdges.h>
//CGAL
#include <CGAL/Surface_mesh_parameterization/parameterize.h>
#include <CGAL/Polygon_mesh_processing/measure.h>
#include <CGAL/Surface_mesh_parameterization/Square_border_parameterizer_3.h>
#include <CGAL/Surface_mesh_parameterization/Mean_value_coordinates_parameterizer_3.h>
#include <CGAL/Surface_mesh_parameterization/Discrete_conformal_map_parameterizer_3.h>
namespace SMP = CGAL::Surface_mesh_parameterization;
typedef SMP::Square_border_arc_length_parameterizer_3<Mesh> Border_parameterizer;
typedef SMP::Mean_value_coordinates_parameterizer_3<Mesh, Border_parameterizer> Parameterizer;


UniformSliceFilter::UniformSliceFilter()
{
	layers = vtkSmartPointer<vtkPolyDataCollection>::New();
}

void UniformSliceFilter::SetSliceMode(int m)
{
	mode = m;
}

void UniformSliceFilter::SetSliceModeToUpward()
{
	SetSliceMode(0);
}

void UniformSliceFilter::SetSliceModeToDownward()
{
	SetSliceMode(1);
}

void UniformSliceFilter::SetSliceModeToTwoDirection()
{
	SetSliceMode(2);
}

void UniformSliceFilter::SetThickness(double t)
{
	thickness = t;
}

void UniformSliceFilter::SetRemesh(bool flag, double length)
{
	isRemesh = flag;
	remeshTargetLenth = length;
}

void UniformSliceFilter::SetFeatureAngle(double top, double bottom)
{
	topAngle = top;
	bottomAngle = bottom;
}

void UniformSliceFilter::SetInput(vtkPolyData* data)
{
	this->polyData = data;
}

void UniformSliceFilter::Excute()
{
	Utility* u = Utility::GetInstance();

	//执行remesh处理
	if (isRemesh)
	{
		polyData = u->RemeshByVCG(polyData, remeshTargetLenth);
	}

	//提取上下表面
	topSurface = this->ExtractTopSurface(polyData);
	bottomSurface = this->ExtractBottomSurface(polyData);

	//为上表面生成在下表面的映射关系
	mapSurface = this->GenerateMapSurface(topSurface, bottomSurface);

	//根据切片方式执行切片
	std::vector<vtkPolyData*> nudeLayers;

	switch (mode)
	{
	case 0: {nudeLayers = this->ExcuteUpwardSlicer(); break; }
	case 1: {nudeLayers = this->ExcuteDownwardSlicer(); break; }
	case 2: {nudeLayers = this->ExcuteTwoDirectionSlicer(); break; }
	default: {nudeLayers = this->ExcuteUpwardSlicer(); break; }
	}

	//处理切好的各个层片

	vtkSmartPointer<vtkAppendPolyData> append = vtkSmartPointer<vtkAppendPolyData>::New();
	for (auto iter = nudeLayers.begin(); iter != nudeLayers.end(); iter++)
	{
		cout << "number of points:" << (*iter)->GetNumberOfPoints() << endl;
		//填充厚度数据
		vtkSmartPointer<vtkDoubleArray> thicknessField = vtkSmartPointer<vtkDoubleArray>::New();
		thicknessField->SetNumberOfTuples((*iter)->GetNumberOfPoints());
		thicknessField->SetNumberOfComponents(1);
		thicknessField->FillValue(this->thickness);
		thicknessField->SetName("Thickness");
		(*iter)->GetPointData()->SetScalars(thicknessField);

		layers->AddItem(*iter);
		append->AddInputData(*iter);
	}
	append->Update();
	this->outputData = append->GetOutput();
}

void UniformSliceFilter::Filter(vtkPolyData* input)
{
	this->SetInput(input);
	this->Excute();
}

vtkPolyDataCollection* UniformSliceFilter::GetLayers()
{
	layers->InitTraversal();
	return layers;
}

vtkPolyDataCollection* UniformSliceFilter::GetResultLayers()
{
	return this->layers;
}

vtkPolyData* UniformSliceFilter::GetResultLayersData()
{
	return this->outputData;
}

void UniformSliceFilter::SetSettings(Settings* input)
{
	this->SetRemesh(input->get<double>("是否Remesh"), input->get<double>("Remesh目标边长"));
	this->SetFeatureAngle(input->get<double>("上表面提取角度阈值"), input->get<double>("下表面提取角度阈值"));
	this->SetThickness(input->get<double>("曲面层厚"));
	this->SetSliceMode(input->get<double>("分层方向"));
	
}

vector<vtkPolyData*> UniformSliceFilter::ExcuteUpwardSlicer()
{
	vector<vtkPolyData*> result;

	//--------------切片步骤---------------
	vtkSmartPointer<vtkDoubleArray> directions = vtkSmartPointer<vtkDoubleArray>::New();
	directions->SetNumberOfComponents(3);
	directions->SetNumberOfTuples(topSurface->GetNumberOfPoints());
	directions->SetName("direction");
	for (int i = 0; i < topSurface->GetNumberOfPoints(); i++)
	{
		double t[3], b[3];
		topSurface->GetPoint(i, t);
		mapSurface->GetPoint(i, b);
		double direction[3];
		vtkMath::Subtract(t, b, direction);
		vtkMath::Normalize(direction);
		directions->SetTuple(i, direction);
	}

	bool end = false;
	double value = 0;

	while (!end)
	{
		vtkSmartPointer<vtkPoints> ps = vtkSmartPointer<vtkPoints>::New();
		bool isIntersect = false;
		for (int i = 0; i < topSurface->GetNumberOfPoints(); i++)
		{
			double p[3], q[3], direction[3], t[3];
			mapSurface->GetPoint(i, p);
			directions->GetTuple(i, direction);
			vtkMath::MultiplyScalar(direction, value);
			vtkMath::Add(p, direction, q);
			ps->InsertNextPoint(q);
			topSurface->GetPoint(i, t);
			double dir[3];
			vtkMath::Subtract(t, q, dir);
			if (vtkMath::Dot(dir, direction) < 0)
			{
				isIntersect = true;
			}
		}

		if (isIntersect)
		{
			vtkSmartPointer<vtkPolyData> clipSurface = vtkSmartPointer<vtkPolyData>::New();
			clipSurface->SetPoints(ps);
			clipSurface->SetPolys(topSurface->GetPolys());
			//使用原始模型切割层片
			vtkPolyData* bottomface = this->Clip(clipSurface, polyData);
			if (bottomface->GetNumberOfPoints() > 0)
			{
				result.push_back(bottomface);
			}
		}
		else
		{
			vtkPolyData* bottomface = vtkPolyData::New();
			bottomface->SetPoints(ps);
			bottomface->SetPolys(topSurface->GetPolys());
			result.push_back(bottomface);
		}

		//结束判断
		//切片结束判断
		if (isIntersect && end == false)
		{
			end = true;
			for (int i = 0; i < ps->GetNumberOfPoints(); i++)
			{
				double t[3], b[3], p[3];
				mapSurface->GetPoint(i, b);
				topSurface->GetPoint(i, t);
				ps->GetPoint(i, p);
				double d1[3], d2[3];
				vtkMath::Subtract(t, b, d1);
				vtkMath::Subtract(t, p, d2);
				//若存在同向的则继续循环
				if (vtkMath::Dot(d1, d2) > 0)
				{
					end = false;
					break;
				}
			}
		}
		value += thickness;
	}

	//存放结果
	return result;
}

vector<vtkPolyData*> UniformSliceFilter::ExcuteDownwardSlicer()
{
	vector<vtkPolyData*> result;

	//--------------切片步骤---------------
	vtkSmartPointer<vtkDoubleArray> directions = vtkSmartPointer<vtkDoubleArray>::New();
	directions->SetNumberOfComponents(3);
	directions->SetNumberOfTuples(topSurface->GetNumberOfPoints());
	directions->SetName("direction");
	for (int i = 0; i < topSurface->GetNumberOfPoints(); i++)
	{
		double t[3], b[3];
		topSurface->GetPoint(i, t);
		mapSurface->GetPoint(i, b);
		double direction[3];
		vtkMath::Subtract(b, t, direction);
		vtkMath::Normalize(direction);
		directions->SetTuple(i, direction);
	}

	bool end = false;
	double value = 0;

	while (!end)
	{
		vtkSmartPointer<vtkPoints> ps = vtkSmartPointer<vtkPoints>::New();
		bool isIntersect = false;
		for (int i = 0; i < topSurface->GetNumberOfPoints(); i++)
		{
			double p[3], q[3], direction[3], b[3];
			topSurface->GetPoint(i, p);
			directions->GetTuple(i, direction);
			vtkMath::MultiplyScalar(direction, value);
			vtkMath::Add(p, direction, q);
			ps->InsertNextPoint(q);
			mapSurface->GetPoint(i, b);
			double dir[3];
			vtkMath::Subtract(b, q, dir);
			if (vtkMath::Dot(dir, direction) < 0)
			{
				isIntersect = true;
			}
		}

		if (isIntersect)
		{
			vtkSmartPointer<vtkPolyData> clipSurface = vtkSmartPointer<vtkPolyData>::New();
			clipSurface->SetPoints(ps);
			clipSurface->SetPolys(topSurface->GetPolys());
			//使用原始模型切割层片
			vtkPolyData* topface = this->Clip(clipSurface, polyData);
			if (topface->GetNumberOfPoints() > 0)
			{
				result.push_back(topface);
			}
			else
			{
				end = true;
			}
		}
		else
		{
			vtkPolyData* topface = vtkPolyData::New();
			topface->SetPoints(ps);
			topface->SetPolys(topSurface->GetPolys());
			result.push_back(topface);
		}

		//结束判断
		if (isIntersect && end == false)
		{
			end = true;
			for (int i = 0; i < ps->GetNumberOfPoints(); i++)
			{
				double t[3], b[3], p[3];
				mapSurface->GetPoint(i, b);
				topSurface->GetPoint(i, t);
				ps->GetPoint(i, p);
				double d1[3], d2[3];
				vtkMath::Subtract(t, b, d1);
				vtkMath::Subtract(p, b, d2);
				//若存在同向的则继续循环
				if (vtkMath::Dot(d1, d2) > 0)
				{
					end = false;
					break;
				}
			}
		}
		value += thickness;
	}

	//存放结果
	std::reverse(result.begin(), result.end());
	return result;
}

vector<vtkPolyData*> UniformSliceFilter::ExcuteTwoDirectionSlicer()
{
	vector<vtkPolyData*> result;

	//--------------切片步骤---------------
	//使用topSurface和mapBottompPoints数据进行切片处理，不需要使用bottomSurface
	bool end = false;
	double value = 0;
	std::vector<vtkPolyData*> topLayers;
	std::vector<vtkPolyData*> bottomLayers;
	vtkSmartPointer<vtkPolyData> baseSurface;
	while (!end)
	{
		vtkSmartPointer<vtkPoints> tps = vtkSmartPointer<vtkPoints>::New();
		vtkSmartPointer<vtkPoints> bps = vtkSmartPointer<vtkPoints>::New();
		//相交标记位
		bool isIntersect = false;
		for (int i = 0; i < topSurface->GetNumberOfPoints(); i++)
		{
			double t[3], b[3];
			topSurface->GetPoint(i, t);
			mapSurface->GetPoint(i, b);

			double up[3], down[3];
			vtkMath::Subtract(t, b, up);
			vtkMath::Normalize(up);
			vtkMath::Subtract(b, t, down);
			vtkMath::Normalize(down);

			double tp[3], bp[3];
			double v = value;
			vtkMath::MultiplyScalar(down, value);
			vtkMath::Add(t, down, tp);
			v += thickness;
			vtkMath::MultiplyScalar(up, v);
			vtkMath::Add(b, up, bp);
			tps->InsertNextPoint(tp);
			bps->InsertNextPoint(bp);
			//判断与up是否同向
			double dir[3];
			vtkMath::Subtract(tp, bp, dir);
			if (vtkMath::Dot(dir, up) < 0)
			{
				isIntersect = true;
			}
		}

		if (isIntersect)
		{
			if (baseSurface == nullptr)
			{
				baseSurface = vtkSmartPointer<vtkPolyData>::New();
				baseSurface->SetPoints(tps);
				baseSurface->SetPolys(topSurface->GetPolys());
				vtkPolyData* topface = vtkPolyData::New();
				topface->DeepCopy(baseSurface);
				topLayers.push_back(topface);
			}

			//用基准表面切割底面
			vtkSmartPointer<vtkPolyData> clipSurface = vtkSmartPointer<vtkPolyData>::New();
			clipSurface->SetPoints(bps);
			clipSurface->SetPolys(topSurface->GetPolys());

			vtkPolyData* bottomface = this->Clip(clipSurface, baseSurface);
			if (bottomface->GetNumberOfPoints() > 0)
			{
				bottomLayers.push_back(bottomface);
			}
			else
			{
				end = true;
			}
			
		}
		else
		{
			vtkPolyData* topface = vtkPolyData::New();
			topface->SetPoints(tps);
			topface->SetPolys(topSurface->GetPolys());
			topLayers.push_back(topface);
			vtkPolyData* bottomface = vtkPolyData::New();
			bottomface->SetPoints(bps);
			bottomface->SetPolys(topSurface->GetPolys());
			bottomLayers.push_back(bottomface);
		}

		//切片结束判断
		if (isIntersect)
		{
			end = true;
			for (int i = 0; i < bps->GetNumberOfPoints(); i++)
			{
				double t[3], b[3], p[3];
				mapSurface->GetPoint(i, b);
				baseSurface->GetPoint(i, t);
				bps->GetPoint(i, p);
				double d1[3], d2[3];
				vtkMath::Subtract(b, t, d1);
				vtkMath::Subtract(p, t, d2);
				//若存在同向的则继续循环
				if (vtkMath::Dot(d1, d2) > 0)
				{
					end = false;
					break;
				}
			}
		}

		value += thickness;
	}

	//存放结果
	std::reverse(topLayers.begin(), topLayers.end());
	result.insert(result.end(), bottomLayers.begin(), bottomLayers.end());
	result.insert(result.end(), topLayers.begin(), topLayers.end());

	return result;
}

vtkPolyData* UniformSliceFilter::ExtractTopSurface(vtkPolyData* data)
{
	vtkSmartPointer<vtkCleanPolyData> clean = vtkSmartPointer<vtkCleanPolyData>::New();
	clean->SetInputData(data);
	clean->Update();
	vtkPolyData* poly = clean->GetOutput();
	//计算种子cell
	double temp = 0;
	for (int i = 0; i < poly->GetNumberOfPoints(); i++)
	{
		double p[3];
		poly->GetPoint(i, p);
		if (p[2] > temp)
		{
			topSeedId = i;
			temp = p[2];
		}
	}

	if (topSeedId == -1)
	{
		cout << "error: can not find top seed" << endl;
		return 0;
	}

	double origin[3];
	polyData->GetPoint(topSeedId, origin);

	double* bounds = polyData->GetBounds();

	origin[2] = bounds[5];
	double target[3] = { origin[0], origin[1], bounds[4] };
	vtkSmartPointer<vtkCellLocator> locator = vtkSmartPointer<vtkCellLocator>::New();
	locator->SetDataSet(polyData);
	locator->BuildLocator();

	double tol = 0.001;
	double t;
	double x[3], pcoords[3];
	int subId;
	locator->IntersectWithLine(origin, target, tol, t, x, pcoords, subId, topSeedId);

	//提取面
	poly->BuildLinks();
	vtkNew<vtkPolyDataNormals> normalFilter;
	normalFilter->SetInputData(poly);
	normalFilter->SetComputePointNormals(false);
	normalFilter->SetComputeCellNormals(true);
	normalFilter->Update();
	auto normals = normalFilter->GetOutput()->GetCellData()->GetNormals();

	std::set<vtkIdType> selected;
	std::queue<vtkIdType> search;
	search.push(topSeedId);

	while (!search.empty())
	{
		//取出元素
		auto s = search.front();
		search.pop();
		if (selected.count(s))
		{
			continue;
		}
		selected.insert(s);
		//寻找邻居
		vtkNew<vtkIdList> pids;
		poly->GetCellPoints(s, pids);
		std::set<vtkIdType> neibour;
		for (int i = 0; i < 3; i++)
		{
			vtkNew<vtkIdList> cids;
			poly->GetPointCells(pids->GetId(i), cids);
			for (int j = 0; j < cids->GetNumberOfIds(); j++)
			{
				neibour.insert(cids->GetId(j));
			}
		}

		for (auto i = neibour.begin(); i != neibour.end(); i++)
		{
			auto c = *i;
			//将符合条件的邻居存入
			double n1[3], n2[3];
			normals->GetTuple(s, n1);
			normals->GetTuple(c, n2);
			double angle = vtkMath::DegreesFromRadians(vtkMath::AngleBetweenVectors(n1, n2));
			if (angle <= topAngle)
			{
				search.push(c);
			}
		}
	}

	//将选中的面片给提取出来
	vtkNew<vtkIdTypeArray> selectCells;
	selectCells->SetNumberOfComponents(1);
	for (auto iter = selected.begin(); iter != selected.end(); iter++)
	{
		selectCells->InsertNextValue(*iter);
	}

	vtkSmartPointer<vtkSelectionNode> node = vtkSmartPointer<vtkSelectionNode>::New();
	node->SetFieldType(vtkSelectionNode::CELL);
	node->SetContentType(vtkSelectionNode::INDICES);
	node->SetSelectionList(selectCells);

	vtkSmartPointer<vtkSelection> selection = vtkSmartPointer<vtkSelection>::New();
	selection->AddNode(node);

	vtkSmartPointer<vtkExtractSelection> extract = vtkSmartPointer<vtkExtractSelection>::New();
	extract->SetInputData(0, poly);
	extract->SetInputData(1, selection);
	extract->Update();

	vtkSmartPointer<vtkDataSetSurfaceFilter> surface = vtkSmartPointer<vtkDataSetSurfaceFilter>::New();
	surface->SetInputConnection(extract->GetOutputPort());
	surface->Update();

	vtkPolyData* result = vtkPolyData::New();
	result->DeepCopy(surface->GetOutput());

	return result;
}

vtkPolyData* UniformSliceFilter::ExtractBottomSurface(vtkPolyData* data)
{
	vtkSmartPointer<vtkCleanPolyData> clean = vtkSmartPointer<vtkCleanPolyData>::New();
	clean->SetInputData(data);
	clean->Update();
	vtkPolyData* poly = clean->GetOutput();
	//计算种子cell
	double origin[3];
	poly->GetPoint(topSeedId, origin);
	origin[2] -= thickness;
	double target[3] = { origin[0], origin[1], origin[2] - 100 };
	vtkSmartPointer<vtkCellLocator> locator = vtkSmartPointer<vtkCellLocator>::New();
	locator->SetDataSet(poly);
	locator->BuildLocator();

	double tol = 0.001;
	double t;
	double x[3], pcoords[3];
	int subId;
	locator->IntersectWithLine(origin, target, tol, t, x, pcoords, subId, bottomSeedId);
	//提取面
	poly->BuildLinks();
	vtkNew<vtkPolyDataNormals> normalFilter;
	normalFilter->SetInputData(poly);
	normalFilter->SetComputePointNormals(true);
	normalFilter->SetComputeCellNormals(true);
	normalFilter->Update();
	auto normals = normalFilter->GetOutput()->GetCellData()->GetNormals();

	std::set<vtkIdType> selected;
	std::queue<vtkIdType> search;
	search.push(bottomSeedId);

	while (!search.empty())
	{
		//取出元素
		auto s = search.front();
		search.pop();
		if (selected.count(s))
		{
			continue;
		}
		selected.insert(s);
		//寻找邻居
		vtkNew<vtkIdList> pids;
		poly->GetCellPoints(s, pids);
		std::set<vtkIdType> neibour;
		for (int i = 0; i < 3; i++)
		{
			vtkNew<vtkIdList> cids;
			poly->GetPointCells(pids->GetId(i), cids);
			for (int j = 0; j < cids->GetNumberOfIds(); j++)
			{
				neibour.insert(cids->GetId(j));
			}
		}

		for (auto i = neibour.begin(); i != neibour.end(); i++)
		{
			auto c = *i;
			//将符合条件的邻居存入
			double n1[3], n2[3];
			normals->GetTuple(s, n1);
			normals->GetTuple(c, n2);
			double angle = vtkMath::DegreesFromRadians(vtkMath::AngleBetweenVectors(n1, n2));
			if (angle <= bottomAngle)
			{
				search.push(c);
			}
		}
	}

	//将选中的面片给提取出来
	vtkNew<vtkIdTypeArray> selectCells;
	selectCells->SetNumberOfComponents(1);
	for (auto iter = selected.begin(); iter != selected.end(); iter++)
	{
		selectCells->InsertNextValue(*iter);
	}

	vtkSmartPointer<vtkSelectionNode> node = vtkSmartPointer<vtkSelectionNode>::New();
	node->SetFieldType(vtkSelectionNode::CELL);
	node->SetContentType(vtkSelectionNode::INDICES);
	node->SetSelectionList(selectCells);

	vtkSmartPointer<vtkSelection> selection = vtkSmartPointer<vtkSelection>::New();
	selection->AddNode(node);

	vtkSmartPointer<vtkExtractSelection> extract = vtkSmartPointer<vtkExtractSelection>::New();
	extract->SetInputData(0, poly);
	extract->SetInputData(1, selection);
	extract->Update();

	vtkSmartPointer<vtkDataSetSurfaceFilter> surface = vtkSmartPointer<vtkDataSetSurfaceFilter>::New();
	surface->SetInputConnection(extract->GetOutputPort());
	surface->Update();

	vtkPolyData* result = vtkPolyData::New();
	result->DeepCopy(surface->GetOutput());

	return result;
}

vtkPolyData* UniformSliceFilter::GenerateMapSurface(vtkPolyData* sourceSurface, vtkPolyData* targetSurface)
{
	Utility* u = Utility::GetInstance();
	//---------------目标面处理-------------------
	vtkSmartPointer<vtkReverseSense> reverse = vtkSmartPointer<vtkReverseSense>::New();
	reverse->SetInputData(targetSurface);
	reverse->ReverseNormalsOn();
	reverse->ReverseCellsOn();
	reverse->Update();
	targetSurface = reverse->GetOutput();

	Mesh bm;
	u->vtkPolyDataToSurfaceMesh(targetSurface, bm);
	//计算底面的参数化边界
	auto bvds = ComputeCorner(targetSurface);
	//计算参数化的源边界
	halfedge_descriptor bbhd = CGAL::halfedge(vertex_descriptor(bvds[0]), bm);
	//UV值缓存
	UV_map buv_map = bm.add_property_map<vertex_descriptor, Point_2>("h:uv").first;
	//执行底面参数化
	SMP::parameterize(bm, Parameterizer(Border_parameterizer(vertex_descriptor(bvds[0]),
		vertex_descriptor(bvds[1]),
		vertex_descriptor(bvds[2]),
		vertex_descriptor(bvds[3]))), bbhd, buv_map);
	vtkSmartPointer<vtkPolyData> targetTexture = CreateTexture(targetSurface, bm, buv_map);

	//---------------源面处理-------------------
	Mesh tm;
	u->vtkPolyDataToSurfaceMesh(sourceSurface, tm);

	auto tvds = ComputeCorner(sourceSurface);
	halfedge_descriptor tbhd = CGAL::halfedge(vertex_descriptor(tvds[0]), tm);
	UV_map tuv_map = tm.add_property_map<vertex_descriptor, Point_2>("h:uv").first;
	SMP::parameterize(tm, Parameterizer(Border_parameterizer(vertex_descriptor(tvds[0]),
		vertex_descriptor(tvds[1]),
		vertex_descriptor(tvds[2]),
		vertex_descriptor(tvds[3]))), tbhd, tuv_map);
	vtkSmartPointer<vtkPolyData> sourceTexture = CreateTexture(sourceSurface, tm, tuv_map);

	//---------------顶点映射---------------
	//目的获得mapBottomPoints，即顶面顶点在底面上的投影
	vtkSmartPointer<vtkPoints> uvPoints = sourceTexture->GetPoints();
	vtkSmartPointer<vtkPoints> mapPoints = vtkSmartPointer<vtkPoints>::New();
	mapPoints->SetNumberOfPoints(sourceTexture->GetNumberOfPoints());
	vtkSmartPointer<vtkCellLocator> locator = vtkSmartPointer<vtkCellLocator>::New();
	locator->SetDataSet(targetTexture);
	locator->BuildLocator();
	locator->Update();

	for (int i = 0; i < sourceTexture->GetNumberOfPoints(); i++)
	{
		double p[3];
		sourceTexture->GetPoint(i, p);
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
				kdlocator->SetDataSet(targetTexture);
				kdlocator->BuildLocator();
				kdlocator->Update();
				vtkSmartPointer<vtkIdList> result = vtkSmartPointer<vtkIdList>::New();
				vtkIdType closestPid = kdlocator->FindClosestPoint(p);
				targetTexture->GetPointCells(closestPid, result);
				cellId = result->GetId(0);
			}
			//替换顶点
			p[0] = c[0];
			p[1] = c[1];
			p[2] = c[2];
			flag = true;
		}
		vtkSmartPointer<vtkIdList> pointIds = targetTexture->GetCell(cellId)->GetPointIds();
		//提取三个UV点，计算质心
		double u1[3];
		double u2[3];
		double u3[3];
		targetTexture->GetPoint(pointIds->GetId(0), u1);
		targetTexture->GetPoint(pointIds->GetId(1), u2);
		targetTexture->GetPoint(pointIds->GetId(2), u3);
		float a = Area(u1, u2, u3);
		float a1 = Area(u2, u3, p) / a;
		float a2 = Area(u3, u1, p) / a;
		float a3 = Area(u1, u2, p) / a;
		//取出空间顶点进行插值
		double p1[3];
		double p2[3];
		double p3[3];
		targetSurface->GetPoint(pointIds->GetId(0), p1);
		targetSurface->GetPoint(pointIds->GetId(1), p2);
		targetSurface->GetPoint(pointIds->GetId(2), p3);
		vtkMath::MultiplyScalar(p1, a1);
		vtkMath::MultiplyScalar(p2, a2);
		vtkMath::MultiplyScalar(p3, a3);
		vtkMath::Add(p1, p2, p);
		vtkMath::Add(p, p3, p);
		mapPoints->SetPoint(i, p);
	}

	//形成表面数据
	vtkPolyData* mapData = vtkPolyData::New();
	mapData->SetPoints(mapPoints);
	mapData->SetPolys(sourceSurface->GetPolys());

	return mapData;
}

vtkPolyData* UniformSliceFilter::Clip(vtkPolyData* origin, vtkPolyData* clipper)
{
	Utility* u = Utility::GetInstance();
	Mesh mesh, function;
	u->vtkPolyDataToSurfaceMesh(origin, mesh);
	u->vtkPolyDataToSurfaceMesh(clipper, function);

	PMP::clip(mesh, function);

	auto result = u->SurfaceMeshToPolyData(mesh);

	return result;
}

vtkPolyData* UniformSliceFilter::Split(vtkPolyData* origin, vtkPolyData* splitter)
{
	Utility* u = Utility::GetInstance();
	Mesh mesh, function;
	u->vtkPolyDataToSurfaceMesh(origin, mesh);
	u->vtkPolyDataToSurfaceMesh(splitter, function);

	PMP::split(mesh, function);

	auto result = u->SurfaceMeshToPolyData(mesh);

	return result;
}

vtkPolyData* UniformSliceFilter::Difference(vtkPolyData* origin, vtkPolyData* minus)
{
	vtkSmartPointer<vtkImplicitPolyDataDistance> implicit = vtkSmartPointer<vtkImplicitPolyDataDistance>::New();
	implicit->SetInput(minus);

	vtkSmartPointer<vtkClipPolyData> clip = vtkSmartPointer<vtkClipPolyData>::New();
	clip->SetInputData(0, origin);
	clip->SetClipFunction(implicit);
	clip->GenerateClippedOutputOn();
	clip->Update();

	vtkPolyData* result = vtkPolyData::New();
	result->DeepCopy(clip->GetClippedOutput());

	return result;
}

std::vector<vtkIdType> UniformSliceFilter::ComputeCorner(vtkPolyData* polyData)
{
	vtkSmartPointer<vtkIdFilter> idFilter = vtkSmartPointer<vtkIdFilter>::New();
	idFilter->SetInputData(polyData);
	idFilter->PointIdsOn();
	idFilter->SetPointIdsArrayName("PointIds");
	idFilter->Update();

	vtkSmartPointer<vtkFeatureEdges> boundary = vtkSmartPointer<vtkFeatureEdges>::New();
	boundary->SetInputData(idFilter->GetOutput());
	boundary->SetBoundaryEdges(1);
	boundary->Update();

	vtkSmartPointer<vtkCleanPolyData> clean = vtkSmartPointer<vtkCleanPolyData>::New();
	clean->SetInputData(boundary->GetOutput());
	clean->Update();

	double* bounds = clean->GetOutput()->GetBounds();
	double* center = clean->GetOutput()->GetCenter();

	vtkSmartPointer<vtkKdTreePointLocator> locator = vtkSmartPointer<vtkKdTreePointLocator>::New();
	locator->SetDataSet(clean->GetOutput());
	locator->BuildLocator();
	locator->Update();

	double left_down[3] = { bounds[0], bounds[2], bounds[4] };
	double left_top[3] = { bounds[0], bounds[3], bounds[4] };
	double right_top[3] = { bounds[1], bounds[3],bounds[4] };
	double right_down[3] = { bounds[1], bounds[2], bounds[4] };

	double up[3] = { center[0], bounds[3], center[2] };
	double down[3] = { center[0], bounds[2], center[2] };
	double left[3] = { bounds[0], center[1], center[2] };
	double right[3] = { bounds[1], center[1] , center[2] };

	vtkIdType left_down_id = locator->FindClosestPoint(left_down);
	vtkIdType left_top_id = locator->FindClosestPoint(left_top);
	vtkIdType right_top_id = locator->FindClosestPoint(right_top);
	vtkIdType right_down_id = locator->FindClosestPoint(right_down);

	vtkIdType up_id = locator->FindClosestPoint(up);
	vtkIdType down_id = locator->FindClosestPoint(down);
	vtkIdType left_id = locator->FindClosestPoint(left);
	vtkIdType right_id = locator->FindClosestPoint(right);

	vector<vtkIdType> vds;
	auto ids = clean->GetOutput()->GetPointData()->GetArray("PointIds");
	vds.push_back(ids->GetTuple1(up_id));
	vds.push_back(ids->GetTuple1(down_id));
	vds.push_back(ids->GetTuple1(left_id));
	vds.push_back(ids->GetTuple1(right_id));
	return vds;
}

vtkSmartPointer<vtkPolyData> UniformSliceFilter::CreateTexture(vtkPolyData* face, Mesh m, UV_map uv_map)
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

float UniformSliceFilter::Area(double* p1, double* p2, double* p3)
{
	double v1[3];
	double v2[3];
	vtkMath::Subtract(p1, p3, v1);
	vtkMath::Subtract(p2, p3, v2);
	return (v1[0] * v2[1] - v1[1] * v2[0]) / 2.0f;
}
