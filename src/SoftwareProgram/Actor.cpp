#include "..\GcodeViewer\Actor.h"
#include "Actor.h"
#include <vtkMath.h>

Actor::Actor()
{
	polyData = vtkPolyData::New();
	port = vtkAlgorithmOutput::New();
	mapper = vtkPolyDataMapper::New();
	actor = vtkActor::New();
	randomColor = false;
}

Actor::Actor(vtkPolyData* input)
{
	polyData = input;
	port = vtkAlgorithmOutput::New();
	mapper = vtkPolyDataMapper::New();
	mapper->SetInputData(polyData);
	//mapper->RemoveAllVertexAttributeMappings();
	actor = vtkActor::New();
	randomColor = false;
}

Actor::Actor(vtkAlgorithmOutput* input)
{
	polyData = vtkPolyData::New();
	port = input;
	mapper = vtkPolyDataMapper::New();
	mapper->SetInputConnection(port);
	actor = vtkActor::New();
	randomColor = false;
}

Actor::Actor(vtkPolyDataMapper* input)
{
	polyData = vtkPolyData::New();
	port = vtkAlgorithmOutput::New();
	mapper = input;
	actor = vtkActor::New();
	randomColor = false;
}

Actor::~Actor()
{
	
}

void Actor::SetInput(vtkPolyData* input)
{
	polyData = input;
	mapper->SetInputData(polyData);
}

void Actor::SetInput(vtkAlgorithmOutput* input)
{
	port = input;
	mapper->SetInputConnection(port);
}

void Actor::SetInput(vtkPolyDataMapper* input)
{
	mapper = input;
}

void Actor::SetInput(vtkPolyDataCollection* input)
{
	vtkSmartPointer<vtkAppendPolyData> append = vtkSmartPointer<vtkAppendPolyData>::New();
	input->InitTraversal();
	for (int i = 0; i < input->GetNumberOfItems(); i++)
	{
		append->AddInputData(input->GetNextItem());
	}
	append->Update();
	mapper->SetInputConnection(append->GetOutputPort());
}


void Actor::SetRandomColorOn()
{
	randomColor = true;
}

void Actor::SetWireFrame()
{
	this->actor->GetProperty()->SetRepresentationToWireframe();
}

vtkActor* Actor::GetActor()
{
	actor->SetMapper(mapper);
	if (randomColor)
	{
		vtkMath* math;
		actor->GetProperty()->SetColor(math->Random(), math->Random(), math->Random());
	}
	else
		actor->GetProperty()->SetColor(1, 1, 1);
	return actor;
}

vtkActor* Actor::MapperToActor(vtkPolyDataMapper* mapper)
{
	vtkActor* temp = vtkActor::New();
	temp->SetMapper(mapper);
	actor->GetProperty()->SetColor(1, 1, 1);
	return temp;
}


