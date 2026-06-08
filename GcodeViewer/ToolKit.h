#pragma once
#include <vtkPolyData.h>
#include <vtkTransform.h>
#include <vtkTransformPolyDataFilter.h>

class ToolKit
{
public:
	static ToolKit* GetInstance()
	{
		static ToolKit instance;
		return &instance;
	}
	/*
	* @brief 执行位移操作
	* @param x,y,z:位移距离(单位mm)
	*/
	vtkPolyData* Translate(vtkPolyData* polyData, double x, double y, double z);

	/*
	* @brief 执行旋转操作
	* @param row,yaw,pitch:旋转角度(单位度数)
	*/
	vtkPolyData* Rotate(vtkPolyData* polyData, double roll, double pitch, double yaw);

	/*
	* @brief 执行缩放操作
	* @param x,y,z:缩放比例
	*/
	vtkPolyData* Scale(vtkPolyData* polyData, double x, double y, double z);

private:
};

