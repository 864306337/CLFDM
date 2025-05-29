#include "SliceStrategy.h"

SliceStrategy::SliceStrategy(FunctionFilter* filter)
{
	this->sliceFilter = filter;
}

SliceStrategy::SliceStrategy(StrategyType type)
{
	switch (type)
	{
	case UniformSlice:
		sliceFilter = new SliceFilter();
		break;
	case VariableSlice:
		sliceFilter = new VariableSliceFilter();
		break;
	case PlaneSlice:
		sliceFilter = new PlaneSlicer();
		break;
	case CustomUniformSlice:
		sliceFilter = new UniformSliceFilter();
		break;
	default:break;
	}
}

SliceStrategy::~SliceStrategy()
{
	delete sliceFilter;
}

void SliceStrategy::SetSettings(Settings* input)
{
	sliceFilter->SetSettings(input);
}

void SliceStrategy::Execute(vtkPolyData* input)
{
	sliceFilter->Filter(input);
}

FunctionFilter* SliceStrategy::GetStrategy()
{
	return this->sliceFilter;
}

vtkPolyDataCollection* SliceStrategy::GetLayers()
{
	return sliceFilter->GetResultLayers();
}

vtkPolyData* SliceStrategy::GetLayersPolyData()
{
	return sliceFilter->GetResultLayersData();
}
