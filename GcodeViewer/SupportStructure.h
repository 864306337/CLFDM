#pragma once
#include <vtkPolyData.h>
#include <vtkTransform.h>
#include <vtkTransformPolyDataFilter.h>
#include <Settings.h>

class SupportStructure
{
public:
	SupportStructure() {};
	virtual void GenerateSupportStructure() = 0;
	//设置单层路径
	void SetPath(vtkPolyData* input);   
	//设置单层切片
	void SetLayer(vtkPolyData* input);  
	//获取单层路径
	vtkPolyData* GetPath();  
	//获取单层切片
	vtkPolyData* GetLayer();        
	//获取支撑结构
	vtkPolyData* GetSupportStructure(); 
	//设置支撑结构垫高的高度
	void SetSupportStructureStep(double input);
	//获取支撑结构垫高的高度
	double GetSupportStructureStep();
	//设置参数
	virtual void SetSettings(Settings* input) = 0;
protected:
	vtkPolyData* path;   //记录单层路径
	vtkPolyData* layer;  //记录单层切片

	vtkPolyData* supportStructure;

	double step = 2;
};

