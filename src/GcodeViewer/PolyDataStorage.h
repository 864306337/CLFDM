#pragma once
#include <vector>
#include "vtkPolyData.h"
#include "vtkPolyDataCollection.h"
#include "PlaneSlicer.h"
#include "GeneratePathFilter.h"
#include "vtkAutoInit.h"
#include <vtkGenericOpenGLRenderWindow.h>
#include <Windows.h>
using namespace std;

//存储vtkPolyData的仓库(单例模式)
class PolyDataStorage
{
public:
	static PolyDataStorage* GetInstance()
	{
		static PolyDataStorage instance;
		return &instance;
	}
	~PolyDataStorage()
	{
		Release();
	}

private:
	PolyDataStorage() { totalData = 0; curPointer = -1; }

public:
	void SetPolyData(vtkPolyData* input);
	vtkPolyData* GetPolyData();

	void SetPolyDataCollection(vtkPolyDataCollection* input);
	vtkPolyDataCollection* GetPolyDataCollection();

	void SetPolyDataVector(vector<vtkPolyData*> input);
	vector<vtkPolyData*> GetPolyDataVector();

	void SetCurveLayers(vtkPolyDataCollection* input);
	vtkPolyDataCollection* GetCurveLayers();

	void SetInputPolyData(vtkPolyData* input);
	vtkPolyData* GetInputPolyData();

	void SetCurvePaths(vector<vtkPolyData*> input);
	vector<vtkPolyData*> GetCurvePaths();

	void SetCurveData(vector<vector<pathNode>> data);
	vector<vector<pathNode>> GetCurveData();

	void SetSupportStructure(vtkPolyData* input);
	vtkPolyData* GetSupportStructure();
	
	void SetSupportSlice(vtkPolyData* input);
	vtkPolyData* GetSupportSlice();

	void SetPlaneData(vector<vector<vector<PlaneNode>>> data);
	vector<vector<vector<PlaneNode>>> GetPlaneData();

	void SetGcodeModel(vtkSmartPointer<vtkPolyData> data);
	vtkSmartPointer<vtkPolyData> GetGcodeModel();

	void Add(vtkPolyData* polydata);
	void Add(vtkPolyDataCollection* collection);
	void Add(vector<vtkPolyData*> vectors);
	void Undo();
	void Redo();
	void Reload();
	void Init();

	vtkPolyData* Get();
	vtkPolyData* Get(int index);
	int GetNumberOfPolyData();
	vtkPolyDataCollection* GetCollection();
	vector<vtkPolyData*> GetVector();
	vtkPolyData* GetCurrent();

	//释放内存
	void Release();

private:
	vtkPolyData* polyData;
	vtkPolyDataCollection* polyDataCollection;
	vector<vtkPolyData*> polyDataVector;

	vtkPolyData* inputPolyData;											//输入模型
	vtkPolyDataCollection* curveLayers;									//曲面切片层
	vector<vtkPolyData*> curvePaths;									//曲面层路径集合
	
	vector<vector<pathNode>> curveData;									//曲面路径数据
	vtkPolyData* supportStructure;										//支撑结构
	vtkPolyData* supportSlice;											//支撑结构平面切片结果
	vector<vector<vector<PlaneNode>>> planeData;						//平面路径数据

	vtkPolyData* cur;													//当前polyData指针
	vector<vtkPolyData*> polyDataContainer;								//polyData数据容器
	vector<vtkPolyDataCollection*> polyDataCollecitonContainer;			//polyDataCollection容器
	vector<vector<vtkPolyData*>> vectorContainer;						//vector<vtkPolyData*>容器

	int totalData;														//当前polyData容器的总数
	int curPointer;														//当前容器的指针

	vtkSmartPointer<vtkPolyData> gcodeModel;							//子渲染窗口指针
};

