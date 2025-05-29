#include "Animation.h"

Animation::Animation()
{
	renderer = vtkSmartPointer<vtkRenderer>::New();
	renWin = vtkSmartPointer<vtkRenderWindow>::New();
	iren = vtkSmartPointer<vtkRenderWindowInteractor>::New();
	scene = vtkSmartPointer<vtkAnimationScene>::New();
	cue1 = vtkSmartPointer<vtkLineAnimationCue>::New();
}

void Animation::SetWindow(Window* w)
{
	vtkSmartPointer<vtkActorCollection> actors = w->GetRenderer()->GetActors();
	actors->InitTraversal();
	for (int i = 0; i < actors->GetNumberOfItems(); i++)
	{
		renderer->AddActor(actors->GetNextItem());
	}
}

void Animation::SetPoints(vtkPoints* ps, vtkDoubleArray* rotates, vtkDataArray* nozzleRotate)
{
	//------------------------------路径模型--------------------------------------
	vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
	points->InsertNextPoint(0, 0, 0);
	points->InsertNextPoint(0.01, 0, 0);
	points->InsertNextPoint(0.01, 0, 0);
	vtkSmartPointer<vtkLineSource> line = vtkSmartPointer<vtkLineSource>::New();
	line->SetPoints(points);
	line->Update();
	vtkSmartPointer<vtkPolyDataMapper> mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
	mapper->SetInputConnection(line->GetOutputPort());
	vtkSmartPointer<vtkActor> trackactor = vtkSmartPointer<vtkActor>::New();
	trackactor->SetMapper(mapper);
	trackactor->GetProperty()->SetColor(1, 0, 0);
	trackactor->GetProperty()->SetLineWidth(1);

	//-------------------------------创建沉积路径-----------------------------------
	vtkSmartPointer<vtkPoints> pathPoints = vtkSmartPointer<vtkPoints>::New();
	vtkSmartPointer<vtkCellArray> pathCells = vtkSmartPointer<vtkCellArray>::New();

	pathPoints->InsertNextPoint(0, 0, 2);
	pathPoints->InsertNextPoint(0, 0, 0);

	vtkSmartPointer<vtkLineSource> path = vtkSmartPointer<vtkLineSource>::New();
	path->SetPoints(pathPoints);
	path->Update();

	vtkSmartPointer<vtkPolyDataMapper> mapper3 = vtkSmartPointer<vtkPolyDataMapper>::New();
	mapper3->SetInputConnection(path->GetOutputPort());
	vtkSmartPointer<vtkActor> pathactor = vtkSmartPointer<vtkActor>::New();
	pathactor->SetMapper(mapper3);
	pathactor->GetProperty()->SetColor(0, 0, 1);
	pathactor->GetProperty()->SetLineWidth(1);

	//-------------------------------创建沉积管道模型-----------------------------
	vtkSmartPointer<vtkTubeFilter> tube = vtkSmartPointer<vtkTubeFilter>::New();
	tube->SetInputData(path->GetOutput());
	tube->SetNumberOfSides(10);
	tube->SetRadius(this->diameter / 2);
	tube->Update();

	vtkSmartPointer<vtkPolyDataMapper> tubeMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
	tubeMapper->SetInputConnection(tube->GetOutputPort());

	vtkSmartPointer<vtkActor> tubeActor = vtkSmartPointer<vtkActor>::New();
	tubeActor->SetMapper(tubeMapper);
	tubeActor->GetProperty()->SetColor(0, 0, 1);

	//-------------------------------创建喷嘴-----------------------------------
	vtkSmartPointer<vtkConeSource> nozzle = vtkSmartPointer<vtkConeSource>::New();
	nozzle->SetHeight(this->nozzleHeight);
	nozzle->SetRadius(this->nozzleHeight / 2);
	nozzle->SetResolution(10);
	nozzle->SetCenter(0, 0, this->nozzleHeight / 2);
	nozzle->SetDirection(0, 0, -1);


	vtkSmartPointer<vtkPolyDataMapper> mapper1 = vtkSmartPointer<vtkPolyDataMapper>::New();
	mapper1->SetInputConnection(nozzle->GetOutputPort());
	vtkSmartPointer<vtkActor> nozzleactor = vtkSmartPointer<vtkActor>::New();
	nozzleactor->SetMapper(mapper1);
	nozzleactor->GetProperty()->SetColor(0, 1, 0);

	//----------------------------创建打印平台----------------------------------
	float w = 150;
	float h = 150;
	int half_w = w / 2;
	int half_h = h / 2;
	double origin[3];
	origin[0] = -half_w;
	origin[1] = -half_h;
	origin[2] = 0;
	double point1[3];
	point1[0] = half_w;
	point1[1] = -half_h;
	point1[2] = 0;
	double point2[3];
	point2[0] = -half_w;
	point2[1] = half_h;
	point2[2] = 0;
	double center[3];
	center[0] = 0;
	center[1] = 0;
	center[2] = 0;
	double normal[3];
	normal[0] = 0;
	normal[1] = 0;
	normal[2] = 1;
	double resolution_x = w / 10;
	double resolution_y = h / 10;

	vtkSmartPointer<vtkPlaneSource> plane = vtkSmartPointer<vtkPlaneSource>::New();
	plane->SetCenter(center);
	plane->SetOrigin(origin);
	plane->SetNormal(normal);
	plane->SetPoint1(point1);
	plane->SetPoint2(point2);
	plane->SetResolution(resolution_x, resolution_y);
	plane->Update();

	vtkSmartPointer<vtkPlaneSource> origin_plane = vtkSmartPointer<vtkPlaneSource>::New();
	origin_plane->SetCenter(center);
	origin_plane->SetOrigin(origin);
	origin_plane->SetNormal(normal);
	origin_plane->SetPoint1(point1);
	origin_plane->SetPoint2(point2);
	origin_plane->SetResolution(resolution_x, resolution_y);
	origin_plane->Update();

	vtkSmartPointer<vtkPolyDataMapper> mapper2 = vtkSmartPointer<vtkPolyDataMapper>::New();
	mapper2->SetInputConnection(plane->GetOutputPort());
	vtkSmartPointer<vtkActor> planeactor = vtkSmartPointer<vtkActor>::New();
	planeactor->SetMapper(mapper2);
	planeactor->GetProperty()->SetColor(1, 1, 1);

	//----------------------------设置渲染器---------------------------
	//设置摄像头参数
	renderer->GetActiveCamera()->SetPosition(0, -250, 300);
	//renderer->GetActiveCamera()->SetPosition(0, -500, 0);
	renderer->GetActiveCamera()->SetFocalPoint(0, 0, 0);
	renderer->GetActiveCamera()->Modified();

	//设置渲染器相关
	if (this->isVisualizeNozzleTrack)
	{
		renderer->AddActor(trackactor);
	}
	renderer->AddActor(nozzleactor);
	if (this->isVisualizeRotatedPlatform)
	{
		renderer->AddActor(planeactor);
	}
	if (this->isVisualizePrintPath)
	{
		renderer->AddActor(pathactor);
	}
	if (this->isVisualizePrintTube)
	{
		renderer->AddActor(tubeActor);
	}
	renderer->ResetCamera();
	renderer->SetBackground(1, 1, 1);
	renWin->AddRenderer(renderer);
	renWin->SetSize(700, 700);
	renWin->SetWindowName("Visualization");
	iren->SetRenderWindow(renWin);
	vtkSmartPointer<vtkInteractorStyleTrackballCamera> style = vtkSmartPointer<vtkInteractorStyleTrackballCamera>::New();
	iren->SetInteractorStyle(style);

	//----------------------------------设置动画场景-----------------------
	//设置动画参数
	scene->SetModeToSequence();
	//scene->SetFrameRate(30);
	scene->SetStartTime(0);
	scene->SetEndTime(ps->GetNumberOfPoints() / 30);
	//scene->SetEndTime(600);
	//设置动画实例参数
	cue1->renderer = renderer;
	cue1->renWin = renWin;
	cue1->points = points;
	cue1->line = line;
	cue1->nozzle = nozzle;
	cue1->nozzleRotates = nozzleRotate;
	cue1->inputPoints = ps;
	cue1->inputRotates = rotates;
	cue1->plane = plane;
	cue1->path = path;
	cue1->pathPoints = pathPoints;
	cue1->tmpdata->SetPoints(pathPoints);
	cue1->pathCells = pathCells;
	cue1->origin_plane = origin_plane;
	cue1->param.center = center;
	cue1->param.normal = normal;
	cue1->param.origin = origin;
	cue1->param.point1 = point1;
	cue1->param.point2 = point2;
	cue1->tube = tube;
	cue1->SetTimeModeToNormalized();//按照场景时间标准化实例的动画时间：0对应动画场景的开始，1对应结束
	cue1->SetStartTime(0);
	cue1->SetEndTime(1.0);
}

void Animation::Start()
{
	//将动画实例载入动画场景
	scene->AddCue(cue1);
	scene->SetLoop(0);
	scene->Play();
	scene->Stop();
	iren->Start();
}

void Animation::SetVisualizeRotatedPlatform(bool flag)
{
	this->isVisualizeRotatedPlatform = flag;
}

void Animation::SetVisualizeNozzleTrack(bool flag)
{
	this->isVisualizeNozzleTrack = flag;
}

void Animation::SetVisualizePrintPath(bool flag)
{
	this->isVisualizePrintPath = flag;
}

void Animation::SetVisualizePrintTube(bool flag)
{
	this->isVisualizePrintTube = flag;
	this->cue1->isTube = flag;
}

void Animation::SetFrameRate(int framePerSecone)
{
	this->cue1->framerate = 1000 / framePerSecone;
}

vtkSmartPointer<vtkRenderer> Animation::GetRenderer()
{
	scene->AddCue(cue1);
	scene->SetLoop(0);
	scene->Play();
	scene->Stop();
	return this->renderer;
}


