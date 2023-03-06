#include "PolyDataStorage.h"

void PolyDataStorage::SetPolyData(vtkPolyData* input)
{
	polyData = input;
}

vtkPolyData* PolyDataStorage::GetPolyData()
{
	return polyData;
}


void PolyDataStorage::SetPolyDataCollection(vtkPolyDataCollection* input)
{
	polyDataCollection = input;
}

vtkPolyDataCollection* PolyDataStorage::GetPolyDataCollection()
{
	return polyDataCollection;
}



void PolyDataStorage::SetPolyDataVector(vector<vtkPolyData*> input)
{
	polyDataVector = input;
}

vector<vtkPolyData*> PolyDataStorage::GetPolyDataVector()
{
	return polyDataVector;
}

void PolyDataStorage::SetCurveLayers(vtkPolyDataCollection* input)
{
	curveLayers = input;
	SetPolyDataCollection(input);
}

vtkPolyDataCollection* PolyDataStorage::GetCurveLayers()
{
	if (!curveLayers)
	{
		return nullptr;
	}
	curveLayers->InitTraversal();
	return curveLayers;
}

void PolyDataStorage::SetInputPolyData(vtkPolyData* input)
{
	inputPolyData = input;
	SetPolyData(input);
}

vtkPolyData* PolyDataStorage::GetInputPolyData()
{
	return inputPolyData;
}

void PolyDataStorage::SetCurvePaths(vector<vtkPolyData*> input)
{
	curvePaths = input;
	SetPolyDataVector(input);
}

vector<vtkPolyData*> PolyDataStorage::GetCurvePaths()
{
	return curvePaths;
}

void PolyDataStorage::SetCurveData(vector<vector<pathNode>> data)
{
	curveData = data;
}

vector<vector<pathNode>> PolyDataStorage::GetCurveData()
{
	return curveData;
}

void PolyDataStorage::SetSupportStructure(vtkPolyData* input)
{
	supportStructure = input;
}

vtkPolyData* PolyDataStorage::GetSupportStructure()
{
	return supportStructure;
}

void PolyDataStorage::SetSupportSlice(vtkPolyData* input)
{
	supportSlice = input;
}

vtkPolyData* PolyDataStorage::GetSupportSlice()
{
	return supportSlice;
}

void PolyDataStorage::SetPlaneData(vector<vector<vector<PlaneNode>>> data)
{
	planeData = data;
}

vector<vector<vector<PlaneNode>>> PolyDataStorage::GetPlaneData()
{
	return planeData;
}

void PolyDataStorage::SetGcodeModel(vtkSmartPointer<vtkPolyData> data)
{
	gcodeModel = data;
}

vtkSmartPointer<vtkPolyData> PolyDataStorage::GetGcodeModel()
{
	return gcodeModel;
}

void PolyDataStorage::Add(vtkPolyData* polydata)
{
	//数据清理(配合Undo和Redo)
	if (curPointer > -1 && curPointer != (totalData - 1))
	{
		for (int i = totalData - 1; i > curPointer; i--)
		{
			polyDataContainer.pop_back();
		}
		totalData = curPointer + 1;
	}
	//数据存储
	polyDataContainer.push_back(polydata);
	//更新索引
	totalData++;
	curPointer = totalData - 1;
}

void PolyDataStorage::Add(vtkPolyDataCollection* collection)
{
	polyDataCollecitonContainer.push_back(collection);
}

void PolyDataStorage::Add(vector<vtkPolyData*> vectors)
{
	vectorContainer.push_back(vectors);
}

void PolyDataStorage::Undo()
{
	curPointer = curPointer - 1;
	if (curPointer < 0) { curPointer = 0; }
}

void PolyDataStorage::Redo()
{
	curPointer = curPointer + 1;
	if (curPointer >= totalData) { curPointer = totalData - 1; }
}

void PolyDataStorage::Reload()
{
	if (polyDataContainer.size() > 1)
	{
		polyDataContainer.erase(polyDataContainer.begin() + 1, polyDataContainer.end());
		totalData = 1;
		curPointer = 0;
	}
}

void PolyDataStorage::Init()
{
	totalData = 0; curPointer = -1;
	//清空渲染数据缓存
	vector<vtkPolyData*>().swap(polyDataContainer);
	//清空曲面切片数据
	if (curveLayers != nullptr)
	{
		curveLayers->Delete();
	}
	
	//清空路径数据
	vector<vtkPolyData*>().swap(curvePaths);
	//清空曲面路径数据
	vector<vector<pathNode>>().swap(curveData);

	//清空支撑结构数据
	if (supportStructure != nullptr)
	{
		supportStructure->Delete();
	}
	if (supportSlice != nullptr)
	{
		supportSlice->Delete();
	}
	vector<vector<vector<PlaneNode>>>().swap(planeData);

	//清空容器
	vector<vtkPolyDataCollection*>().swap(polyDataCollecitonContainer);
	vector<vector<vtkPolyData*>>().swap(vectorContainer);
	if (cur != nullptr)
	{
		cur->Delete();
	}
}

vtkPolyData* PolyDataStorage::Get()
{
	return polyDataContainer[curPointer];
}

vtkPolyData* PolyDataStorage::Get(int index)
{
	return polyDataContainer[index];
}

int PolyDataStorage::GetNumberOfPolyData()
{
	return polyDataContainer.size();
}

vtkPolyDataCollection* PolyDataStorage::GetCollection()
{
	return polyDataCollecitonContainer[polyDataCollecitonContainer.size() - 1];
}

vector<vtkPolyData*> PolyDataStorage::GetVector()
{
	return vectorContainer[vectorContainer.size()-1];
}

vtkPolyData* PolyDataStorage::GetCurrent()
{
	return cur;
}


void PolyDataStorage::Release()
{

	//清空渲染数据缓存
	vector<vtkPolyData*>().swap(polyDataContainer);
	//清空曲面切片数据
	if (curveLayers != nullptr)
	{
		curveLayers->RemoveAllItems();
	}
	//清空路径数据
	vector<vtkPolyData*>().swap(curvePaths);
	//清空曲面路径数据
	vector<vector<pathNode>>().swap(curveData);

	//清空支撑结构数据
	if (supportStructure != nullptr)
	{
		supportStructure->Delete();
	}
	if (supportSlice != nullptr)
	{
		supportSlice->Delete();
	}
	vector<vector<vector<PlaneNode>>>().swap(planeData);

	//清空容器
	vector<vtkPolyDataCollection*>().swap(polyDataCollecitonContainer);
	vector<vector<vtkPolyData*>>().swap(vectorContainer);
	if (cur != nullptr)
	{
		cur->Delete();
	}
	if (polyData != nullptr)
	{
		polyData->Delete();
	}
	if (inputPolyData != nullptr)
	{
		inputPolyData->Delete();
	}
}
