#pragma once
#include "FunctionFilter.h"
#include "ExtractSurfaceFilter.h"
#include "OffsetFilter.h"
#include "Settings.h"

#include <exception>
#include <vtkPolyDataCollection.h>
#include <vtkSTLWriter.h>
#include <vtkTriangleFilter.h>
#include <vtkMassProperties.h>
#include <vtkImplicitPolyDataDistance.h>
#include <vtkClipPolyData.h>
#include <vtkButterflySubdivisionFilter.h>
#include <vtkAppendPolyData.h>

#define REMESH_EVERY_LAYER

//曲面切片器：实现整个模型的曲面切层功能
class SliceFilter : public FunctionFilter
{
public:
	SliceFilter();
	/*
	* @brief 模型逐层曲面切层
	* @param input:输入原模型
	* @return 切片结果集
	*/
	virtual void Filter(vtkPolyData* input);
	//更改设置
	virtual void SetSettings(Settings* input);
	//获取设置
	Settings* GetSettings();
	//获取切片结果集(从0开始遍历为从底层到高层)
	vector<vtkPolyData*> GetSliceLayers();
	//获取偏置结果集(从0开始遍历为从底层到高层)
	vector<vtkPolyData*> GetOffsetLayers();
	//获取结果集(从0开始遍历为从底层到高层)
	virtual vtkPolyDataCollection* GetResultLayers();
	virtual vtkPolyData* GetResultLayersData();
	//获取原始模型上表面
	vtkPolyData* GetTopSurface();
	//获取原始模型下表面
	vtkPolyData* GetBottomSurface();
	//获取原始模型侧面
	vtkPolyData* GetSideSurface();
	//设置是否在偏置前先进行Remesh操作(Remesh功能将调用偏移器中的Remesh,默认true)
	void SetRemeshOn(bool input);
	//设置表面提取操作中上表面的角度阈值(默认20度)
	void SetTopAngleTheshold(double angle);
	//设置表面提取操作中下表面的角度阈值(默认20度)
	void SetBottomAngleTheshold(double angle);
	//设置Remesh目标边长，param越大表面越简单，单位mm(默认1.0)
	void SetRemeshParameter(double param);
	//设置曲面层厚，与喷嘴直径大小相同,单位mm(默认0.4)
	void SetCurveThickness(double thickness);

protected:
	/*
	* @brief 使用VTK的切割功能实现曲面切片
	* @param input:被切割的原始模型
	* @param clipper:用于切片的模型
	* @return 被切割后的模型
	*/
	vtkPolyData* ClipByUsingVTK(vtkPolyData* input, vtkPolyData* clipper);
	/*
	* 输出各层模型到文件中(仅供测试用)
	*/

#ifdef EXPORT_LAYERS
	void ExportLayersPolyData();
#endif // EXPORT_LAYERS




private:
	ExtractSurfaceFilter extract; //表面提取器：能够提取上表面、下表面和侧面

	OffsetFilter offset; //曲面偏置器：对单层曲面实现向上偏置或向下偏置

	vector<vtkPolyData*> offsetLayers; //偏置面缓存(未进行边缘切割处理)

	vector<vtkPolyData*> sliceLayers; //切面缓存

	vtkPolyDataCollection* layers; //切面结果集(从底面到顶面)

	Utility* u = Utility::GetInstance();  //几何处理工具类

	vtkPolyData* topSurface;      //模型上表面
	vtkPolyData* bottomSurface;   //模型下表面
	vtkPolyData* sideSurface;     //模型侧面
	double curveThickness;		  //曲面层厚

	Settings* settings;  //切片设置

	int offsetMode = 0;  //偏置模式:0为顶面向下偏置，1为底面向上偏置

	int numLayers = 0;  //切片层数

	bool isRemeshOn = true;

	double remeshParameter = 1.0;  //Remesh系数

	int nps;
};

