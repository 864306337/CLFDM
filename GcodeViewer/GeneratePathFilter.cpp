#include "GeneratePathFilter.h"



GeneratePathFilter::GeneratePathFilter()
{
}

void GeneratePathFilter::Filter(IsoContourFilter input)
{
	this->contour = input;
	vtkPolyData* contourEdge = this->contour.GetContourEdgePolyData();
	vtkFloatArray* pointData = (vtkFloatArray*)contourEdge->GetPointData()->GetScalars();
	//获取顶点法向量表
	vtkNew<vtkPolyDataNormals> normals;
	normals->SetInputData(contour.GetOutputData());
	normals->ComputeCellNormalsOn();
	normals->ComputePointNormalsOn();
	normals->Update();

	vtkPolyDataCollection* paths = vtkPolyDataCollection::New();
	paths->InitTraversal();

	//取出路径间隔，根据路径间隔取出顶点标量值，必须与生成等高线步骤采样相同的计算方式，否则取不出点
	vtkIdType index = 0;
	double* range = contour.GetRange();
	this->diameter = contour.GetDiameter();
	double value = range[0] + this->diameter / 2;
	//遍历等高值
	while (value < range[1])
	{
		//取出单条等高线
		vtkThresholdPoints* singlePath = vtkThresholdPoints::New();
		singlePath->SetInputData(contourEdge);
		singlePath->SetLowerThreshold(value);
		singlePath->SetUpperThreshold(value); 
		singlePath->Update();
		//Q:此处如果是X轴模式的话，会出现两条等高线
		
		//寻找该条等高线中各顶点的法向量，并将法向量赋予到点属性中
		vtkDataArray* normalArray = normals->GetOutput()->GetPointData()->GetNormals();
		vtkDoubleArray* singlePathNormal = vtkDoubleArray::New();
		singlePathNormal->SetNumberOfTuples(singlePath->GetOutput()->GetNumberOfPoints());
		singlePathNormal->SetNumberOfComponents(3);
		singlePathNormal->SetName("Normals");	
		for (int i = 0; i < singlePath->GetOutput()->GetNumberOfPoints(); i++)
		{
			double p[3];
			double n[3];
			singlePath->GetOutput()->GetPoint(i, p);
			vtkIdType id = normals->GetOutput()->FindPoint(p);
			normalArray->GetTuple(id, n);
			singlePathNormal->InsertTuple(i, n);
		}
		singlePath->GetOutput()->GetPointData()->SetNormals(singlePathNormal);
		//检查修正顶点的顺序
		Utility* utility = Utility::GetInstance();
		vtkIdTypeArray* ids = utility->SortPointsByCloestNeighbor(singlePath->GetOutput()->GetPoints());
		singlePath->GetOutput()->GetPointData()->SetScalars(ids);
		singlePath->GetOutput()->Modified();
		//至此，该单条等高线满足顶点顺序从0开始按照邻点有序排列，能够组成喷头移动路径，并且每个顶点属性中有法向量，能够计算用于计算平台旋转角

		//将该条等高线按顺序存入该曲面层的路径集合中
		paths->AddItem(singlePath->GetOutput());
		//递进一个等高线值
		value += this->diameter;
		index++;
	}
	
	//输出结果
	this->outputData = contourEdge;
	this->pathCollection = paths;
}

//TODO:修复轴向顶点被略掉的问题
vtkPolyData* GeneratePathFilter::GenerateLinkedPath(IsoContourFilter input, int mode)
{
	this->contour = input;
	//取出等高线模型数据
	vtkPolyData* contourEdge = this->contour.GetContourEdgePolyData();
	//获取顶点法向量表,所有路径点的法向量都可以从normals中检索
	vtkNew<vtkPolyDataNormals> normals;
	normals->SetInputData(contour.GetOutputData());
	normals->ComputeCellNormalsOn();
	normals->ComputePointNormalsOn();
	normals->SetAutoOrientNormals(true);
	normals->Update();
	//遍历等高线的值
	double z[3] = { 0,0,1 };
	vtkMath* math;
	vtkIdType index = 0;
	double* range = contour.GetRange();
	this->diameter = contour.GetDiameter();
	double value = range[0] + this->diameter / 2;
	cout << "测地距离范围：" << range[0] << " 到 " << range[1] << endl;
	vtkPolyDataCollection* paths = vtkPolyDataCollection::New();
	paths->InitTraversal();
	//遍历等高值
	while (value < range[1])
	{
		//cout << "第" << index + 1 << "条路径开始" << endl;
		list<pathNode> path;
		//取出单条等高线
		vtkSmartPointer<vtkThreshold> threshold = vtkSmartPointer<vtkThreshold>::New();
		threshold->SetAllScalars(true);
		threshold->SetLowerThreshold(value);
		threshold->SetUpperThreshold(value); 
		threshold->SetInputArrayToProcess(0, 0, 0,
			vtkDataObject::FIELD_ASSOCIATION_POINTS_THEN_CELLS,
			vtkDataSetAttributes::SCALARS);
		threshold->SetInputData(contourEdge);
		threshold->Update();
		//存入法向量进入路径顶点中
		vtkDataArray* normalArray = normals->GetOutput()->GetPointData()->GetNormals();
		vtkDoubleArray* singlePathNormal = vtkDoubleArray::New();
		singlePathNormal->SetNumberOfComponents(3);
		singlePathNormal->SetName("Normals");
		for (int i = 0; i < threshold->GetOutput()->GetNumberOfPoints(); i++)
		{
			double p[3];
			double n[3];
			threshold->GetOutput()->GetPoint(i, p);
			vtkIdType id = normals->GetOutput()->FindPoint(p);
			if (normalArray != nullptr)
			{
				normalArray->GetTuple(id, n);
			}
			else
			{
				n[0] = 0;
				n[1] = 0;
				n[2] = 1;
			}
			//singlePathNormal->InsertTuple(i, n);
			//修正法向量
			double angle = math->AngleBetweenVectors(n, z);
			angle = (angle / math->Pi()) * 180;
			if (-45 < angle || angle > 45)
			{
				math->Add(n, z, n);
				math->Normalize(n);
			}

			singlePathNormal->InsertNextTuple3(n[0], n[1], n[2]);
		}
		threshold->GetOutput()->GetPointData()->SetNormals(singlePathNormal);

		vtkSmartPointer<vtkDataSetSurfaceFilter> singlePath = vtkSmartPointer<vtkDataSetSurfaceFilter>::New();
		singlePath->SetInputConnection(threshold->GetOutputPort());
		singlePath->Update();
		singlePath->GetOutput()->GetPointData()->SetNormals(singlePathNormal);
		paths->AddItem(singlePath->GetOutput());
		//边界模式处理
		if (mode == 0)
		{
			vtkPolyData* singleData = singlePath->GetOutput();
			singleData->BuildLinks();

			vtkSmartPointer<vtkKdTreePointLocator> plocator = vtkSmartPointer<vtkKdTreePointLocator>::New();
			plocator->SetDataSet(singleData);
			plocator->BuildLocator();

			vtkSmartPointer<vtkCellLocator> clocator = vtkSmartPointer<vtkCellLocator>::New();
			clocator->SetDataSet(singleData);
			clocator->BuildLocator();

			vtkDoubleArray* singleNormal = static_cast<vtkDoubleArray*>(singleData->GetPointData()->GetNormals());

			//设置一个未访问缓存和一个已访问缓存
			set<vtkIdType> visiting;
			set<vtkIdType> visited;
			set<vtkIdType> visited_cell;
			for (vtkIdType i = 0; i < singleData->GetNumberOfPoints(); i++)
			{
				visiting.insert(i);
			}
			//处理起始点,顶点索引使用0
			double* bound = singleData->GetBounds();
			double left_corner[3];
			left_corner[0] = bound[0];
			left_corner[1] = bound[2];
			left_corner[2] = bound[4];
			//vtkIdType current_pid = plocator->FindClosestPoint(left_corner);
			vtkIdType current_pid = 0;
			//cout << "找到初始种子点" << endl;
			//开始遍历路径点
			//找出当前点的所在cell
			vtkIdType current_cid = clocator->FindCell(singleData->GetPoint(current_pid));
			vtkCell* current_cell = singleData->GetCell(current_cid);
			vtkIdList* pids = current_cell->GetPointIds();
			current_pid = pids->GetId(0);

			double p[3];
			singleData->GetPoint(current_pid, p);
			double n[3];
			singleNormal->GetTuple(current_pid, n);
			pathNode originNode(current_pid, p, n, value);
			path.push_back(originNode);  //插入起始节点
			visiting.erase(current_pid);  //更新缓存
			visited.insert(current_pid);

			vtkIdType next_pid = pids->GetId(1);
			//cout << "开始遍历路径" << endl;
			while (visiting.size() > 0)
			{
				//处理next_pid，插入顶点信息
				singleData->GetPoint(next_pid, p);
				singleNormal->GetTuple(next_pid, n);
				pathNode node(next_pid, p, n, value);
				path.push_back(node);
				visiting.erase(next_pid);
				visited.insert(next_pid);
				visited_cell.insert(current_cid);
				//找cell的邻居
				vtkIdList* nei_cids = vtkIdList::New();
				vtkIdList* use_point = vtkIdList::New();
				use_point->InsertNextId(next_pid);
				singleData->GetCellNeighbors(current_cid, use_point, nei_cids);
				//看看邻居cell中包含next_pid的才是目标cell
				if (nei_cids->GetNumberOfIds() > 0)  //有邻居继续遍历
				{
					vtkIdList* nei_pids = vtkIdList::New();
					for (int i = 0; i < nei_cids->GetNumberOfIds(); i++)
					{
						if (current_cid != nei_cids->GetId(i))
						{
							vtkCell* nei_cell = singleData->GetCell(nei_cids->GetId(i));
							nei_pids = nei_cell->GetPointIds();
							if (visited_cell.count(nei_cids->GetId(i)) == 0)
							{
								current_cid = nei_cids->GetId(i);
								break;
							}

						}
					}
					//遇到闭环且存在另一个环
					if (visited_cell.count(current_cid) > 0 && visiting.size() > 0)
					{
						//从未访问的顶点中选一个出来
						next_pid = *(visiting.begin());
						double tmp_point_location[3];
						singleData->GetPoint(next_pid, tmp_point_location);
						current_cid = clocator->FindCell(tmp_point_location);

						current_cell = singleData->GetCell(current_cid);
						nei_pids = current_cell->GetPointIds();

						singleData->GetPoint(next_pid, p);
						singleNormal->GetTuple(next_pid, n);
						pathNode node(next_pid, p, n, value);
						path.push_back(node);
						visiting.erase(next_pid);
						visited.insert(next_pid);

						for (int j = 0; j < nei_pids->GetNumberOfIds(); j++)
						{
							if (next_pid != nei_pids->GetId(j) && visited.count(next_pid) == 0)
							{
								next_pid = nei_pids->GetId(j);
								break;
							}
						}
					}

					for (int i = 0; i < nei_pids->GetNumberOfIds(); i++)
					{
						if (next_pid != nei_pids->GetId(i) && visited.count(nei_pids->GetId(i)) == 0)
						{
							next_pid = nei_pids->GetId(i);
							break;
						}
					}

				}
				else  //无邻居——找最近的未访问p以及其所在的cell
				{
					//cout << "没有找到邻居" << endl;
					double tmp_point_location[3];
					singleData->GetPoint(next_pid, tmp_point_location);
					vtkIdList* closest_pid = vtkIdList::New();
					plocator->FindClosestNPoints(10, tmp_point_location, closest_pid);
					bool isFindNei = false;
					for (int i = 0; i < closest_pid->GetNumberOfIds(); i++)
					{
						if (visited.count(closest_pid->GetId(i)) == 0)
						{
							next_pid = closest_pid->GetId(i);
							singleData->GetPoint(next_pid, tmp_point_location);
							current_cid = clocator->FindCell(tmp_point_location);
							isFindNei = true;
							break;
						}
					}
					if (isFindNei == false)
					{
						break;
					}
					//cout << "获取新的种子点" << endl;
					//处理next_pid
					current_cell = singleData->GetCell(current_cid);
					pids = current_cell->GetPointIds();

					singleData->GetPoint(next_pid, p);
					singleNormal->GetTuple(next_pid, n);
					pathNode node(next_pid, p, n, value);
					path.push_back(node);
					visiting.erase(next_pid);
					visited.insert(next_pid);

					for (int j = 0; j < pids->GetNumberOfIds(); j++)
					{
						if (next_pid != pids->GetId(j) && visited.count(next_pid) == 0)
						{
							next_pid = pids->GetId(j);
							break;
						}
					}
				}

			}
			visited.clear();
			visited_cell.clear();
			visiting.clear();
			index++;
			this->linkedPaths.push_back(path);  //将path加入到路径集合中，顺序按从低到高遍历
			path.clear();
		}
		//X轴模式处理
		else if (mode == 1)
		{
			//初始数据声明
			vtkPolyData* singleData = singlePath->GetOutput();
			singleData->BuildLinks();
			//cout << "该路径总点数:" << singleData->GetNumberOfPoints() << endl;

			vtkSmartPointer<vtkKdTreePointLocator> plocator = vtkSmartPointer<vtkKdTreePointLocator>::New();
			plocator->SetDataSet(singleData);
			plocator->BuildLocator();

			vtkSmartPointer<vtkCellLocator> clocator = vtkSmartPointer<vtkCellLocator>::New();
			clocator->SetDataSet(singleData);
			clocator->BuildLocator();

			vtkDoubleArray* singleNormal = static_cast<vtkDoubleArray*>(singleData->GetPointData()->GetNormals());
			//选取种子cell
			double* bound = singleData->GetBounds();
			double left_corner[3];
			left_corner[0] = bound[0];
			left_corner[1] = bound[2];
			left_corner[2] = bound[4];
			vtkIdType closestPid = plocator->FindClosestPoint(left_corner);
			vtkIdType seedCid = clocator->FindCell(singleData->GetPoint(closestPid));
			//从顶点出发双向往尽头游走
			set<vtkIdType> visiting_point;
			set<vtkIdType> visited_point;
			set<vtkIdType> visited_cell;
			set<vtkIdType> visiting_cell;
			for (vtkIdType i = 0; i < singleData->GetNumberOfPoints(); i++)
			{
				visiting_point.insert(i);
			}
			for (vtkIdType i = 0; i < singleData->GetNumberOfCells(); i++)
			{
				visiting_cell.insert(i);
			}
			bool isChangePath = false;
			//cout << "值：" << value << endl;
			while (visiting_cell.size() > 0)
			{
				//cout << "新一条路径处理" << endl;
				vtkIdType curCid = seedCid;
				//提取cell的两个顶点
				vtkIdList* ptIds = vtkIdList::New();
				singleData->GetCellPoints(curCid, ptIds);
				vtkIdType lpid = ptIds->GetId(0);
				vtkIdType rpid = ptIds->GetId(1);
				int ncs = 1;
				//左边方向
				while (ncs > 0)
				{
					//存储当前顶点
					double p[3];
					double n[3];
					singleData->GetPoint(lpid, p);
					singleNormal->GetTuple(lpid, n);
					pathNode node(lpid, p, n, value);
					path.push_front(node);
					visiting_point.erase(lpid);
					visited_point.insert(lpid);
					visited_cell.insert(curCid);
					visiting_cell.erase(curCid);
					//取出邻接顶点
					ncs = this->GetNeibourPointId(lpid, curCid, singleData);
				}
				//右边方向
				curCid = seedCid;
				ncs = 1;
				while (ncs > 0)
				{
					//存储当前顶点
					double p[3];
					double n[3];
					singleData->GetPoint(rpid, p);
					singleNormal->GetTuple(rpid, n);
					pathNode node(rpid, p, n, value);
					path.push_back(node);
					visiting_point.erase(rpid);
					visited_point.insert(rpid);
					visited_cell.insert(curCid);
					visiting_cell.erase(curCid);
					//取出邻接顶点
					ncs = this->GetNeibourPointId(rpid, curCid, singleData);
				}
				//存储当前路径，再切换路径，更改seed
				//存储路径
				//TODO:仍然会有个别的存错方向的问题，需要解决
				if (isChangePath == false && visiting_cell.size() > 0)
				{
					linkedPaths.push_front(path);
					//cout << "该路径顶点数: " << path.size() << endl;
				}
				else
				{
					linkedPaths.push_back(path);
					//cout << "该路径顶点数: " << path.size() << endl;
				}
				//取出新的seed
				if (visiting_cell.size() > 0)
				{
					seedCid = *(visiting_cell.begin());
					isChangePath = 1 - isChangePath;
					path.clear();
				}
				index++;
			}
			visited_cell.clear();
			visited_point.clear();
			visiting_cell.clear();
			visiting_point.clear();

		}
		//cout << "当前value:" << value << endl;
		//新的轴向模式处理算法
		else if (mode == 2)
		{
			
		}
		value += this->diameter;
		
	}
	//cout << "路径索引数：" << index << " 存入路径数量：" << linkedPaths.size() << endl;

	
	//在计算法向量前对路径进行重采样，单挑路径处理即可
	cout << "开始处理路径重采样" << endl;
	this->ResampleLinkedPaths();
	cout << "处理完路径重采样" << endl;
	//利用linkedpaths计算路径点的法向量
	this->ComputePathNormals();
	vtkPolyData* output = vtkPolyData::New();
	output = this->ConnectPath(mode);
	
	if (isPathVisualize)
	{
		output = this->SmoothLinkedPath();
	}
	this->pathCollection = paths;
	return output;
}

vtkPolyData* GeneratePathFilter::GeneratePolyFromLinkedPath(list<list<pathNode>> input, int mode)
{
	this->linkedPaths = input;
	return this->ConnectPath(mode);
	
}

double GeneratePathFilter::GetDiameter()
{
	return this->diameter;
}

vtkPolyDataCollection* GeneratePathFilter::GetPaths()
{
	return this->pathCollection;
}

void GeneratePathFilter::PrintLinkedPath()
{
	cout << "单条路径的数量: " << this->linkedPaths.size() << endl;
	int i = 1;
	for (auto iter = linkedPaths.cbegin(); iter != linkedPaths.cend(); iter++)
	{
		cout << "第" << i++ << "条路径的顶点信息： " << endl;
		cout << "路径点数：" << (*iter).size() << endl;
		for (auto p = (*iter).cbegin(); p != (*iter).cend(); p++)
		{
			if (p == (*iter).begin())
			{
				cout << "路径值： " << (*p).scalar << endl;
			}
			//cout << "顶点id: " << (*p).id << endl;
		}
	}
}

void GeneratePathFilter::PrintLinkedPath(int lines)
{
	cout << "单条路径的数量: " << this->linkedPaths.size() << endl;
	int i = 1;
	for (auto iter = linkedPaths.cbegin(); iter != linkedPaths.cend(); iter++)
	{
		cout << "第"<<i++<<"条路径的顶点信息： " << endl;
		for (auto p = (*iter).cbegin(); p != (*iter).cend(); p++)
		{
			if (p == (*iter).begin())
			{
				cout << "路径值： " << (*p).scalar << endl;
			}
			cout << "顶点id: " << (*p).id << endl;
		}
		if (i > lines)
			break;
	}
}

list<list<pathNode>> GeneratePathFilter::GetLinkedPaths()
{
	return this->linkedPaths;
}

vector<pathNode> GeneratePathFilter::GetPrintPath()
{
	return this->printpath;
}

void GeneratePathFilter::isVisualizeThePath(bool flag)
{
	this->isPathVisualize = flag;
}

double* GeneratePathFilter::GetContourRange()
{
	return this->contour.GetRange();
}

int GeneratePathFilter::GetNeibourPointId(vtkIdType& pid, vtkIdType& cid, vtkPolyData* data)
{
	vtkIdList* inpts = vtkIdList::New();
	inpts->InsertNextId(pid);
	vtkIdList* cids = vtkIdList::New();
	data->GetCellNeighbors(cid, inpts, cids);
	
	if (cids->GetNumberOfIds() == 0)
		return 0;

	vtkIdList* neipts = vtkIdList::New();
	vtkIdType tmpcid = cid;
	for (int i = 0; i < cids->GetNumberOfIds(); i++)
	{
		if (cids->GetId(i) != cid)
		{
			cid = cids->GetId(i);
			break;
		}
	}

	if (cid == tmpcid)
		return 0;

	vtkCell* cell = data->GetCell(cid);
	neipts = cell->GetPointIds();
	vtkIdType tmppid = pid;
	for (int i = 0; i < neipts->GetNumberOfIds(); i++)
	{
		if (pid != neipts->GetId(i))
		{
			pid = neipts->GetId(i);
			break;
		}
	}

	if (pid == tmppid)
		return 0;

	return cids->GetNumberOfIds();
}

vtkPolyData* GeneratePathFilter::SmoothLinkedPath()
{
	
	cout << "开始生成平滑路径" << endl;
	
	vtkPoints* ps = vtkPoints::New();
	for (auto iter = printpath.cbegin(); iter != printpath.cend(); iter++)
	{
		ps->InsertNextPoint((*iter).corrdinate);
	}

	//利用ps连接样条
	vtkNew<vtkKochanekSpline> xSpline;
	vtkNew<vtkKochanekSpline> ySpline;
	vtkNew<vtkKochanekSpline> zSpline;

	vtkNew<vtkParametricSpline> spline;
	spline->SetXSpline(xSpline);
	spline->SetYSpline(ySpline);
	spline->SetZSpline(zSpline);
	spline->SetPoints(ps);

	vtkParametricFunctionSource* functionSource = vtkParametricFunctionSource::New();
	functionSource->SetParametricFunction(spline);
	functionSource->SetUResolution(20 * ps->GetNumberOfPoints());
	functionSource->SetVResolution(20 * ps->GetNumberOfPoints());
	functionSource->SetWResolution(20 * ps->GetNumberOfPoints());
	functionSource->Update();
	vtkPolyData* out = functionSource->GetOutput();

	cout << "生成路径完毕" << endl;
	return out;
}

vtkPolyData* GeneratePathFilter::ConnectPath(int mode)
{
	int pid = 0;
	vtkMath* math;
	double p[3] = { 0,0,0 };
	if (mode == 1)  //处理X轴路径模式
	{
		this->SortLinkedPath();
		for (auto iter = linkedPaths.cbegin(); iter != linkedPaths.cend(); iter++)
		{
			auto begin = (*iter).front().corrdinate;
			auto end = (*iter).back().corrdinate;
			if (math->Distance2BetweenPoints(p, begin) < math->Distance2BetweenPoints(p, end))
			{

				for (auto i = (*iter).cbegin(); i != (*iter).cend(); i++)
				{
					auto point = (*i).corrdinate;
					auto normal = (*i).normal;
					auto scalar = (*i).scalar;
					pathNode node;
					node.id = pid++;
					node.corrdinate[0] = point[0];
					node.corrdinate[1] = point[1];
					node.corrdinate[2] = point[2];
					node.normal[0] = normal[0];
					node.normal[1] = normal[1];
					node.normal[2] = normal[2];
					node.scalar = scalar;
					this->printpath.push_back(node);

				}
				p[0] = (*iter).back().corrdinate[0];
				p[1] = (*iter).back().corrdinate[1];
				p[2] = (*iter).back().corrdinate[2];
			}
			else
			{
				for (auto i = (*iter).rbegin(); i != (*iter).rend(); i++)
				{
					auto point = (*i).corrdinate;
					auto normal = (*i).normal;
					auto scalar = (*i).scalar;
					pathNode node;
					node.id = pid++;
					node.corrdinate[0] = point[0];
					node.corrdinate[1] = point[1];
					node.corrdinate[2] = point[2];
					node.normal[0] = normal[0];
					node.normal[1] = normal[1];
					node.normal[2] = normal[2];
					node.scalar = scalar;
					this->printpath.push_back(node);
				}
				p[0] = (*iter).front().corrdinate[0];
				p[1] = (*iter).front().corrdinate[1];
				p[2] = (*iter).front().corrdinate[2];
			}
		}
	}
	else if (mode == 0)  //处理边界路径模式
	{
		this->SortLinkedPath();
		vtkMath* math;
		//遍历每一条路径
		for (auto iter = linkedPaths.cbegin(); iter != linkedPaths.cend(); iter++)
		{
			//找出当前路径中与参考点的最近点closest_id作为起点
			double closest_distance = 9999;
			double closest_normal[3];
			vtkIdType closest_id = -1;
			for (auto i = (*iter).cbegin(); i != (*iter).cend(); i++)
			{
				double distance = math->Distance2BetweenPoints(p, (*i).corrdinate);
				if (distance < closest_distance)
				{
					closest_distance = distance;
					closest_id = (*i).id;
				}
			}
			vector<pathNode> front;
			bool isFind = false;
			//遍历路径并存储
			for (auto i = (*iter).cbegin(); i != (*iter).cend(); i++)
			{
				if ((*i).id == closest_id)
				{
					isFind = true;
					p[0] = (*i).corrdinate[0]; //p点记录了当前路径的起点坐标
					p[1] = (*i).corrdinate[1];
					p[2] = (*i).corrdinate[2];
					closest_normal[0] = (*i).normal[0];
					closest_normal[1] = (*i).normal[1];
					closest_normal[2] = (*i).normal[2];
				}

				if (isFind == true)
				{
					auto point = (*i).corrdinate;
					auto normal = (*i).normal;
					auto scalar = (*i).scalar;
					pathNode node;
					node.id = pid++;
					node.corrdinate[0] = point[0];
					node.corrdinate[1] = point[1];
					node.corrdinate[2] = point[2];
					node.normal[0] = normal[0];
					node.normal[1] = normal[1];
					node.normal[2] = normal[2];
					node.scalar = scalar;
					this->printpath.push_back(node);
				}
				else if (isFind == false)
				{
					front.push_back((*i));
				}
			}
			for (auto i = front.cbegin(); i != front.cend(); i++)
			{
				auto point = (*i).corrdinate;
				auto normal = (*i).normal;
				auto scalar = (*i).scalar;
				pathNode node;
				node.id = pid++;
				node.corrdinate[0] = point[0];
				node.corrdinate[1] = point[1];
				node.corrdinate[2] = point[2];
				node.normal[0] = normal[0];
				node.normal[1] = normal[1];
				node.normal[2] = normal[2];
				node.scalar = scalar;
				this->printpath.push_back(node);
			}
			if (!front.empty())
			{
				//补充起点与终点间的空隙，起点是p坐标，终点是front的最后一点
				auto end_point = front.back().corrdinate;
				auto end_normal = front.back().normal;
				double interpolate_scalar = front.back().scalar;
				//如果距离大于等于直径就要插值
				double dist = sqrt(math->Distance2BetweenPoints(p, end_point));
				if (dist >= this->diameter)
				{
					double alpha = (dist - this->diameter / 2) / dist;
					double interpolate_point[3];
					interpolate_point[0] = end_point[0] + alpha * (p[0] - end_point[0]);
					interpolate_point[1] = end_point[1] + alpha * (p[1] - end_point[1]);
					interpolate_point[2] = end_point[2] + alpha * (p[2] - end_point[2]);
					double interpolate_normal[3];
					interpolate_normal[0] = alpha * closest_normal[0] + (1 - alpha) * end_normal[0];
					interpolate_normal[1] = alpha * closest_normal[1] + (1 - alpha) * end_normal[1];
					interpolate_normal[2] = alpha * closest_normal[2] + (1 - alpha) * end_normal[2];
					//插值
					pathNode node;
					node.id = pid++;
					node.corrdinate[0] = interpolate_point[0];
					node.corrdinate[1] = interpolate_point[1];
					node.corrdinate[2] = interpolate_point[2];
					node.normal[0] = closest_normal[0];
					node.normal[1] = closest_normal[1];
					node.normal[2] = closest_normal[2];
					node.scalar = interpolate_scalar;
					this->printpath.push_back(node);
				}
			}
		}
	}

	//根据处理好的有序路径信息，连接成polyData用于可视乎输出，要求：包含标量和法向量属性
	vtkDoubleArray* scalarAttributes = vtkDoubleArray::New();
	scalarAttributes->SetNumberOfComponents(1);
	scalarAttributes->SetName("Scalar");
	
	vtkDoubleArray* normalAttributes = vtkDoubleArray::New();
	normalAttributes->SetNumberOfComponents(3);
	normalAttributes->SetName("Normal");


	vtkPoints* points = vtkPoints::New();
	vtkCellArray* cells = vtkCellArray::New();

	//遍历printpoints的信息组织数据
	for (int i = 0; i < this->printpath.size(); i++)
	{
		points->InsertNextPoint(printpath[i].corrdinate);
		normalAttributes->InsertNextTuple(printpath[i].normal);
		scalarAttributes->InsertNextValue(printpath[i].scalar);
	}
	
	for (int i = 0; i < points->GetNumberOfPoints() - 1; i++)
	{
		vtkLine* line = vtkLine::New();
		line->GetPointIds()->SetId(0, i);
		line->GetPointIds()->SetId(1, i + 1); //TODO:临界处理
		cells->InsertNextCell(line);
	}

	vtkPolyData* linesData = vtkPolyData::New();
	linesData->SetPoints(points);
	linesData->SetLines(cells);
	linesData->GetPointData()->SetNormals(normalAttributes);
	linesData->GetPointData()->SetScalars(scalarAttributes);

	this->printpathPolyData = linesData;
	return linesData;
}

void GeneratePathFilter::SortLinkedPath()
{
	//将路径集合使用vector改存为二维数组，方便随机存取
	vector<vector<pathNode>> paths;
	for (auto iter = linkedPaths.begin(); iter != linkedPaths.end(); iter++)
	{
		vector<pathNode> path;
		for (auto j = (*iter).begin(); j != (*iter).end(); j++)
		{
			path.push_back(*j);
		}
		paths.push_back(path);
	}
	int method = 2;
	//遍历每条路径根据路径之间距离排序
	//方案1：计算第一条路径距离每条路径最近距离，存入数组，再对数组排序，再将结果路径按数组顺序存入linkedpath
	if (method == 1)
	{
		vector<double> sort;
		sort.push_back(0);
		vector<pathNode> base = paths[0];
		for (int i = 1; i < paths.size(); i++)
		{
			vector<pathNode> object = paths[i];
			//（1）取第一条路径的中心来计算最近最远
			//（2）更准确，计算路径点对之间的最短值
			double distance = this->DistanceBetweenPath(base, object);
			sort.push_back(distance);
		}
		//根据路径距离数组重新组织linkedpath
		linkedPaths.clear();
		for (int i = 0; i < sort.size(); i++)  //遍历路径编号，访问对应的距离
		{
			int index = -1;
			double min = FLT_MAX;
			for (int j = 0; j < sort.size(); j++)
			{
				if (min > sort[j])
				{
					index = j;
					min = sort[j];
				}
			}
			if (index == -1)
			{
				break;
			}
			sort[index] = FLT_MAX;
			//将index索引路径存入linkedPaths中
			vector<pathNode> path = paths[index];
			list<pathNode> link;
			for (int j = 0; j < path.size(); j++)
			{
				link.push_back(path[j]);
			}
			if (link.size() > 5)
			{
				this->linkedPaths.push_back(link);
			}
		}
	}
	//方案2：推进地找，不断地找距离当前路径最近的路径，按顺序存入linkedpath中
	//TODO:提示vector超出遍历范围，需要DeBug
	if (method == 2)
	{
		vector<int> sort;
		set<int> visited; //利用set记录已经访问过的，只处理未访问的路径
		int num = paths.size();
		int index = 0;
		auto base = paths[0];
		while (index < num)
		{
			int flag = -1;
			double min = VTK_DOUBLE_MAX;

			for (int i = 0; i < paths.size(); i++)
			{
				if (visited.count(i) > 0 || paths[i].size() < 2)		//原来是5，现在改为3
				{
					continue;
				}
				//计算两路径之间的最值，找出最小值
				double distance = this->DistanceBetweenPath(base, paths[i]);
				if (min > distance)
				{
					flag = i;
					min = distance;
				}
			}
			//根据最小值记录路径编号，记录为脏数据
			if (flag >= 0)
			{
				sort.push_back(flag);
				base = paths[flag];
				visited.insert(flag);
			}
			index++;
		}
		//根据sort的编号排序存入数据
		linkedPaths.clear();
		for (int i = 0; i < sort.size(); i++)
		{
			list<pathNode> link;
			int id = sort[i];
			if (id < 0)
			{
				continue;
			}
			auto path = paths[id];
			for (int j = 0; j < path.size(); j++)
			{
				link.push_back(path[j]);
			}
			if (link.size() > 4)
			{
				this->linkedPaths.push_back(link);
			}
		}
	}

}

double GeneratePathFilter::DistanceBetweenPath(vector<pathNode> base, vector<pathNode> object)
{
	vtkMath* math;
	double min = VTK_DOUBLE_MAX;
	//只需要不断计算找出最小值，不需要知道是哪两个点对
	for (int i = 0; i < base.size(); i++)
	{
		double* a = base[i].corrdinate;
		for (int j = 0; j < object.size(); j++)
		{
			double* b = object[j].corrdinate;
			double distance = math->Distance2BetweenPoints(a, b);
			if (min > distance)
			{
				min = distance;
			}
		}
	}

	return min;
}

void GeneratePathFilter::ComputePathNormals()
{
	vtkMath* math;
	//用来参考的法向量计算
	vtkPolyData* ref = this->contour.GetPolyData();
	ref->BuildLinks();
	//计算法向量
	vtkPolyDataNormals* normalsFilter = vtkPolyDataNormals::New();
	normalsFilter->SetInputData(ref);
	normalsFilter->SetComputePointNormals(true);
	normalsFilter->SetComputeCellNormals(true);
	normalsFilter->SetAutoOrientNormals(true);
	normalsFilter->Update();
	vtkDataArray* normals =normalsFilter->GetOutput()->GetCellData()->GetNormals();
	vtkDataArray* pnormals = normalsFilter->GetOutput()->GetPointData()->GetNormals();
	//初始化定位器
	vtkCellLocator* cellLocator = vtkCellLocator::New();
	cellLocator->SetDataSet(ref);
	cellLocator->BuildLocator();
	vtkKdTreePointLocator* pointLocator = vtkKdTreePointLocator::New();
	pointLocator->SetDataSet(ref);
	pointLocator->BuildLocator();
	//逐条路径遍历处理
	for (auto iter = linkedPaths.begin(); iter != linkedPaths.end(); iter++)
	{
		//遍历路径的每个顶点
		for (auto i = (*iter).begin(); i != (*iter).end(); i++)
		{
			auto p = (*i).corrdinate;
			vtkIdType clspid = pointLocator->FindClosestPoint(p);
			double clsp[3];
			ref->GetPoint(clspid, clsp);
			vtkIdType cid = cellLocator->FindCell(clsp);
			if (cid == -1)
			{
				double* pnormal = pnormals->GetTuple3(clspid);
				(*i).normal[0] = pnormal[0];
				(*i).normal[1] = pnormal[1];
				(*i).normal[2] = pnormal[2];
				continue;
			}
			vtkIdList* pids = vtkIdList::New();
			ref->GetCellPoints(cid, pids);
			vtkIdList* neicids = vtkIdList::New();
			ref->GetCellNeighbors(cid, pids, neicids);
			double* normal = normals->GetTuple3(cid);
			for (int j = 0; j < neicids->GetNumberOfIds(); j++)
			{
				vtkIdType neicid = neicids->GetId(j);
				double *neinormal = normals->GetTuple3(neicid);
				math->Add(normal, neinormal, normal);
			}
			math->MultiplyScalar(normal, 1 / (neicids->GetNumberOfIds() + 1));

			(*i).normal[0] = normal[0];
			(*i).normal[1] = normal[1];
			(*i).normal[2] = normal[2];
		}

	}
	
}

#define RESAMPLE_BY_POINTCOUNT
void GeneratePathFilter::ResampleLinkedPaths()
{
	//逐路径处理
#ifdef RESAMPLE_BY_LENGTH
	for (auto iter = linkedPaths.begin(); iter != linkedPaths.end(); iter++)
	{
		//初始化拓扑数据
		vtkPoints* points = vtkPoints::New();
		vtkCellArray* cells = vtkCellArray::New();
		double scalar = (*iter).front().scalar;
		//存储路径顶点信息
		for (auto i = (*iter).begin(); i != (*iter).end(); i++)
		{
			points->InsertNextPoint((*i).corrdinate);
		}
		//构建拓扑信息
		for (int i = 0; i < points->GetNumberOfPoints() - 1; i++)
		{
			vtkLine* line = vtkLine::New();
			line->GetPointIds()->SetId(0, i);
			line->GetPointIds()->SetId(1, i + 1); 
			cells->InsertNextCell(line);
		}
		//构建连线
		vtkPolyData* linesData = vtkPolyData::New();
		linesData->SetPoints(points);
		linesData->SetLines(cells);
		//连线重采样
		vtkNew<vtkKochanekSpline> spline;
		vtkSplineFilter* splineFilter = vtkSplineFilter::New();
		splineFilter->SetInputData(linesData);
		//splineFilter->SetSpline(spline);
		splineFilter->SetSubdivideToLength();
		splineFilter->SetLength(this->diameter);
		splineFilter->Update();
		vtkTriangleFilter* tri = vtkTriangleFilter::New();
		tri->SetInputData(splineFilter->GetOutput());
		tri->Update();
		vtkPolyData* resample = tri->GetOutput();
		//将重采样的顶点结果重新存入linkedPaths
		int index = 0;
		list<pathNode> resamplePath;
		//取出第一个点，沿着遍历方向计算点之间距离，仅仅加入超过直径的点，剔除过密点
		double base[3];
		vtkMath* math;
		for (int i = 0; i < resample->GetNumberOfPoints(); i++)
		{
			if (i == 0) //初始化base点
			{
				resample->GetPoint(i, base);
			}
			else //计算点对之间距离，判断加入或剔除
			{
				double ref[3];
				resample->GetPoint(i, ref);
				double dist = sqrt(math->Distance2BetweenPoints(base, ref));
				if (dist < diameter && i != resamplePoints->GetNumberOfPoints() - 1)
				{
					continue;
				}
			}
			pathNode node;
			node.id = index++;
			resample->GetPoint(i, node.corrdinate);
			resample->GetPoint(i, base);
			node.scalar = scalar;
			resamplePath.push_back(node);
		}
		*iter = resamplePath;
	}
#endif

	//TODO:需要自适应地改变角度间隔
#ifdef RESAMPLE_BY_ANGLE

	vtkSmartPointer<vtkPlaneSource> plane = vtkSmartPointer<vtkPlaneSource>::New();
	plane->SetOrigin(0, 0, 0);
	plane->SetPoint1(70, 0, 0);
	plane->SetPoint2(0, 0, 70);
	plane->SetCenter(35, 0, 35);
	plane->SetNormal(0, 1, 0);
	plane->Update();
	vtkPolyData* planeData = plane->GetOutput();
	vector<vtkPolyData*> collection;
	double angle = 0;
	double delta = 5;
	while (angle < 360)
	{
		vtkSmartPointer<vtkTransform> trans = vtkSmartPointer<vtkTransform>::New();
		trans->RotateZ(delta);
		trans->Update();

		vtkSmartPointer<vtkTransformPolyDataFilter> transform = vtkSmartPointer<vtkTransformPolyDataFilter>::New();
		transform->SetInputData(planeData);
		transform->SetTransform(trans);
		transform->Update();
		planeData->DeepCopy(transform->GetOutput());
		collection.push_back(planeData);

		angle += delta;
	}
	
	for (auto iter = linkedPaths.begin(); iter != linkedPaths.end(); iter++)
	{
		//提取路径顶点
		vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
		double scalar = (*iter).front().scalar;
		for (auto i = (*iter).begin(); i != (*iter).end(); i++)
		{
			points->InsertNextPoint((*i).corrdinate);
		}
		//遍历线段和面，寻找交点
		int index = 0;
		list<pathNode> resamplePath;
		vtkSmartPointer<vtkPoints> resamplePoints = vtkSmartPointer<vtkPoints>::New();
		for (int j = 0; j < collection.size(); j++)
		{
			vtkSmartPointer<vtkOBBTree> tree =
				vtkSmartPointer<vtkOBBTree>::New();
			tree->SetDataSet(collection[j]);
			tree->BuildLocator();
			
			for (int i = 0; i < points->GetNumberOfPoints() - 1; i++)
			{
				double p1[3];
				double p2[3];
				double tolerance = 0.001;
				double t;
				double x[3];
				double pcoords[3];
				int subId;
				points->GetPoint(i, p1);
				points->GetPoint(i + 1, p2);
				tree->IntersectWithLine(p1, p2, tolerance, t, x, pcoords, subId);
				resamplePoints->InsertNextPoint(x);
			}
		}
		for (int i = 0; i < resamplePoints->GetNumberOfPoints(); i++)
		{
			
			//保存交点坐标进入新的路径结果中
			pathNode node;
			node.id = index++;
			resamplePoints->GetPoint(i, node.corrdinate);
			node.scalar = scalar;
			resamplePath.push_back(node);
		}
		*iter = resamplePath;
		//计算法向量，怎么算还要研究
	}
#endif

#ifdef RESAMPLE_BY_POINTCOUNT
	for (auto iter = linkedPaths.begin(); iter != linkedPaths.end(); iter++)
	{
		//提取路径顶点
		vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
		double scalar = (*iter).front().scalar;
		for (auto i = (*iter).begin(); i != (*iter).end(); i++)
		{
			points->InsertNextPoint((*i).corrdinate);
		}
		//遍历线段和面，寻找交点
		int index = 0;
		list<pathNode> resamplePath;
		vtkSmartPointer<vtkPoints> resamplePoints = vtkSmartPointer<vtkPoints>::New();

		vtkNew<vtkSCurveSpline> xSpline;
		vtkNew<vtkSCurveSpline> ySpline;
		vtkNew<vtkSCurveSpline> zSpline;

		vtkNew<vtkParametricSpline> spline;
		spline->SetXSpline(xSpline);
		spline->SetYSpline(ySpline);
		spline->SetZSpline(zSpline);
		spline->SetPoints(points);

		int nps = points->GetNumberOfPoints();
		/*nps = nps - 1 > 0 ? nps - 1 : nps;*/
		double step = 1.0 / nps;
		
		for (int i = 0; i <= nps; i++)
		{
			double u[3] = { i * step,0,0 }, p[3];
			spline->Evaluate(u, p, NULL);
			resamplePoints->InsertNextPoint(p);
		}

		double base[3];
		vtkMath* math;
		for (int i = 0; i < resamplePoints->GetNumberOfPoints(); i++)
		{
			if (i == 0) //初始化base点
			{
				resamplePoints->GetPoint(i, base);
			}
			else //计算点对之间距离，判断加入或剔除
			{
				double ref[3];
				resamplePoints->GetPoint(i, ref);
				double dist = sqrt(math->Distance2BetweenPoints(base, ref));
				if (dist < diameter && i != resamplePoints->GetNumberOfPoints()-1)
				{
					continue;
				}
			}
			//保存交点坐标进入新的路径结果中
			pathNode node;
			node.id = index++;
			resamplePoints->GetPoint(i, node.corrdinate);
			resamplePoints->GetPoint(i, base);
			node.scalar = scalar;
			resamplePath.push_back(node);
		}
		
		*iter = resamplePath;
	}

	
#endif

}

vtkPolyData* GeneratePathFilter::GetPrintPathPolyData()
{
	return this->printpathPolyData;
}

