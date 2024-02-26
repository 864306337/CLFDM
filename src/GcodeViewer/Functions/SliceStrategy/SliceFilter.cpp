#include "SliceFilter.h"
#include <ppl.h>
#include "Logging.h"

SliceFilter::SliceFilter()
{
	this->layers = vtkPolyDataCollection::New();
	this->layers->InitTraversal();
}

void SliceFilter::Filter(vtkPolyData* input)
{
	settings = Settings::GetInstance();
	this->polyData = input;
	//-------------------------------提取表面------------------------------
	//提取模型的上表面、下表面和侧面
	ProgressBar(5);
	extract.ExtractTopSurface(this->polyData);
	extract.ExtractBottomSurface(extract.GetPolyData());
	extract.ExtractSideSurface(extract.GetPolyData());
	

	this->topSurface = extract.GetTopSurface();
	this->bottomSurface = extract.GetBottomSurface();

	this->sideSurface = extract.GetSideSurface();
	LOG("Complete surface extraction");
	ProgressBar(20);
	//------------------------------计算偏置方向----------------------------
	//根据上下表面的面积决定偏置方向
	vtkMassProperties* topMass = vtkMassProperties::New();
	topMass->SetInputData(topSurface);
	float topArea = topMass->GetSurfaceArea();
	topMass->Delete();

	vtkMassProperties* bottomMass = vtkMassProperties::New();
	bottomMass->SetInputData(bottomSurface);
	float bottomArea = bottomMass->GetSurfaceArea();
	bottomMass->Delete();
	if (topArea > bottomArea)
	{
		this->offsetMode = 0;  //上表面面积更大-->顶面向下偏置
	}
	else
	{
		this->offsetMode = 1;  //下表面面积更大-->底面向上偏置
	}
	LOG("Complete offset direction computed");
	ProgressBar(40);
	int progress = 40;
	//-------------------------------开始偏置-------------------------------
	//TODO:将以下改为对函数名的引用，可以简化代码
	//顶面向下偏置
	if (offsetMode == 0)
	{
		cout << " 向下偏置 " << endl;
#ifdef REMESH_EVERY_LAYER
		if (this->isRemeshOn)
			topSurface = u->RemeshByVCG(topSurface, remeshParameter);
#endif // REMESH_EVERY_LAYER

		//首次偏移获得基础曲面
		offset.SetThickness(curveThickness / 2);
		offset.OffsetTopSurface(topSurface);
		vtkPolyData* top = offset.GetOffsetTopData();
#ifdef REMESH_EVERY_LAYER
		if (this->isRemeshOn)
			top = u->RemeshByVCG(top, remeshParameter);
#endif // REMESH_EVERY_LAYER
		//根据偏置面是否与侧面相交继续切片
		bool isContinue = true;
		offset.SetThickness(curveThickness);
		while (isContinue)
		{
			//存储第i层
			{
				if (top->GetNumberOfPoints() == 0)
				{
					break;
				}
				offsetLayers.push_back(top);
				cout << "完成第" << offsetLayers.size() << "层偏置" << endl;
			}
			//开始第i+1层偏置及相交检测
			offset.OffsetTopSurface(top);
			top = offset.GetOffsetTopData();
#ifdef REMESH_EVERY_LAYER
			if (this->isRemeshOn)
				top = u->RemeshByVCG(top, remeshParameter);
#endif // REMESH_EVERY_LAYER
			isContinue = u->SurfaceIntersection(top, sideSurface);
			progress += 5;
			vtkMath::ClampValue<int>(progress, 40, 80);
			string current_layer_id = "Slice layer ";
			current_layer_id += to_string(offsetLayers.size());
			LOG(QString::fromStdString(current_layer_id));
			ProgressBar(progress);
		}
		//根据偏置方向更改切片顺序:向下偏置时顺序为从高到低层，需要反转操作
		reverse(offsetLayers.begin(), offsetLayers.end());
	}
	//底面向上偏置
	else if (offsetMode == 1)
	{
		cout << " 向上偏置 " << endl;
#ifdef REMESH_EVERY_LAYER
		if (this->isRemeshOn)
			bottomSurface = u->RemeshByVCG(bottomSurface, remeshParameter);
#endif // REMESH_EVERY_LAYER
		//首次偏置获得基础偏置面
		offset.SetThickness(curveThickness / 2);
		offset.OffsetBottomSurface(bottomSurface);
		vtkPolyData* bottom = offset.GetOffsetBottomData();
#ifdef REMESH_EVERY_LAYER
		if (this->isRemeshOn)
			bottom = u->RemeshByVCG(bottom, remeshParameter);
#endif // REMESH_EVERY_LAYER
		//根据偏置面是否与侧面相交继续切片
		bool isContinue = true;
		offset.SetThickness(curveThickness);
		while (isContinue)
		{
			//存储第i层
			{
				if (bottom->GetNumberOfPoints() == 0)
				{
					break;
				}
				offsetLayers.push_back(bottom);
				cout << "完成第" << offsetLayers.size() << "层偏置" << endl;
			}
			//开始第i+1层偏置及相交检测
			offset.OffsetBottomSurface(bottom);
			bottom = offset.GetOffsetBottomData();
#ifdef REMESH_EVERY_LAYER
			if (this->isRemeshOn)
				bottom = u->RemeshByVCG(bottom, remeshParameter);
#endif // REMESH_EVERY_LAYER
			isContinue = u->SurfaceIntersection(bottom, sideSurface);
			progress += 5;
			vtkMath::ClampValue<int>(progress, 40, 80);
			string current_layer_id = "Slice layer ";
			current_layer_id += to_string(offsetLayers.size());
			LOG(QString::fromStdString(current_layer_id));
			ProgressBar(progress);
		}
	}
	ProgressBar(80);
	//-------------------------------切割偏置面------------------------------
	//原模型对偏置面边缘切割
	//*****并行处理偏置面切割***** TODO:因为用到Utility类，单例模式造成数据冲突，需要改正
	//sliceLayers.resize(offsetLayers.size());
	//concurrency::parallel_for(size_t(0), offsetLayers.size(), [&](size_t i) {
	//	vtkPolyData* layer = offsetLayers[i];
	//	Mesh mesh; //被切割对象为当前层
	//	Mesh clipper;  //切割器为原模型
	//	u->vtkPolyDataToSurfaceMesh(layer, mesh);
	//	u->vtkPolyDataToSurfaceMesh(input, clipper);
	//	try
	//	{
	//		u->Clip(mesh, clipper);
	//		cout << "clip success" << endl;
	//		u->FillHole(mesh, 10, 10);
	//		vtkPolyData* s = u->SurfaceMeshToPolyData(mesh);
	//		if (s->GetNumberOfPoints() > 0)
	//			sliceLayers[i] = (s);
	//	}
	//	catch (exception e)
	//	{
	//		cout << "使用VTK进行切片" << endl;
	//		vtkPolyData* s = this->ClipByUsingVTK(layer, input);
	//		if (s->GetNumberOfPoints() > 0)
	//			sliceLayers[i] = (s);
	//	}
	//	});
	//*****串行处理偏置面切割*****
	Mesh clipper;  //切割器为原模型
	u->vtkPolyDataToSurfaceMesh(input, clipper);
	u->RepairSelfIntersectionAndNomManifold(clipper);
	for (size_t i = 0; i < offsetLayers.size(); i++)
	{
		vtkPolyData* layer = offsetLayers[i];

		Mesh mesh; //被切割对象为当前层
		u->vtkPolyDataToSurfaceMesh(layer, mesh);
		try
		{
			u->Clip(mesh, clipper);
			cout << "clip success" << endl;
			u->FillHole(mesh, 10, 10);
			vtkPolyData* s = u->SurfaceMeshToPolyData(mesh);
			if (s->GetNumberOfPoints() > 0)
				sliceLayers.push_back(s);
		}
		catch (exception e)
		{
			cout << "使用VTK进行切片" << endl;
			vtkPolyData* s = this->ClipByUsingVTK(layer, input);
			if (s->GetNumberOfPoints() > 0)
				sliceLayers.push_back(s);
		}

	}
	this->numLayers = sliceLayers.size();
	LOG("Complete clip operation");
	ProgressBar(90);

	//------------------------------孔洞检查--------------------------------
	for (size_t i = 0; i < sliceLayers.size(); i++)
	{
		if (i >= sliceLayers.size() || i < 0) { cout << "vetcor下标越界" << endl; break; }
		//提取边界
		vtkFeatureEdges* boundarys = vtkFeatureEdges::New();
		boundarys->SetInputData(sliceLayers[i]);
		boundarys->SetBoundaryEdges(true);
		boundarys->SetFeatureEdges(false);
		boundarys->SetNonManifoldEdges(false);
		boundarys->SetManifoldEdges(false);
		boundarys->Update();
		//检查连通性，查看是否大于1
		vtkPolyDataConnectivityFilter* connectivity = vtkPolyDataConnectivityFilter::New();
		connectivity->SetInputConnection(boundarys->GetOutputPort());
		connectivity->SetExtractionModeToAllRegions();
		connectivity->Update();
		//存入结果集this->layers
		if (connectivity->GetNumberOfExtractedRegions() > 1)
		{
			vtkFillHolesFilter* fillHoles = vtkFillHolesFilter::New();
			fillHoles->SetInputData(sliceLayers[i]);
			fillHoles->SetHoleSize(15);
			fillHoles->Update();
			cout << "修复切割面孔洞" << endl;
			vtkSmartPointer<vtkDoubleArray> thicknessField = vtkSmartPointer<vtkDoubleArray>::New();
			thicknessField->SetNumberOfTuples(fillHoles->GetOutput()->GetNumberOfPoints());
			thicknessField->SetNumberOfComponents(1);
			thicknessField->FillValue(settings->get<double>("曲面层厚"));
			thicknessField->SetName("Thickness");
			fillHoles->GetOutput()->GetPointData()->SetScalars(thicknessField);
			this->layers->AddItem(fillHoles->GetOutput());
		}
		else
		{
			vtkSmartPointer<vtkDoubleArray> thicknessField = vtkSmartPointer<vtkDoubleArray>::New();
			thicknessField->SetNumberOfTuples(sliceLayers[i]->GetNumberOfPoints());
			thicknessField->SetNumberOfComponents(1);
			thicknessField->FillValue(settings->get<double>("曲面层厚"));
			thicknessField->SetName("Thickness");
			sliceLayers[i]->GetPointData()->SetScalars(thicknessField);
			this->layers->AddItem(sliceLayers[i]);
		}
	}
	LOG("Complete hole filling");
	ProgressBar(100);
#ifdef EXPORT_LAYERS
	cout << "输出各层模型" << endl;
	this->ExportLayersPolyData();
#endif // EXPORT_LAYERS

}

void SliceFilter::SetSettings(Settings* input)
{
	this->SetCurveThickness(input->get<double>("曲面层厚"));
	this->SetTopAngleTheshold(input->get<double>("上表面提取角度阈值"));
	this->SetBottomAngleTheshold(input->get<double>("下表面提取角度阈值"));
	this->SetRemeshOn(input->get<double>("是否Remesh"));
	this->SetRemeshParameter(input->get<double>("Remesh目标边长"));
}

Settings* SliceFilter::GetSettings()
{
	return this->settings;
}

vector<vtkPolyData*> SliceFilter::GetSliceLayers()
{
	return this->sliceLayers;
}

vector<vtkPolyData*> SliceFilter::GetOffsetLayers()
{
	return this->offsetLayers;
}

vtkPolyDataCollection* SliceFilter::GetResultLayers()
{
	this->layers->InitTraversal();
	return this->layers;
}

vtkPolyData* SliceFilter::GetResultLayersData()
{
	this->layers->InitTraversal();
	cout << "切片层数：" << this->layers->GetNumberOfItems() << endl;
	if (this->layers->GetNumberOfItems() <= 1)
	{
		return this->layers->GetNextItem();
	}
	vtkAppendPolyData* append = vtkAppendPolyData::New();
	for (int i = 0; i < layers->GetNumberOfItems(); i++)
	{
		append->AddInputData(layers->GetNextItem());
	}
	append->Update();
	return append->GetOutput();
}

vtkPolyData* SliceFilter::GetTopSurface()
{
	return extract.GetTopSurface();
}

vtkPolyData* SliceFilter::GetBottomSurface()
{
	return extract.GetBottomSurface();
}

vtkPolyData* SliceFilter::GetSideSurface()
{
	return extract.GetSideSurface();
}

void SliceFilter::SetRemeshOn(bool input)
{
	this->isRemeshOn = input;
}

void SliceFilter::SetTopAngleTheshold(double angle)
{
	this->extract.SetTheshold(angle);
}

void SliceFilter::SetBottomAngleTheshold(double angle)
{
	this->extract.SetBottomThreshold(angle);
}

void SliceFilter::SetRemeshParameter(double param)
{
	this->remeshParameter = param;
}

void SliceFilter::SetCurveThickness(double thickness)
{
	this->curveThickness = thickness;
}



vtkPolyData* SliceFilter::ClipByUsingVTK(vtkPolyData* input, vtkPolyData* clipper)
{
	vtkImplicitPolyDataDistance* implicitPoly = vtkImplicitPolyDataDistance::New();
	implicitPoly->SetInput(clipper);

	vtkClipPolyData* clipFilter = vtkClipPolyData::New();
	clipFilter->SetInputData(input);
	clipFilter->SetClipFunction(implicitPoly);
	clipFilter->GenerateClippedOutputOn();
	clipFilter->Update();

	vtkFillHolesFilter* fill = vtkFillHolesFilter::New();
	fill->SetInputData(clipFilter->GetClippedOutput());
	fill->SetHoleSize(10);
	fill->Update();
	vtkPolyData* output = fill->GetOutput();

	implicitPoly->Delete();
	clipFilter->Delete();
	fill->Delete();

	return output;
}

#ifdef EXPORT_LAYERS
void SliceFilter::ExportLayersPolyData()
{
	int n = this->layers->GetNumberOfItems();
	this->layers->InitTraversal();
	for (int i = 1; i <= n; i++)
	{
		string filename = "D://layer" + to_string(i) + ".stl";
		vtkSTLWriter* writer = vtkSTLWriter::New();
		writer->SetFileName(filename.c_str());
		writer->SetInputData(this->layers->GetNextItem());
		writer->SetFileTypeToBinary();
		writer->Write();
		writer->Delete();
	}
	this->layers->InitTraversal();
}
#endif

