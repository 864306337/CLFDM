#include "ExtractSurfaceFilter.h"

ExtractSurfaceFilter::ExtractSurfaceFilter()
{
	this->threshold = 20;
	this->reduction = 0.25;
	this->holeSize = 10.0;
	this->nHoleEdges = 10;
	this->maxAngle = 90.0;
	this->bottomThreshold = 20;
	this->thickness = 0.4;
}
//-----------------------------------------------------提取上表面---------------------------------------------------
void ExtractSurfaceFilter::Filter(vtkPolyData* input)
{
	polyData = input;

	this->ComputeSeed();

	//计算面片法向量和顶点法向量，用于控制条件
	vtkNew<vtkPolyDataNormals> normals;
	normals->SetInputData(polyData);
	normals->SetComputePointNormals(true);
	normals->SetComputeCellNormals(true);
	normals->Update();
	//提取面片法向量
	polyData = normals->GetOutput();
	polyData->BuildCells();
	polyData->BuildLinks();
	this->cellNormals = static_cast<vtkDoubleArray*>(polyData->GetCellData()->GetNormals());
	this->pointNormals = static_cast<vtkDoubleArray*>(polyData->GetPointData()->GetNormals());
	//----------------------------------------区域增长提取-------------------------------------
	//设置种子点
	vtkIdType id = polyData->FindPoint(this->topSeed);
	double point[3];
	polyData->GetPoint(id, point);
	//定义缓存区
	vtkNew<vtkIdList> area;
	queue<vtkIdType> seed;
	std::set<vtkIdType> visited;
	//找出point邻接的cell存入到seed中
	vtkIdList* pointCells = vtkIdList::New();
	polyData->GetPointCells(id, pointCells);
	for (int i = 0; i < pointCells->GetNumberOfIds(); i++)
	{
		vtkIdType cid = pointCells->GetId(i);
		seed.push(cid);
		area->InsertNextId(cid);
	}
	//从队列中遍历cell,区域增长法
	while (!seed.empty())
	{
		vtkIdType cellId = seed.front();
		seed.pop();
		const bool is_in = visited.find(cellId) != visited.end();
		if (is_in == true)
		{
			continue;
		}
		//取出该cell的顶点集合，然后寻找每条边的邻居
		vtkCell* cell = polyData->GetCell(cellId);
		vtkIdList* pts = cell->GetPointIds();
		vtkIdType npts = cell->GetNumberOfPoints();

		vector<Edge> currentEdges;
		for (int i = 0; i < 3; i++)
		{
			Edge edge;
			edge.cellId = cellId;
			edge.edgePt1 = pts->GetId(i);
			edge.edgePt2 = pts->GetId((i + 1) % 3);
			currentEdges.push_back(edge);
		}
		visited.insert(cellId);
		//遍历一个Cell中的所有边，找出边的邻居Cell，遍历完等于处理完当前Cell
		for (int i = 0; i < currentEdges.size(); ++i)
		{
			Edge edge = currentEdges[i];
			vtkNew<vtkIdList> neighborCellIds;
			polyData->GetCellEdgeNeighbors(edge.cellId, edge.edgePt1, edge.edgePt2, neighborCellIds);

			for (int j = 0; j < neighborCellIds->GetNumberOfIds(); ++j)
			{
				auto neiCellId = neighborCellIds->GetId(j);
				const bool in = visited.find(neiCellId) != visited.end();
				if (in == true)
				{
					continue;
				}
				vtkCell* neiCell = polyData->GetCell(neiCellId);
				vtkIdList* neiPts = neiCell->GetPointIds();
				vtkIdType neiNpts = neiCell->GetNumberOfPoints();

				if (cellId > cellNormals->GetNumberOfTuples()) continue;
				if (neiCellId > cellNormals->GetNumberOfTuples()) continue;

				double curCenter[3];
				this->CellCenter(cellId, curCenter);
				double neiCenter[3];
				this->CellCenter(neiCellId, neiCenter);

				if (!Condition(cellId,neiCellId))
				{
					if (curCenter[2] > neiCenter[2])
					{
						visited.insert(neiCellId);
					}
					continue;
				}

				area->InsertNextId(neiCellId);
				seed.push(neiCellId);
			}
		}

	}

	vtkNew<vtkDoubleArray> cellTypes;
	vtkNew<vtkDoubleArray> pointTypes;
	cellTypes->SetName("SurfaceCell");
	pointTypes->SetNumberOfComponents(1);
	pointTypes->SetName("SurfacePoint");
	for (int i = 0; i < polyData->GetNumberOfCells(); ++i)
	{
		cellTypes->InsertNextValue(0);
	}
	for (int i = 0; i < polyData->GetNumberOfPoints(); ++i)
	{
		pointTypes->InsertNextValue(0);
	}
	for (vtkIdType i = 0; i < area->GetNumberOfIds(); ++i)
	{
		auto cellId = area->GetId(i);
		cellTypes->InsertValue(cellId, 1);
	}
	vtkIdType nCells = polyData->GetNumberOfCells();
	//-----------------------------------------填孔----------------------------------------
	//补孔操作：检查每个标记为0的cell，若三条边的邻居cell的标记1数量>=2,则将该cell也标记为1（检查cell是否被标记的cell包围 ）
	for (vtkIdType cid = 0; cid < nCells; ++cid)
	{
		double type;
		type = cellTypes->GetTuple1(cid);
		//填充顶点属性:在标记为1点处寻找
		if (type == 1)
		{
			vtkCell* cell = polyData->GetCell(cid);
			vtkIdList* pts = cell->GetPointIds();
			vtkIdType npts = cell->GetNumberOfPoints();
			//取出邻接cell的ids,该ids就是要检查点邻接cell标记的检索范围
			vtkIdList* neiCellIds = vtkIdList::New();
			polyData->GetCellNeighbors(cid, pts, neiCellIds);
			//遍历该cell的三个点
			for (int i = 0; i < npts; i++)
			{
				vtkIdType pointId = pts->GetId(i);
				pointTypes->SetValue(pointId, 1);
				pointTypes->Modified();
				//每个点维护一个邻接Cell的id
				vtkIdList* cellList = vtkIdList::New();
				polyData->GetPointCells(pointId, cellList);
				
				vtkIdType tag = -1;
				int nTags = 0;
				//统计该点的邻接Cell中，标记为0的cell的数量和首个cell的id
				for (vtkIdType j = 0; j < cellList->GetNumberOfIds(); ++j)
				{
					vtkIdType neiId = cellList->GetId(j);
					double type = cellTypes->GetTuple1(neiId);
					if (type == 0)
					{
						tag = neiId;
						nTags++;
						if (nTags > 1)
							break;
					}
				}
				//判断nTags的个数是否符合只有1的要求
				if (nTags == 1 && tag != -1)
				{
					cellTypes->SetTuple1(tag, 1);
					cellTypes->Modified();
				}
			}
			continue;
		}
		//若cell标记为0，则检查是否被标记为1的cell包围
		vtkIdType cellId = cid;
		//统计邻居的标记数量,若邻居标记为1的数量>=2,那就判断其为孔，也设置cell标记为1
		int nTags = 0;
		vtkCell* cell = polyData->GetCell(cellId);
		vtkIdList* pts = cell->GetPointIds();
		vtkIdType npts = cell->GetNumberOfPoints();
		vector<Edge> currentEdges;
		for (int i = 0; i < 3; i++)
		{
			Edge edge;
			edge.cellId = cellId;
			edge.edgePt1 = pts->GetId(i);
			edge.edgePt2 = pts->GetId((i + 1) % 3);
			currentEdges.push_back(edge);
		}
		for (int i = 0; i < currentEdges.size(); ++i)
		{
			Edge edge = currentEdges[i];
			vtkNew<vtkIdList> neighborCellIds;
			polyData->GetCellEdgeNeighbors(edge.cellId, edge.edgePt1, edge.edgePt2, neighborCellIds);
			for (int j = 0; j < neighborCellIds->GetNumberOfIds(); ++j)
			{
				auto neiCellId = neighborCellIds->GetId(j);
				double tag = cellTypes->GetTuple1(neiCellId);
				if (tag == 1)
				{
					nTags++;
				}
			}
		}
		if (nTags >= 2)
		{
			cellTypes->SetTuple1(cid, 1);
			cellTypes->Modified();
			//填入顶点属性
			for (int i = 0; i < npts; i++)
			{
				vtkIdType pointId = pts->GetId(i);
				pointTypes->SetValue(pointId, 1);
				pointTypes->Modified();
			}
		}
	}

	//将满足条件的面片编号在面片属性上标记
	polyData->GetCellData()->SetScalars(cellTypes);
	polyData->GetCellData()->Modified();
	polyData->GetPointData()->SetScalars(pointTypes);
	polyData->GetPointData()->Modified();

	vtkPolyData* temp = polyData;

	vtkNew<vtkThreshold> threshold;
	threshold->SetAllScalars(true);
	threshold->SetLowerThreshold(1);
	threshold->SetUpperThreshold(1); 
	threshold->SetInputArrayToProcess(0, 0, 0,
		vtkDataObject::FIELD_ASSOCIATION_POINTS_THEN_CELLS,
		vtkDataSetAttributes::SCALARS);
	threshold->SetInputData(polyData);
	threshold->Update();

	vtkNew<vtkDataSetSurfaceFilter> surface;
	surface->SetInputConnection(threshold->GetOutputPort());
	surface->Update();

	vtkNew<vtkCleanPolyData> cleandata;
	cleandata->SetInputData(surface->GetOutput());
	cleandata->Update();
	this->polyData = cleandata->GetOutput();
	//是否网格简化
	if (isDecimation)
	{
		this->SetReduction(cleandata->GetOutput());
		vtkNew<vtkQuadricDecimation> decimation;
		decimation->SetInputData(cleandata->GetOutput());
		decimation->SetTargetReduction(this->reduction);
		decimation->Update();
		this->polyData = decimation->GetOutput();
	}
	//是否填孔
	if (isFillHole)
	{
		//填孔操作
		Utility* u = Utility::GetInstance();
		Mesh mesh;
		u->vtkPolyDataToSurfaceMesh(this->polyData, mesh);

		u->FillHole(mesh, this->holeSize, this->nHoleEdges);
		vtkUnstructuredGrid* grid = u->SurfaceMeshToUnstructuredGrid(mesh);
		this->polyData = u->UnstructuredGridToPolyData(grid);
	}
	this->outputData = this->polyData;
	this->topData = this->polyData;
	this->polyData = temp;
}
//过时方法，弃用
void ExtractSurfaceFilter::FilterOld(vtkPolyData* input)
{
	//计算模型各个顶点和面片的法向量
	vtkPolyDataNormals* normalsFilter = vtkPolyDataNormals::New();
	normalsFilter->SetInputData(input);
	normalsFilter->SetComputeCellNormals(1);
	normalsFilter->SetComputePointNormals(1);
	normalsFilter->SetSplitting(0);
	normalsFilter->SetConsistency(0);
	normalsFilter->Update();
	//提取面片的法向量数组
	vtkDataArray* cellNormals = normalsFilter->GetOutput()->GetCellData()->GetNormals();
	int nNormals = cellNormals->GetNumberOfTuples();

	vtkMath* math;
	//用于存储提取出的表面
	vtkPolyData* surface = vtkPolyData::New();
	//提取出模型的点集合
	vtkPoints* points = vtkPoints::New();
	int nPoints = normalsFilter->GetOutput()->GetNumberOfPoints();
	points->Allocate(nPoints);
	points->DeepCopy(polyData->GetPoints());
	//将所有顶点的坐标值都设为（0，0，0）
	for (int i = 0; i < points->GetNumberOfPoints(); i++)
	{
		vtkIdType id = i;
		double zero[3] = { 0,0,0 };
		points->SetPoint(id, zero);
	}

	vtkCellArray* cellArray = vtkCellArray::New();

	vtkPointSet* pointSet;

	int cellType;
	double theshold = 3.14159 / 2;

	for (int i = 0; i < nNormals; i++)
	{

		//提取面片的法向量
		double normal[3];
		cellNormals->GetTuple(i, normal);
		math->Normalize(normal);

#if 0
		//计算法向量与Z轴的夹角,通过夹角对比跳过下表面
		double angle = acos(math->Dot(normal, z));

		if (angle > theshold)
			continue;
#endif

#if 1
		//若归一化法向量Z值小于0则代码是下表面
		if (normal[2] < 0)
			continue;
#endif
		//提取上表面(面数据+拓扑信息）
		vtkCell* cell;
		vtkIdType cellId;
		cellId = i;
		cell = polyData->GetCell(cellId);
		cellType = cell->GetCellType();
		cellArray->InsertNextCell(cell);
		vtkIdList* pointList = cell->GetPointIds();
		for (int j = 0; j < pointList->GetNumberOfIds(); j++)
		{
			vtkIdType pointId = pointList->GetId(j);
			points->SetPoint(pointId, polyData->GetPoint(pointId));
		}
	}
	//利用提取的点和单元数据构建上表面
	surface->SetPoints(points);
	surface->SetPolys(cellArray);
	//提取最大的连通区域
	vtkPolyDataConnectivityFilter* connectivityFilter = vtkPolyDataConnectivityFilter::New();
	connectivityFilter->SetInputData(surface);
	connectivityFilter->SetExtractionModeToLargestRegion();
	connectivityFilter->Update();
	//TODO:检查封闭性，如果不检查封闭性可能会程序出错

	vtkPolyDataNormals* normalsFilter2 = vtkPolyDataNormals::New();
	normalsFilter2->SetInputData(connectivityFilter->GetOutput());
	normalsFilter2->SetComputeCellNormals(1);
	normalsFilter2->SetComputePointNormals(1);
	normalsFilter2->SetSplitting(0);
	normalsFilter2->SetConsistency(0);
	normalsFilter2->Update();

	this->outputPort = normalsFilter2->GetOutputPort();
	this->outputData = normalsFilter2->GetOutput();
}
//--------------------------------------------------------提取上表面--------------------------------------------------------
void ExtractSurfaceFilter::ExtractTopSurface(vtkPolyData* input)
{
	this->Filter(input);
}
//--------------------------------------------------------提取下表面--------------------------------------------------------
void ExtractSurfaceFilter::ExtractBottomSurface(vtkPolyData* input)
{
	this->polyData = input;
	//计算面片法向量和顶点法向量，用于控制条件
	vtkNew<vtkPolyDataNormals> normals;
	normals->SetInputData(polyData);
	normals->SetComputePointNormals(true);
	normals->SetComputeCellNormals(true);
	normals->Update();
	//提取面片法向量
	polyData = normals->GetOutput();
	polyData->BuildCells();
	polyData->BuildLinks();
	this->cellNormals = static_cast<vtkDoubleArray*>(polyData->GetCellData()->GetNormals());
	this->pointNormals = static_cast<vtkDoubleArray*>(polyData->GetPointData()->GetNormals());
	//设置种子点
	vtkIdType id = polyData->FindPoint(this->bottomSeed);
	double point[3];
	polyData->GetPoint(id, point);
	//定义缓存区
	vtkNew<vtkIdList> area;
	queue<vtkIdType> seed;
	std::set<vtkIdType> visited;
	//找出point邻接的cell存入到seed中
	vtkIdList* pointCells = vtkIdList::New();
	polyData->GetPointCells(id, pointCells);
	for (int i = 0; i < pointCells->GetNumberOfIds(); i++)
	{
		vtkIdType cid = pointCells->GetId(i);
		seed.push(cid);
		area->InsertNextId(cid);
	}
	
	//------------------------------------区域增长法------------------------------------
	//从队列中遍历cell,区域增长法
	while (!seed.empty())
	{
		vtkIdType cellId = seed.front();
		seed.pop();
		const bool is_in = visited.find(cellId) != visited.end();
		if (is_in == true)
		{
			continue;
		}
		//取出该cell的顶点集合，然后寻找每条边的邻居
		vtkCell* cell = polyData->GetCell(cellId);
		vtkIdList* pts = cell->GetPointIds();
		vtkIdType npts = cell->GetNumberOfPoints();

		vector<Edge> currentEdges;
		for (int i = 0; i < 3; i++)
		{
			Edge edge;
			edge.cellId = cellId;
			edge.edgePt1 = pts->GetId(i);
			edge.edgePt2 = pts->GetId((i + 1) % 3);
			currentEdges.push_back(edge);
		}
		visited.insert(cellId);
		//遍历一个Cell中的所有边，找出边的邻居Cell，遍历完等于处理完当前Cell
		for (int i = 0; i < currentEdges.size(); ++i)
		{
			Edge edge = currentEdges[i];
			vtkNew<vtkIdList> neighborCellIds;
			polyData->GetCellEdgeNeighbors(edge.cellId, edge.edgePt1, edge.edgePt2, neighborCellIds);

			for (int j = 0; j < neighborCellIds->GetNumberOfIds(); ++j)
			{
				auto neiCellId = neighborCellIds->GetId(j);
				const bool in = visited.find(neiCellId) != visited.end();
				if (in == true)
				{
					continue;
				}
				vtkCell* neiCell = polyData->GetCell(neiCellId);
				vtkIdList* neiPts = neiCell->GetPointIds();
				vtkIdType neiNpts = neiCell->GetNumberOfPoints();

				if (cellId > cellNormals->GetNumberOfTuples()) continue;
				if (neiCellId > cellNormals->GetNumberOfTuples()) continue;

				double curCenter[3];
				this->CellCenter(cellId, curCenter);
				double neiCenter[3];
				this->CellCenter(neiCellId, neiCenter);
				if (!this->BottomCondition(cellId, neiCellId))
				{
					if (curCenter[2] > neiCenter[2])
					{
						visited.insert(neiCellId);
					}
					continue;
				}

				area->InsertNextId(neiCellId);
				seed.push(neiCellId);
			}
		}

	}
	vtkDoubleArray* cellTypes = dynamic_cast<vtkDoubleArray*>(polyData->GetCellData()->GetScalars("SurfaceCell"));
	vtkDoubleArray* pointTypes = dynamic_cast<vtkDoubleArray*>(polyData->GetPointData()->GetScalars("SurfacePoint"));
	for (vtkIdType i = 0; i < area->GetNumberOfIds(); ++i)
	{
		auto cellId = area->GetId(i);
		cellTypes->SetTuple1(cellId, 2);
	}
	vtkIdType nCells = polyData->GetNumberOfCells();
	//---------------------------------------------补孔-----------------------------------------
	//补孔操作：检查每个标记为0的cell，若三条边的邻居cell的标记1数量>=2,则将该cell也标记为2（检查cell是否被标记的cell包围 ）
	for (vtkIdType cid = 0; cid < nCells; ++cid)
	{
		double type;
		type = cellTypes->GetTuple1(cid);
		//填充顶点属性:在标记为2点处寻找
		if (type == 2)
		{
			vtkCell* cell = polyData->GetCell(cid);
			vtkIdList* pts = cell->GetPointIds();
			vtkIdType npts = cell->GetNumberOfPoints();
			//取出邻接cell的ids,该ids就是要检查点邻接cell标记的检索范围
			vtkIdList* neiCellIds = vtkIdList::New();
			polyData->GetCellNeighbors(cid, pts, neiCellIds);
			//遍历该cell的三个点
			for (int i = 0; i < npts; i++)
			{
				vtkIdType pointId = pts->GetId(i);
				pointTypes->SetValue(pointId, 2);
				pointTypes->Modified();
				//每个点维护一个邻接Cell的id
				vtkIdList* cellList = vtkIdList::New();
				polyData->GetPointCells(pointId, cellList);

				vtkIdType tag = -1;
				int nTags = 0;
				//统计该点的邻接Cell中，标记为0的cell的数量和首个cell的id
				for (vtkIdType j = 0; j < cellList->GetNumberOfIds(); ++j)
				{
					vtkIdType neiId = cellList->GetId(j);
					double type = cellTypes->GetTuple1(neiId);
					if (type == 0)
					{
						tag = neiId;
						nTags++;
						if (nTags > 1)
							break;
					}
				}
				//判断nTags的个数是否符合只有1的要求
				if (nTags == 1 && tag != -1)
				{
					cellTypes->SetTuple1(tag, 2);
					cellTypes->Modified();
				}
			}
			continue;
		}
		//若cell标记为0，则检查是否被标记为2的cell包围
		vtkIdType cellId = cid;
		//统计邻居的标记数量,若邻居标记为2的数量>=2,那就判断其为孔，也设置cell标记为2
		int nTags = 0;
		vtkCell* cell = polyData->GetCell(cellId);
		vtkIdList* pts = cell->GetPointIds();
		vtkIdType npts = cell->GetNumberOfPoints();
		vector<Edge> currentEdges;
		for (int i = 0; i < 3; i++)
		{
			Edge edge;
			edge.cellId = cellId;
			edge.edgePt1 = pts->GetId(i);
			edge.edgePt2 = pts->GetId((i + 1) % 3);
			currentEdges.push_back(edge);
		}
		for (int i = 0; i < currentEdges.size(); ++i)
		{
			Edge edge = currentEdges[i];
			vtkNew<vtkIdList> neighborCellIds;
			polyData->GetCellEdgeNeighbors(edge.cellId, edge.edgePt1, edge.edgePt2, neighborCellIds);
			for (int j = 0; j < neighborCellIds->GetNumberOfIds(); ++j)
			{
				auto neiCellId = neighborCellIds->GetId(j);
				double tag = cellTypes->GetTuple1(neiCellId);
				if (tag == 2)
				{
					nTags++;
				}
			}
		}
		if (nTags >= 2)
		{
			cellTypes->SetTuple1(cid, 2);
			cellTypes->Modified();
			//填入顶点属性
			for (int i = 0; i < npts; i++)
			{
				vtkIdType pointId = pts->GetId(i);
				pointTypes->SetValue(pointId, 2);
				pointTypes->Modified();
			}
		}
	}
	//将满足条件的面片编号在面片属性上标记
	cellTypes->SetName("SurfaceCell");
	polyData->GetCellData()->SetScalars(cellTypes);
	polyData->GetCellData()->Modified();
	pointTypes->SetName("SurfacePoint");
	polyData->GetPointData()->SetScalars(pointTypes);
	polyData->GetPointData()->Modified();
	vtkPolyData* temp = this->polyData;

	vtkNew<vtkThreshold> threshold;
	threshold->SetAllScalars(true);
	threshold->SetLowerThreshold(2);
	threshold->SetUpperThreshold(2);
	threshold->SetInputArrayToProcess(0, 0, 0,
		vtkDataObject::FIELD_ASSOCIATION_POINTS_THEN_CELLS,
		vtkDataSetAttributes::SCALARS);
	threshold->SetInputData(polyData);
	threshold->Update();

	vtkNew<vtkDataSetSurfaceFilter> surface;
	surface->SetInputConnection(threshold->GetOutputPort());
	surface->Update();

	vtkNew<vtkCleanPolyData> cleandata;
	cleandata->SetInputData(surface->GetOutput());
	cleandata->Update();
	this->polyData = cleandata->GetOutput();

	//-------------------------------------网格简化-------------------------------
	//是否网格简化
	if (isDecimation)
	{
		this->SetReduction(cleandata->GetOutput());
		vtkNew<vtkQuadricDecimation> decimation;
		decimation->SetInputData(cleandata->GetOutput());
		decimation->SetTargetReduction(this->reduction);
		decimation->Update();
		this->polyData = decimation->GetOutput();
	}
	//--------------------------------简化后填孔--------------------------------------
	//是否填孔
	if (isFillHole)
	{
		//填孔操作
		Utility* u = Utility::GetInstance();
		Mesh mesh;
		u->vtkPolyDataToSurfaceMesh(this->polyData, mesh);

		u->FillHole(mesh, this->holeSize, this->nHoleEdges);
		vtkUnstructuredGrid* grid = u->SurfaceMeshToUnstructuredGrid(mesh);
		this->polyData = u->UnstructuredGridToPolyData(grid);
	}
	this->bottomData = this->polyData;
	this->polyData = temp;



}

//---------------------------------------------------提取剩余面--------------------------------------------------
vtkPolyData* ExtractSurfaceFilter::ExtractSide(vtkPolyData* input)
{
	this->polyData = input;
	//检查输入模型的Cell属性，1代表上表面，2代表下表面，0表示剩余面，提取所有标记为0的面
	vtkDoubleArray* cellTypes = dynamic_cast<vtkDoubleArray*>(polyData->GetCellData()->GetScalars("SurfaceCell"));
	vtkDoubleArray* pointTypes = dynamic_cast<vtkDoubleArray*>(polyData->GetPointData()->GetScalars("SurfacePoint"));
	//创建新的几何体，构建模型的侧面
	vtkIdType nCells = polyData->GetNumberOfCells();

	vtkPolyData* temp = this->polyData;
	//-----------------------------------提取剩余面-------------------------------
	vtkNew<vtkIdTypeArray> ids;
	ids->SetNumberOfComponents(1);
	//记录非上表面以及非下表面的cell id
	for (int i = 0; i < nCells; i++)
	{
		int tag = cellTypes->GetTuple1(i);
		//TODO:检查cell是否为侧面的Cell，是再提取
		if (tag == 0)
		{
			//检查三个顶点的type是否同为1或者同为2
			vtkIdList* pts = vtkIdList::New();
			polyData->GetCellPoints(i, pts);
			vtkIdType p0 = pts->GetId(0);
			vtkIdType p1 = pts->GetId(1);
			vtkIdType p2 = pts->GetId(2);
			if (p0 == 1 && p1 == 1 && p2 == 1)
				continue;
			if (p0 == 2 && p1 == 2 && p2 == 2)
				continue;
			ids->InsertNextValue(i);
		}
	}
	//根据记录的cell id提取面
	vtkNew<vtkSelectionNode> selectionNode;
	selectionNode->SetFieldType(vtkSelectionNode::CELL);
	selectionNode->SetContentType(vtkSelectionNode::INDICES);
	selectionNode->SetSelectionList(ids);

	vtkNew<vtkSelection> selection;
	selection->AddNode(selectionNode);

	vtkNew<vtkExtractSelection> extractSelection;
	extractSelection->SetInputData(0, polyData);
	extractSelection->SetInputData(1, selection);
	extractSelection->Update();

	vtkNew<vtkUnstructuredGrid> selected;
	selected->ShallowCopy(extractSelection->GetOutput());

	Utility* u = Utility::GetInstance();
	polyData = u->UnstructuredGridToPolyData(selected);

	return polyData;
}

void ExtractSurfaceFilter::ComputeSeed()
{
	//--------------------------利用射线求交获取上下表面提取的种子点--------------------------
	double* aabb = polyData->GetBounds();
	double center[2];
	center[0] = aabb[0] + (aabb[1] - aabb[0]) / 2;
	center[1] = aabb[2] + (aabb[3] - aabb[2]) / 2;
	double origin[3];
	origin[0] = center[0];
	origin[1] = center[1];
	origin[2] = aabb[4];
	double target[3];
	target[0] = center[0];
	target[1] = center[1];
	target[2] = aabb[5];
	vtkPoints* seedPoints = vtkPoints::New();
	vtkIdList* seedCells = vtkIdList::New();
	double tol = 1e-8;
	//包围盒中心线求交点
	vtkOBBTree* obbtree = vtkOBBTree::New();
	obbtree->SetTolerance(tol);
	obbtree->SetDataSet(polyData);
	obbtree->BuildLocator();
	obbtree->IntersectWithLine(origin, target, seedPoints, seedCells);
	obbtree->Update();
	//判定种子点
	bottomSeed[0] = center[0];
	bottomSeed[1] = center[1];
	bottomSeed[2] = 9999;
	topSeed[0] = center[0];
	topSeed[1] = center[1];
	topSeed[2] = -9999;
	for (int i = 0; i < seedPoints->GetNumberOfPoints(); i++)
	{
		double p[3];
		seedPoints->GetPoint(i, p);
		//判断Z值，觉得上下表面种子点
		if (p[2] < bottomSeed[2])
		{
			bottomSeed[0] = p[0];
			bottomSeed[1] = p[1];
			bottomSeed[2] = p[2];
		}
		else if (p[2] > topSeed[2])
		{
			topSeed[0] = p[0];
			topSeed[1] = p[1];
			topSeed[2] = p[2];
		}
	}
}

//---------------------------------------------------提取侧面（已修复碎面）--------------------------------------------------
void ExtractSurfaceFilter::ExtractSideSurface(vtkPolyData* input)
{
	vtkPolyData* output = this->ExtractSide(input);
	Utility* u = Utility::GetInstance();

	polyData = output;
	Mesh mesh;
	u->vtkPolyDataToSurfaceMesh(polyData, mesh);
	PMP::stitch_borders(mesh);
	polyData = u->UnstructuredGridToPolyData(u->SurfaceMeshToUnstructuredGrid(mesh));

	vtkNew<vtkPolyDataConnectivityFilter> connect;
	connect->SetInputData(polyData);
	connect->SetExtractionModeToLargestRegion();
	connect->Update();
	polyData = connect->GetOutput();
	//----------------------翘三角修复------------------------
	vtkIdList* deleteCids = vtkIdList::New();
	deleteCids->Initialize();
	int ncs = 0;  //翘起cell数量
	do {
		ncs = 0;
		polyData->BuildLinks();
		for (int c = 0; c < polyData->GetNumberOfCells(); c++)
		{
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

	this->sideData = polyData;
}

void ExtractSurfaceFilter::SetTheshold(double t)
{
	this->threshold = t;
	double range[2] = { 0.0001, 90 };
	math->ClampValue(&threshold, range);
}

double ExtractSurfaceFilter::GetTheshold()
{
	return this->threshold;
}

void ExtractSurfaceFilter::SetHoleSize(double s)
{
	this->holeSize = s;
	double range[2] = { 0.01, 20 };
	math->ClampValue(&holeSize, range);
}

double ExtractSurfaceFilter::GetHoleSize()
{
	return this->holeSize;
}

void ExtractSurfaceFilter::SetNumHoleEdges(double n)
{
	double range[2] = { 0.01, 20 };
	math->ClampValue(&n, range);
	this->nHoleEdges = n;
}

int ExtractSurfaceFilter::GetNumHoleEdges()
{
	return this->nHoleEdges;
}

void ExtractSurfaceFilter::SetFillHoleOn(bool value)
{
	this->isFillHole = value;
}

void ExtractSurfaceFilter::SetReduction(double r)
{
	this->reduction = r;
	double range[2] = { 0,1.0 };
	math->ClampValue(&reduction, range);
}

void ExtractSurfaceFilter::SetReduction(vtkPolyData* source)
{
}

double ExtractSurfaceFilter::GetReduction()
{
	return this->reduction;
}

void ExtractSurfaceFilter::SetDecimationOn(bool value)
{
	this->isDecimation = value;
}

void ExtractSurfaceFilter::SetMaxAngle(double angle)
{
	this->maxAngle = angle;
	double range[2] = { 0.001,180.0 };
	math->ClampValue(&angle, range);
}

double ExtractSurfaceFilter::GetMaxAngle()
{
	return this->maxAngle;
}

void ExtractSurfaceFilter::SetBottomThreshold(double t)
{
	this->bottomThreshold = t;
	double range[2] = { 0.0001, 90 };
	math->ClampValue(&bottomThreshold, range);
}

double ExtractSurfaceFilter::GetBottomThreshold()
{
	return this->bottomThreshold;
}

void ExtractSurfaceFilter::SetThickness(double t)
{
	this->thickness = t;
}

double ExtractSurfaceFilter::GetThickness()
{
	return this->thickness;
}

vtkPolyData* ExtractSurfaceFilter::GetPolyData()
{
	return this->polyData;
}

vtkPolyData* ExtractSurfaceFilter::GetTopSurface()
{
	return this->topData;
}

vtkPolyData* ExtractSurfaceFilter::GetBottomSurface()
{
	return this->bottomData;
}

vtkPolyData* ExtractSurfaceFilter::GetSideSurface()
{
	return this->sideData;
}


bool ExtractSurfaceFilter::Condition(vtkIdType cellId,vtkIdType neiCellId)
{
	//判断两个Cell的法向量的夹角是否大于阈值
	double curNorm[3]; 
	cellNormals->GetTuple(cellId,curNorm);
	double neiNorm[3];
	cellNormals->GetTuple(neiCellId,neiNorm);

	//具体判断条件
	vtkMath* math;
	double angle = math->AngleBetweenVectors(curNorm, neiNorm);
	angle = angle / math->Pi() * 180;

	double z[3] = { 0,0,1 };
	double maxA = math->AngleBetweenVectors(neiNorm, z);
	maxA = maxA / math->Pi() * 180;

	if (angle>this->threshold)
	{
		return false;
	}
	if (maxA > this->maxAngle)
	{
		return false;
	}
	return true;
}

bool ExtractSurfaceFilter::BottomCondition(vtkIdType cellId, vtkIdType neiCellId)
{
	//判断两个Cell的法向量的夹角是否大于阈值
	double curNorm[3];
	cellNormals->GetTuple(cellId, curNorm);
	double neiNorm[3];
	cellNormals->GetTuple(neiCellId, neiNorm);

	//具体判断条件
	vtkMath* math;
	double angle = math->AngleBetweenVectors(curNorm, neiNorm);
	angle = angle / math->Pi() * 180;

	double z[3] = { 0,0,-1 };
	double maxA = math->AngleBetweenVectors(neiNorm, z);
	maxA = maxA / math->Pi() * 180;

	if (angle > this->bottomThreshold)
	{
		return false;
	}
	if (maxA > this->maxAngle)
	{
		return false;
	}
	return true;
}

bool ExtractSurfaceFilter::CellCenter(vtkIdType id, double center[3])
{
	if (id > this->polyData->GetNumberOfCells()) return false;
	vtkCell* cell = this->polyData->GetCell(id);
	vtkIdList* list = cell->GetPointIds();
	for (vtkIdType i = 0; i < list->GetNumberOfIds(); i++)
	{
		double point[3];
		this->polyData->GetPoint(list->GetId(i), point);
		for (int j = 0; j < 3; j++)
		{
			center[j] += point[j];
		}
	}
	for (int j = 0; j < 3; j++)
	{
		center[j] /= list->GetNumberOfIds();
	}
	return true;
}
