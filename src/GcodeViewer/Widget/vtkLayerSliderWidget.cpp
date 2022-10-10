#include "vtkLayerSliderWidget.h"

vtkLayerSliderWidget::vtkLayerSliderWidget(vtkRenderWindowInteractor* iren)
{
	renderWindowInteractor = iren;

	//获取控件的目标坐标位置
	vtkSmartPointer<vtkCoordinate> coor = vtkSmartPointer<vtkCoordinate>::New();
	coor->SetCoordinateSystemToNormalizedDisplay();
	coor->SetValue(0.5, 1.0);

	auto renderers = iren->GetRenderWindow()->GetRenderers();
	renderers->InitTraversal();
	renderer = renderers->GetNextItem();
	
	//定义样式
	sliderRep = vtkSliderRepresentation2D::New();

	//定义控件
	sliderWidget = vtkSliderWidget::New();

}

void vtkLayerSliderWidget::SetLayers(vtkPolyDataCollection* ls)
{
	layers = ls;
}

void vtkLayerSliderWidget::Init()
{
	sliderRep->SetMinimumValue(0);
	sliderRep->SetMaximumValue(layers->GetNumberOfItems());
	sliderRep->SetValue(layers->GetNumberOfItems());
	sliderRep->SetTitleText("Layer");
	sliderRep->GetPoint1Coordinate()->SetCoordinateSystemToNormalizedDisplay();
	sliderRep->GetPoint1Coordinate()->SetValue(0.3, 0.1);
	sliderRep->GetPoint2Coordinate()->SetCoordinateSystemToNormalizedDisplay();
	sliderRep->GetPoint2Coordinate()->SetValue(0.6, 0.1);

	sliderWidget->SetInteractor(renderWindowInteractor);
	sliderWidget->SetRepresentation(sliderRep);
	sliderWidget->SetAnimationModeToAnimate();
	sliderWidget->EnabledOn();

	vtkSmartPointer<vtkSliderCallback> callback = vtkSmartPointer<vtkSliderCallback>::New();
	callback->SetRenderer(renderer);
	callback->SetLayers(layers);
	sliderWidget->AddObserver(vtkCommand::InteractionEvent, callback);

	widget = sliderWidget;
	command = callback;
}
