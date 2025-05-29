#include "SupportFunction.h"

#include "QtConcurrent/qtconcurrentrun.h"

#include "Logging.h"

SupportFunction::SupportFunction()
{
	setting = Settings::GetInstance();
	SetTypeName("支撑结构类型");
	SetFirstButtonName("生成支撑结构");
	//填充支撑结构类型
	AddType("墙壁支撑结构", PlaneSupport);
	AddType("网格支撑结构", GridSupport);
	AddType("切向曲面支撑结构", TangentSupport);
	AddType("无支撑结构", NonSupport);

	//初始化参数列表
	SetIndex(PlaneSupport);
	AddParameter("墙壁间隔", 2, CLFDM::spinbox, 1, 5, 1);
	AddParameter("曲面层厚", 0.4, CLFDM::spinbox, 0.1, 0.6, 0.1);
	AddParameter("平面层厚", 0.4, CLFDM::spinbox, 0.1, 0.6, 0.1);
	AddParameter("支撑垫高", 0, CLFDM::spinbox, 0, 2, 1);
	AddParameter("墙壁宽度", 1, CLFDM::spinbox, 1, 4, 1);
	AddParameter("是否生成边缘支撑", 1, CLFDM::checkbox, 0, 0, 0);
	AddParameter("墙壁支撑方向", 0, CLFDM::combobox, 0, 0, 0);
	AddPatern("Y轴方向", 0);
	AddPatern("X轴方向", 1);

	SetIndex(GridSupport);
	AddParameter("网格间隔", 2, CLFDM::spinbox, 1, 5, 0.1);
	AddParameter("曲面层厚", 0.4, CLFDM::spinbox, 0.1, 0.6, 0.1);
	AddParameter("平面层厚", 0.4, CLFDM::spinbox, 0.1, 0.6, 0.1);
	AddParameter("支撑垫高", 0, CLFDM::spinbox, 0, 5, 1);
	AddParameter("是否生成边缘支撑", 1, CLFDM::checkbox, 0, 0, 0);

	SetIndex(TangentSupport);
	AddParameter("平面层厚", 0.4, CLFDM::spinbox, 0.1, 0.6, 0.1);
	AddParameter("墙壁宽度", 2, CLFDM::spinbox, 2, 6, 0.5);

	//设置默认支撑结构
	SetIndex(PlaneSupport);
}

SupportFunction::~SupportFunction()
{
	delete plane;
	delete grid;
	delete slicer;
}

void SupportFunction::Execute()
{
	LOG("Begin Support Generation...");
	ProgressBar(0);
	switch (GetIndex())
	{
	case PlaneSupport:
	{
		QtConcurrent::run(this, &SupportFunction::ExecutePlane);
		break;
	}
	case GridSupport:
	{
		QtConcurrent::run(this, &SupportFunction::ExecuteGrid);
		break;
	}
	case TangentSupport:
	{
		QtConcurrent::run(this, &SupportFunction::ExecuteTangent);
	}
	case NonSupport:
	{
		ExecuteNone();
		break;
	}
	default:
		break;
	}
	setting->SupportExecuteButtonDependency();
}

void SupportFunction::Recover()
{
	BaseFunction::Recover();
	setting->SupportRecoverButtonDependency();
}

void SupportFunction::UpdateParameter(int index, double value)
{
	BaseFunction::UpdateParameter(index, value);
}

void SupportFunction::ExecutePlane()
{
	plane = new SupportStructurePlane();
	slicer = new PlaneSlicer();
	polyDataStorage = PolyDataStorage::GetInstance();
	auto layers = polyDataStorage->GetCurveLayers();
	//更新参数
	plane->SetSettings(setting);
	slicer->SetSettings(setting);
	//生成支撑结构
	LOG("Generate support structure");
	ProgressBar(20);
	plane->SetLayer(layers->GetNextItem());
	plane->GenerateSupportStructure();
	ProgressBar(40);
	polyDataStorage->SetSupportStructure(plane->GetSupportStructure());
	//支撑结构平面切片
	LOG("Plane slicing");
	ProgressBar(60);
	slicer->Filter(plane->GetSupportStructure());
	polyDataStorage->SetPlaneData(slicer->GetPlanPaths());
	polyDataStorage->SetSupportSlice(slicer->GetOutputData());
	polyDataStorage->Add(slicer->GetWholeSlicePolyData(polyDataStorage->GetCurvePaths(), setting->GetSupportStep()));
	ProgressBar(100);

	renderUpdate = true;
	LOG("End Support Generation...");
}

void SupportFunction::ExecuteGrid()
{
	grid = new SupportStructureGrid();
	slicer = new PlaneSlicer();
	polyDataStorage = PolyDataStorage::GetInstance();
	auto layers = polyDataStorage->GetCurveLayers();
	//更新参数
	grid->SetSettings(setting);
	slicer->SetSettings(setting);
	//生成支撑结构
	LOG("Generate support structure");
	ProgressBar(20);
	grid->SetLayer(layers->GetNextItem());
	grid->GenerateSupportStructure();
	polyDataStorage->SetSupportStructure(grid->GetSupportStructure());
	ProgressBar(40);
	//支撑结构平面切片
	LOG("Plane slicing");
	ProgressBar(60);
	slicer->Filter(grid->GetSupportStructure());
	polyDataStorage->SetPlaneData(slicer->GetPlanPaths());
	polyDataStorage->SetSupportSlice(slicer->GetOutputData());
	polyDataStorage->Add(slicer->GetWholeSlicePolyData(polyDataStorage->GetCurvePaths(), setting->GetSupportStep()));
	ProgressBar(100);

	renderUpdate = true;
	LOG("End Support Generation...");
}

void SupportFunction::ExecuteTangent()
{
	tangent = new SupportStructureCurve();
	tangentSlicer = new TangentSlicer();
	polyDataStorage = PolyDataStorage::GetInstance();
	auto layers = polyDataStorage->GetCurveLayers();
	layers->InitTraversal();
	//更新参数
	tangent->SetSettings(setting);
	tangentSlicer->SetSettings(setting);
	//生成支撑结构
	LOG("Generate support structure");
	ProgressBar(20);
	//生成支撑结构
	auto layer = layers->GetNextItem();
	vtkSmartPointer<vtkPolyData> l = vtkSmartPointer<vtkPolyData>::New();
	l->DeepCopy(layer);
	tangent->SetLayer(layer);
	tangent->GenerateSupportStructure();
	vtkAppendPolyData* supportPolyData = vtkAppendPolyData::New();
	supportPolyData->AddInputData(tangent->GetBoundarySupport());
	supportPolyData->AddInputData(tangent->GetCurveSupport());
	supportPolyData->AddInputData(tangent->GetBrimSupport());
	supportPolyData->Update();
	polyDataStorage->SetSupportStructure(supportPolyData->GetOutput());	//存储支撑结构
	ProgressBar(40);
	//支撑结构切片
	tangentSlicer->Start(tangent->GetBrimSupport(), tangent->GetBoundarySupport(), l);
	polyDataStorage->SetPlaneData(tangentSlicer->GetPlanPaths());
	auto curveData = polyDataStorage->GetCurveData();
	
	//curveData.insert(curveData.begin(), *(tangentSlicer->GetCurvePaths().begin()));
	//将曲面路径第一层换成切向打印面路径数据
	*(curveData.begin()) = *(tangentSlicer->GetCurvePaths().begin());
	polyDataStorage->SetCurveData(curveData);
	
	ProgressBar(60);
	//生成所有曲面+支撑结构的打印路径模型
	auto paths = polyDataStorage->GetCurvePaths();
	vtkAppendPolyData* slicePolyData = vtkAppendPolyData::New();
	for (int i = 1; i < paths.size(); i++)
	{
		slicePolyData->AddInputData(paths[i]);
	}
	slicePolyData->AddInputData(tangentSlicer->GetOutputData());
	slicePolyData->Update();

	polyDataStorage->SetSupportSlice(tangentSlicer->GetOutputData());
	polyDataStorage->Add(slicePolyData->GetOutput());
	ProgressBar(100);

	renderUpdate = true;
	LOG("End Support Generation...");
}

void SupportFunction::ExecuteNone()
{
	polyDataStorage = PolyDataStorage::GetInstance();
	polyDataStorage->Add(polyDataStorage->Get());

	ProgressBar(100);
	renderUpdate = true;
	LOG("End Support Generation...");
}
