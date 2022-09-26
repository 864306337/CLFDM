#include "ConnectPointsToLine.h"

ConnectPointsToLine::ConnectPointsToLine()
{
	this->pts = vtkPoints::New();
	this->npts = 0;
	this->polyData = vtkPolyData::New();
}

vtkPolyData* ConnectPointsToLine::Connect(vtkPoints* input)
{
	this->pts = input;
	this->npts = pts->GetNumberOfPoints();
	//构建脏数据位示图和点顺序缓存
	int* flag = new int[this->npts];
	for (int i = 0; i < this->npts; i++)
	{
		flag[i] = 0;
	}
	
	vtkIdTypeArray* order = vtkIdTypeArray::New();
	order->SetNumberOfTuples(this->npts);
	order->SetNumberOfComponents(1);

	vtkKdTree* kdtree = vtkKdTree::New();
	kdtree->BuildLocatorFromPoints(input);
	
	//取出起始点
	double *p = pts->GetPoint(0);
	order->Initialize();
	order->InsertNextValue(0);
	//从起始点出发遍历点集获取ID顺序
	vtkIdType index = kdtree->FindPoint(p);
	flag[index] = 1;
	vtkIdType i = 0;
	while (i < this->npts-1)
	{
		//找出离当前点p最近的两个点ID 
		vtkIdType k = 20;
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
		p = this->pts->GetPoint(index);
		i++;
	}
	//遍历order缓存，将点连接成线
	vtkPolyLine* line = vtkPolyLine::New();
	line->GetPointIds()->SetNumberOfIds(this->npts);
	for (int i = 0; i < this->npts-1 ; i++)
	{
		vtkIdType target = order->GetTuple1(i);
		line->GetPointIds()->SetId(i, target);
	}
	line->GetPointIds()->SetId(this->npts - 1, order->GetTuple1(0));
	//将line定义为Cell
	vtkCellArray* cells = vtkCellArray::New();
	cells->InsertNextCell(line);
	
	this->polyData->SetPoints(this->pts);
	this->polyData->SetLines(cells);
	return this->polyData;
}

vtkPolyData* ConnectPointsToLine::Connect(vtkPolyData* input)
{
	return this->Connect(input->GetPoints());
}

vtkPolyData* ConnectPointsToLine::GetOutputData()
{
	return this->polyData;
}

