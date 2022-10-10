#pragma once
#include "vtkBaseWidget.h"
#include <vtkSliderRepresentation2D.h>
#include <vtkSliderWidget.h>
#include <vtkPolyDataCollection.h>
#include "Actor.h"
//定义回调函数
class vtkSliderCallback : public vtkCommand
{
public:
	static vtkSliderCallback* New()
	{
		return new vtkSliderCallback;
	}
	virtual void Execute(vtkObject* caller, unsigned long, void*)
	{
		auto as = renderer->GetActors();
		as->InitTraversal();
		for (int i = 0; i < as->GetNumberOfItems(); i++)
		{
			renderer->RemoveActor(as->GetNextActor());
		}

		actors->InitTraversal();
		vtkSliderWidget* slider = reinterpret_cast<vtkSliderWidget*>(caller);
		int num = static_cast<vtkSliderRepresentation*>(slider->GetRepresentation())->GetValue();
		for (int i = 0; i < num; i++)
		{
			renderer->AddActor(actors->GetNextActor());
		}
		renderer->Render();
	}

	void SetRenderer(vtkRenderer* r)
	{
		this->renderer = r;
	}
	void SetLayers(vtkPolyDataCollection* l)
	{
		this->layers = l;
		layers->InitTraversal();
		actors = vtkActorCollection::New();
		actors->InitTraversal();
		for (int i = 0; i < layers->GetNumberOfItems(); i++)
		{
			Actor* actor = new Actor();
			actor->SetInput(layers->GetNextItem());
			actor->SetRandomColorOn();
			actors->AddItem(actor->GetActor());
		}
	}
private:
	vtkRenderer* renderer;
	vtkPolyDataCollection* layers;
	vtkActorCollection* actors;
};
//定义vtk的切片滑动条控件类
class vtkLayerSliderWidget :
    public vtkBaseWidget
{
public:
    vtkLayerSliderWidget(vtkRenderWindowInteractor* iren);
    void SetLayers(vtkPolyDataCollection* ls);

    virtual void Init() override;

private:
    vtkSliderRepresentation2D* sliderRep;       //样式
    vtkSliderWidget* sliderWidget;              //控件
    vtkPolyDataCollection* layers;              //切层数据
	vtkRenderer* renderer;						//渲染器
};

