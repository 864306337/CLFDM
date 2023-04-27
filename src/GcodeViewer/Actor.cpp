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

void Actor::SetInput(vtkPolyDataCollection* collection)
{
	vtkAppendPolyData* append = vtkAppendPolyData::New();
	collection->InitTraversal();
	for (int i = 0; i < collection->GetNumberOfItems(); i++)
	{
		append->AddInputData(collection->GetNextItem());
	}
	append->Update();
	polyData = append->GetOutput();
	mapper->SetInputData(polyData);
}

void Actor::SetInput(vector<vtkPolyData*> container)
{
	vtkAppendPolyData* append = vtkAppendPolyData::New();
	for (int i = 0; i < container.size(); i++)
	{
		append->AddInputData(container[i]);
	}
	append->Update();
	polyData = append->GetOutput();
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

void Actor::SetRandomColorOn()
{
	randomColor = true;
}

void Actor::SetWireFrame()
{
	this->actor->GetProperty()->SetRepresentationToWireframe();
}

void Actor::SetColor(double r, double g, double b)
{
	color[0] = r;
	color[1] = g;
	color[2] = b;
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
		actor->GetProperty()->SetColor(color);
	return actor;
}

vtkActor* Actor::MapperToActor(vtkPolyDataMapper* mapper)
{
	vtkActor* temp = vtkActor::New();
	temp->SetMapper(mapper);
	actor->GetProperty()->SetColor(1, 1, 1);
	return temp;
}


