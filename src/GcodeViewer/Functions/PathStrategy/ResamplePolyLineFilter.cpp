#include "ResamplePolyLineFilter.h"
#include <vtkPointData.h>

ResamplePolyLineFilter::ResamplePolyLineFilter()
{
}

void ResamplePolyLineFilter::Filter(vtkPolyData* input)
{
	Compute(input);
}

void ResamplePolyLineFilter::SetNumberOfSubdivision(int num)
{
	this->numOfSub = num;
}

double ResamplePolyLineFilter::GetTotalLength()
{
	return length;
}

void ResamplePolyLineFilter::Compute(vtkPolyData* input)
{
	this->polyData = input;

	vtkSmartPointer<vtkSplineFilter> splineFilter = vtkSmartPointer<vtkSplineFilter>::New();
	splineFilter->SetInputData(this->polyData);
	if (this->numOfSub == -1)
	{
		splineFilter->SetNumberOfSubdivisions(this->polyData->GetNumberOfPoints());
	}
	else
	{
		splineFilter->SetNumberOfSubdivisions(this->numOfSub);
	}
	splineFilter->Update();

	//该函数只能使得顶点排布均匀且有序，并非真实等分，步长更类似高斯分布
	vtkSmartPointer<vtkTriangleFilter> spline = vtkSmartPointer<vtkTriangleFilter>::New();
	spline->SetInputConnection(splineFilter->GetOutputPort());
	spline->Update();

	//=================开始执行等分=========================
	auto sorted = spline->GetOutput();
	//计算线条总长度
	for (int i = 1; i < sorted->GetNumberOfPoints(); i++)
	{
		double p[3], q[3];
		sorted->GetPoint(i - 1, p);
		sorted->GetPoint(i, q);
		double d = sqrt(vtkMath::Distance2BetweenPoints(p, q));
		length += d;
	}

	vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
	double value = 0;
	double step = length / numOfSub;	//Debug:如果导致程序出错就使用(sorted->GetNumberOfPoints() - 1)
	double cur = 0;			//当前遍历长度
	double index = 0;		//当前顶点索引
	double segment = 0;		//当前线段长度
	double id = 0;
	while (id <= numOfSub)
	{
		//开始对id这个点插值
		value = id * step;
		double p[3], q[3];
		sorted->GetPoint(index, p);
		sorted->GetPoint(index + 1, q);
		segment = sqrt(vtkMath::Distance2BetweenPoints(p, q));

		while (cur + segment < value)
		{
			index++;
			cur += segment;
			sorted->GetPoint(index, p);
			sorted->GetPoint(index + 1, q);
			segment = sqrt(vtkMath::Distance2BetweenPoints(p, q));
		}

		double alpha = (value - cur) / segment;
		double t[3];
		double pq[3];
		vtkMath::Subtract(q, p, pq);
		vtkMath::MultiplyScalar(pq, alpha);
		vtkMath::Add(p, pq, t);
		points->InsertNextPoint(t);

		id++;
	}
	vtkSmartPointer<vtkLineSource> resample = vtkSmartPointer<vtkLineSource>::New();
	resample->SetPoints(points);
	resample->Update();

	this->outputData = resample->GetOutput();
	this->outputPort = resample->GetOutputPort();
}

void ResamplePolyLineFilter::Compute(vtkPolyData* input, vtkDoubleArray* field)
{
	this->polyData = input;
	this->attrib = vtkSmartPointer<vtkDoubleArray>::New();
	attrib->SetNumberOfComponents(field->GetNumberOfComponents());
	attrib->SetName(field->GetName());

	//=================开始执行等分=========================
	auto sorted = polyData;
	//计算线条总长度
	for (int i = 1; i < sorted->GetNumberOfPoints(); i++)
	{
		double p[3], q[3];
		sorted->GetPoint(i - 1, p);
		sorted->GetPoint(i, q);
		double d = sqrt(vtkMath::Distance2BetweenPoints(p, q));
		length += d;
	}

	vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
	double value = 0;
	double step = length / numOfSub;	//Debug:如果导致程序出错就使用(sorted->GetNumberOfPoints() - 1)
	double cur = 0;			//当前遍历长度
	double index = 0;		//当前顶点索引
	double segment = 0;		//当前线段长度
	double id = 0;
	while (id <= numOfSub)
	{
		//开始对id这个点插值
		value = id * step;
		double p[3], q[3];
		double a1, a2;
		sorted->GetPoint(index, p);
		sorted->GetPoint(index + 1, q);
		a1 = field->GetTuple1(index);
		a2 = field->GetTuple1(index + 1);
		segment = sqrt(vtkMath::Distance2BetweenPoints(p, q));

		while (cur + segment < value)
		{
			index++;
			cur += segment;
			sorted->GetPoint(index, p);
			sorted->GetPoint(index + 1, q);
			a1 = field->GetTuple1(index);
			a2 = field->GetTuple1(index + 1);
			segment = sqrt(vtkMath::Distance2BetweenPoints(p, q));
		}

		double alpha = (value - cur) / segment;
		double a;	//插值属性值
		double t[3];//插值坐标值
		double pq[3];
		vtkMath::Subtract(q, p, pq);
		vtkMath::MultiplyScalar(pq, alpha);
		vtkMath::Add(p, pq, t);
		a = a1 + alpha * (a2 - a1);
		points->InsertNextPoint(t);
		attrib->InsertNextTuple1(a);
		id++;
	}
	vtkSmartPointer<vtkLineSource> resample = vtkSmartPointer<vtkLineSource>::New();
	resample->SetPoints(points);
	resample->Update();
	resample->GetOutput()->GetPointData()->SetScalars(attrib);

	this->outputData = resample->GetOutput();
	this->outputPort = resample->GetOutputPort();
}

vtkSmartPointer<vtkDoubleArray> ResamplePolyLineFilter::GetInterpolateAttrib()
{
	return attrib;
}
