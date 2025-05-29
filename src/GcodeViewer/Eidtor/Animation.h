#pragma once
#include "Window.h"
#include <vtkDoubleArray.h>
#include <vtkAnimationScene.h>
#include <vtkAnimationCue.h>
#include <vtkLineSource.h>
#include <vtkConeSource.h>
#include <vtkTransformPolyDataFilter.h>
#include <vtkTransform.h>
#include <vtkLine.h>
#include <vtkTubeFilter.h>
#include <Windows.h>

namespace
{
	struct PlaneParam
	{
		double* center;
		double* origin;
		double* point1;
		double* point2;
		double* normal;
	};

	class vtkLineAnimationCue : public vtkAnimationCue
	{
	public:
		vtkTypeMacro(vtkLineAnimationCue, vtkAnimationCue);
		static vtkLineAnimationCue* New();
		vtkSmartPointer<vtkRenderer> renderer;
		vtkSmartPointer<vtkRenderWindow> renWin;
		vtkSmartPointer<vtkPoints> points;
		vtkSmartPointer<vtkLineSource> line;
		vtkSmartPointer<vtkPoints> inputPoints;
		vtkSmartPointer<vtkDoubleArray> inputRotates;

		vtkSmartPointer<vtkConeSource> nozzle;
		vtkSmartPointer<vtkDataArray> nozzleRotates;
		vtkSmartPointer<vtkPlaneSource> plane;
		vtkSmartPointer<vtkPlaneSource> origin_plane;
		PlaneParam param;
		vtkSmartPointer<vtkLineSource> path;
		vtkSmartPointer<vtkPoints> pathPoints;
		vtkSmartPointer<vtkCellArray> pathCells;
		vtkSmartPointer<vtkPolyData> tmpdata = vtkSmartPointer<vtkPolyData>::New();
		vtkSmartPointer<vtkTubeFilter> tube;
		int i = 0;
		float framerate = 0;
		bool isTube = false;
		bool isNozzleTrack = false;

	protected:
		vtkLineAnimationCue()
		{
			
		}
		//旋转功能
		vtkSmartPointer<vtkPolyData> RotateModel(vtkPolyData* poly, double* axis1, double angle1, double* axis2, double angle2, bool isInverse)
		{
			angle1 = (angle1 / vtkMath::Pi()) * 180;
			angle2 = (angle2 / vtkMath::Pi()) * 180;

			vtkSmartPointer<vtkTransform> retrans = vtkSmartPointer<vtkTransform>::New();
			retrans->RotateWXYZ(angle1, axis1);
			retrans->RotateWXYZ(angle2, axis2);
			retrans->Update();
			if (isInverse == true)
			{
				retrans->Inverse();
				retrans->Update();
			}

			vtkSmartPointer<vtkTransformPolyDataFilter> retransform = vtkSmartPointer<vtkTransformPolyDataFilter>::New();
			retransform->SetTransform(retrans);
			retransform->SetInputData(poly);
			retransform->Update();
			return retransform->GetOutput();
		}

		//帧功能
		virtual void TickInternal(double currenttime, double deltatime, double clocktime) //在每一帧调用的重新绘制函数
		{

			if (i < inputPoints->GetNumberOfPoints())
			{

				//----------------------------------增量连接喷嘴轨迹---------------------------------------
				double p[3];
				this->inputPoints->GetPoint(i, p);
				if (isNozzleTrack)
				{
					this->points->InsertNextPoint(p);
					this->line->Modified();
				}

				//----------------------------------更新打印沉积路径---------------------------------------
				if (this->inputRotates != nullptr && this->inputRotates->GetNumberOfTuples() > i)
				{

					double rotate[2];
					this->inputRotates->GetTuple(i, rotate);
					double A = rotate[0];
					double B = rotate[1];

					if (i > 0)
					{
						double pre_rotate[2];
						this->inputRotates->GetTuple(i - 1, pre_rotate);

						double pre_A = pre_rotate[0];
						double pre_B = pre_rotate[1];

						tmpdata = RotateModel(tmpdata, x, pre_A, y, pre_B, true);
						//tmpdata = RotateModel(tmpdata, x, pre_A, z, pre_B, true);

					}
					//增量插入顶点路径
					tmpdata = RotateModel(tmpdata, x, A, y, B, false);
					//tmpdata = RotateModel(tmpdata, x, A, z, B, false);
					tmpdata->GetPoints()->InsertNextPoint(p);
					tmpdata->Modified();
					this->pathPoints->InsertNextPoint(p);	//这行已经作用不大
					this->path->SetPoints(tmpdata->GetPoints());
					this->path->Modified();
				}

				//-----------------------------------更新沉积管道模型
				if (this->isTube)
				{
					this->tube->RemoveAllInputs();
					this->tube->SetInputData(this->path->GetOutput());
					this->tube->Modified();
				}

				//-----------------------------------更新喷嘴位置--------------------------------------
				p[2] += this->nozzleHeight / 2;
				this->nozzle->SetCenter(p);
				this->nozzle->Modified();
				//旋转喷嘴
				if (this->nozzleRotates != nullptr && this->nozzleRotates->GetNumberOfTuples() > i)
				{
					//接受的是法向量调整喷嘴的朝向
					double n[3];
					nozzleRotates->GetTuple(i, n);
					this->nozzle->SetDirection(-n[0], -n[1], -n[2]);
					this->Modified();
				}

				//-----------------------------------更新旋转平台-------------------------------------------
				if (this->inputRotates != nullptr && this->inputRotates->GetNumberOfTuples() > i)
				{

					double rotate[2];
					this->inputRotates->GetTuple(i, rotate);
					double A = rotate[0];
					double B = rotate[1];

					vtkSmartPointer<vtkPolyData> tmpPlane = RotateModel(origin_plane->GetOutput(), x, A, y, B, false);
					//vtkSmartPointer<vtkPolyData> tmpPlane = RotateModel(origin_plane->GetOutput(), x, A, z, B, false);
					
					plane->GetOutput()->SetPoints(tmpPlane->GetPoints());
				}

				i++;
			}
			Sleep(this->framerate);
			this->renWin->Render();//重新渲染
			
		}
	private:
		double x[3] = { 1,0,0 };
		double y[3] = { 0,1,0 };
		double z[3] = { 0,0,1 };
		vtkMath* math;

		float nozzleHeight = 4;
	};

	vtkStandardNewMacro(vtkLineAnimationCue);

}

//需要包装Window，用来输出路径规划的动画
class Animation
{
public:
	Animation();
	/*
	* @brief 包装Window类，激活路径规划动画的第一步
	* @param w:已经载入数据的Window
	*/
	void SetWindow(Window* w);

	/*
	* @brief  输入路径顶点坐标集合，激活路径规划动画的第二步
	* @param ps:有序路径点坐标(坐标点要求xyz三个轴)
	* @param rotates:各路径点的平台旋转角度(要求输入Gcode中记录的A、B两轴的弧度值)
	* @param nozzleRotate:各个路径点的法向量(要求输入变换前的原路径点的法向量，要求是xyz组成的元素)
	*/
	void SetPoints(vtkPoints* ps, vtkDoubleArray* rotates = nullptr, vtkDataArray* nozzleRotate = nullptr);
	//执行开始渲染命令
	void Start();

	//设置是否可视化平台旋转（默认开启）
	void SetVisualizeRotatedPlatform(bool flag);
	//设置是否可视化喷嘴的移动轨迹（默认关闭）
	void SetVisualizeNozzleTrack(bool flag);
	//设置是否可视化沉积路径(默认开启)
	void SetVisualizePrintPath(bool flag);
	//设置是否可视化打印沉积管道模型(默认关闭)
	void SetVisualizePrintTube(bool flag);
	//设置可视化帧率（喷头一秒移动多少个顶点）
	void SetFrameRate(int framePerSecone);
	//获取渲染器
	vtkSmartPointer<vtkRenderer> GetRenderer();

private:
	vtkSmartPointer<vtkRenderer> renderer;
	vtkSmartPointer<vtkRenderWindow> renWin;
	vtkSmartPointer<vtkRenderWindowInteractor> iren;

	vtkSmartPointer<vtkAnimationScene> scene;
	vtkSmartPointer<vtkLineAnimationCue> cue1;

	bool isVisualizeRotatedPlatform = true;
	bool isVisualizeNozzleTrack = false;
	bool isVisualizePrintPath = true;
	bool isVisualizePrintTube = false;

	//打印机可视化参数
	float nozzleHeight = 4;
	float diameter = 0.4;

};

