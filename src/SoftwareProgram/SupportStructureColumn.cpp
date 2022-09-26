#include "SupportStructureColumn.h"

SupportStructureColumn::SupportStructureColumn()
{
}

void SupportStructureColumn::GenerateSupportStructure()
{
	//找出path中用来做样本的点，记录下来并存储
	vector<SNode> supportNodes;
	set<vtkIdType> deleted;
	vector<vtkIdType> used;
	//遍历所有顶点
	if (path != nullptr)
	{
		vtkKdTreePointLocator* kdtree = vtkKdTreePointLocator::New();
		kdtree->SetDataSet(path);
		kdtree->BuildLocator();
		kdtree->Update();
		for (vtkIdType id = 0; id < path->GetNumberOfPoints(); id++)
		{
			if (deleted.count(id) > 0)//查看当前点是否被删除
			{
				continue;
			}
			else //将点标记为有用点
			{
				used.push_back(id);
			}
			//取出未删除点，记录其半径以内的顶点用于剔除
			double p[3];
			path->GetPoint(id, p);
			vtkIdList* result = vtkIdList::New();
			kdtree->FindPointsWithinRadius(density, p, result);   //这里的半径决定了柱子之间的密度
			for (vtkIdType i = 0; i < result->GetNumberOfIds(); i++)
			{
				deleted.insert(result->GetId(i));
			}
		}
		//遍历有用点生成支撑结构信息
		for (int i = 0; i < used.size(); i++)
		{
			vtkIdType id = used[i];
			double p[3];
			path->GetPoint(id, p);
			SNode node;
			node.target[0] = p[0];
			node.target[1] = p[1];
			node.target[2] = p[2];
			node.origin[0] = p[0];
			node.origin[1] = p[1];
			node.origin[2] = 0;
			supportNodes.push_back(node);
		}
	}
	else if (path == nullptr && paths != nullptr)  //TODO：需要调整邻接更优
	{
		//遍历每条路径
		paths->InitTraversal();
		for (int i = 0; i < paths->GetNumberOfItems(); i++)
		{
			//清空缓存
			used.clear();
			deleted.clear();
			//取出路径
			vtkSmartPointer<vtkPolyData> cur = paths->GetNextItem();
			vtkSmartPointer<vtkKdTreePointLocator> kdtree = vtkSmartPointer<vtkKdTreePointLocator>::New();
			kdtree->SetDataSet(cur);
			kdtree->BuildLocator();
			kdtree->Update();
			//遍历当前路径顶点
			for (vtkIdType id = 0; id < cur->GetNumberOfPoints(); id++)
			{
				if (deleted.count(id) > 0)//查看当前点是否被删除
				{
					continue;
				}
				else //将点标记为有用点
				{
					used.push_back(id);
				}
				//取出未删除点，记录其半径以内的顶点用于剔除
				double p[3];
				cur->GetPoint(id, p);
				vtkIdList* result = vtkIdList::New();
				kdtree->FindPointsWithinRadius(density, p, result);   //这里的半径决定了柱子之间的密度
				for (vtkIdType i = 0; i < result->GetNumberOfIds(); i++)
				{
					deleted.insert(result->GetId(i));
				}
			}
			//遍历有用点生成支撑结构信息
			for (int i = 0; i < used.size(); i++)
			{
				vtkIdType id = used[i];
				double p[3];
				cur->GetPoint(id, p);
				SNode node;
				node.target[0] = p[0];
				node.target[1] = p[1];
				node.target[2] = p[2];
				node.origin[0] = p[0];
				node.origin[1] = p[1];
				node.origin[2] = 0;
				supportNodes.push_back(node);
			}
		}
	}
	else if (path == nullptr && paths == nullptr)  //TODO:采用顺序推进式寻找采样点
	{
		vtkMath* math;
		double acc = 0;  //计算路径间距累积
		int index = 0;
		//取出顺序路径
		auto linkedPaths = this->pathFilter->GetLinkedPaths();
		//遍历每一条路径
		for (auto iter = linkedPaths.begin(); iter != linkedPaths.end(); iter++)
		{
			//当前路径在已经生成支柱的可支撑范围内，跳过路径
			if (acc < topRadius)
			{
				acc += pathFilter->GetDiameter();
				continue;
			}
			else
			{
				acc = 0;  //归零重新累积
				index++;  //表示新一条路径点要用来采样
			}
			
			auto i = (*iter).begin();  //记录初始点
			//路径起点端存入支撑点
			double *p = (*i).corrdinate;
			SNode bnode;
			bnode.target[0] = p[0];
			bnode.target[1] = p[1];
			bnode.target[2] = p[2];
			bnode.origin[0] = p[0];
			bnode.origin[1] = p[1];
			bnode.origin[2] = 0;
			supportNodes.push_back(bnode);
			//实现奇数偶数排,让初始点移动半个距离
			if (index % 2 == 1)
			{
				//寻找出离初始点为密度一半的点，作为新的初始点并存起来
				for (auto j = (*iter).begin(); j != (*iter).end(); j++)
				{
					double dist = sqrt(math->Distance2BetweenPoints((*i).corrdinate, (*j).corrdinate));
					if (dist < density / 2)
					{
						continue;
					}
					double* q = (*j).corrdinate;
					SNode tnode;
					tnode.target[0] = q[0];
					tnode.target[1] = q[1];
					tnode.target[2] = q[2];
					tnode.origin[0] = q[0];
					tnode.origin[1] = q[1];
					tnode.origin[2] = 0;
					supportNodes.push_back(tnode);
					i = j;
					break;
				}
			}
			//处理路径的每个顶点
			for (auto j = i; j != (*iter).end(); j++)
			{
				double dist = sqrt(math->Distance2BetweenPoints((*i).corrdinate, (*j).corrdinate));
				if (dist < density)
				{
					continue;
				}
				//当前点存入支撑点
				double* q = (*j).corrdinate;
				SNode snode;
				snode.target[0] = q[0];
				snode.target[1] = q[1];
				snode.target[2] = q[2];
				snode.origin[0] = q[0];
				snode.origin[1] = q[1];
				snode.origin[2] = 0;
				supportNodes.push_back(snode);
				i = j;
			}
			//路径终点端存入
			auto endNode = (*iter).back();
			double* q = endNode.corrdinate;
			SNode enode;
			enode.target[0] = q[0];
			enode.target[1] = q[1];
			enode.target[2] = q[2];
			enode.origin[0] = q[0];
			enode.origin[1] = q[1];
			enode.origin[2] = 0;
			supportNodes.push_back(enode);
		}
	}
	//过滤支撑结构
	vtkAppendPolyData* append = vtkAppendPolyData::New();
	vector<int> located;
	vtkMath* math;
	for (int i = 0; i < supportNodes.size(); i++)
	{
		bool flag = false;
		for (int j = 0; j < located.size(); j++)
		{
			double dist = sqrt(math->Distance2BetweenPoints(supportNodes[i].origin, supportNodes[located[j]].origin));
			if (dist < topRadius)
			{
				flag = true;
				break;
			}
		}
		if (flag)
		{
			located.push_back(i);
			continue;
		}
		else
		{
			located.push_back(i);
		}
	}
	//生成柱状支撑结构
	for (int id = 0; id < located.size(); id++)
	{
		int i = located[id];
		if (supportNodes[i].target[2] > height)
		{
			vtkSmartPointer<vtkLineSource> line = vtkSmartPointer<vtkLineSource>::New();
			line->SetPoint1(supportNodes[i].origin);
			line->SetPoint2(supportNodes[i].target[0],
				supportNodes[i].target[1],
				supportNodes[i].target[2] - height);
			line->Update();

			double rad;
			vtkSmartPointer<vtkTupleInterpolator> interpolatedRadius =
				vtkSmartPointer<vtkTupleInterpolator>::New();
			interpolatedRadius->SetInterpolationTypeToLinear();
			interpolatedRadius->SetNumberOfComponents(1);
			rad = bottomRadius; interpolatedRadius->AddTuple(0, &rad);
			rad = topRadius; interpolatedRadius->AddTuple(1, &rad);

			int n = line->GetOutput()->GetNumberOfPoints();
			vtkSmartPointer<vtkDoubleArray> radius = vtkSmartPointer<vtkDoubleArray>::New();
			radius->SetNumberOfTuples(n);
			radius->SetNumberOfComponents(1);
			radius->SetName("radius");
			double tMin = interpolatedRadius->GetMinimumT();
			double tMax = interpolatedRadius->GetMaximumT();
			double r;
			for (int i = 0; i < n; ++i)
			{
				double t = (tMax - tMin) / (n - 1) * i + tMin;
				interpolatedRadius->InterpolateTuple(t, &r);
				radius->SetTuple1(i, r);
			}

			vtkSmartPointer<vtkPolyData> tubeData = vtkSmartPointer<vtkPolyData>::New();
			tubeData = line->GetOutput();
			tubeData->GetPointData()->AddArray(radius);
			tubeData->GetPointData()->SetActiveScalars("radius");

			vtkSmartPointer<vtkTubeFilter> tube = vtkSmartPointer<vtkTubeFilter>::New();
			tube->SetInputData(tubeData);
			//tube->SetRadius(1.0);
			tube->SetVaryRadiusToVaryRadiusByAbsoluteScalar();
			tube->SetNumberOfSides(sides);
			tube->CappingOff();
			tube->Update();
			append->AddInputData(tube->GetOutput());


			vtkSmartPointer<vtkConeSource> cone = vtkSmartPointer<vtkConeSource>::New();
			cone->SetCenter(supportNodes[i].target[0],
				supportNodes[i].target[1],
				supportNodes[i].target[2] + height);
			cone->SetHeight(height * 4);
			cone->SetRadius(topRadius);
			cone->SetDirection(0, 0, 1);
			cone->SetResolution(sides);
			cone->SetCapping(false);
			cone->Update();
			append->AddInputData(cone->GetOutput());
		}
		else
		{
			double center = supportNodes[i].target[2];
			vtkSmartPointer<vtkConeSource> cone = vtkSmartPointer<vtkConeSource>::New();
			cone->SetCenter(supportNodes[i].target[0],
				supportNodes[i].target[1],
				center);
			cone->SetHeight(center * 2);
			cone->SetRadius(topRadius* (center / height));
			cone->SetDirection(0, 0, 1);
			cone->SetResolution(sides);
			cone->SetCapping(false);
			cone->Update();
			append->AddInputData(cone->GetOutput());
		}
	}
	append->Update();
	//切割获得最终的模型
	supportStructure = u->ClipByUsingVTK(append->GetOutput(), layer);

}

void SupportStructureColumn::SetDensity(double input)
{
	this->density = input;
}

double SupportStructureColumn::GetDensity()
{
	return this->density;
}

void SupportStructureColumn::SetHeight(double input)
{
	this->height = input;
}

double SupportStructureColumn::GetHeight()
{
	return this->height;
}

void SupportStructureColumn::SetTopRadius(double input)
{
	this->topRadius = input;
}

double SupportStructureColumn::GetTopRadius()
{
	return this->topRadius;
}

void SupportStructureColumn::SetBottomRadius(double input)
{
	this->bottomRadius = input;
}

double SupportStructureColumn::GetBottomRadius()
{
	return this->bottomRadius;
}

void SupportStructureColumn::SetColumnSides(int input)
{
	this->sides = input;
}

int SupportStructureColumn::GetColumnSides()
{
	return this->sides;
}

void SupportStructureColumn::SetPaths(vtkPolyDataCollection *input)
{
	this->paths = input;
	this->path = nullptr;
}

vtkPolyDataCollection* SupportStructureColumn::GetPaths()
{
	return this->paths;
}

void SupportStructureColumn::SetSortedPath(GeneratePathFilter* input)
{
	this->pathFilter = input;
	this->path = nullptr;
	this->paths = nullptr;
}
