#include "OffsetFilter.h"


OffsetFilter::OffsetFilter()
{

}


//--------------------------------------------------偏置上表面（实现自交修复+翘面修复）---------------------------------------------

void OffsetFilter::Filter(vtkPolyData* input)
{
	polyData = input;
	Utility* u = Utility::GetInstance();
	//--------------------------根据顶点法向量偏置---------------------------
	vtkNew<vtkQuadricDecimation> decimation;
	decimation->SetInputData(polyData);
	decimation->SetTargetReduction(0.25);
	decimation->Update();
	this->polyData = decimation->GetOutput();

	vtkPolyDataNormals* normalFilter = vtkPolyDataNormals::New();
	normalFilter->SetInputData(polyData);
	normalFilter->SetComputePointNormals(1);
	normalFilter->SetComputeCellNormals(1);
	normalFilter->SetSplitting(0);
	//normalFilter->SetConsistency(1);
	normalFilter->SetAutoOrientNormals(1);
	normalFilter->Update();

	if (normalFilter->GetOutput()->GetPointData()->GetNormals()->GetTuple(0)[2] < 0)
	{
		auto normals = normalFilter->GetOutput()->GetPointData()->GetNormals();
		for (int i = 0; i < normals->GetNumberOfTuples(); i++)
		{
			double n[3];
			normals->GetTuple(i, n);
			vtkMath::MultiplyScalar(n, -1);
			normals->SetTuple(i, n);
		}
		
		normalFilter->GetOutput()->GetPointData()->SetNormals(normals);
		normalFilter->GetOutput()->GetPointData()->Modified();
	}

	vtkDataArray* pNormals = normalFilter->GetOutput()->GetPointData()->GetNormals();
	int nNormals = pNormals->GetNumberOfTuples();
	vtkPolyData* normalData = normalFilter->GetOutput();

	vtkPoints* temp = vtkPoints::New();
	temp->DeepCopy(normalData->GetPoints());

	vtkMath* math;
	//PS：也可以使用vtkWarpVector来实现最基础的法向量偏置功能
	for (int i = 0; i < nNormals; i++)
	{
		//提取每个顶点的坐标和法向量
		double* org;
		org = normalData->GetPoint(i);
		double* nor;
		nor = normalData->GetPointData()->GetNormals()->GetTuple(i);
		//根据顶点法向量偏置顶点坐标
		double tar[3];
		//偏置顶点
		math->MultiplyScalar(nor, thickness);
		math->Subtract(org, nor, tar);
		//更新原数据
		temp->SetPoint(i, tar);
	}
	//替换顶点数据作为偏置结果
	normalData->SetPoints(temp);
	//清理孤立点以及退化面等数据
	vtkCleanPolyData* cleanFilter = vtkCleanPolyData::New();
	cleanFilter->SetInputData(normalData);
	cleanFilter->Update();
	//--------------------------修复自交---------------------------
	//获取自交点集
	Mesh mesh;
	u->vtkPolyDataToSurfaceMesh(cleanFilter->GetOutput(), mesh);
	vtkPoints* ps = u->SelfIntersection(mesh);
	//无自交则不用经过一下修复步骤，直接返回
	if (ps->GetNumberOfPoints() == 0)
	{
		this->outputData = cleanFilter->GetOutput();
		return;
	}
	//根据自交点集删除cell
	polyData = cleanFilter->GetOutput();
	polyData->BuildLinks();
	polyData->BuildCellLocator();
	polyData->BuildPointLocator();
	//存储边界,做边界保护
	vtkNew<vtkIdFilter> idFilter;
	idFilter->SetInputData(polyData);
	idFilter->SetPointIdsArrayName("ids");
	idFilter->SetPointIds(true);
	idFilter->SetCellIds(false);
	idFilter->Update();

	vtkNew<vtkFeatureEdges> edges;
	edges->SetInputConnection(idFilter->GetOutputPort());
	edges->SetBoundaryEdges(true);
	edges->SetFeatureEdges(false);
	edges->SetManifoldEdges(false);
	edges->SetNonManifoldEdges(false);
	edges->Update();
	//应该提取出最大连通分区才是真正的边界
	vtkNew<vtkPolyDataConnectivityFilter> connectivity;
	connectivity->SetInputConnection(edges->GetOutputPort());
	connectivity->SetExtractionModeToLargestRegion();
	connectivity->Update();
	//边界点的原生ID都在里面
	vtkDataArray* bids = connectivity->GetOutput()->GetPointData()->GetArray("ids");
	vtkIdList* deleteCids = vtkIdList::New();
	deleteCids->Initialize();
	int i = 0;
	while (i < ps->GetNumberOfPoints())
	{
		double s[3];
		double t[3];
		ps->GetPoint(i++, s);
		ps->GetPoint(i++, t);
		vtkIdType v_source = polyData->FindPoint(s);
		vtkIdType v_target = polyData->FindPoint(t);
		vtkIdList* s_cells = vtkIdList::New();
		vtkIdList* t_cells = vtkIdList::New();
		//取出自交邻接的点集
		polyData->GetPointCells(v_source, s_cells);
		polyData->GetPointCells(v_target, t_cells);
		//TODO:将以下Cell删除的条件整合
		for (vtkIdType j = 0; j < s_cells->GetNumberOfIds(); j++)
		{
			vtkIdType cid1 = s_cells->GetId(j);
			vtkIdList* pids1 = vtkIdList::New();
			polyData->GetCellPoints(cid1, pids1);
			int nps1 = 0;
			for (int p = 0; p < pids1->GetNumberOfIds(); p++)
			{
				if (nps1 >= 2)
				{
					break;
				}
				for (int b = 0; b < bids->GetNumberOfTuples(); b++)
				{
					if (pids1->GetId(p) == bids->GetTuple1(b))
					{
						nps1++;
						break;
					}
				}
			}
			if (nps1 < 2)
			{
				deleteCids->InsertNextId(cid1);
				//polyData->DeleteCell(cid1);
			}

		}
		for (vtkIdType k = 0; k < t_cells->GetNumberOfIds(); k++)
		{
			vtkIdType cid2 = t_cells->GetId(k);
			vtkIdList* pids2 = vtkIdList::New();
			polyData->GetCellPoints(cid2, pids2);
			int nps2 = 0;
			for (int p = 0; p < pids2->GetNumberOfIds(); p++)
			{
				if (nps2 >= 2)
				{
					break;
				}
				for (int b = 0; b < bids->GetNumberOfTuples(); b++)
				{
					if (pids2->GetId(p) == bids->GetTuple1(b))
					{
						nps2++;
						break;
					}
				}
			}
			if (nps2 < 2)
			{
				deleteCids->InsertNextId(cid2);
				//polyData->DeleteCell(cid2);
			}
		}
	}
	for (vtkIdType id = 0; id < deleteCids->GetNumberOfIds(); id++)
	{
		polyData->DeleteCell(deleteCids->GetId(id));
	}
	polyData->RemoveDeletedCells();
	deleteCids->Initialize();
	//----------------------翘三角修复------------------------
	int ncs = 0;  //翘起cell数量
	do {
		ncs = 0;
		polyData->BuildLinks();
		for (int c = 0; c < polyData->GetNumberOfCells(); c++)
		{
			//-------------检查边界cell-----------------
			//for (int j = 0; j < bids->GetNumberOfTuples(); j++)
			//{
			//	vtkIdList* cells = vtkIdList::New();
			//	vtkIdType pid = bids->GetTuple1(j);
			//	polyData->GetPointCells(pid, cells);
			//	//遍历边界顶点的所有邻接cell
			//	for (int c = 0; c < cells->GetNumberOfIds(); c++)
			//	{
			//		vtkIdType cid = cells->GetId(c);
			//		vtkCell* cell = polyData->GetCell(cid);
			//		vtkIdList* pts = cell->GetPointIds();
			//		vtkIdType npts = cell->GetNumberOfPoints();
			//		//记录cell的每条边信息
			//		std::vector<Edge> currentEdges;
			//		for (int k = 0; k < 3; k++)
			//		{
			//			Edge edge;
			//			edge.cellId = cid;
			//			edge.edgePt1 = pts->GetId(k);
			//			edge.edgePt2 = pts->GetId((k + 1) % 3);
			//			currentEdges.push_back(edge);
			//		}
			//		int neis = 0;
			//		//遍历每条边寻找邻居cell
			//		for (int e = 0; e < currentEdges.size(); ++e)
			//		{
			//			Edge edge = currentEdges[e];
			//			vtkNew<vtkIdList> neighborCellIds;
			//			polyData->GetCellEdgeNeighbors(edge.cellId, edge.edgePt1, edge.edgePt2, neighborCellIds);
			//			//无cell邻居则判断累加1，若满足为2则删除该cell
			//			if (neighborCellIds->GetNumberOfIds() == 0)
			//				neis++;
			//		}
			//		if (neis >= 2)
			//		{
			//			deleteCids->InsertNextId(cid);
			//			//polyData->DeleteCell(cid);
			//		}
			//	}
			//}

			//------全部Cell都检查----------
			vtkIdType cid = c;
			vtkCell* cell = polyData->GetCell(cid);
			vtkIdList* pts = cell->GetPointIds();
			vtkIdType npts = cell->GetNumberOfPoints();
			//记录cell的每条边信息
			std::vector<Edge> currentEdges;
			for (int k = 0; k < 3; k++)
			{
				Edge edge;
				edge.cellId = cid;
				edge.edgePt1 = pts->GetId(k);
				edge.edgePt2 = pts->GetId((k + 1) % 3);
				currentEdges.push_back(edge);
			}
			int neis = 0; //无邻接Cell的边数量
			//遍历每条边寻找邻居cell
			for (int e = 0; e < currentEdges.size(); ++e)
			{
				Edge edge = currentEdges[e];
				vtkNew<vtkIdList> neighborCellIds;
				polyData->GetCellEdgeNeighbors(edge.cellId, edge.edgePt1, edge.edgePt2, neighborCellIds);
				//无cell邻居则判断累加1，若满足为2则删除该cell
				if (neighborCellIds->GetNumberOfIds() == 0)
					neis++;
			}
			if (neis >= 2)
			{
				ncs++;
				deleteCids->InsertNextId(cid);
			}
		}
		for (vtkIdType id = 0; id < deleteCids->GetNumberOfIds(); id++)
		{
			polyData->DeleteCell(deleteCids->GetId(id));
		}
		polyData->RemoveDeletedCells();
		deleteCids->Initialize();
	} while (ncs > 0);


	//移除孤立点
	vtkNew<vtkCleanPolyData> clean2;
	clean2->SetInputData(polyData);
	clean2->Update();
	polyData = clean2->GetOutput();
	//自交面移除后的填孔
	Mesh remesh;
	u->vtkPolyDataToSurfaceMesh(polyData, remesh);
	u->FillHole(remesh, 15, 15);
	polyData = u->UnstructuredGridToPolyData(u->SurfaceMeshToUnstructuredGrid(remesh));
	if (this->isRemesh == true)
	{
		polyData = u->RemeshByVCG(polyData);
	}
	this->outputData = polyData;
	return;
}


//--------------------------------------------------偏置上表面（调用Filter）---------------------------------------------

void OffsetFilter::OffsetTopSurface(vtkPolyData* base)
{
	this->Filter(base);
	this->offsetTopData = this->outputData;
}

//--------------------------------------------------偏置下表面（修复自交非流行边翘面）---------------------------------------------

void OffsetFilter::OffsetBottomSurface(vtkPolyData* base)
{
	Utility* u = Utility::GetInstance();

	this->polyData = base;
	//TODO:设计简化阈值——根据最小面片面积来决定，或者面积极值比。
	if (this->t < this->times)
	{
		vtkNew<vtkQuadricDecimation> decimation;
		decimation->SetInputData(polyData);
		decimation->SetTargetReduction(0.25);
		decimation->Update();
		this->polyData = decimation->GetOutput();
	}
#if 0 
	/*1.计算法向量，还是得在用前算一遍
	vtkNew<vtkPolyDataNormals> normalFilter;
	normalFilter->SetInputData(this->polyData);
	normalFilter->SetComputePointNormals(1);
	normalFilter->SetComputeCellNormals(1);
	normalFilter->SetSplitting(0);
	normalFilter->SetConsistency(1);
	normalFilter->SetAutoOrientNormals(1);
	normalFilter->Update();
	2.计算偏移面
	vtkWarpVector *warp = vtkWarpVector::New();
	warp->SetInputConnection(normalFilter->GetOutputPort());
	warp->SetInputArrayToProcess(0, 0, 0, vtkDataObject::FIELD_ASSOCIATION_POINTS_THEN_CELLS,
		vtkDataSetAttributes::NORMALS);
	warp->SetScaleFactor(1.0 * this->thickness);
	warp->Update();

	vtkCleanPolyData* cleanFilter = vtkCleanPolyData::New();
	cleanFilter->SetInputData(warp->GetPolyDataOutput());
	cleanFilter->Update();
	polyData = cleanFilter->GetOutput();*/
#endif

	//1.计算法向量
	vtkPolyDataNormals* normalFilter = vtkPolyDataNormals::New();
	normalFilter->SetInputData(polyData);
	normalFilter->SetComputePointNormals(1);
	normalFilter->SetComputeCellNormals(1);
	normalFilter->SetSplitting(0);
	normalFilter->Update();

	vtkDataArray* pNormals = normalFilter->GetOutput()->GetPointData()->GetNormals();
	int nNormals = pNormals->GetNumberOfTuples();
	vtkPolyData* normalData = normalFilter->GetOutput();

	vtkPoints* temp = vtkPoints::New();
	temp->DeepCopy(normalData->GetPoints());
	//2.计算偏移面
	vtkMath* math;
	for (int i = 0; i < nNormals; i++)
	{
		//提取每个顶点的坐标和法向量
		double* org;
		org = normalData->GetPoint(i);
		double* nor;
		nor = normalData->GetPointData()->GetNormals()->GetTuple(i);
		//根据顶点法向量偏置顶点坐标
		double tar[3];
		//偏置顶点
		math->MultiplyScalar(nor, thickness);
		math->Subtract(org, nor, tar);
		//更新原数据
		temp->SetPoint(i, tar);
	}
	//替换顶点数据作为偏置结果
	normalData->SetPoints(temp);
	//清理孤立点以及退化面等数据
	vtkCleanPolyData* cleanFilter = vtkCleanPolyData::New();
	cleanFilter->SetInputData(normalData);
	cleanFilter->Update();
	polyData = cleanFilter->GetOutput();

	//3.偏移面修补
	//更严格的方案：尽可能删除有问题的面片
	if (this->isStrict)
	{
		//a.修复自交
		polyData = this->FixSelfIntersection(polyData);
		//b.修复翘面
		polyData = this->FixWarpedTriangle(polyData);
		//c.修复非流行边
		polyData = this->FixNonManifold(polyData);

		//TODO:对修补后的偏置面重新区域增长法提取表面，最后把关

		//移除孤立点
		vtkCleanPolyData* clean = vtkCleanPolyData::New();
		clean->SetInputData(polyData);
		clean->Update();
		polyData = clean->GetOutput();
		//自交面移除后的填孔
		Mesh remesh;
		u->vtkPolyDataToSurfaceMesh(polyData, remesh);
		u->FillHole(remesh, 15, 15);
		polyData = u->SurfaceMeshToPolyData(remesh);
	}
	else
	{
		//更保守的方案：尽可能保留面片
		//a.直接修复自交和翘面
		Mesh mesh;
		u->vtkPolyDataToSurfaceMesh(polyData, mesh);
		u->RepairSelfIntersectionAndNomManifold(mesh);
		//b.补孔
		u->FillHole(mesh, 15, 15);
		polyData = u->SurfaceMeshToPolyData(mesh);
		//c.修复翘面
		polyData = this->FixWarpedTriangle(polyData);
	}
	if (this->isRemesh == true)
	{
		polyData = u->RemeshByVCG(polyData);
	}
	this->offsetBottomData = polyData;
	return;
}

void OffsetFilter::SetThickness(double input)
{
	thickness = input;
}

double OffsetFilter::GetThickness()
{
	return thickness;
}

void OffsetFilter::SetDecimationTimes(int times)
{
	this->times < 0 ? 0 : times;
}

void OffsetFilter::SetStrictRepire(bool flag)
{
	this->isStrict = flag;
}

void OffsetFilter::SetRemeshOn(bool flag)
{
	this->isRemesh = flag;
}

void OffsetFilter::OffsetSurfaceUpward(vtkPolyData* base)
{
	Utility* u = Utility::GetInstance();

	this->polyData = u->RemeshByVCG(base, 2.0f);

	//1.计算法向量
	vtkSmartPointer<vtkPolyDataNormals> normalFilter = vtkSmartPointer<vtkPolyDataNormals>::New();
	normalFilter->SetInputData(polyData);
	normalFilter->SetComputePointNormals(1);
	normalFilter->SetComputeCellNormals(1);
	normalFilter->SetAutoOrientNormals(1);
	normalFilter->Update();

	auto pNormals = normalFilter->GetOutput()->GetPointData()->GetNormals();
	int nNormals = pNormals->GetNumberOfTuples();
	auto normalData = normalFilter->GetOutput();

	vtkSmartPointer<vtkPoints> temp = vtkSmartPointer<vtkPoints>::New();
	temp->DeepCopy(normalData->GetPoints());
	//2.计算偏移面
	vtkMath* math;
	for (int i = 0; i < nNormals; i++)
	{
		//提取每个顶点的坐标和法向量
		double org[3];
		normalData->GetPoint(i, org);
		double nor[3];
		normalData->GetPointData()->GetNormals()->GetTuple(i, nor);
		//根据顶点法向量偏置顶点坐标
		double tar[3];
		//偏置顶点
		math->MultiplyScalar(nor, thickness);
		math->Add(org, nor, tar);
		//更新原数据
		temp->SetPoint(i, tar);
	}
	temp->Modified();
	//替换顶点数据作为偏置结果
	normalData->SetPoints(temp);
	//清理孤立点以及退化面等数据
	vtkCleanPolyData* cleanFilter = vtkCleanPolyData::New();
	cleanFilter->SetInputData(normalData);
	cleanFilter->Update();

	upwardData = cleanFilter->GetOutput();
	cout << "增加层片" << endl;
}

void OffsetFilter::SetRemeshNumberOfPoints(int input)
{
	this->nps = input;
}

vtkPolyData* OffsetFilter::GetOffsetTopData()
{
	return this->offsetTopData;
}

vtkPolyData* OffsetFilter::GetOffsetBottomData()
{
	return this->offsetBottomData;
}

vtkPolyData* OffsetFilter::GetUpwardData()
{
	return upwardData;
}

void OffsetFilter::Initialize()
{
	this->t = 0;
	this->thickness = 0.4;
	this->times = 2;
	this->polyData = nullptr;
	this->outputData = nullptr;
	this->offsetBottomData = nullptr;
	this->offsetTopData = nullptr;
	this->isStrict = false;
}

vtkPolyData* OffsetFilter::FixWarpedTriangle(vtkPolyData* input)
{
	vtkIdList* deleteCids = vtkIdList::New();
	deleteCids->Initialize();

	int ncs = 0;  //翘起cell数量
	do {
		ncs = 0;
		input->BuildLinks();
		input->BuildCellLocator();
		input->BuildPointLocator();
		for (int c = 0; c < input->GetNumberOfCells(); c++)
		{
			//------全部Cell都检查----------
			vtkIdType cid = c;
			vtkCell* cell = input->GetCell(cid);
			vtkIdList* pts = cell->GetPointIds();
			vtkIdType npts = cell->GetNumberOfPoints();
			//记录cell的每条边信息
			std::vector<Edge> currentEdges;
			for (int k = 0; k < 3; k++)
			{
				Edge edge;
				edge.cellId = cid;
				edge.edgePt1 = pts->GetId(k);
				edge.edgePt2 = pts->GetId((k + 1) % 3);
				currentEdges.push_back(edge);
			}
			int neis = 0; //无邻接Cell的边数量
			//遍历每条边寻找邻居cell
			for (int e = 0; e < currentEdges.size(); ++e)
			{
				Edge edge = currentEdges[e];
				vtkNew<vtkIdList> neighborCellIds;
				input->GetCellEdgeNeighbors(edge.cellId, edge.edgePt1, edge.edgePt2, neighborCellIds);
				//无cell邻居则判断累加1，若满足为2则删除该cell
				if (neighborCellIds->GetNumberOfIds() == 0)
					neis++;
			}
			if (neis >= 2)
			{
				ncs++;
				deleteCids->InsertNextId(cid);
			}
		}
		for (vtkIdType id = 0; id < deleteCids->GetNumberOfIds(); id++)
		{
			input->DeleteCell(deleteCids->GetId(id));
		}
		input->RemoveDeletedCells();
		deleteCids->Initialize();
	} while (ncs > 0);

	//移除孤立点
	vtkCleanPolyData* clean2 = vtkCleanPolyData::New();
	clean2->SetInputData(input);
	clean2->Update();

	return clean2->GetOutput();
}

vtkPolyData* OffsetFilter::FixSelfIntersection(vtkPolyData* input)
{
	//根据自交点集删除cell
	Utility* u = Utility::GetInstance();
	input->BuildLinks();
	input->BuildCellLocator();
	input->BuildPointLocator();
	//存储边界,做边界保护
	vtkNew<vtkIdFilter> idFilter;
	idFilter->SetInputData(input);
	idFilter->SetPointIdsArrayName("ids");
	idFilter->SetPointIds(true);
	idFilter->SetCellIds(false);
	idFilter->Update();

	vtkNew<vtkFeatureEdges> edges;
	edges->SetInputConnection(idFilter->GetOutputPort());
	edges->SetBoundaryEdges(true);
	edges->SetFeatureEdges(false);
	edges->SetManifoldEdges(false);
	edges->SetNonManifoldEdges(false);
	edges->Update();
	//应该提取出最大连通分区才是真正的边界
	vtkNew<vtkPolyDataConnectivityFilter> connectivity;
	connectivity->SetInputConnection(edges->GetOutputPort());
	connectivity->SetExtractionModeToLargestRegion();
	connectivity->Update();
	//边界点的原生ID都在里面
	vtkDataArray* bids = connectivity->GetOutput()->GetPointData()->GetArray("ids");
	vtkIdList* deleteCids = vtkIdList::New();
	deleteCids->Initialize();

	//--------------------------修复自交---------------------------
	//获取自交点集
	Mesh mesh;
	u->vtkPolyDataToSurfaceMesh(input, mesh);
	vtkPoints* ps = u->SelfIntersection(mesh);
	//无自交则不用经过一下修复步骤，直接返回
	if (ps->GetNumberOfPoints() == 0)
	{
		return input;
	}

	int i = 0;
	while (i < ps->GetNumberOfPoints())
	{
		double s[3];
		double t[3];
		ps->GetPoint(i++, s);
		ps->GetPoint(i++, t);
		vtkIdType v_source = input->FindPoint(s);
		vtkIdType v_target = input->FindPoint(t);
		vtkIdList* s_cells = vtkIdList::New();
		vtkIdList* t_cells = vtkIdList::New();
		//取出自交邻接的点集
		input->GetPointCells(v_source, s_cells);
		input->GetPointCells(v_target, t_cells);
		//TODO:将以下Cell删除的条件整合
		for (vtkIdType j = 0; j < s_cells->GetNumberOfIds(); j++)
		{
			vtkIdType cid1 = s_cells->GetId(j);
			vtkIdList* pids1 = vtkIdList::New();
			input->GetCellPoints(cid1, pids1);
			int nps1 = 0;
			for (int p = 0; p < pids1->GetNumberOfIds(); p++)
			{
				if (nps1 >= 2)
				{
					break;
				}
				for (int b = 0; b < bids->GetNumberOfTuples(); b++)
				{
					if (pids1->GetId(p) == bids->GetTuple1(b))
					{
						nps1++;
						break;
					}
				}
			}
			if (nps1 < 2)
			{
				deleteCids->InsertNextId(cid1);
				//input->DeleteCell(cid1);
			}

		}
		for (vtkIdType k = 0; k < t_cells->GetNumberOfIds(); k++)
		{
			vtkIdType cid2 = t_cells->GetId(k);
			vtkIdList* pids2 = vtkIdList::New();
			input->GetCellPoints(cid2, pids2);
			int nps2 = 0;
			for (int p = 0; p < pids2->GetNumberOfIds(); p++)
			{
				if (nps2 >= 2)
				{
					break;
				}
				for (int b = 0; b < bids->GetNumberOfTuples(); b++)
				{
					if (pids2->GetId(p) == bids->GetTuple1(b))
					{
						nps2++;
						break;
					}
				}
			}
			if (nps2 < 2)
			{
				deleteCids->InsertNextId(cid2);
				//input->DeleteCell(cid2);
			}
		}
	}
	for (vtkIdType id = 0; id < deleteCids->GetNumberOfIds(); id++)
	{
		input->DeleteCell(deleteCids->GetId(id));
	}
	input->RemoveDeletedCells();
	deleteCids->Delete();
	return input;
}

vtkPolyData* OffsetFilter::FixNonManifold(vtkPolyData* input)
{
	Utility* u = Utility::GetInstance();
	input->BuildLinks();
	input->BuildCellLocator();
	input->BuildPointLocator();
	//cell标记缓存
	vtkIdList* deleteCids = vtkIdList::New();
	deleteCids->Initialize();

	Mesh mesh;
	u->vtkPolyDataToSurfaceMesh(input, mesh);
	vtkPoints* ps = u->SelfIntersection(mesh);
	//无非流行顶点则不用经过一下修复步骤，直接返回
	if (ps->GetNumberOfPoints() == 0)
	{
		return input;
	}
	int i = 0;
	while (i < ps->GetNumberOfPoints())
	{
		//取出自交顶点
		double p[3];
		ps->GetPoint(i++, p);
		vtkIdType pid = input->FindPoint(p);
		//提取自交顶点邻接cell,并标记删除
		vtkIdList* p_cells = vtkIdList::New();
		input->GetPointCells(pid, p_cells);
		for (vtkIdType j = 0; j < p_cells->GetNumberOfIds(); j++)
		{
			vtkIdType cid = p_cells->GetId(j);
			deleteCids->InsertNextId(cid);
		}
	}
	for (vtkIdType id = 0; id < deleteCids->GetNumberOfIds(); id++)
	{
		input->DeleteCell(deleteCids->GetId(id));
	}
	input->RemoveDeletedCells();
	deleteCids->Delete();
	return input;
}

//vtkPolyData* OffsetFilter::Remesh(vtkPolyData* input)
//{
//	CGAL::Timer t;
//	cout << "begin remesh" << endl;
//	t.start();
//	vtkSurface* surface = vtkSurface::New();
//	surface->CreateFromPolyData(input);
//	vtkIsotropicDiscreteRemeshing* remesh =
//		vtkIsotropicDiscreteRemeshing::New();
//	remesh->SetInput(surface);
//	int nClusters = this->nps > input->GetNumberOfPoints() ? this->nps : input->GetNumberOfPoints();
//	remesh->SetNumberOfClusters(nClusters);
//	remesh->SetForceManifold(1);
//	remesh->SetBoundaryFixing(1);
//	remesh->Remesh();
//	t.stop();
//	vtkTriangleFilter* triangle = vtkTriangleFilter::New();
//	triangle->SetInputData(remesh->GetOutput());
//	triangle->Update();
//	cout << "end remesh" << endl;
//	cout << "remesh cost time: " << t.time() << endl;
//	remesh->Delete();
//	return triangle->GetOutput();;
//}


