#include "SupportStructureGrid.h"

SupportStructureGrid::SupportStructureGrid()
{
}

void SupportStructureGrid::GenerateSupportStructure()
{
	//-----------------------------------------------支撑面计算--------------------------------
	//将layer向内偏移一个层厚
	OffsetFilter offset;
	offset.SetThickness(thickness * -1.0);
	offset.OffsetTopSurface(layer);
	layer = offset.GetOffsetTopData();

	//-------------------------------------------------数据初始化-----------------------------------------------
	//获取支撑面包围盒信息
	double* bound = layer->GetBounds();
	this->height = bound[5];
	//创建XOY投影平面
	vtkSmartPointer<vtkPlane> projection = vtkSmartPointer<vtkPlane>::New();
	projection->SetOrigin(0, 0, 0);
	projection->SetNormal(0, 0, 1);
	//取出layer的拓扑结构和点数据
	vtkSmartPointer<vtkCellArray> cells = layer->GetPolys();
	vtkSmartPointer<vtkPoints> points = layer->GetPoints();
	//对每个顶点数据投影
	vtkSmartPointer<vtkPoints> ptpoints = vtkSmartPointer<vtkPoints>::New();			//投影结果集
	vtkSmartPointer<vtkDoubleArray> scalars_y = vtkSmartPointer<vtkDoubleArray>::New();	//支撑采样点标量场
	scalars_y->SetNumberOfComponents(1);
	scalars_y->SetName("distance_y");
	vtkSmartPointer<vtkDoubleArray> scalars_x = vtkSmartPointer<vtkDoubleArray>::New();
	scalars_x->SetNumberOfComponents(1);
	scalars_x->SetName("distance_x");
	for (vtkIdType i = 0; i < points->GetNumberOfPoints(); i++)
	{
		double p[3];			//初始点
		double projected[3];	//投影点
		points->GetPoint(i, p);
		projection->ProjectPoint(p, projected);
		ptpoints->InsertNextPoint(projected);
		scalars_y->InsertNextValue(projected[0]);
		scalars_x->InsertNextValue(projected[1]);
	}

	//-----------------------------------------------生成网格支撑结构---------------------------------------------------
	//创建投影面polydata数据
	vtkSmartPointer<vtkPolyData> grid_x = vtkSmartPointer<vtkPolyData>::New();
	grid_x->SetPoints(ptpoints);
	grid_x->SetPolys(cells);
	grid_x->GetPointData()->SetScalars(scalars_x);

	vtkSmartPointer<vtkPolyData> grid_y = vtkSmartPointer<vtkPolyData>::New();
	grid_y->SetPoints(ptpoints);
	grid_y->SetPolys(cells);
	grid_y->GetPointData()->SetScalars(scalars_y);

	vtkSmartPointer<vtkPolyData> contourEdge_x = this->GenerateContour(grid_x);
	vtkSmartPointer<vtkPolyData> contourEdge_y = this->GenerateContour(grid_y);

	vtkSmartPointer<vtkAppendPolyData> append = vtkSmartPointer<vtkAppendPolyData>::New();
	append->AddInputData(this->GenerateWall(contourEdge_x, 0));
	append->AddInputData(this->GenerateWall(contourEdge_y, 1));
	
	//-------------------------------------------------边缘支撑结构----------------------------------------------
	if (isGenerateBoundary)
	{
		vtkSmartPointer<vtkFeatureEdges> feature = vtkSmartPointer<vtkFeatureEdges>::New();
		feature->SetInputData(grid_x);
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
	append->Update();
	vtkTriangleFilter* triangle = vtkTriangleFilter::New();		//三角化支撑结构
	triangle->SetInputData(append->GetOutput());
	triangle->Update();
	//切割支撑结构
	Utility* u = Utility::GetInstance();
	vtkPolyData* planes = u->RemeshByVCG(triangle->GetOutput());
	vtkPolyData* clipped = u->ClipByUsingVTK(planes, layer);
	this->supportStructure = clipped;
}

double SupportStructureGrid::SetInterval(double input)
{
	return this->interval = input;
}

double SupportStructureGrid::GetInterval(double input)
{
	return this->interval;
}

double SupportStructureGrid::SetCurveThickness(double input)
{
	return this->thickness = input;
}

double SupportStructureGrid::GetCurveThickness(double input)
{
	return this->thickness;
}

void SupportStructureGrid::SetGenerateBoundarySupport(bool flag)
{
	this->isGenerateBoundary = flag;
}

void SupportStructureGrid::SetSettings(Settings* input)
{
	SetInterval(input->get<double>("网格间隔"));
	SetCurveThickness(input->get<double>("曲面层厚"));
	SetSupportStructureStep(input->get<double>("支撑垫高"));
	SetGenerateBoundarySupport(input->get<double>("是否生成边缘支撑"));
}

vtkSmartPointer<vtkPolyData> SupportStructureGrid::GenerateContour(vtkPolyData* xoy)
{
	vtkSmartPointer<vtkDoubleArray> scalars = dynamic_cast<vtkDoubleArray*>(xoy->GetPointData()->GetScalars());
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
	return contourEdge;
}

vtkSmartPointer<vtkPolyData> SupportStructureGrid::GenerateWall(vtkPolyData* contourEdge,int oriented)
{
	vtkSmartPointer<vtkAppendPolyData> append = vtkSmartPointer<vtkAppendPolyData>::New();
	double* range = contourEdge->GetPointData()->GetScalars()->GetRange();
	double value = range[0];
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
		if (oriented == 0)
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
		else if (oriented == 1)
		{
			double maxnode[3] = { value,0,0 };  
			double minnode[3] = { value,0,0 }; 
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
		vtkSmartPointer<vtkPlaneSource> plane = vtkSmartPointer<vtkPlaneSource>::New();
		plane->SetOrigin(maxn[0], maxn[1], 0);
		plane->SetPoint1(minn[0], minn[1], 0);
		plane->SetPoint2(maxn[0], maxn[1], height);
		plane->Update();
		append->AddInputData(plane->GetOutput());
		//利用两端点构造平面
		value += interval;
	}
	append->Update();
	return append->GetOutput();
}
