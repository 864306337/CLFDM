#include "RenderWindow.h"



RenderWindow::RenderWindow()
{
	window = vtkGenericOpenGLRenderWindow::New();
	cur = nullptr;
	nRenderers = 0;
}

void RenderWindow::Init()
{
	if (nRenderers > 0)
	{
		vtkRendererCollection* rendererCollection = window->GetRenderers();
		rendererCollection->InitTraversal();
		for (int i = 0; i < rendererCollection->GetNumberOfItems(); i++)
		{
			vtkRenderer* renderer = rendererCollection->GetNextItem();
			window->RemoveRenderer(renderer);
			nRenderers += -1;
		}
	}
	return;
}

bool RenderWindow::Add(vtkRenderer* renderer)
{
	if (nRenderers == 0)
	{
		nRenderers++;
		cur = renderer;
		window->Initialize();
		window->AddRenderer(renderer);
		window->Render();
	}
	else
		return false;
	return true;
	
}

void RenderWindow::Render()
{
	window->Render();
}

vtkGenericOpenGLRenderWindow* RenderWindow::Get()
{
	return window;
}

void RenderWindow::FrontView()
{
	double position[3] = { 0, -500, 0 };
	double up[3] = { 0,0,1 };
	SetView(position, up);
}

void RenderWindow::LeftView()
{
	double position[3] = { -500, 0, 0 };
	double up[3] = { 0,0,1 };
	SetView(position, up);
}

void RenderWindow::TopView()
{
	double position[3] = { 0, 0, 500 };
	double up[3] = { 0,1,0 };
	SetView(position, up);
}

void RenderWindow::ResetView()
{
	double position[3] = { 0, -400, 200 };
	SetView(position);
}

void RenderWindow::SetView(double* position)
{
	vtkCamera* camera = vtkCamera::New();
	camera->SetPosition(position[0], position[1], position[2]);
	camera->SetFocalPoint(0, 0, 0);
	cur = GetRenderer();
	cur->SetActiveCamera(camera);
	Init();
	Add(cur);
}

void RenderWindow::SetView(double* position, double* up)
{
	vtkCamera* camera = vtkCamera::New();
	camera->SetPosition(position[0], position[1], position[2]);
	camera->SetFocalPoint(0, 0, 0);
	camera->SetViewUp(up[0], up[1], up[2]);
	cur = GetRenderer();
	cur->SetActiveCamera(camera);
	Init();
	Add(cur);
}

void RenderWindow::DisplayWireframe()
{
	cur = GetRenderer();
	auto actors = cur->GetActors();
	actors->InitTraversal();

	cur->Delete();
	cur = vtkRenderer::New();
	cur->SetBackground(1, 1, 1);

	for (int i = 0; i < actors->GetNumberOfItems(); i++)
	{
		auto actor = actors->GetNextItem();
		double* position = actor->GetCenter();
		if (position[2] > 0)
		{
			actor->GetProperty()->SetRepresentationToWireframe();
		}
		cur->AddActor(actor);
	}

	Init();
	Add(cur);
	ResetView();
}

void RenderWindow::DisplaySurface()
{
	cur = GetRenderer();
	auto actors = cur->GetActors();
	actors->InitTraversal();

	cur->Delete();
	cur = vtkRenderer::New();
	cur->SetBackground(1, 1, 1);

	for (int i = 0; i < actors->GetNumberOfItems(); i++)
	{
		auto actor = actors->GetNextItem();
		double* position = actor->GetCenter();
		if (position[2] > 0)
		{
			actor->GetProperty()->SetRepresentationToSurface();
		}
		cur->AddActor(actor);
	}

	Init();
	Add(cur);
	ResetView();
}

vtkRenderer* RenderWindow::GetRenderer()
{
	auto renderers = window->GetRenderers();
	renderers->InitTraversal();
	return renderers->GetNextItem();
}
