#include "Window.h"
#include <vtkProperty.h>
#include <vtkMath.h>

Window::Window()
{
	camera = vtkCamera::New();
	camera->SetPosition(0, -400, 200);
	camera->SetFocalPoint(0, 0, 0);

	renderer = vtkRenderer::New();
	renderer->SetBackground(1, 1, 1);
	renderer->SetActiveCamera(camera);

	window = vtkRenderWindow::New();
	window->SetSize(512, 512);

	ball = vtkInteractorStyleTrackballCamera::New();

	rwi = vtkRenderWindowInteractor::New();

	height = 512;
	width = 512;
}

Window::~Window()
{
	camera->Delete();
	window->Delete();
	renderer->Delete();
	rwi->Delete();
	ball->Delete();
}

void Window::AddActor(vtkActor* actor)
{
	renderer->AddActor(actor);
}

void Window::AddActor(vtkActor2D* actor)
{
	renderer->AddActor2D(actor);
}



void Window::AddActor(vtkActorCollection* collection)
{
	int nActors = collection->GetNumberOfItems();
	collection->InitTraversal();
	for (int i = 0; i < nActors; i++)
	{
		renderer->AddActor(collection->GetNextActor());
	}

}

void Window::AddActor(vtkAxesActor* axes)
{
	renderer->AddActor(axes);
}

void Window::AddActor(vtkCubeAxesActor* axes)
{
	renderer->AddActor(axes);
}

void Window::AddPathsDisplay(vtkPolyDataCollection* paths)
{
	Utility* u = Utility::GetInstance();
	for (int l = 0; l < paths->GetNumberOfItems(); l++)
	{
		vtkPolyData* vis = vtkPolyData::New();
		vtkPolyLine* line = vtkPolyLine::New();
		vtkPolyData* cur = static_cast<vtkPolyData*>(paths->GetItemAsObject(l));
		//TODO:将各个顶点连接起来——路径可视化
		if (l > 0)
		{
			//取出上一条路径，取出当条路径和上一条路径的起点
			bool mode = false;
			vtkPolyData* pre = static_cast<vtkPolyData*>(paths->GetItemAsObject(l - 1));
			if (l % 2 == 1)
			{
				mode = false;
			}
			else
			{
				mode = true;
			}
			vtkPolyData* connectData = u->GenerateConnectPath(cur, pre, mode);
			Actor connectActor;
			connectActor.SetInput(connectData);
			connectActor.GetActor()->GetProperty()->SetLineWidth(2);
			renderer->AddActor(connectActor.GetActor());
		}

		vtkIdType n = cur->GetNumberOfPoints();
		line->GetPointIds()->SetNumberOfIds(n);
		for (int i = 0; i < n; i++)
		{
			vtkIdType target = cur->GetPointData()->GetScalars()->GetTuple1(i);
			line->GetPointIds()->SetId(i, target);
		}

		vtkCellArray* cells = vtkCellArray::New();
		cells->InsertNextCell(line);
		vis->SetPoints(cur->GetPoints());
		vis->SetLines(cells);

		Actor actor;
		actor.SetInput(vis);
		actor.GetActor()->GetProperty()->SetLineWidth(2);
		actor.GetActor()->GetProperty()->SetColor(0, 1, 1);

		renderer->AddActor(actor.GetActor());
	}
}

void Window::AddRenderer(vtkActor* actor)
{
	vtkRenderer* tmp = vtkRenderer::New();
	tmp->SetActiveCamera(camera);
	tmp->SetBackground(1, 1, 1);
	tmp->ResetCamera();
	tmp->AddActor(actor);
	renderer->SetViewport(0, 0, 0.5, 1.0);
	tmp->SetViewport(0.5, 0, 1.0, 1.0);
	window->AddRenderer(tmp);
	tmp->Delete();
}

void Window::Ready()
{
	renderer->SetActiveCamera(camera);
	renderer->ResetCamera();

	window->AddRenderer(renderer);

	rwi->SetRenderWindow(window);
	rwi->SetInteractorStyle(ball);
	rwi->Initialize();
}

void Window::Start()
{
	renderer->SetActiveCamera(camera);
	renderer->ResetCamera();

	window->AddRenderer(renderer);

	rwi->SetRenderWindow(window);
	rwi->SetInteractorStyle(ball);
	rwi->Initialize();
	rwi->Start();
}

void Window::SetBackgroundColor(double x, double y, double z)
{
	vtkMath* math;
	const double range[2] = { 0,1 };
	math->ClampAndNormalizeValue(x, range);
	math->ClampAndNormalizeValue(y, range);
	math->ClampAndNormalizeValue(z, range);
	renderer->SetBackground(x, y, z);
}

void Window::SetBackgroundColor(double c[3])
{
	vtkMath* math;
	const double range[2] = { 0,1 };
	math->ClampAndNormalizeValue(c[0], range);
	math->ClampAndNormalizeValue(c[1], range);
	math->ClampAndNormalizeValue(c[2], range);
	renderer->SetBackground(c);
}

vtkRenderer* Window::GetRenderer()
{
	return this->renderer;
	
}

vtkRenderWindow* Window::GetRenderWindow()
{
	renderer->SetActiveCamera(camera);
	renderer->ResetCamera();

	window->AddRenderer(renderer);
	return this->window;
}

void Window::DisplayCoordinateSystem(bool flag)
{
	if (flag)
	{
		this->AddCoordinateSystem();
	}
}

void Window::DisplayCoordinateOrigin(bool flag)
{
	if (flag)
	{
		this->AddCoordinateOrigin();
	}
}

void Window::DisplayPrintPlatform(bool flag, int w, int h)
{
	if (flag)
	{
		this->AddPrintPlatform(w, h);
	}
}

void Window::AddCoordinateSystem()
{
	vtkAxesActor* axes = vtkAxesActor::New();
	axes->SetPosition(0, 0, 0);		//坐标系的原点位置
	axes->SetTotalLength(2, 2, 2);	//轴的长度
	axes->SetShaftType(0);	 //旋转轴的类型：圆柱体、线或者自定义(用于显示)
	axes->SetAxisLabels(0);  //是否显示标签
	axes->SetCylinderRadius(0.02);	//设置轴的半径(用于显示)
	this->renderer->AddActor(axes);
}

void Window::AddCoordinateOrigin()
{
	vtkSphereSource* origin = vtkSphereSource::New();
	origin->SetThetaResolution(16);
	origin->SetPhiResolution(16);
	origin->SetRadius(1);
	origin->SetCenter(0, 0, 0);
	origin->Update();

	vtkPolyDataMapper* mapper = vtkPolyDataMapper::New();
	mapper->SetInputConnection(origin->GetOutputPort());
	mapper->Update();

	vtkActor* actor = vtkActor::New();
	actor->SetMapper(mapper);

	this->renderer->AddActor(actor);
}

void Window::AddPrintPlatform(int w, int h)
{
	PrintPlatform printPlatform(w, h);
	this->renderer->AddActor(printPlatform.getActor());
}
