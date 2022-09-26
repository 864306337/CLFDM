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
		vtkRenderer* renderer;
		vtkRenderWindow* renWin;
		vtkPoints* points;
		vtkLineSource* line;
		vtkPoints* inputPoints;
		vtkDoubleArray* inputRotates;

		vtkConeSource* nozzle;
		vtkDataArray* nozzleRotates;
		vtkPlaneSource* plane;
		vtkPlaneSource* origin_plane;
		PlaneParam param;
		vtkLineSource* path;
		vtkPoints* pathPoints;
		vtkCellArray* pathCells;

		vtkTubeFilter* tube;
		int i = 0;
		float framerate = 0;
		bool isTube = false;

	protected:
		vtkLineAnimationCue()
		{
			this->renderer = nullptr;
			this->renWin = nullptr;
			this->points = nullptr;
			this->line = nullptr;
			this->inputPoints = nullptr;
			this->inputRotates = nullptr;
			this->nozzle = nullptr;
			this->nozzleRotates = nullptr;
			this->plane = nullptr;
			this->origin_plane = nullptr;
			this->path = nullptr;
			this->pathPoints = nullptr;
			this->pathCells = nullptr;
			this->tube = nullptr;
		}

		virtual void TickInternal(double currenttime, double deltatime, double clocktime) //在每一帧调用的重新绘制函数
		{
			
			if (i < inputPoints->GetNumberOfPoints())
			{

				//----------------------------------增量连接喷嘴轨迹---------------------------------------
				double p[3];
				this->inputPoints->GetPoint(i, p);
				this->points->InsertNextPoint(p);
				this->line->Modified();

				//----------------------------------更新打印沉积路径---------------------------------------
				if (this->inputRotates != nullptr && this->inputRotates->GetNumberOfTuples() > i)
				{

					double rotate[2];
					this->inputRotates->GetTuple(i, rotate);
					double A = rotate[0];
					double B = rotate[1];

					A = (A / math->Pi()) * 180;
					B = (B / math->Pi()) * 180;

					vtkPolyData* tmpdata = vtkPolyData::New();
					tmpdata->SetPoints(pathPoints);
					if (i > 0)
					{
						double pre_rotate[2];
						this->inputRotates->GetTuple(i - 1, pre_rotate);
				
						double pre_A = pre_rotate[0];
						double pre_B = pre_rotate[1];

						pre_A = (pre_A / math->Pi()) * 180;
						pre_B = (pre_B / math->Pi()) * 180;

						vtkTransform* retrans = vtkTransform::New();
						retrans->RotateWXYZ(pre_A, x);
						retrans->RotateWXYZ(pre_B, y);
						retrans->Update();
						retrans->Inverse();
						retrans->Update();

						vtkTransformPolyDataFilter* retransform = vtkTransformPolyDataFilter::New();
						retransform->SetTransform(retrans);
						retransform->SetInputData(tmpdata);
						retransform->Update();
						tmpdata->GetPoints()->DeepCopy(retransform->GetOutput()->GetPoints());

						retrans->Delete();
						retransform->Delete();
					}

					vtkTransform* trans = vtkTransform::New();
					trans->RotateWXYZ(A, x);
					trans->RotateWXYZ(B, y);
					trans->Update();

					vtkTransformPolyDataFilter* transform = vtkTransformPolyDataFilter::New();
					transform->SetTransform(trans);
					transform->SetInputData(tmpdata);
					transform->Update();

					this->pathPoints->DeepCopy(transform->GetOutput()->GetPoints());
					
					trans->Delete();
					tmpdata->Delete();
					transform->Delete();
					
				}
				vtkIdType id = this->pathPoints->InsertNextPoint(p);
				this->path->SetPoints(this->pathPoints);
				this->path->Modified();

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
					nozzleRotates->GetTuple(i,n);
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

					A = (A / math->Pi()) * 180; 
					B = (B / math->Pi()) * 180;

					vtkTransform* trans = vtkTransform::New();
					trans->RotateWXYZ(A, x);
					trans->RotateWXYZ(B, y);
					trans->Update();

					vtkTransformPolyDataFilter* transform = vtkTransformPolyDataFilter::New();
					transform->SetTransform(trans);
					transform->SetInputConnection(origin_plane->GetOutputPort());
					transform->Update();

					plane->GetOutput()->SetPoints(transform->GetOutput()->GetPoints());
					trans->Delete();
					transform->Delete();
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
	void SetWindow(Window *w);
	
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
private:
	vtkRenderer* renderer;
	vtkRenderWindow* renWin;
	vtkRenderWindowInteractor* iren;
	
	vtkAnimationScene* scene;
	vtkLineAnimationCue* cue1;

	bool isVisualizeRotatedPlatform = true;
	bool isVisualizeNozzleTrack = false;
	bool isVisualizePrintPath = true;
	bool isVisualizePrintTube = false;

	//打印机可视化参数
	float nozzleHeight = 4;
	float diameter = 0.4;
	
};

