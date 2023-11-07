#include "SupportStructurePlane.h"

SupportStructurePlane::SupportStructurePlane()
{
}

void SupportStructurePlane::GenerateSupportStructure()
{
	//-----------------------------------------------支撑面计算--------------------------------
	//将layer向内偏移一个层厚
	OffsetFilter offset;
	//设置支撑结构间隙大小，从二分之一层厚改为一个层厚
	offset.SetThickness(curveThickness);
	offset.OffsetTopSurface(layer);
	layer = offset.GetOffsetTopData();

	//-------------------------------------------------数据初始化-----------------------------------------------
	//获取支撑面包围盒信息
	double* bound = layer->GetBounds();
	double height = bound[5];
	//创建XOY投影平面
	vtkSmartPointer<vtkPlane> projection = vtkSmartPointer<vtkPlane>::New();
	projection->SetOrigin(0, 0, 0);
	projection->SetNormal(0, 0, 1);
	//取出layer的拓扑结构和点数据
	vtkSmartPointer<vtkCellArray> cells = layer->GetPolys();
	vtkSmartPointer<vtkPoints> points = layer->GetPoints();
	//对每个顶点数据投影
	vtkSmartPointer<vtkPoints> ptpoints = vtkSmartPointer<vtkPoints>::New();			//投影结果集
	vtkSmartPointer<vtkDoubleArray> scalars = vtkSmartPointer<vtkDoubleArray>::New();	//支撑采样点标量场
	scalars->SetNumberOfComponents(1);
	scalars->SetName("distance");
	for (vtkIdType i = 0; i < points->GetNumberOfPoints(); i++)
	{
		double p[3];			//初始点
		double projected[3];	//投影点
		points->GetPoint(i, p);
		projection->ProjectPoint(p, projected);
		ptpoints->InsertNextPoint(projected);
		if (oriented == oriented_x)			//决定墙壁方向
		{
			scalars->InsertNextValue(projected[1]);		
		}
		else if (oriented == oriented_y)
		{
			scalars->InsertNextValue(projected[0]);
		}
		
	}
	//-----------------------------------------------生成面状支撑结构---------------------------------------------------
	//创建投影面polydata数据
	vtkSmartPointer<vtkPolyData> xoy = vtkSmartPointer<vtkPolyData>::New();
	xoy->SetPoints(ptpoints);
	xoy->SetPolys(cells);
	xoy->GetPointData()->SetScalars(scalars);
	//计算等高线
	vtkSmartPointer<vtkBandedPolyDataContourFilter> contour = vtkSmartPointer<vtkBandedPolyDataContourFilter>::New();
	contour->SetInputData(xoy);
	contour->SetScalarModeToValue();
	contour->SetClipping(true);
	contour->GenerateContourEdgesOn();
	double* range = scalars->GetRange();
	vtkIdType index = 0;
	double value = range[0];
	while (value < range[1])
	{
		contour->SetValue(index++, value);
		value += interval;
	}
	contour->Update();
	contour->GetOutput(1)->GetPointData()->SetScalars(contour->GetOutput()->GetPointData()->GetScalars());
	vtkSmartPointer<vtkPolyData> contourEdge = contour->GetOutput(1);
	//处理每一条等值线，于每条线上作平面
	vtkSmartPointer<vtkAppendPolyData> append = vtkSmartPointer<vtkAppendPolyData>::New();
	value = range[0];
	while (value < range[1])
	{
		//提取单条等值线
		vtkSmartPointer<vtkThresholdPoints> threshold = vtkSmartPointer<vtkThresholdPoints>::New();
		threshold->SetInputData(contourEdge);
		threshold->SetUpperThreshold(value);
		threshold->SetLowerThreshold(value);
		threshold->Update();
		//提取等值线的两头端点
		vtkPolyData* line = threshold->GetOutput();
		double* maxn = new double[3];
		double* minn = new double[3];
		if (oriented == oriented_x)
		{
			double maxnode[3] = { 0,value,0 };   //记录线条的大端
			double minnode[3] = { 0,value,0 };  //记录线条的小端
			for (int i = 1; i < line->GetNumberOfPoints(); i++)
			{
				double p[3];
				line->GetPoint(i, p);
				if (value != p[1])
				{
					continue;
				}
				if (p[0] > maxnode[0])
				{
					maxnode[0] = p[0];
				}
				if (p[0] < minnode[0])
				{
					minnode[0] = p[0];
				}
			}
			maxn = maxnode;
			minn = minnode;
		}
		else if (oriented == oriented_y)
		{
			double maxnode[3] = { value,0,0 };   //记录线条的大端
			double minnode[3] = { value,0,0 };  //记录线条的小端
			for (int i = 1; i < line->GetNumberOfPoints(); i++)
			{
				double p[3];
				line->GetPoint(i, p);
				if (value != p[0])
				{
					continue;
				}
				if (p[1] > maxnode[1])
				{
					maxnode[1] = p[1];
				}
				if (p[1] < minnode[1])
				{
					minnode[1] = p[1];
				}
			}
			maxn = maxnode;
			minn = minnode;
		}
		//创建平面
		vtkSmartPointer<vtkPlaneSource> plane = vtkSmartPointer<vtkPlaneSource>::New();
		plane->SetOrigin(maxn[0], maxn[1], 0);
		plane->SetPoint1(minn[0], minn[1], 0);
		plane->SetPoint2(maxn[0], maxn[1], height);
		plane->Update();
		append->AddInputData(plane->GetOutput());
		//利用两端点构造平面
		value += interval;
	}
	//-------------------------------------------------边缘支撑结构----------------------------------------------
	if (isGenerateBoundary)
	{
		vtkSmartPointer<vtkFeatureEdges> feature = vtkSmartPointer<vtkFeatureEdges>::New();
		feature->SetInputData(xoy);
		feature->SetBoundaryEdges(true);
		feature->SetFeatureEdges(false);
		feature->SetNonManifoldEdges(false);
		feature->SetManifoldEdges(false);
		feature->Update();

		vtkSmartPointer<vtkLinearExtrusionFilter> boundary = vtkSmartPointer<vtkLinearExtrusionFilter>::New();
		boundary->SetInputData(feature->GetOutput());
		boundary->SetExtrusionTypeToNormalExtrusion();
		boundary->SetVector(0, 0, 1);
		boundary->SetScaleFactor(height);
		boundary->Update();
		append->AddInputData(boundary->GetOutput());
	}
	append->Update();											//提交面支撑结构
	vtkTriangleFilter* triangle = vtkTriangleFilter::New();		//三角化支撑结构
	triangle->SetInputData(append->GetOutput());
	triangle->Update();
	//切割支撑结构
	Utility* u = Utility::GetInstance();
	vtkPolyData* planes = u->RemeshByVCG(triangle->GetOutput());
	vtkPolyData* clipped = u->ClipByUsingVTK(planes, layer);
	//------------------------------------------------厚度拉伸支撑结构-----------------------------------------------
	if (isGenerateThickness)
	{
		vtkSmartPointer<vtkPolyDataNormals> normals = vtkSmartPointer<vtkPolyDataNormals>::New();
		normals->SetInputData(clipped);
		normals->ComputePointNormalsOn();
		normals->ComputeCellNormalsOn();
		normals->Update();
		vtkSmartPointer<vtkLinearExtrusionFilter> extrusion = vtkSmartPointer<vtkLinearExtrusionFilter>::New();
		extrusion->SetInputData(normals->GetOutput());
		extrusion->SetExtrusionTypeToNormalExtrusion();
		extrusion->SetScaleFactor(thickness);
		extrusion->Update();

		vtkTriangleFilter* tri = vtkTriangleFilter::New();
		tri->SetInputData(extrusion->GetOutput());
		tri->Update();
		clipped = tri->GetOutput();
	}
	
	this->supportStructure = clipped;
}

void SupportStructurePlane::SetInterval(double input)
{	
	this->interval = input;
}

double SupportStructurePlane::GetInterval()
{
	return this->interval;
}

void SupportStructurePlane::SetThickness(double input)
{
	this->thickness = input;
}

double SupportStructurePlane::GetThickness()
{
	return this->thickness;
}

void SupportStructurePlane::SetCurveThickness(double input)
{
	this->curveThickness = input;
}

double SupportStructurePlane::GetCurveThickness()
{
	return this->curveThickness;
}

void SupportStructurePlane::SetGenerateBoundarySupport(bool flag)
{
	this->isGenerateBoundary = flag;
}

void SupportStructurePlane::SetGenerateSupportThickness(bool flag)
{
	this->isGenerateThickness = flag;
}

void SupportStructurePlane::SetSupportOriented(int input)
{
	this->oriented = input;
}

void SupportStructurePlane::SetSettings(Settings* input)
{
	SetInterval(input->get<double>("墙壁间隔"));
	SetCurveThickness(input->get<double>("曲面层厚"));
	SetSupportStructureStep(input->get<double>("支撑垫高"));
	SetThickness(input->get<double>("墙壁宽度"));
	SetGenerateBoundarySupport(input->get<double>("是否生成边缘支撑"));
	SetSupportOriented(input->get<double>("墙壁支撑方向"));
}
