#include "SupportStructureCurve.h"
#include <vtkTransform.h>
#include <vtkTransformPolyDataFilter.h>
#include <vtkLinearExtrusionFilter.h>
#include <vtkAppendPolyData.h>
#include <vtkPlane.h>
#include <vtkPlaneSource.h>

SupportStructureCurve::SupportStructureCurve()
{

}

void SupportStructureCurve::GenerateSupportStructure()
{
	//1.偏移底面	//TEST:不做偏移，直接将第一层曲面作为支撑面，同时也作为自身实体的下表面不去除
	//switch (method)
	//{
	//case 0:
	//{
	//	//方案1：根据法向量偏移
	//	OffsetFilter* offset = new OffsetFilter();
	//	offset->SetThickness(thickness * 1.0);
	//	offset->OffsetTopSurface(layer);
	//	layer = offset->GetOffsetTopData();
	//	break;
	//}
	//case 1:
	//{
	//	//方案2：垂直向下偏移
	//	vtkNew<vtkTransform> t;
	//	t->Translate(0, 0, thickness * -1.0);
	//	t->Update();
	//	vtkSmartPointer<vtkTransformPolyDataFilter> trans = vtkSmartPointer<vtkTransformPolyDataFilter>::New();
	//	trans->SetInputData(layer);
	//	trans->SetTransform(t);
	//	trans->Update();
	//	layer = trans->GetOutput();
	//	break;
	//}
	//default:
	//	break;
	//}

	//vtkNew<vtkPlane> xoy;
	//xoy->SetOrigin(0, 0, 0);
	//xoy->SetNormal(0, 0, 1);
	//vtkNew<vtkClipPolyData> clip;
	//clip->SetInputData(layer);
	//clip->SetClipFunction(xoy);
	//clip->Update();
	//layer = clip->GetOutput();

	//2.生成投影面
	vtkSmartPointer<vtkPolyData> face = vtkSmartPointer<vtkPolyData>::New();
	face->DeepCopy(layer);
	cout << face->GetNumberOfPoints() << endl;
	vtkSmartPointer<vtkPoints> newPoints = vtkSmartPointer<vtkPoints>::New();
	newPoints->SetNumberOfPoints(face->GetNumberOfPoints());
	auto ps = face->GetPoints();
	for (int i = 0; i < ps->GetNumberOfPoints(); i++)
	{
		double p[3];
		ps->GetPoint(i, p);
		p[2] = 0;
		newPoints->SetPoint(i, p);
	}
	face->SetPoints(newPoints);
	face->Modified();

	//2.1生成边缘支撑
	vtkSmartPointer<vtkFeatureEdges> feature = vtkSmartPointer<vtkFeatureEdges>::New();
	feature->SetInputData(face);
	feature->SetBoundaryEdges(true);
	feature->SetFeatureEdges(false);
	feature->SetNonManifoldEdges(false);
	feature->SetManifoldEdges(false);
	feature->Update();

	double* bounds = layer->GetBounds();
	vtkSmartPointer<vtkLinearExtrusionFilter> extrusion = vtkSmartPointer<vtkLinearExtrusionFilter>::New();
	extrusion->SetInputData(feature->GetOutput());
	extrusion->SetExtrusionTypeToVectorExtrusion();
	extrusion->SetVector(0, 0, 1);
	extrusion->SetScaleFactor(bounds[5]);
	extrusion->Update();

	vtkSmartPointer<vtkTriangleFilter> triangle = vtkSmartPointer<vtkTriangleFilter>::New();		//三角化支撑结构
	triangle->SetInputData(extrusion->GetOutput());
	triangle->Update();

	vtkSmartPointer<vtkImplicitPolyDataDistance> implicitPoly = vtkSmartPointer<vtkImplicitPolyDataDistance>::New();
	implicitPoly->SetInput(layer);

	vtkSmartPointer<vtkClipPolyData> clipFilter = vtkSmartPointer<vtkClipPolyData>::New();
	clipFilter->SetInputData(triangle->GetOutput());
	clipFilter->SetClipFunction(implicitPoly);
	clipFilter->GenerateClippedOutputOn();
	clipFilter->Update();

	vtkSmartPointer<vtkPolyData> ref;
	auto a = clipFilter->GetClippedOutput();
	auto b = clipFilter->GetOutput();
	vtkSmartPointer<vtkCleanPolyData> CleanA = vtkSmartPointer<vtkCleanPolyData>::New();
	CleanA->SetInputData(a);
	CleanA->Update();
	vtkSmartPointer<vtkCleanPolyData> CleanB = vtkSmartPointer<vtkCleanPolyData>::New();
	CleanB->SetInputData(b);
	CleanB->Update();

	double center_a[3], center_b[3];
	CleanA->GetOutput()->GetCenter(center_a);
	CleanB->GetOutput()->GetCenter(center_b);

	ref = center_a[2] < center_b[2] ? a : b;

	//2.2 生成底座（有边缘支撑的情况下）
	bool isBrim = false;
	if (ref->GetNumberOfPoints() > 0)
	{
		double range[6];
		ref->GetBounds(range);
		//生成矩形网格底座
		double x_min, x_max, y_min, y_max;
		x_min = range[0];
		x_max = range[1];
		y_min = range[2];
		y_max = range[3];
		vtkSmartPointer<vtkAppendPolyData>  grid = vtkSmartPointer<vtkAppendPolyData>::New();
		for (int i = 0; i < (x_max - x_min); i++)
		{
			double x = x_min + i;
			vtkSmartPointer<vtkPlaneSource> patch = vtkSmartPointer<vtkPlaneSource>::New();
			patch->SetOrigin(x, y_min, 0);
			patch->SetPoint1(x, y_max, 0);
			patch->SetPoint2(x, y_min, 0.5);
			patch->Update();
			grid->AddInputConnection(patch->GetOutputPort());
		}
		for (int i = 0; i < (y_max - y_min); i++)
		{
			double y = y_min + i;
			vtkSmartPointer<vtkPlaneSource> patch = vtkSmartPointer<vtkPlaneSource>::New();
			patch->SetOrigin(x_min, y, 0);
			patch->SetPoint1(x_max, y, 0);
			patch->SetPoint2(x_min, y, 0.5);
			patch->Update();
			grid->AddInputConnection(patch->GetOutputPort());
		}
		grid->Update();

		this->brim = grid->GetOutput();
		cout << "生成底座" << endl;
		isBrim = true;
	}

	//方案1： 通过法向量偏移获得收缩面
	vtkSmartPointer<vtkPolyDataNormals> normals = vtkSmartPointer<vtkPolyDataNormals>::New();
	normals->SetInputData(ref);
	normals->SetComputePointNormals(true);
	normals->Update();

	vtkSmartPointer<vtkLinearExtrusionFilter> wall = vtkSmartPointer<vtkLinearExtrusionFilter>::New();
	wall->SetInputData(normals->GetOutput());
	wall->SetExtrusionTypeToNormalExtrusion();
	wall->SetScaleFactor(wallThickness);
	wall->Update();

	//方案2：通过缩放顶点获得收缩面
	vtkSmartPointer<vtkTransform> t = vtkSmartPointer<vtkTransform>::New();
	t->Scale(0.8, 0.8, 1);
	t->Update();
	vtkSmartPointer<vtkTransformPolyDataFilter> transform = vtkSmartPointer<vtkTransformPolyDataFilter>::New();
	transform->SetInputData(ref);
	transform->SetTransform(t);
	transform->Update();
	vtkSmartPointer<vtkAppendPolyData> combineBoundary = vtkSmartPointer<vtkAppendPolyData>::New();
	combineBoundary->AddInputData(ref);
	combineBoundary->AddInputData(transform->GetOutput());
	combineBoundary->Update();
	
	this->curve = layer;
	this->boundary = combineBoundary->GetOutput();

	if (isBrim)
	{
		vtkSmartPointer<vtkPlane> plane = vtkSmartPointer<vtkPlane>::New();
		plane->SetOrigin(0, 0, 0.4);
		plane->SetNormal(0, 0, 1);

		vtkSmartPointer<vtkClipPolyData> clipBoundary = vtkSmartPointer<vtkClipPolyData>::New();
		clipBoundary->SetInputData(combineBoundary->GetOutput());
		clipBoundary->SetClipFunction(plane);
		clipBoundary->GenerateClippedOutputOn();
		clipBoundary->Update();

		vtkSmartPointer<vtkCleanPolyData> Clean = vtkSmartPointer<vtkCleanPolyData>::New();
		Clean->SetInputData(clipBoundary->GetOutput());
		Clean->Update();

		this->boundary = Clean->GetOutput();
	}

	vtkSmartPointer<vtkAppendPolyData> append = vtkSmartPointer<vtkAppendPolyData>::New();
	append->AddInputData(curve);
	append->AddInputData(boundary);
	if (isBrim) { append->AddInputData(brim); cout << "加入底座" << endl; };
	append->Update();
	
	this->supportStructure = append->GetOutput();
}

void SupportStructureCurve::SetSupportCurveToNormalDirection()
{
	this->method = 0;
}

void SupportStructureCurve::SetSupportCurveToZAxisDirection()
{
	this->method = 1;
}

void SupportStructureCurve::SetThickness(double input)
{
	this->thickness = input;
}

void SupportStructureCurve::SetWallThickness(double input)
{
	this->wallThickness = input;
}

void SupportStructureCurve::SetSettings(Settings* input)
{
	SetThickness(input->get<double>("曲面层厚"));
	SetWallThickness(input->get<double>("墙壁宽度"));
}

vtkSmartPointer<vtkPolyData> SupportStructureCurve::GetCurveSupport()
{
	return this->curve;
}

vtkSmartPointer<vtkPolyData> SupportStructureCurve::GetBoundarySupport()
{
	return this->boundary;
}

vtkSmartPointer<vtkPolyData> SupportStructureCurve::GetBrimSupport()
{
	return brim;
}
