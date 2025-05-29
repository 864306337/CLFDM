#pragma once
#include "FunctionFilter.h"
#include <vector>
#include <vtkBandedPolyDataContourFilter.h>
#include <vtkCutter.h>
#include <vtkPolyDataCollection.h>
#include <vtkPlane.h>
#include <vtkDoubleArray.h>
#include <vtkPointData.h>
#include <vtkAppendPolyData.h>
#include <vtkThreshold.h>
#include <vtkSelectPolyData.h>
#include <vtkTransformPolyDataFilter.h>
#include <Windows.h>
#include "Settings.h"

constexpr auto ContourMode = 1;
constexpr auto CutterMode = 2;

using namespace std;

struct PlaneNode
{
	vtkIdType id;
	double p[3];
};

//平面切片器
class PlaneSlicer : public FunctionFilter
{
public:
	PlaneSlicer();
	/*
	* @brief 实现平面切片
	* @param input:被切割的vtkPolyData模型
	* @return output:每层切片
	*/
	void Filter(vtkPolyData* input) override;
	//设置切片模式(默认:等高线切片)
	void SetSliceModeToContour();		
	//设置切片模式(裁剪切片)
	void SetSliceModeToCutter();	
	//设置平面切片层厚(默认0.4mm)
	void SetLayerHeight(double input);	
	//获取切片层数
	int  GetNumberOfLayers();		
	//获取切片数据
	vector<vtkPolyData*> GetLayers();			
	//获取有序规划的路径点(结构：层集->路径集->路径点集->顶点坐标信息)
	vector<vector<vector<PlaneNode>>> GetPlanPaths();
	/*
	* @brief 输出曲面层和支撑结构平面层的切片模型
	* @param curves:来自曲面切片器的切片几何数据
	* @param step:支撑结构垫高高度
	* @return 完整的打印模型
	*/
	vtkPolyData* GetWholeSlicePolyData(vector<vtkPolyData*> curves, double step);
	//设置参数
	void SetSettings(Settings* input);
	
	vtkPolyDataCollection* GetResultLayers() override;
	vtkPolyData* GetResultLayersData() override;

protected:
	/*
	* @brief 获取顶点的邻居cell和邻居point的索引号
	* @param pid:当前点索引
	* @param cid:当前cell索引
	* @param data:源模型数据
	* @return 对输入的pid和cid修改为邻居pid和邻居cid
	*/
	int GetNeibourPointId(vtkIdType& pid, vtkIdType& cid, vtkPolyData* data);
	/*
	* @brief 对路径规划的点按拓扑排序
	* @param input:单层切片的路径数据
	* @return path:单层切片的拓扑有序索引
	*/
	vector<list<vtkIdType>> SortLayerPoints(vtkPolyData* input);
	
private:
	int mode = 1;										//切片模式
	double thickness = 0.4;								//切片层厚mm
	int numOfLayers;									//切片层数
	vector<vtkPolyData*> layers;						//切片数据
	vector<vector<vector<PlaneNode>>> planPaths;		//有序规划路径点
	vtkSmartPointer<vtkPolyDataCollection> resultLayers;//平面切片分片数模型
	vtkSmartPointer<vtkPolyData> resultLayersPoly;		//平面切片整体模型
};

