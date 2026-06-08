#if 0 
#include <vtkCone.h>
#include <vtkSmartPointer.h>
#include <vtkExtractEdges.h>
#include <vtkTubeFilter.h>
#include <vtkSphereSource.h>
#include <vtkGlyph3D.h>
#include <vtkPlane.h>
#include <vtkMath.h>
#include <vtkDelaunay2D.h>
#include <vtkPoints.h>
#include <vtkProperty.h>
#include <vtkPolyData.h>
#include <vtkSphere.h>
#include <vtkImplicitBoolean.h>
#include <vtkSampleFunction.h>
#include <vtkContourFilter.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>
#include <vtkWindow.h>
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkAutoInit.h>
VTK_MODULE_INIT(vtkRenderingOpenGL2)

int main()
{
	vtkSmartPointer<vtkCone> cone = vtkSmartPointer<vtkCone>::New();
	cone->SetAngle(20);

	vtkSmartPointer<vtkPlane> vertPlane = vtkSmartPointer<vtkPlane>::New();
	vertPlane->SetOrigin(0.1, 0, 0);
	vertPlane->SetNormal(-1, 0, 0);

	vtkSmartPointer<vtkPlane> basePlane = vtkSmartPointer<vtkPlane>::New();
	basePlane->SetOrigin(1.2, 0, 0);
	basePlane->SetNormal(1, 0, 0);
	
	vtkSmartPointer<vtkSphere> iceCream = vtkSmartPointer<vtkSphere>::New();
	iceCream->SetCenter(1.333, 0, 0);
	iceCream->SetRadius(0.5);

	vtkSmartPointer<vtkSphere> bite = vtkSmartPointer<vtkSphere>::New();
	bite->SetCenter(1.5, 0, 0.5);
	bite->SetRadius(0.25);

	//combine
	vtkSmartPointer<vtkImplicitBoolean> theCone = vtkSmartPointer<vtkImplicitBoolean>::New();
	theCone->SetOperationTypeToIntersection();
	theCone->AddFunction(cone);
	theCone->AddFunction(vertPlane);
	theCone->AddFunction(basePlane);

	vtkSmartPointer<vtkImplicitBoolean> theCream = vtkSmartPointer<vtkImplicitBoolean>::New();
	theCream->SetOperationTypeToDifference();
	theCream->AddFunction(iceCream);
	theCream->AddFunction(bite);

	vtkSmartPointer<vtkSampleFunction> theConeSample = vtkSmartPointer<vtkSampleFunction>::New();
	theConeSample->SetImplicitFunction(theCone);
	theConeSample->SetModelBounds(-1, 1.5, -1.25, 1.25, -1.25, 1.25);
	theConeSample->SetSampleDimensions(100, 100,  100);
	theConeSample->ComputeNormalsOff();

	vtkSmartPointer<vtkContourFilter> theConeSurface = vtkSmartPointer<vtkContourFilter>::New();
	theConeSurface->SetInputConnection(theConeSample->GetOutputPort());
	theConeSurface->SetValue(0, 0.0);

	vtkSmartPointer<vtkPolyDataMapper> coneMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
	coneMapper->SetInputConnection(theConeSurface->GetOutputPort());
	coneMapper->ScalarVisibilityOff();

	vtkSmartPointer<vtkActor> coneActor = vtkSmartPointer<vtkActor>::New();
	coneActor->SetMapper(coneMapper);
	coneActor->GetProperty()->SetColor(1, 0, 0);

	vtkSmartPointer<vtkSampleFunction> theCreamSample = vtkSmartPointer<vtkSampleFunction>::New();
	theCreamSample->SetImplicitFunction(theCream);
	theCreamSample->SetModelBounds(0, 2.5, -1.25, 1.25, -1.25, 1.25);
	theCreamSample->SetSampleDimensions(500, 500, 500);
	theCreamSample->ComputeNormalsOff();

	vtkSmartPointer<vtkContourFilter> theCreamSurface = vtkSmartPointer<vtkContourFilter>::New();
	theCreamSurface->SetInputConnection(theCreamSample->GetOutputPort());
	theCreamSurface->SetValue(0, 0.0);
	
	vtkSmartPointer<vtkPolyDataMapper> creamMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
	creamMapper->SetInputConnection(theCreamSurface->GetOutputPort());
	creamMapper->ScalarVisibilityOff();

	vtkSmartPointer<vtkActor> creamActor = vtkSmartPointer<vtkActor>::New();
	creamActor->SetMapper(creamMapper);
	creamActor->GetProperty()->SetColor(0, 1, 0);

	vtkNew<vtkMath> math;
	vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
	for (int i = 0; i < 50; i++)
	{
		double point[3];
		point[0] = math->Random(0, 1);
		point[1] = math->Random(0, 1);
		point[2] = 0;
		points->InsertNextPoint(point);
	}

	vtkSmartPointer<vtkPolyData> profile = vtkSmartPointer<vtkPolyData>::New();
	profile->SetPoints(points);

	vtkSmartPointer<vtkDelaunay2D> del = vtkSmartPointer<vtkDelaunay2D>::New();
	del->SetInputData(profile);
	del->SetTolerance(0.001);
	
	vtkSmartPointer<vtkPolyDataMapper> mapMesh = vtkSmartPointer<vtkPolyDataMapper>::New();
	mapMesh->SetInputConnection(del->GetOutputPort());
	
	vtkSmartPointer<vtkActor> meshActor = vtkSmartPointer<vtkActor>::New();;
	meshActor->SetMapper(mapMesh);
	meshActor->GetProperty()->SetColor(0, 0, 1);
	
	vtkSmartPointer<vtkExtractEdges> extract = vtkSmartPointer<vtkExtractEdges>::New();
	extract->SetInputConnection(del->GetOutputPort());  //del is result of delanuey

	vtkSmartPointer<vtkTubeFilter> tubes = vtkSmartPointer<vtkTubeFilter>::New();
	tubes->SetInputConnection(extract->GetOutputPort());
	tubes->SetRadius(0.01);
	tubes->SetNumberOfSides(6);
	tubes->Update();

	vtkSmartPointer<vtkPolyDataMapper> mapEdges = vtkSmartPointer<vtkPolyDataMapper>::New();
	mapEdges->SetInputConnection(tubes->GetOutputPort());

	vtkSmartPointer<vtkActor> edgeActor = vtkSmartPointer<vtkActor>::New(); 
	edgeActor->SetMapper(mapEdges);
	edgeActor->GetProperty()->SetColor(1, 1, 0);

	vtkSmartPointer<vtkSphereSource> sphere = vtkSmartPointer<vtkSphereSource>::New();
	sphere->SetRadius(0.025);
	sphere->SetThetaResolution(12);
	sphere->SetPhiResolution(12);

	vtkSmartPointer<vtkGlyph3D> spheres = vtkSmartPointer<vtkGlyph3D>::New();
	spheres->SetInputConnection(del->GetOutputPort());
	spheres->SetSourceConnection(del->GetOutputPort());
	spheres->Update();

	vtkSmartPointer<vtkPolyDataMapper> mapBalls = vtkSmartPointer<vtkPolyDataMapper>::New();
	mapBalls->SetInputConnection(spheres->GetOutputPort());

	vtkSmartPointer<vtkActor> ballActor = vtkSmartPointer<vtkActor>::New();
	ballActor->SetMapper(mapBalls);
	ballActor->GetProperty()->SetColor(0, 1, 1);

	vtkSmartPointer<vtkRenderer> renderer = vtkSmartPointer<vtkRenderer>::New();
	//renderer->AddActor(coneActor);
	//renderer->AddActor(creamActor);
	//renderer->AddActor(meshActor);
	renderer->AddActor(edgeActor);
	renderer->AddActor(ballActor);
	renderer->SetBackground(0, 0, 0);
	renderer->ResetCamera();

	vtkSmartPointer<vtkRenderWindow> renderWindow = vtkSmartPointer<vtkRenderWindow>::New();
	renderWindow->AddRenderer(renderer);
	renderWindow->SetSize(640, 320);
	
	vtkSmartPointer<vtkInteractorStyleTrackballCamera> ball = vtkSmartPointer<vtkInteractorStyleTrackballCamera>::New();

	vtkSmartPointer<vtkRenderWindowInteractor> rwi = vtkSmartPointer<vtkRenderWindowInteractor>::New();
	rwi->SetRenderWindow(renderWindow);
	rwi->SetInteractorStyle(ball);
	rwi->Initialize();
	rwi->Start();
}
#endif

#if 0
#include <iostream>
#include <math.h>
#include <vtk-9.0/vtkPolyDataMapper.h>
#include <vtkRenderer.h>
#include <vtkPolyData.h>
#include <vtkCamera.h>
#include <vtkProperty.h>
#include <vtkWindows.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkAutoInit.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkPoints.h>
#include <vtkCellData.h>
#include <vtkCell.h>
#include <vtkCellArray.h>
#include <vtkPointData.h>
#include <vtkPolyDataNormals.h>
#include <vtkPointSet.h>
#include <vtkDataArray.h>
#include <vtkDoubleArray.h>
#include <vtkFloatArray.h>
#include <vtkMath.h>
#include <vtkExtractUnstructuredGrid.h>
#include <vtkMergeFilter.h>
#include <vtkUnstructuredGrid.h>
#include <vtkUnstructuredGridAlgorithm.h>
#include <vtkCastToConcrete.h>
#include <vtkWarpVector.h>
#include <vtkConnectivityFilter.h>
#include <vtkGeometryFilter.h>
#include <vtkLookupTable.h>
#include <vtkDataSetSurfaceFilter.h>
#include <vtkIdList.h>
#include <vtkPolyDataConnectivityFilter.h>
#include <vtkLoopSubdivisionFilter.h>
#include <vtkLinearSubdivisionFilter.h>
#include <vtkButterflySubdivisionFilter.h>
#include <vtkFeatureEdges.h>
#include <vtkStripper.h>
#include <vtkCleanPolyData.h>
#include <vtkBooleanOperationPolyDataFilter.h>
#include <vtkExtractEdges.h>
#include <vtkTubeFilter.h>
#include <vtkProperty.h>
#include <vtkDelaunay2D.h>
#include <cmath>
#include <vtkDoubleArray.h>
#include <vtkFillHolesFilter.h>
#include <vtkClipPolyData.h>
#include <vtkImplicitPolyDataDistance.h>
#include <vtkIntersectionPolyDataFilter.h>
#include <vtkTriangleFilter.h>
#include <vtkAppendPolyData.h>
#include <vtkDijkstraGraphGeodesicPath.h>
#include <vtkContourFilter.h>
#include "vtkImplicitPolyData.h"
#include "FileReader.h"
VTK_MODULE_INIT(vtkRenderingOpenGL2)

void Normalize(double vector[3])
{
	const double uZero = 1e-6;
	double len = sqrtf(vector[0] * vector[0] + vector[1] * vector[1] + vector[2] * vector[2]);
	if (len < uZero)
		len = 1;
	len = 1 / len;
	vector[0] *= len;
	vector[1] *= len;
	vector[2] *= len;
}

int main()
{
	std::string filename = "D:\\hemiSphere.stl";
	FileReader fileReader(filename);
	vtkSTLReader* reader = fileReader.GetReader();
	vtkPolyData* polyData = fileReader.GetPolyData();

	int nPoints;
	int nNormals;
	int nCells;

	nPoints = polyData->GetNumberOfPoints();
	nCells = polyData->GetNumberOfCells();

	vtkNew<vtkPolyDataNormals> normalsFilter;
	normalsFilter->SetInputConnection(reader->GetOutputPort());
	normalsFilter->SetComputeCellNormals(1);
	normalsFilter->SetComputePointNormals(1);
	normalsFilter->SetSplitting(0);
	normalsFilter->SetConsistency(0);
	normalsFilter->Update();

	vtkDataArray* cellNormals = normalsFilter->GetOutput()->GetCellData()->GetNormals();
	nNormals = cellNormals->GetNumberOfTuples();

	double z[3] = { 0,0,1 };

	vtkMath *math;

	vtkNew<vtkPolyData> surface;

	vtkNew<vtkPoints> points;
	points->Allocate(nPoints);
	points->DeepCopy(polyData->GetPoints());
	for (int i = 0; i < points->GetNumberOfPoints(); i++)
	{
		vtkIdType id = i;
		double zero[3] = { 0,0,0 };
		points->SetPoint(id, zero);
	}
	vtkNew<vtkCellArray> cellArray;

	vtkPointSet* pointSet;

	vtkIdList* pointIdList = vtkIdList::New();
	//pointIdList->Allocate(nPoints);

	int cellType;

	for (int i = 0; i < nNormals; i++)
	{
		//提取法向量
		double normal[3];
		cellNormals->GetTuple(i, normal);
		//计算法向量与Z轴的夹角
		double angle = acos(math->Dot(normal, z));
		double theshold = 3.14159 / 2;
	    if (angle > theshold)
		    continue;
		//提取上表面(面数据+拓扑信息）
		vtkCell* cell;
		vtkIdType cellId;
		cellId = i;
		cell = polyData->GetCell(cellId);
		cellType = cell->GetCellType();
		cellArray->InsertNextCell(cell);
		vtkIdList* pointList = cell->GetPointIds();
		for (int j = 0; j < pointList->GetNumberOfIds(); j++)
		{
			vtkIdType pointId = pointList->GetId(j);
			points->SetPoint(pointId, polyData->GetPoint(pointId));
		}
	}
	//利用提取的点和单元数据构建上表面
	surface->SetPoints(points);
	surface->SetPolys(cellArray);
	//提取最大的连通区域
	vtkNew<vtkPolyDataConnectivityFilter> connectivityFilter;
	connectivityFilter->SetInputData(surface);
	connectivityFilter->SetExtractionModeToLargestRegion();
	connectivityFilter->Update();
	//补洞前先判断是否封闭
	vtkNew<vtkFeatureEdges> featureEdges;
	featureEdges->SetInputConnection(connectivityFilter->GetOutputPort());
	featureEdges->BoundaryEdgesOn();
	featureEdges->FeatureEdgesOff();
	featureEdges->ManifoldEdgesOff();
	featureEdges->NonManifoldEdgesOff();
	featureEdges->Update();
	int nOpenEdges = featureEdges->GetOutput()->GetNumberOfCells();
	if (nOpenEdges)
	{
		cout << " 提取的上表面是封闭的" << endl;
	}
	else
	{
		cout << " 提取的上表面是非封闭的" << endl;
	}
	//对连通区域填补洞
	vtkNew<vtkFillHolesFilter> holeFilter;
	holeFilter->SetInputConnection(connectivityFilter->GetOutputPort());
	holeFilter->SetHoleSize(2);
	holeFilter->Update();
	//计算提取表面的顶点法向量
	vtkNew<vtkPolyDataNormals> surfaceNormals;
	surfaceNormals->SetInputConnection(holeFilter->GetOutputPort());
	surfaceNormals->SetComputePointNormals(1);
	surfaceNormals->SetComputeCellNormals(1);
	surfaceNormals->SetSplitting(0);
	surfaceNormals->SetConsistency(1);
	surfaceNormals->SetAutoOrientNormals(1);
	surfaceNormals->Update();
	//遍历顶点，利用法向量偏置顶点
	double thickness = 0.4;
	vtkDataArray* pointNormals = surfaceNormals->GetOutput()->GetPointData()->GetNormals();
	int nPointNormals = pointNormals->GetNumberOfTuples();
	vtkPolyData* normalData = surfaceNormals->GetOutput();
	
	vtkNew<vtkPoints> temp;
	temp->DeepCopy(normalData->GetPoints());
	//提取边界
	vtkNew<vtkFeatureEdges> boundryFilter;
	boundryFilter->SetInputConnection(surfaceNormals->GetOutputPort());
	boundryFilter->BoundaryEdgesOn();
	boundryFilter->FeatureEdgesOff();
	boundryFilter->ManifoldEdgesOff();
	boundryFilter->NonManifoldEdgesOff();
	boundryFilter->Update();

	vtkNew<vtkStripper> stripper;
	stripper->SetInputConnection(boundryFilter->GetOutputPort());
	stripper->JoinContiguousSegmentsOn();

	vtkNew<vtkCleanPolyData> cleanData;
	cleanData->SetInputConnection(stripper->GetOutputPort());
	cleanData->Update();
	
	vtkPolyData* boundryData = cleanData->GetOutput();

	for (int i = 0; i < nPointNormals; i++)
	{
		//提取每个顶点的坐标和法向量
		double *org;
		org = normalData->GetPoint(i);
		double* nor;
		nor = normalData->GetPointData()->GetNormals()->GetTuple(i);
		//根据顶点法向量偏置顶点坐标
		double tar[3];
		vtkIdType id = boundryData->FindPoint(org);
		bool isBoundry = false;
		/*if (id >= 0)  //边界的处理方法不通用
		{
			double* findPoint = boundryData->GetPoint(id);
			if (findPoint[0] != org[0] || findPoint[1] != org[1] || findPoint[2] != org[2])
				continue;
			else
				isBoundry = true;
		}*/
		if (isBoundry == false)//非边界顶点
		{
			math->MultiplyScalar(nor, thickness);
			math->Subtract(org, nor, tar);
		}
		else if(isBoundry == true) //边界顶点
		{
			double cosin = math->Dot(nor, z);
			double e[3] = { 0,0,-1 };
			math->MultiplyScalar(e, thickness);
			math->MultiplyScalar(e, 1 / cosin);
			math->Subtract(org, e, tar);
		}
		
		//更新原数据
		temp->SetPoint(i,tar);
	}
	normalData->SetPoints(temp);

	vtkNew<vtkExtractEdges> surfaceEdge;
	surfaceEdge->SetInputData(normalData);

	vtkNew<vtkTubeFilter> tubeFilter;
	tubeFilter->SetInputConnection(surfaceEdge->GetOutputPort());
	tubeFilter->SetRadius(0.01);
	tubeFilter->SetNumberOfSides(6);
	tubeFilter->Update();

	vtkImplicitPolyDataDistance* implicitPoly = vtkImplicitPolyDataDistance::New();
	implicitPoly->SetInput(normalData);
	//implicitPoly->SetTolerance(0.5);

	vtkNew<vtkClipPolyData> clipData;
	clipData->SetInputData(polyData);
	clipData->SetClipFunction(implicitPoly);
	clipData->GenerateClippedOutputOn();
	clipData->Update();

	vtkNew<vtkTriangleFilter> triangleFilter;
	triangleFilter->SetInputConnection(clipData->GetOutputPort());
	triangleFilter->Update();

	//得到了被切片后的模型
	vtkNew<vtkIntersectionPolyDataFilter> intersectFilter;
	intersectFilter->SetInputData(0, polyData);
	intersectFilter->SetInputData(1, normalData);
	intersectFilter->SplitFirstOutputOff();
	intersectFilter->SplitSecondOutputOn();
	intersectFilter->SetTolerance(0.8);
	intersectFilter->ComputeIntersectionPointArrayOn();
	intersectFilter->CheckMeshOn();
	intersectFilter->Update();

	vtkNew<vtkAppendPolyData> appendFilter;
	appendFilter->SetInputData(normalData);
	appendFilter->AddInputData(clipData->GetClippedOutput());
	appendFilter->Update();

	// Create model actor
	vtkNew<vtkPolyDataMapper> modelMapper;
	modelMapper->SetInputData(polyData);
	modelMapper->ScalarVisibilityOff();

	vtkNew<vtkActor> modelActor;
	modelActor->GetProperty()->SetColor(0.825,0.825,0.825);
	modelActor->SetMapper(modelMapper);

	// Create surface actor
	vtkNew<vtkPolyDataMapper> surfaceMapper;
	surfaceMapper->SetInputConnection(connectivityFilter->GetOutputPort());
	surfaceMapper->ScalarVisibilityOff();

	vtkNew<vtkActor> surfaceActor;
	surfaceActor->GetProperty()->SetColor(0.825, 0.825, 0.825);
	surfaceActor->SetMapper(surfaceMapper);

	vtkNew<vtkPolyDataMapper> subdivisionMapper;
	subdivisionMapper->SetInputData(holeFilter->GetOutput());
	subdivisionMapper->ScalarVisibilityOff();

	vtkNew<vtkActor> subdivisionActor;
	subdivisionActor->GetProperty()->SetColor(0.825, 0.825, 0.825);
	subdivisionActor->SetMapper(subdivisionMapper);

	vtkNew<vtkPolyDataMapper> offsetMapper;
	offsetMapper->SetInputData(normalData);
	offsetMapper->ScalarVisibilityOff();

	vtkNew<vtkActor> offsetActor;
	offsetActor->GetProperty()->SetColor(0.825, 0.825, 0.825);
	offsetActor->SetMapper(offsetMapper);

	vtkNew<vtkPolyDataMapper> cleanMapper;
	cleanMapper->SetInputConnection(boundryFilter->GetOutputPort());
	cleanMapper->ScalarVisibilityOff();

	vtkNew<vtkActor> cleanActor;
	cleanActor->GetProperty()->SetColor(0.825, 0, 0);
	cleanActor->SetMapper(cleanMapper);

	//vtkNew<vtkPolyDataMapper> booleanMapper;
	//booleanMapper->SetInputConnection(differenceFilter->GetOutputPort());
	//booleanMapper->ScalarVisibilityOff();

	//vtkNew<vtkActor> booleanActor;
	//booleanActor->GetProperty()->SetColor(0, 0.825, 0);
	//booleanActor->SetMapper(booleanMapper);

	vtkNew<vtkPolyDataMapper> edgeMapper;
	edgeMapper->SetInputConnection(tubeFilter->GetOutputPort());
	edgeMapper->ScalarVisibilityOff();

	vtkNew<vtkActor> edgeActor;
	edgeActor->GetProperty()->SetColor(0, 0, 0.825);
	edgeActor->SetMapper(edgeMapper);

	vtkNew<vtkPolyDataMapper> clipMapper;
	clipMapper->SetInputData(clipData->GetOutput());
	clipMapper->ScalarVisibilityOff();

	vtkNew<vtkActor> clipActor;
	clipActor->GetProperty()->SetColor(0, 0.825, 0.825);
	clipActor->SetMapper(clipMapper);

	vtkNew<vtkPolyDataMapper> intersectMapper;
	intersectMapper->SetInputConnection(intersectFilter->GetOutputPort(2));
	intersectMapper->ScalarVisibilityOff();

	vtkNew<vtkActor> intersectActor;
	intersectActor->GetProperty()->SetColor(0.225, 0.625, 0.825);
	intersectActor->SetMapper(intersectMapper);

	vtkNew<vtkPolyDataMapper> appendMapper;
	appendMapper->SetInputConnection(appendFilter->GetOutputPort());
	appendMapper->ScalarVisibilityOff();

	vtkNew<vtkActor> appendActor;
	appendActor->GetProperty()->SetColor(0.225, 0.625, 0.825);
	appendActor->SetMapper(appendMapper);

	//路径规划算法
	//选取零参考点
	vtkPolyData* testData;
	//vtkNew<vtkPolyData> dd;
	//vtkPoints* ddp;
	//ddp = poly[0]->GetPoints();
	//dd->SetPoints(ddp);

	//vtkNew<vtkDelaunay2D> subdivision;
	//subdivision->SetInputData(dd);
	//subdivision->Update();

	testData = connectivityFilter->GetOutput();
	vtkPoints* ps = testData->GetPoints();
	//以第0点作为零参考点
	int zeroIdx = 0;
	//计算所有顶点到零参考点的测地距离
	vtkNew<vtkDijkstraGraphGeodesicPath> pathFilter;
	pathFilter->SetInputData(testData);
	int num = testData->GetNumberOfPoints();

	vtkDoubleArray* distanceArray = vtkDoubleArray::New();
	distanceArray->SetNumberOfTuples(num);
	distanceArray->SetNumberOfComponents(1);

	for (int i = 0; i < num; i++)
	{
		pathFilter->SetStartVertex(zeroIdx);
		pathFilter->SetEndVertex(i);
		pathFilter->Update();
		//路径的顶点坐标集
		vtkIdList* l = pathFilter->GetIdList();
		int nl = l->GetNumberOfIds();
		//测地距离
		double distance = 0;
		//遍历测地路径，累计距离
		for (int j = 0; j < nl; j++)
		{
			double a[3];
			double b[3];

			int idx1 = l->GetId(j);
			double* p1 = testData->GetPoint(idx1);
			a[0] = p1[0]; a[1] = p1[1]; a[2] = p1[2];

			if (j + 1 >= nl)
				break;

			int idx2 = l->GetId((int)(j + 1));
			double* p2 = testData->GetPoint(idx2);
			b[0] = p2[0]; b[1] = p2[1]; b[2] = p2[2];

			vtkMath* math;
			double result = sqrt(math->Distance2BetweenPoints(a, b));
			distance = distance + result;
		}
		distanceArray->SetTuple1(i, distance);
	}
	//将各点的测地距离值加入为顶点属性构建测地距离场(目前是double值，精度较高，需要容忍值)
	testData->GetPointData()->SetScalars(distanceArray);
	vtkDataArray* tempArray = testData->GetPointData()->GetScalars();

	double scalarRange[2];
	testData->GetScalarRange(scalarRange);

	vtkLookupTable* lut = vtkLookupTable::New();
	lut->SetHueRange(0.0, 0.67);
	lut->SetNumberOfColors(256);
	lut->Build();

	vtkNew<vtkContourFilter> tempcontour;
	tempcontour->SetInputData(testData);
	tempcontour->GenerateValues(100, scalarRange); //(scalarRange[1] - scalarRange[0]) / 0.4
	tempcontour->Update();

	vtkNew<vtkExtractEdges> pathEdges;
	pathEdges->SetInputConnection(connectivityFilter->GetOutputPort());
	pathEdges->Update();

	vtkNew<vtkTubeFilter> pathTube;
	pathTube->SetInputConnection(pathEdges->GetOutputPort());
	pathTube->SetRadius(0.1);
	pathTube->SetNumberOfSides(6);
	pathTube->Update();
	
	vtkNew<vtkPolyDataMapper> pathMapper;
	pathMapper->SetInputConnection(tempcontour->GetOutputPort());
	pathMapper->ScalarVisibilityOff();

	vtkNew<vtkActor> pathActor;
	pathActor->GetProperty()->SetColor(0.0, 0.0, 0.825);
	pathActor->SetMapper(pathMapper);

	vtkNew<vtkPolyDataMapper> pathTubeMapper;
	pathTubeMapper->SetInputConnection(pathTube->GetOutputPort());
	pathTubeMapper->ScalarVisibilityOff();

	vtkNew<vtkActor> pathTubeActor;
	pathTubeActor->GetProperty()->SetColor(0.0, 0.825, 0);
	pathTubeActor->SetMapper(pathTubeMapper);

	



	vtkNew<vtkCamera> camera;
	camera->SetPosition(0, -1, 0);
	camera->SetFocalPoint(0, 0, 0);

	double leftViewport[4] = { 0.0, 0.0, 0.25, 1.0 };
	double middleViewport[4] = { 0.25, 0.0, 0.5, 1.0 };
	double rightViewport[4] = { 0.5, 0.0, 0.75, 1.0 };
	double oddViewport[4] = { 0.75, 0.0, 1.0, 1.0 };

	vtkRenderer* render = vtkRenderer::New();
	render->SetViewport(leftViewport);
	render->AddActor(modelActor);
	render->SetBackground(0, 0, 0);
	render->SetActiveCamera(camera);
	render->ResetCamera();

	vtkRenderer* render2 = vtkRenderer::New();
	render2->SetViewport(middleViewport);
	//render2->AddActor(surfaceActor);
	render2->AddActor(pathTubeActor);
	render2->AddActor(pathActor);
	render2->SetBackground(0, 0, 0);
	render2->SetActiveCamera(camera);
	render2->ResetCamera();

	vtkRenderer* render3 = vtkRenderer::New();
	render3->SetViewport(rightViewport);
	//render3->AddActor(subdivisionActor);
	//render3->AddActor(offsetActor);
	render3->AddActor(clipActor);
	//render3->AddActor(intersectActor);
	render3->AddActor(cleanActor);
	render3->SetBackground(0, 0, 0);
	render3->SetActiveCamera(camera);
	render3->ResetCamera();

	vtkRenderer* render4 = vtkRenderer::New();
	render4->SetViewport(oddViewport);
	//render4->AddActor(intersectActor);
	//render4->AddActor(offsetActor);
	render4->AddActor(cleanActor);
	//render4->AddActor(edgeActor);
	render4->AddActor(appendActor);
	render4->SetBackground(0, 0, 0);
	render4->SetActiveCamera(camera);
	render4->ResetCamera();

	vtkRenderWindow* window = vtkRenderWindow::New();
	window->SetSize(1024, 512);
	window->AddRenderer(render);
	window->AddRenderer(render2);
	window->AddRenderer(render3);
	window->AddRenderer(render4);

	vtkInteractorStyleTrackballCamera* ball = vtkInteractorStyleTrackballCamera::New();

	vtkRenderWindowInteractor* iren = vtkRenderWindowInteractor::New();
	iren->SetRenderWindow(window);
	iren->SetInteractorStyle(ball);
	window->Render();
	iren->Initialize();
	iren->Start();

}

#endif

#if 0
#include<iostream>
//#include <vtkSTLReader.h>
//#include <vtkSTLWriter.h>
#include <vtk-9.0/vtkPolyDataMapper.h>
#include <vtkLODActor.h>
#include <vtkRenderer.h>
#include <vtkPolyData.h>
#include <vtkCamera.h>
#include <vtkLight.h>
#include <vtkProperty.h>
#include <vtkWindows.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkShrinkPolyData.h>
#include <vtkTriangle.h>
#include <vtkAutoInit.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkRenderPass.h>
#include <vtkOSPRayPass.h>
#include <vtkOSPRayRendererNode.h>
#include <vtkDijkstraGraphGeodesicPath.h>
#include <vtkCurvatures.h>
#include <vtkLookupTable.h>
#include <vtkScalarBarActor.h>
#include <vtkPointData.h>
#include <vtkSmoothPolyDataFilter.h>
#include <vtkMarchingContourFilter.h>
#include <vtkAxesActor.h>
#include <vtkOrientationMarkerWidget.h>
#include <vtkPlane.h>
#include <vtkQuadric.h>
#include <vtkNamedColors.h>
#include <vtkPoints.h>
#include <vtkClipPolyData.h>
#include <vtkDoubleArray.h>
#include <vtkCutter.h>
#include <vtkContourFilter.h>
#include <vtkOutlineFilter.h>
#include <vtkSampleFunction.h>
#include "FileReader.h"
VTK_MODULE_INIT(vtkRenderingOpenGL2)
VTK_MODULE_INIT(vtkInteractionStyle)

int main()
{
	std::string filename = "D:\\Bunny.stl";
	FileReader fileReader(filename);
	vtkSTLReader* reader = fileReader.GetReader();
	vtkPolyData* polyData = fileReader.GetPolyData();
	
	int nPoints;
	int nNormals;
	int nCells;
	
	nPoints = polyData->GetNumberOfPoints();
	nCells = polyData->GetNumberOfCells();
	nNormals = polyData->GetNumberOfPolys();
	cout << nPoints << " " << nNormals << " " << nCells << endl;

	vtkNew<vtkNamedColors> colors;
	int numberOfCuts = 30;

	double bounds[6];
	reader->GetOutput()->GetBounds(bounds);

	std::string outputfile = "D:\\test.stl";
	vtkSTLWriter* writer = vtkSTLWriter::New();
	writer->SetFileName(outputfile.c_str());

	vtkDijkstraGraphGeodesicPath* dijstra = vtkDijkstraGraphGeodesicPath::New();
	dijstra->SetInputData(reader->GetOutput());
	dijstra->SetStartVertex(0);
	dijstra->SetEndVertex(200);
	dijstra->Update();

	vtkCurvatures* curvatureFilter = vtkCurvatures::New();
	curvatureFilter->SetInputConnection(reader->GetOutputPort());
	curvatureFilter->SetCurvatureTypeToMaximum();
	curvatureFilter->Update();


	vtkSmoothPolyDataFilter* smoothFilter = vtkSmoothPolyDataFilter::New();
	smoothFilter->SetInputConnection(reader->GetOutputPort());
	smoothFilter->SetNumberOfIterations(100);
	smoothFilter->Update();

	double scalarRange[2];
	curvatureFilter->GetOutput()->GetScalarRange(scalarRange);

	vtkLookupTable* lut = vtkLookupTable::New();
	lut->SetHueRange(0.0, 0.6);
	lut->SetAlphaRange(1.0, 1.0);
	lut->SetValueRange(1.0, 1.0);
	lut->SetSaturationRange(1.0, 1.0);
	lut->SetNumberOfTableValues(256);
	lut->SetRange(scalarRange);
	lut->Build();

	vtkPolyDataMapper* mapper = vtkPolyDataMapper::New();
	mapper->SetInputData(curvatureFilter->GetOutput());
	mapper->SetLookupTable(lut);
	mapper->SetScalarRange(scalarRange);

	vtkPolyDataMapper* pathMapper = vtkPolyDataMapper::New();
	pathMapper->SetInputData(dijstra->GetOutput());

	vtkPolyDataMapper* smoothMapper = vtkPolyDataMapper::New();
	smoothMapper->SetInputConnection(smoothFilter->GetOutputPort());

	vtkActor* actor = vtkActor::New();
	actor->SetMapper(mapper);
	actor->GetProperty()->SetColor(colors->GetColor3d("Flesh").GetData());


	vtkAxesActor* axes = vtkAxesActor::New();
	axes->SetScale(10);

	vtkScalarBarActor* scalarBar = vtkScalarBarActor::New();
	scalarBar->SetLookupTable(mapper->GetLookupTable());
	scalarBar->SetTitle(curvatureFilter->GetOutput()->GetPointData()->GetScalars()->GetName());
	scalarBar->SetNumberOfLabels(5);

	vtkActor* pathActor = vtkActor::New();
	pathActor->SetMapper(pathMapper);
	pathActor->GetProperty()->SetColor(1, 0, 0);
	pathActor->GetProperty()->SetLineWidth(5);

	vtkActor* smoothActor = vtkActor::New();
	smoothActor->SetMapper(smoothMapper);

	//////////////////////Clip/////////////////////////////
	vtkNew<vtkPlane> plane;
	plane->SetOrigin((bounds[1] + bounds[0]) / 2.0, (bounds[3] + bounds[2]) / 2.0,
		(bounds[5] + bounds[4]) / 2.0);
	plane->SetNormal(0, 0, 1);

	// Create Scalars
	vtkNew<vtkDoubleArray> scalars;
	int numberOfPoints = reader->GetOutput()->GetNumberOfPoints();
	scalars->SetNumberOfTuples(numberOfPoints);
	vtkPoints* pts = reader->GetOutput()->GetPoints();
	for (int i = 0; i < numberOfPoints; ++i)
	{
		double point[3];
		pts->GetPoint(i, point);
		scalars->SetTuple1(i, plane->EvaluateFunction(point));
	}
	reader->GetOutput()->GetPointData()->SetScalars(scalars);
	reader->GetOutput()->GetPointData()->GetScalars()->GetRange();

	// Create cutter
	vtkNew<vtkContourFilter> cutter;
	cutter->SetInputConnection(reader->GetOutputPort());
	cutter->ComputeScalarsOff();
	cutter->ComputeNormalsOff();
	cutter->GenerateValues(
		numberOfCuts,
		.99 * reader->GetOutput()->GetPointData()->GetScalars()->GetRange()[0],
		.99 * reader->GetOutput()->GetPointData()->GetScalars()->GetRange()[1]);

	vtkNew<vtkPolyDataMapper> cutterMapper;
	cutterMapper->SetInputConnection(cutter->GetOutputPort());
	cutterMapper->ScalarVisibilityOff();

	// Create cut actor
	vtkNew<vtkActor> cutterActor;
	cutterActor->GetProperty()->SetColor(colors->GetColor3d("Banana").GetData());
	cutterActor->GetProperty()->SetLineWidth(2);
	cutterActor->SetMapper(cutterMapper);

	// Create model actor
	vtkNew<vtkPolyDataMapper> modelMapper;
	modelMapper->SetInputData(polyData);
	modelMapper->ScalarVisibilityOff();

	vtkNew<vtkActor> modelActor;
	modelActor->GetProperty()->SetColor(colors->GetColor3d("Flesh").GetData());
	modelActor->SetMapper(modelMapper);


	vtkClipPolyData* clipData = vtkClipPolyData::New();
	clipData->SetInputConnection(reader->GetOutputPort());
	clipData->SetClipFunction(plane);
	clipData->GenerateClippedOutputOn();
	//clipData->SetValue(127.5);
	clipData->GenerateClipScalarsOff();
	clipData->InsideOutOn();
	clipData->GetOutput()->GetPointData()->CopyScalarsOff();
	clipData->Update();

	vtkCutter* cutterData = vtkCutter::New();
	cutterData->SetInputConnection(reader->GetOutputPort());
	cutterData->SetCutFunction(plane);
	cutterData->Update();

	vtkPolyDataMapper* clipMapper = vtkPolyDataMapper::New();
	clipMapper->SetInputConnection(clipData->GetOutputPort());

	vtkPolyDataMapper* clipedMapper = vtkPolyDataMapper::New();
	clipedMapper->SetInputConnection(clipData->GetClippedOutputPort());

	vtkActor* clipActor = vtkActor::New();
	clipActor->SetMapper(clipMapper);

	vtkActor* clipedActor = vtkActor::New();
	clipedActor->SetMapper(clipedMapper);

	vtkPolyDataMapper* cutMapper = vtkPolyDataMapper::New();
	cutMapper->SetInputConnection(cutterData->GetOutputPort());

	vtkActor* cutActor = vtkActor::New();
	cutActor->SetMapper(cutMapper);

	vtkNew<vtkQuadric> quadric;
	quadric->SetCoefficients(.5, 1, .2, 0, .1, 0, 0, .2, 0, 0);
	vtkNew<vtkSampleFunction> sample;
	sample->SetSampleDimensions(50, 50, 50);
	sample->SetImplicitFunction(quadric);

	vtkNew<vtkContourFilter> contour;
	contour->SetInputConnection(sample->GetOutputPort());
	contour->GenerateValues(5, 0, 1.2);

	vtkNew<vtkPolyDataMapper> contourMapper;
	contourMapper->SetInputConnection(contour->GetOutputPort());
	contourMapper->SetScalarRange(0, 1.2);

	vtkNew<vtkActor> contourActor;
	contourActor->SetMapper(contourMapper);

	vtkClipPolyData* clippedData = vtkClipPolyData::New();
	clippedData->SetInputConnection(reader->GetOutputPort());
	clippedData->SetClipFunction(plane);
	clippedData->GenerateClippedOutputOn();
	clippedData->Update();

	vtkPolyDataMapper* clippedMapper = vtkPolyDataMapper::New();
	clippedMapper->SetInputConnection(clippedData->GetOutputPort());

	vtkActor* clippedActor = vtkActor::New();
	clippedActor->SetMapper(clippedMapper);
	clippedActor->GetProperty()->SetColor(colors->GetColor3d("Flesh").GetData());

	// Create outline
	vtkNew<vtkOutlineFilter> outline;
	outline->SetInputConnection(sample->GetOutputPort());

	vtkNew<vtkPolyDataMapper> outlineMapper;
	outlineMapper->SetInputConnection(outline->GetOutputPort());

	vtkNew<vtkActor> outlineActor;
	outlineActor->SetMapper(outlineMapper);
	outlineActor->GetProperty()->SetColor(colors->GetColor3d("Brown").GetData());
	outlineActor->GetProperty()->SetLineWidth(3.0);

	
	/*writer->SetInputConnection(reader->GetOutputPort());
	writer->SetFileTypeToBinary();
	writer->Write();*/
	
	vtkOSPRayPass* osprayPass = vtkOSPRayPass::New();

	vtkCamera* camera = vtkCamera::New();
	camera->SetPosition(1, 1, 1);
	camera->SetFocalPoint(0, 0, 0);

	double leftViewport[4] = { 0.0, 0.0, 0.5, 1.0 };
	double rightViewport[4] = { 0.5, 0.0, 1.0, 1.0 };

	
	
	vtkRenderer* render = vtkRenderer::New();
	//render->AddActor(clippedActor);
	//render->AddActor(contourActor);
	//render->AddActor(outlineActor);
	render->AddActor(modelActor);
	render->AddActor(cutterActor);
	//render->AddActor(pathActor);
	//render->AddActor2D(scalarBar);
	render->SetViewport(leftViewport);
	render->SetBackground(0, 0, 0);
	//render->SetActiveCamera(camera);
	render->ResetCamera();
	//render->GetActiveCamera()->Zoom(1.5);
	//render->SetPass(osprayPass);


	vtkRenderer* render2 = vtkRenderer::New();
	render2->AddActor(clipedActor);
	render2->SetViewport(rightViewport);
	render2->SetBackground(0, 0, 0);
	render2->ResetCamera();

	vtkRenderer* smoothRender = vtkRenderer::New();
	smoothRender->AddActor(smoothActor);
	smoothRender->SetViewPoint(rightViewport);
	smoothRender->SetBackground(0, 0, 0);
	//smoothRender->SetActiveCamera(camera);
	smoothRender->ResetCamera();

	vtkRenderWindow* window = vtkRenderWindow::New();
	window->SetSize(600, 300);
	window->AddRenderer(render);
	window->AddRenderer(render2);
	//window->AddRenderer(smoothRender);
	
	//window->SetMultiSamples(0);

	

	vtkInteractorStyleTrackballCamera* ball = vtkInteractorStyleTrackballCamera::New();

	vtkRenderWindowInteractor* iren = vtkRenderWindowInteractor::New();
	iren->SetRenderWindow(window);
	iren->SetInteractorStyle(ball);

	vtkOrientationMarkerWidget* widget = vtkOrientationMarkerWidget::New();
	widget->SetOutlineColor(0.93, 0.57, 0.13);
	widget->SetOrientationMarker(axes);
	widget->SetInteractor(iren);
	widget->SetViewport(0.0, 0.0, 0.3, 0.3);
	widget->SetEnabled(1);
	widget->InteractiveOn();

	window->Render();
	iren->Initialize();
	//iren->Render();
	iren->Start();

	reader->Delete();
	mapper->Delete();
	actor->Delete();
	render->Delete();
	window->Delete();
	iren->Delete();

	return 0;
}
#endif

//提取表面等距离偏置切片功能
#if 0
#include <iostream>
#include <cmath>
#include <string>
#include <vector>
#include "FileReader.h"
#include "Slicer.h"
#include "Window.h"
#include "FunctionFilter.h"
#include "ExtractSurfaceFilter.h"
#include "Actor.h"
#include "PathFilter.h"
#include "OffsetFilter.h"
#include "ClipFilter.h"
#include "Utility.h"
#include "ConnectPointsToLine.h"
#include "ResamplePolyLineFilter.h"
#include "GcodeWriter.h"

#include <vtkFeatureEdges.h>
#include <vtkConnectivityFilter.h>
#include <vtkSphereSource.h>
#include <vtkStripper.h>
#include <vtkIdFilter.h>
#include <vtkSelectVisiblePoints.h>
#include <vtkLabeledDataMapper.h>
#include <vtkActor2D.h>
#include <vtkPointData.h>
#include <vtkArrowSource.h>
#include <vtkMaskPoints.h>
#include <vtkGlyph3D.h>
#include <vtkPolyDataNormals.h>
#include <vtkDoubleArray.h>
#include "IsoContourFilter.h"
#include "GeneratePathFilter.h"
#include "GeodeticFieldFilter.h"

using namespace std;

int main()
{
	std::string filename = "D:\\hemisphere.stl";
	FileReader fileReader(filename);

	vtkSmartPointer<vtkPolyData> polyData;
	polyData = fileReader.GetPolyData();
	//TODO:找出准确的方法判断循环结束条件
	
	int idx = 0;	
	vtkActorCollection* collection = vtkActorCollection::New();
	collection->InitTraversal();

	vector<Actor> actor(100);
	vector<vtkPolyData*> poly(100);

	bool flag = false;
	int tag1 = 0;
	int tag2 = 0;

	//曲面分层循环
	do
	{
		ExtractSurfaceFilter extract;
		extract.SetTheshold(20);
		extract.SetHoleSize(5);
		extract.SetReduction(0.0);
		extract.Filter(polyData);

		OffsetFilter offset;
		offset.Filter(extract.GetOutputData());

		/*ExtractSurfaceFilter extractSurface;
		extractSurface.Filter(offset.GetOutputData());*/

		ClipFilter clip;
		clip.SetOriginalModel(polyData);
		clip.Filter(offset.GetOutputData());

		poly[idx] = offset.GetOutputData();

		actor[idx].SetInput(offset.GetOutputPort());
		actor[idx].SetRandomColorOn();
		collection->AddItem(actor[idx].GetActor());

		polyData = clip.GetClippedOutputData();

		vtkNew<vtkFeatureEdges> edge;
		edge->SetInputData(polyData);
		edge->BoundaryEdgesOn();
		edge->FeatureEdgesOff();
		edge->ManifoldEdgesOff();
		edge->NonManifoldEdgesOff();
		edge->Update();

		vtkNew<vtkConnectivityFilter> connect;
		connect->SetInputConnection(edge->GetOutputPort());
		connect->Update();

		if (flag == false)
		{
			tag1 = connect->GetNumberOfExtractedRegions();
			tag2 = connect->GetNumberOfExtractedRegions();
			flag = true;
		}
		else
		{
			tag2 = connect->GetNumberOfExtractedRegions();
		}
		idx++;
		cout << "一层切片完成" << endl;
	} while (idx<1);
	
	//各层路径规划
	vector<vtkPolyDataCollection*> layerPaths(idx);
	int mode = 0;
	vtkPolyData* tmp;
	//TODO:idx=1是测试作用，原来记录了曲面层的层数，要真是层数的话把这一行删掉
	//idx = 1;
	//遍历曲面层，为每一层生成路径点
	vtkActorCollection* contourCollection = vtkActorCollection::New();
	contourCollection->InitTraversal();

	vector<Actor> contouractor(100);

	for (int i = 0; i < idx; i++)
	{
		//计算测地距离场
		cout << "path process " << ((double)i / (double)idx) * 100 << "%" << endl;
		GeodeticFieldFilter geodetic;
		geodetic.Filter(poly[i]);
		//生成等高线
		IsoContourFilter contour;
		contour.SetDiameter(0.5);
		contour.Filter(geodetic.GetOutputData(), geodetic.getGeodeticField());
		contour.PrintInfomation();

		contouractor[idx].SetInput(contour.GetOutputData());
		contouractor[idx].SetRandomColorOn();
		contourCollection->AddItem(contouractor[idx].GetActor());
		//处理每一层等高线为路径有序点集
		GeneratePathFilter paths;
		paths.Filter(contour);
		//将单层路径点集存入切片层路径缓存中
		layerPaths[i] = paths.GetPaths();
	}
	cout << "path process 100%" << endl;
	//TODO:连接登高轮廓线
	
	//TODO:输出Gcode代码
	GcodeWriter gcoder;
	if (!gcoder.GenerateGcode(layerPaths))
	{
		cout << "生成Gcode失败" << endl;
	}

	//结果可视化
	Window win;
	//for (int l = 0; l < idx; l++)
	//{
	//	vtkPolyDataCollection* pathCollection = layerPaths[l];
	//	pathCollection->InitTraversal();
	//	for (int i = 0; i < pathCollection->GetNumberOfItems(); i++)
	//	{
	//		Actor actor;
	//		vtkPolyData* cur = static_cast<vtkPolyData*>(pathCollection->GetItemAsObject(i));
	//		actor.SetInput(cur);
	//		//输出控制台：检查拓扑顺序
	//		/*
	//		if (i == 5)
	//		{
	//			Utility* utility = Utility::GetInstance();
	//			vtkActor2D* label = utility->PointsIndexLabelActor(cur);
	//			win.AddActor(label);
	//			vtkDataArray *order = cur->GetPointData()->GetScalars(); 
	//			for (int k = 0; k < cur->GetNumberOfPoints(); k++)
	//			{
	//				double p[3];
	//				cur->GetPoint(k, p);
	//				vtkIdType id = cur->FindPoint(p);
	//				vtkIdType od = order->GetTuple1(id);
	//				cout << "id:" << id << "  or:" << od << endl;
	//			}
	//		}
	//		*/
	//		actor.GetActor()->GetProperty()->SetPointSize(1);
	//		win.AddActor(actor.GetActor());
	//	}
	//}
	Utility* u = Utility::GetInstance();
	win.AddPathsDisplay(layerPaths[0]);
	//win.AddActor(contourCollection);
	int t = 0;
	win.AddActor(u->GenerateGlobalAxis());
	win.SetBackgroundColor(0, 0, 0);
	win.Start();

	return 0;
}

#endif

//表面测地距离轮廓线切片功能
#if 0
#include <iostream>
#include <cmath>
#include <string>
#include <vector>
#include "FileReader.h"
#include "Window.h"
#include "FunctionFilter.h"
#include "Actor.h"
#include "BottomFilter.h"
#include "GeodeticFieldFilter.h"
#include "PrintPlatform.h"
#include <vtkPointData.h>
#include <vtkContourFilter.h>
#include "vtkFastMarchingGeodesicDistance.h"
#include "ResamplePolyLineFilter.h"
#include "SortPointsFilter.h"
#include "SurfaceReconstructionFilter.h"
#include <vtkCellArray.h>
#include <vtkIdList.h>
#include <vtkCellData.h>
#include <vtkPolyDataMapper.h>
#include <vtkScalarsToColors.h>
#include <vtkScalarBarWidget.h>
#include <vtkScalarBarActor.h>
#include <vtkClipPolyData.h>
#include <vtkPlane.h>
#include <vtkPolyDataConnectivityFilter.h>
#include <vtkTable.h>
#include <vtkPCAStatistics.h>
#include <vtkPolyDataCollection.h>
#include <vector>
#include <queue>
#include <vtkGlyph3DMapper.h>
#include <vtkSphereSource.h>
#include <vtkParametricSpline.h>
#include <vtkParametricFunctionSource.h>
#include <vtkDataArrayCollection.h>
#include <vtkPolyLine.h>
#include <vtkCellArray.h>
#include <vtkKdTree.h>
#include <vtkPointsProjectedHull.h>
#include "ConnectPointsToLine.h"
#include <vtkParametricSpline.h>
#include <vtkParametricFunctionSource.h>
#include <vtkCardinalSpline.h>
#include <vtkSplineFilter.h>
#include <vtkDelaunay2D.h>
#include <vtkDataSetMapper.h>
#include <vtkProperty.h>
#include <vtkFillHolesFilter.h>
#include <vtkPolyDataNormals.h>
#include <vtkSurfaceReconstructionFilter.h>
#include <vtkSelectPolyData.h>
#include <vtkDelaunay3D.h>
#include <vtkTransform.h>
#include <vtkTransformPolyDataFilter.h>
#include <vtkPlaneSource.h>
#include <vtkLinearSubdivisionFilter.h>
#include <vtkLoopSubdivisionFilter.h>
#include <vtkButterflySubdivisionFilter.h>
#include <vtkMinimalStandardRandomSequence.h>
#include <vtkBoundedPointSource.h>
#include <time.h>
#include <vtkClipClosedSurface.h>
#include <vtkImplicitPolyDataDistance.h>
#include <vtkClipPolyData.h>
#include <vtkSmoothPolyDataFilter.h>
#include "PathFilter.h"
using namespace std;

int main()
{
	std::string filename = "D:\\Bunny.stl";
	FileReader fileReader(filename);

	double thickness = 0.2;
	vtkSmartPointer<vtkPolyData> polyData;
	polyData = fileReader.GetPolyData();

	vtkPoints* points = polyData->GetPoints();
	int number = points->GetNumberOfPoints();
	//1.提取出底部边界与顶点
	BottomFilter bottom;
	bottom.SetBottomHeight(0.1);
	bottom.Filter(polyData);
	vtkPoints* bottomPoints = bottom.GetBottomPoints();
	//1.1 将模型底部切掉
	vtkPlane* plane = vtkPlane::New();
	plane->SetOrigin(0, 0, thickness);
	plane->SetNormal(0, 0, 1);
	vtkNew<vtkClipPolyData> clip;
	clip->SetInputData(polyData);
	clip->SetClipFunction(plane);
	clip->Update();
	polyData = clip->GetOutput();

	//2.计算每个每个点到底部边界的测地距离，计算出测地距离
	GeodeticFieldFilter field;
	field.Filter(polyData,bottomPoints);
	vtkDoubleArray* geodetic = field.getGeodeticField();
	polyData->GetPointData()->SetScalars(geodetic);
	//3.计算等高线
	double range[2] = { 0,thickness };
	field.GetOutputData()->GetScalarRange(range);	

	//3.1提取最大连通分量
	vtkNew<vtkPolyDataConnectivityFilter> connectivity;
	connectivity->SetInputData(field.GetOutputData());
	connectivity->SetExtractionModeToLargestRegion();
	connectivity->Update();

	//3.2自适应提取等高线
	vtkNew<vtkPolyDataCollection> contourCollection;
	vtkNew<vtkPolyDataCollection> projectedCollection;
	vtkNew<vtkDataArrayCollection> normalsCollection;
	contourCollection->InitTraversal();
	projectedCollection->InitTraversal();
	normalsCollection->InitTraversal();

	int idx = 0;
	//n取了底边的上一层，底边可以通过求边界得到
	double n = range[0];
	while(n<4)
	{
		vtkNew<vtkContourFilter> contour;
		contour->SetInputData(connectivity->GetOutput());
		contour->SetValue(idx++, n);
		contour->Update(); //计算得到一条等高线
		contourCollection->AddItem(contour->GetOutput());
		//取出单条等高线顶点
		vtkPoints* points;
		points = contour->GetOutput()->GetPoints();
		//计算PCA主成分分析
		vtkNew<vtkDoubleArray> xArray;
		xArray->SetNumberOfComponents(1);
		xArray->SetName("x");
		vtkNew<vtkDoubleArray> yArray;
		yArray->SetNumberOfComponents(1);
		yArray->SetName("y");
		vtkNew<vtkDoubleArray> zArray;
		zArray->SetNumberOfComponents(1);
		zArray->SetName("z");
		vtkDoubleArray* normals = vtkDoubleArray::New();
		normals->SetNumberOfComponents(3);
		normals->SetNumberOfTuples(1);
		

		for (int i = 0; i < points->GetNumberOfPoints(); i++)
		{
			double* p = points->GetPoint(i);
			xArray->InsertNextValue(p[0]);
			yArray->InsertNextValue(p[1]);
			zArray->InsertNextValue(p[2]);
		}

		vtkNew<vtkTable> datasetTable;
		datasetTable->AddColumn(xArray);
		datasetTable->AddColumn(yArray);
		datasetTable->AddColumn(zArray);

		vtkNew<vtkPCAStatistics> pca;
		pca->SetInputData(vtkStatisticsAlgorithm::INPUT_DATA,datasetTable);
		pca->SetColumnStatus("x", 1);
		pca->SetColumnStatus("y", 1);
		pca->SetColumnStatus("z", 1);
		pca->RequestSelectedColumns();
		pca->SetDeriveOption(true);
		pca->Update();
		//取出特征值
		vtkNew<vtkDoubleArray> eigenValues;
		pca->GetEigenvalues(eigenValues);
		//取出特征向量
		vtkNew<vtkDoubleArray> eigenVector;
		pca->GetEigenvector(2, eigenVector);
		double origin[3] = { 0,0,0 };
		double normal[3];
		normal[0] = (-1) * eigenVector->GetValue(0);
		normal[1] = (-1) * eigenVector->GetValue(1);
		normal[2] = (-1) * eigenVector->GetValue(2);
		//使用特征向量平面化轮廓 
		vtkNew<vtkPoints> projectedPoint;
		vtkNew<vtkPlane> plane;
		plane->SetOrigin(origin);
		plane->SetNormal(normal);
		normals->InsertNextTuple3(normal[0], normal[1], normal[2]);
		normalsCollection->AddItem(normals);

		for (int i = 0; i < points->GetNumberOfPoints(); i++)
		{
			double* p = points->GetPoint(i);
			double newPoint[3] = { 0,0,0 };
			plane->ProjectPoint(p, origin, normal, newPoint);
			projectedPoint->InsertNextPoint(newPoint);
		}
		vtkNew<vtkPolyData> projectedPolyData;
		projectedPolyData->SetPoints(projectedPoint);
		projectedPolyData->BuildCells();
		projectedPolyData->BuildLinks();
		projectedCollection->AddItem(projectedPolyData);

		n += 2;
	}

	//3D原等高线
	contourCollection->InitTraversal();
	contourCollection->GetNextItem();
	vtkPolyDataMapper* mapper = vtkPolyDataMapper::New();
	mapper->SetInputData(contourCollection->GetNextItem());
	mapper->GetLookupTable()->SetRange(range[0], range[1]);
	mapper->ScalarVisibilityOn();
	mapper->UseLookupTableScalarRangeOn();
	
	Actor actor;
	actor.SetInput(mapper);
	//actor.SetRandomColorOn();
	
	//投影平面化等高线
	vtkSmartPointer<vtkSphereSource> pointsSphere =
		vtkSmartPointer<vtkSphereSource>::New();
	pointsSphere->SetPhiResolution(21);
	pointsSphere->SetThetaResolution(21);
	pointsSphere->SetRadius(.1);

	projectedCollection->InitTraversal();
	projectedCollection->GetNextItem();

	//Test:Random point
	projectedCollection->InitTraversal();
	projectedCollection->GetNextItem();

	//double p0[3] = { 3.0, 1.0, 0.0 };
	//double p1[3] = { 4.0, 4.0, 0.0 };
	//double p2[3] = { 1.0, 3.0, 0.0 };
	//double p3[3] = { 5.0, 2.0, 0.0 };
	//vtkSmartPointer<vtkPoints> pts =
	//	vtkSmartPointer<vtkPoints>::New();
	//pts->InsertNextPoint(p0);
	//pts->InsertNextPoint(p1);
	//pts->InsertNextPoint(p2);
	//pts->InsertNextPoint(p3);
	vtkPoints* pts = projectedCollection->GetNextItem()->GetPoints();

	ConnectPointsToLine connect;
	connect.Connect(pts);
	
	ResamplePolyLineFilter resample;
	resample.Filter(connect.GetOutputData());

	vtkNew<vtkPolyDataConnectivityFilter> connectivityFilter;
	connectivityFilter->SetInputData(resample.GetOutputData());
	connectivityFilter->SetExtractionModeToAllRegions();
	connectivityFilter->Update();

	//取出法向量求出旋转轴重建表面
	normalsCollection->InitTraversal();
	vtkDoubleArray* n1data = (vtkDoubleArray*)normalsCollection->GetNextItem();
	SurfaceReconstructionFilter surface;
	surface.Filter(connectivityFilter->GetOutput(), n1data->GetTuple3(0));

	//为重建表面做路径规划
	PathFilter path;
	path.SetZeroPointToCenter(surface.GetOutputData());
	path.SetSliceModeToXaxis();
	path.Filter(surface.GetOutputData());

	projectedCollection->InitTraversal();
	projectedCollection->GetNextItem();
	vtkNew<vtkGlyph3DMapper> pointsMapper;
	pointsMapper->SetInputData(projectedCollection->GetNextItem());
	pointsMapper->SetSourceConnection(pointsSphere->GetOutputPort());
	
	
	vtkSmartPointer<vtkActor> pointsActor =
		vtkSmartPointer<vtkActor>::New();
	pointsActor->SetMapper(pointsMapper);
	pointsActor->GetProperty()->SetColor(0, 1, 0);

	Actor actor2;
	actor2.SetInput(path.GetOutputData());
	//actor2.SetRandomColorOn();
	actor2.GetActor()->GetProperty()->SetRepresentationToWireframe();

	Actor actor3;
	actor3.SetInput(resample.GetOutputData());
	actor3.SetRandomColorOn();
	//TODO:可以将平台功能加入到window中
	PrintPlatform platform;

	Window window;
	window.AddActor(actor.GetActor());
	//window.AddActor(pointsActor);
	window.AddActor(actor2.GetActor());
	window.AddActor(actor3.GetActor());
	//window.AddActor(platform.getActor());
	window.Start();

}

#endif

//Filter Test
#if 1
#define CGAL_PMP_USE_CERES_SOLVER

#include <vtkActor.h>
#include <vtkBandedPolyDataContourFilter.h>
#include <vtkCamera.h>
#include <vtkCellArray.h>
#include <vtkFloatArray.h>
#include <vtkNamedColors.h>
#include <vtkNew.h>
#include <vtkPointData.h>
#include <vtkPolyDataMapper.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkRenderer.h>
#include <vtkSphereSource.h>
#include <vtkDoubleArray.h>
#include <vtkPointData.h>
#include <vtkCellData.h>
#include <vtkFloatArray.h>
#include <vtkThresholdPoints.h>
#include "Actor.h"
#include "Window.h"
#include "IsoContourFilter.h"
#include "GeodeticFieldFilter.h"
#include <vtkIdFilter.h>
#include <vtkLabeledDataMapper.h>
#include <vtkProperty.h>
#include <vtkActor2D.h>
#include <vtkTextProperty.h>
#include "Utility.h"
#include <vtkPolyDataNormals.h>
#include <vtkArrowSource.h>
#include <vtkGlyph3D.h>
#include "GeneratePathFilter.h"
#include "GcodeWriter.h"
#include "CubeAxesActor.h"
#include <vtkTransform.h>
#include <vtkTransformPolyDataFilter.h>
#include <vtkMath.h>
#include <cmath>
#include <vtkPolyLine.h>
#include "FileReader.h"
#include "ClipFilter.h"
#include "ExtractSurfaceFilter.h"
#include "OffsetFilter.h"
#include "Settings.h"
#include <vtkSmoothPolyDataFilter.h>
#include <vtkSphereSource.h>
#include <vtkSelectionNode.h>
#include <vtkTriangleFilter.h>
#include <vtkDataSetMapper.h>
#include <vtkSelection.h>
#include <vtkExtractSelection.h>
#include <set>
#include <queue>
#include <vtkCell.h>
#include <vtkIdFilter.h>
#include <vtkLabeledDataMapper.h>
#include <vtkActor2D.h>
#include <vtkCellCenters.h>
#include <vtkCharArray.h>
#include <vtkColorTransferFunction.h>
#include <vtkThreshold.h>
#include <vtkThresholdPoints.h>
#include <vtkDataSetSurfaceFilter.h>
#include <vtkFillHolesFilter.h>
#include "GeodeticFieldFilter.h"
#include "IsoContourFilter.h"
#include "GeneratePathFilter.h"
#include  <vtkFeatureEdges.h>
#include "OffsetFilter.h"
#include <vtkContourFilter.h>
#include <vtkSurfaceReconstructionFilter.h>
#include <vtkReverseSense.h>
#include <vtkSmoothPolyDataFilter.h>
#include <vtkQuadricDecimation.h>
#include <vtkCleanPolyData.h>
#include <vtkWarpVector.h>
#include <vtkPointLocator.h>
#include <vtkCellLocator.h>
#include <vtkIdFilter.h>
#include <vtkDistancePolyDataFilter.h>
#include <vtkHausdorffDistancePointSetFilter.h>
#include <vtkSurfaceReconstructionFilter.h>
#include <vtkButterflySubdivisionFilter.h>
#include <vtkPlaneSource.h>
//#include <vtkIsotropicDiscreteRemeshing.h>
#include "vtkIsotropicRemeshingFilter.h"
#include <vtkIntersectionPolyDataFilter.h>
#include <vtkImplicitPolyDataDistance.h>
#include <vtkClipPolyData.h>
#include <vtkBooleanOperationPolyDataFilter.h>
#include <vtkGlyph3DMapper.h>
#include <vtkMassProperties.h>
#include <vtkAppendPolyData.h>
#include "SliceFilter.h"
#include "PathPlanningFilter.h"
#include "Animation.h"
#include "SupportStructurePlane.h"
#include "PlaneSlicer.h"
#include "SupportStructureGrid.h"

using namespace std;
using namespace vcg;

Utility* u = Utility::GetInstance();
int nps;

vtkPolyData* Clip(vtkPolyData* layer, vtkPolyData* polyData)
{
	//用于对偏移面修正朝向
	vtkPolyDataNormals* normalFilter = vtkPolyDataNormals::New();
	normalFilter->SetInputData(layer);
	normalFilter->SetComputePointNormals(1);
	normalFilter->SetComputeCellNormals(1);
	normalFilter->SetSplitting(0);
	normalFilter->SetConsistency(1);
	normalFilter->SetAutoOrientNormals(1);
	normalFilter->Update();
	layer = normalFilter->GetOutput();

	CGAL::Timer t;
	cout << "Clip remesh" << endl;
	t.start();
	Mesh mesh; //被切割对象为当前层
	Mesh clipper;  //切割器为原模型
	u->vtkPolyDataToSurfaceMesh(layer, mesh);
	u->vtkPolyDataToSurfaceMesh(polyData, clipper);
	u->Clip(mesh, clipper);
	t.stop();
	cout << "end clip" << endl;
	cout << "clip cost time: " << t.time() << endl;
	//TODO:这里的fillHole应该根据实际情况进行选取半径大小
	u->FillHole(mesh, 10, 10);
	//TODO:增加一个判断条件来启用补充填孔
	//补充填孔。这里CGAL的填孔会填不完整。
	vtkFillHolesFilter* fill = vtkFillHolesFilter::New();
	fill->SetInputData(u->SurfaceMeshToPolyData(mesh));
	fill->SetHoleSize(20);
	fill->Update();
	return fill->GetOutput();
}

list<list<pathNode>> CombinePaths(GeneratePathFilter vtk_paths, GeneratePathFilter cgal_paths, int num)
{
	cout << "开始组合路径" << endl;
	//取出用list存储的路径集合
	auto vtkLinkedPaths = vtk_paths.GetLinkedPaths();
	cout << vtkLinkedPaths.size() << endl;
	auto cgalLinkedPaths = cgal_paths.GetLinkedPaths();
	cout << cgalLinkedPaths.size() << endl;
	//取出等值线范围
	double* vtk_range = vtk_paths.GetContourRange();
	cout << vtk_range[0] << " " << vtk_range[1] << endl;
	double* cgal_range = cgal_paths.GetContourRange();
	cout << cgal_range[0] << " " << cgal_range[1] << endl;
	//将路径集合从list改用vector存储，方便遍历修改
	vector<list<pathNode>> vtkVectorPaths;
	vector<list<pathNode>> cgalVectorPaths;

	for (auto iter = vtkLinkedPaths.begin(); iter != vtkLinkedPaths.end(); iter++)
	{
		vtkVectorPaths.push_back(*iter);
	}

	for (auto iter = cgalLinkedPaths.begin(); iter != cgalLinkedPaths.end(); iter++)
	{
		cgalVectorPaths.push_back(*iter);
	}
	cout << "开始遍历替换" << endl;
	//取出值为第一条和第二条和第三条的路径
	double d = vtk_paths.GetDiameter();
	double vtk_value = vtk_range[0] + d / 2;
	double cgal_value = cgal_range[0] + d / 2;
	//替换路径操作做num次
	for (int i = 0; i < num; i++)
	{
		cout << "当前测地线值序列为" << i << ",vtk值为：" << vtk_value << "，cgal值为：" << cgal_value;
		//记录要用来替换的路径编号,目的将vtk的头三条路径替换到cgal中
		vector<int> vtk_index;
		vector<int> cgal_index;
		//找出vtk中所有vtk_value的路径
		for (int j = 0; j < vtkVectorPaths.size(); j++)
		{
			if (vtkVectorPaths[j].front().scalar == vtk_value)
			{
				vtk_index.push_back(j);
			}
		}
		cout << "vtk找到路径数量：" << vtk_index.size();
		//找出cgal中所有cgal_value的路径
		for (int j = 0; j < cgalVectorPaths.size(); j++)
		{
			if (cgalVectorPaths[j].front().scalar == cgal_value)
			{
				cgal_index.push_back(j);
			}
		}
		cout << ",cgal找到路径数量：" << cgal_index.size() << endl;
		int size = cgal_index.size() <= vtk_index.size() ? cgal_index.size() : vtk_index.size();
		for (int j = 0; j < size; j++)
		{
			cgalVectorPaths[cgal_index[j]] = vtkVectorPaths[vtk_index[j]];
		}
		vtk_value += d;
		cgal_value += d;
	}
	cout << "开始重新组织路径" << endl;
	//将结果路径集合重新以list组织，用于返回统一后续操作的输入
	list<list<pathNode>> combinePaths;
	for (int i = 0; i < cgalVectorPaths.size(); i++)
	{
		combinePaths.push_back(cgalVectorPaths[i]);
	}
	return combinePaths;
}

vtkPolyData* refpolydata = vtkPolyData::New();
vtkPolyData* tmp = vtkPolyData::New();

vtkPolyData* Planner(vtkPolyData* layer)
{
	
	//------------------------边界模式----------------------
	cout << "提取边界" << endl;
	vtkFeatureEdges* boundary = vtkFeatureEdges::New();
	boundary->SetInputData(layer);
	boundary->SetBoundaryEdges(true);
	boundary->SetFeatureEdges(false);
	boundary->SetManifoldEdges(false);
	boundary->SetNonManifoldEdges(false);
	boundary->Update();
	vtkPolyDataConnectivityFilter* connect = vtkPolyDataConnectivityFilter::New();
	connect->SetInputData(boundary->GetOutput());
	connect->SetExtractionModeToLargestRegion();
	connect->Update();
	//-------------------------Y轴模式----------------------
	//平面的起点
	double* center = layer->GetCenter();
	//法向量中心点向Y轴方向
	double normal[3] = {  0,center[1],0 };
	//创建切割平面
	vtkNew<vtkPlane> plane;
	plane->SetOrigin(center);
	plane->SetNormal(normal);
	//计算模型与平面的交线
	vtkCutter* cutter = vtkCutter::New();
	cutter->SetCutFunction(plane);
	cutter->SetInputData(layer);
	cutter->SetGenerateTriangles(true);
	cutter->Update();
	cout << "完成X轴模式参考点计算" << endl;
	layer = u->ModifyVertices(layer, cutter->GetOutput());
	cout << "计算测地距离场" << endl;
	GeodeticFieldFilter geodetic;
	geodetic.SetComputeModeToCGAL();
    geodetic.Filter(layer, cutter->GetOutput()); //cutter->GetOutput()   connect->GetOutput()

	cout << "计算等高线" << endl;
	IsoContourFilter contour;
	contour.Filter(geodetic.GetOutputData(), geodetic.getGeodeticField());

	cout << "完成路径规划" << endl; 

	GeneratePathFilter gpath;
	gpath.isVisualizeThePath(false);
	vtkPolyData* paths = gpath.GenerateLinkedPath(contour, 1);

	vector<Path> printpaths;
	printpaths.push_back(gpath.GetPrintPath());

	GcodeWriter gcoder;
	gcoder.GenerateGcode(printpaths);
	return paths;
}


int main()
{
	
	FileReader reader;
	reader.SetFileName("D://Clip.stl");
	reader.StlRead();
	vtkPolyData* polyData = reader.GetPolyData();

	FileReader layerReader;
	layerReader.SetFileName("D://Layer_3.stl");
	layerReader.StlRead();
	vtkPolyData* layer = layerReader.GetPolyData();

	//ExtractSurfaceFilter extract;
	//extract.SetBottomThreshold(8);
	//extract.ExtractTopSurface(polyData);
	//extract.ExtractBottomSurface(extract.GetPolyData());
	//extract.ExtractSideSurface(extract.GetPolyData());

	//layer = extract.GetSideSurface();

	//vtkTransform* s = vtkTransform::New();
	//s->Scale(0.5, 0.5, 0.6);
	//s->Update();
	//vtkTransformPolyDataFilter* scale = vtkTransformPolyDataFilter::New();
	//scale->SetInputData(layer);
	//scale->SetTransform(s);
	//scale->Update();
	//layer = scale->GetOutput();

	////layer = u->SmoothMeshByVCG(layer, 10);
	//layer = u->RemeshByVCG(layer); //路径规划前remesh应该可选
	////
	//vtkPolyData* remeshed = Planner(layer);
	////
	//Actor actor;
	//actor.SetInput(remeshed);
	//
	////
	//Actor actor2;
	//actor2.SetInput(layer);

	//
	//Window win;
	//win.AddActor(actor.GetActor());
	//win.AddActor(actor2.GetActor());
	//win.SetBackgroundColor(1, 1, 1);
	//win.Start();



	
	//-------------------------------缩小模型尺寸---------------------------------
	vtkTransform* s = vtkTransform::New();
	s->Scale(0.5, 0.5, 0.6);
	s->Update();
	vtkTransformPolyDataFilter* scale = vtkTransformPolyDataFilter::New();
	scale->SetInputData(polyData);
	scale->SetTransform(s);
	scale->Update();
	polyData = scale->GetOutput();

	double curveThickness = 0.4;    //曲面厚度
	//---------------------------------------曲面切片------------------------------
	cout << "----------------------曲面切片-----------------" << endl;
	SliceFilter slicer;
	Settings settings;
	settings.SetThickness(curveThickness);
	slicer.SetRemeshOn(true);
	slicer.Filter(polyData);
	vtkPolyDataCollection* layers = slicer.GetResultLayers();

	cout << "---------------------曲面路径规划--------------" << endl;
	PathPlanningFilter planner;
	planner.SetRemeshOn(true);
	planner.SetSmoothOn(true);
	planner.SetSubdivision(false);
	planner.Filter(slicer.GetResultLayers());
	vector<vtkPolyData*> paths = planner.GetPathsPolyData();

	//----------------------------------支撑结构切片--------------------------------
	cout << "---------------------生成支撑结构--------------" << endl;
	/*layers->InitTraversal();
	SupportStructurePlane support;
	support.SetSupportOriented(1);
	support.SetLayer(layers->GetNextItem());
	support.SetCurveThickness(curveThickness);
	support.GenerateSupportStructure();*/

	layers->InitTraversal();
	SupportStructureGrid support;
	support.SetLayer(layers->GetNextItem());
	support.SetInterval(3);
	support.SetCurveThickness(curveThickness);
	support.GenerateSupportStructure();

	cout << "---------------------支撑结构切片与路径规划--------------" << endl;
	PlaneSlicer planeslicer;
	planeslicer.Filter(support.GetSupportStructure());

	cout << "---------------------生成Gcode文件-----------------" << endl;
	GcodeWriter gcoder;
	gcoder.SetNozzleTemperature(220);
	gcoder.SetCurveSpeed(2400);
	gcoder.SetThickness(curveThickness);
	gcoder.SetPlaneSpeed(900);
	gcoder.SetExtrudeScale(1.2);
	gcoder.SetVariableSpeedContorl(false);
	gcoder.GenerateGcode(planner.GetPrintPaths(),planeslicer.GetPlanPaths());

	cout << "---------------------渲染窗口-------------------" << endl;
	Window win;
	win.DisplayCoordinateSystem(true);
	win.DisplayPrintPlatform(true);
	//layers->InitTraversal();
	//layers->GetNextItem();
	//int j = 0;
	//for (int i = 0; i < layers->GetNumberOfItems(); i++)
	//{
	//	if (j == 1) break;
	//	Actor actor;
	//	vtkPolyData* output = layers->GetNextItem();
	//	actor.SetInput(output);
	//	actor.SetRandomColorOn();
	//	win.AddActor(actor.GetActor());
	//	j++;
	//}
	/*for (int i = 0; i < paths.size()-1; i++)
	{
		if (i == 0)
		{
			Actor actor;
			actor.SetInput(paths[i]);
			actor.SetRandomColorOn();
			win.AddActor(actor.GetActor());
		}
		
	}*/

	Actor supportActor;
	supportActor.SetInput(planeslicer.GetOutputData());
	supportActor.SetRandomColorOn();
	win.AddActor(supportActor.GetActor());
	/*auto planes = planeslicer.GetLayers();
	for (int i = 0; i < planes.size(); i++)
	{
		Actor actor;
		actor.SetInput(planes[i]);
		win.AddActor(actor.GetActor());
	}*/
	win.SetBackgroundColor(1, 1, 1);
	cout << "win start" << endl;
	win.Start();

	char gcodename[] = "D://FiveAxisPrintting.gcode";
	FileReader gcodereader;
	gcodereader.SetFileName(gcodename);
	gcodereader.GcodeRead();

	vtkPoints* inputPoints = gcodereader.GetGcodePoints();
	vtkDoubleArray* inputRotates = gcodereader.GetGcodeRotates();

	Animation anim;
	//anim.SetFrameRate(30);
	anim.SetVisualizeNozzleTrack(true);
	anim.SetPoints(inputPoints, inputRotates);
	anim.Start();
	return 0;
}
#endif

//法向量旋转测试
#if 0

#include <iostream>
#include <vtkVertex.h>
#include <vtkSphereSource.h>
#include <vtkVertexGlyphFilter.h>
#include <vtkAnimationScene.h>
#include <vtkAnimationCue.h>
#include <vtkLineSource.h>
#include <vtkIntersectionPolyDataFilter.h>
#include <vtkImplicitPolyDataDistance.h>
#include <vtkCutter.h>
#include <vtkPointSmoothingFilter.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include "GcodeWriter.h"
//#include "Utility.h"
#include "Window.h"
#include "Animation.h"
#include "FileReader.h"
#include "ExtractSurfaceFilter.h"
#include "SliceFilter.h"
#include "PathPlanningFilter.h"


vtkPolyData* Plane()
{
	float w = 150;
	float h = 150;
	int half_w = w / 2;
	int half_h = h / 2;
	double origin[3];
	origin[0] = -half_w;
	origin[1] = -half_h;
	origin[2] = 0;
	double point1[3];
	point1[0] = half_w;
	point1[1] = -half_h;
	point1[2] = 0;
	double point2[3];
	point2[0] = -half_w;
	point2[1] = half_h;
	point2[2] = 0;
	double center[3];
	center[0] = 0;
	center[1] = 0;
	center[2] = 0;
	double normal[3];
	normal[0] = 0;
	normal[1] = 0;
	normal[2] = 1;
	double resolution_x = w / 10;
	double resolution_y = h / 10;

	vtkPlaneSource* plane = vtkPlaneSource::New();
	plane->SetCenter(center);
	plane->SetOrigin(origin);
	plane->SetNormal(normal);
	plane->SetPoint1(point1);
	plane->SetPoint2(point2);
	plane->SetResolution(resolution_x, resolution_y);
	plane->Update();

	vtkPlaneSource* origin_plane = vtkPlaneSource::New();
	origin_plane->SetCenter(center);
	origin_plane->SetOrigin(origin);
	origin_plane->SetNormal(normal);
	origin_plane->SetPoint1(point1);
	origin_plane->SetPoint2(point2);
	origin_plane->SetResolution(resolution_x, resolution_y);
	origin_plane->Update();
	return origin_plane->GetOutput();
}

int main()
{
	//-------------------------------------路径规划DeBug--------------------------------


	
	
	//-------------------------------------给丝量计算-----------------------------------
	/*float extrude_scale = 1.0;
	float plane_height = 0.2;
	float nozzle_diameter = 0.4;
	float filament_diameter = 1.75;

	vtkMath* math;
	double e = 0;
	double p[3] = { -20,-20,0.2 };
	double q[3] = { -20,20,0.2 };
	double distance = sqrt(math->Distance2BetweenPoints(p, q));
	e = extrude_scale * (plane_height * nozzle_diameter * distance) / (math->Pi() * 0.25 * (filament_diameter) * (filament_diameter));
	cout << "计算值: " << 2.66082+e << endl;

	float d = 1.330441 / 5 /4;
	for (int i = 0; i < 400; i++)
	{
		cout << d * i << endl;
	}*/
	//cout << "参考值: " << 2.47455 - 1.23728 << endl;
	//-------------------------------------旋转测试-------------------------------------
	//Utility* u = Utility::GetInstance();
	////测试多组数据
	//double p[3] = { -30,-30,0 };
	//double A = -30;
	//double B = 30;
	//
	//vtkPoints* points = vtkPoints::New();
	//points->InsertNextPoint(p);

	//vtkPolyData* plane = Plane();
	//
	//double q[3];
	//vtkTransform* t = vtkTransform::New();
	//t->RotateX(A);
	//t->RotateY(B);
	//t->TransformPoint(p, q);
	//t->Update();

	//vtkTransformPolyDataFilter* trans = vtkTransformPolyDataFilter::New();
	//trans->SetInputData(plane);
	//trans->SetTransform(t);
	//trans->Update();

	//vtkMath* math;
	//cout << "变换前坐标点:" << p[0] << " " << p[1] << " " << p[2] << endl;
	//cout << "旋转弧度值:  " << math->RadiansFromDegrees(A) << " " << math->RadiansFromDegrees(B) << endl;
	//cout << "变换后坐标点:" << q[0] << " " << q[1] << " " << q[2] << endl;
	////
	//vtkSphereSource* origin = vtkSphereSource::New();
	//origin->SetCenter(p);
	//origin->SetRadius(0.5);
	//origin->Update();

	//vtkSphereSource* target = vtkSphereSource::New();
	//target->SetCenter(q);
	//target->SetRadius(0.5);
	//target->Update();

	//Actor a1;
	//a1.SetInput(origin->GetOutput());

	//Actor a2;
	//a2.SetInput(target->GetOutput());
	//a2.SetRandomColorOn();

	//Actor p1;
	//p1.SetInput(plane);
	//p1.SetWireFrame();
	//
	//Actor p2;
	//p2.SetInput(trans->GetOutput());
	//p2.SetRandomColorOn();


	//Window win;
	//win.AddActor(u->GenerateGlobalAxis());
	//win.AddActor(a1.GetActor());
	//win.AddActor(a2.GetActor());
	//win.AddActor(p1.GetActor());
	//win.AddActor(p2.GetActor());
	//win.SetBackgroundColor(1, 1, 1);
	//win.Start();

	
	//------------------------------------GcodeAB轴可视化----------------------------------
	/*char filename[] = "D://2层颅骨.gcode";
	FileReader reader;
	reader.SetFileName(filename);
	reader.GcodeRead();
	 
	vtkPoints* inputPoints = reader.GetGcodePoints();
	vtkDoubleArray* inputRotates = reader.GetGcodeRotates();*/

	//double start = 0;
	//double step = 1;
	//vtkMath* math;
	//vtkPoints* points = vtkPoints::New();
	//vtkCellArray* cells = vtkCellArray::New();
	//for (int i = 0; i < inputRotates->GetNumberOfTuples(); i++)
	//{
	//	double ab[2];
	//	inputRotates->GetTuple(i, ab);
	//	vtkIdType pid[1];
	//	ab[0] = ab[0] / math->Pi() * 180;
	//	ab[1] = ab[1] / math->Pi() * 180;
	//	//检查每一个顶点是否超出45度角，修正旋转角度
	//	if (ab[0] < -45 || ab[0]>45 || ab[1] < -45 || ab[1]>45)
	//	{
	//		double p[3] = { ab[0],ab[1],0 };
	//		double o[3] = { 0,0,0 };
	//		double length = sqrt(math->Distance2BetweenPoints(p, o));
	//		double a = 45 / length;
	//		double vec[3];
	//		math->Subtract(p, o, vec);
	//		math->MultiplyScalar(vec, a);
	//		ab[0] = vec[0];
	//		ab[1] = vec[1];
	//	}
	//	pid[0] = points->InsertNextPoint(ab[0], ab[1], start);
	//	cells->InsertNextCell(1, pid);
	//	start += step;
	//}


	//cout << "begin resample" << endl;
	//vtkPolyData* out = vtkPolyData::New();
	//{
	//	vtkNew<vtkSCurveSpline> xSpline;
	//	vtkNew<vtkSCurveSpline> ySpline;
	//	vtkNew<vtkSCurveSpline> zSpline;

	//	vtkNew<vtkParametricSpline> spline;
	//	spline->SetXSpline(xSpline);
	//	spline->SetYSpline(ySpline);
	//	spline->SetZSpline(zSpline);
	//	
	//	spline->SetPoints(points);

	//	vtkParametricFunctionSource* functionSource =
	//		vtkParametricFunctionSource::New();
	//	functionSource->SetParametricFunction(spline);
	//	functionSource->SetUResolution(points->GetNumberOfPoints()/10);
	//	functionSource->SetVResolution(points->GetNumberOfPoints()/10);
	//	functionSource->SetWResolution(points->GetNumberOfPoints()/10);
	//	functionSource->Update();
	//	out = functionSource->GetOutput();
	//}
	//
	//{
	//	vtkNew<vtkKochanekSpline> xSpline;
	//	vtkNew<vtkKochanekSpline> ySpline;
	//	vtkNew<vtkKochanekSpline> zSpline;

	//	vtkNew<vtkParametricSpline> spline;
	//	spline->SetXSpline(xSpline);
	//	spline->SetYSpline(ySpline);
	//	spline->SetZSpline(zSpline);
	//	spline->SetPoints(out->GetPoints());

	//	vtkParametricFunctionSource* functionSource =
	//		vtkParametricFunctionSource::New();
	//	functionSource->SetParametricFunction(spline);
	//	functionSource->SetUResolution(5 * points->GetNumberOfPoints());
	//	functionSource->SetVResolution(5 * points->GetNumberOfPoints());
	//	functionSource->SetWResolution(5 * points->GetNumberOfPoints());
	//	functionSource->Update();
	//	out = functionSource->GetOutput();
	//}
	//
	//cout << "end resample" << endl;

	////游历全部顶点重采样
	//double end = points->GetPoint(points->GetNumberOfPoints() - 1)[2];
	//start = 0;
	//vtkPoints* resample = vtkPoints::New();
	//for (int i = 0; i < out->GetNumberOfPoints()-1; i++)
	//{
	//	double p[3], q[3];
	//	out->GetPoint(i, p);
	//	out->GetPoint(i + 1, q);
	//	if (p[2] == start)
	//	{
	//		resample->InsertNextPoint(p);
	//	}
	//	else if (q[2] == start)
	//	{
	//		resample->InsertNextPoint(q);
	//	}
	//	else if (p[2]<start && q[2]>start)
	//	{
	//		if ((start - p[2]) < (q[2] - start))
	//		{
	//			resample->InsertNextPoint(p);
	//		}
	//		else
	//		{
	//			resample->InsertNextPoint(q);
	//		}
	//	}
	//	else if (p[2] > start)
	//	{
	//		resample->InsertNextPoint(p);
	//	}
	//	else if (q[2] < start)
	//	{
	//		continue;
	//	}

	//	start += step;
	//	if (start > end)
	//	{
	//		if (resample->GetNumberOfPoints() != points->GetNumberOfPoints())
	//		{
	//			for (int j = resample->GetNumberOfPoints(); j < points->GetNumberOfPoints(); j++)
	//			{
	//				double p[3];
	//				points->GetPoint(j, p);
	//				resample->InsertNextPoint(p);
	//			}
	//		}
	//		break;
	//	}
	//}
	//vtkPolyData* polyData = vtkPolyData::New();
	//polyData->SetPoints(resample);
	//polyData->SetVerts(cells);

	//vtkLineSource* line = vtkLineSource::New();
	//line->SetPoints(points);
	//line->Update();

	//vtkLineSource* line2 = vtkLineSource::New();
	//line2->SetPoints(resample);
	//line2->Update();
	//cout << out->GetNumberOfPoints();

	//Actor actor;
	//actor.SetInput(out);
	//actor.SetRandomColorOn();
	//actor.SetWireFrame();
	//Actor actor1;
	//actor1.SetInput(polyData);
	//actor1.SetRandomColorOn();
	//actor1.GetActor()->GetProperty()->SetPointSize(5);

	//Actor actor2;
	//actor2.SetInput(line2->GetOutput());
	//actor2.SetRandomColorOn();

	//Window win;
	//win.AddActor(actor.GetActor());
	//////win.AddActor(actor1.GetActor());
	//win.AddRenderer(actor2.GetActor());
	//win.DisplayPrintPlatform();
	//win.SetBackgroundColor(1, 1, 1);
	//win.Start();
	
	//Animation anim;
	//anim.SetPoints(inputPoints,inputRotates);
	//anim.SetFrameRate(60);
	//anim.Start();

	//-------------------------------------提取上表面-----------------------------------
	//FileReader file;
	//file.SetFileName("D://skull.stl");
	//file.StlRead();
	//vtkPolyData* polyData = file.GetPolyData();

	//ExtractSurfaceFilter extract;
	//extract.ExtractTopSurface(polyData);
	//vtkPolyData* top = extract.GetTopSurface();

	//file.SetOutputFileName("D://spherelayer.stl");
	//file.StlWrite(top);

	//-------------------------------------模型可视化-----------------------------------
	//vtkSmartPointer<vtkPlaneSource> plane = vtkSmartPointer<vtkPlaneSource>::New();
	//plane->SetOrigin(2, 0, 0);
	//plane->SetPoint1(70, 0, 0);
	//plane->SetPoint2(2, 0, 70);
	//plane->SetCenter(36, 0, 36);
	//plane->SetNormal(0, 1, 0);
	//plane->Update();
	//vtkPolyData* planeData = plane->GetOutput();

	//double angle = 0;
	//double delta = 5;

	//vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
	//points->InsertNextPoint(0, -10, 10);
	//points->InsertNextPoint(6, -6, 10);
	//points->InsertNextPoint(10, 0, 10);
	//points->InsertNextPoint(6, 6, 10);
	//points->InsertNextPoint(0, 10, 10);
	//points->InsertNextPoint(-6, 6, 10);
	//points->InsertNextPoint(-10, 0, 10);
	//points->InsertNextPoint(-6, -6, 10);
	//points->InsertNextPoint(0, -10, 10);

	//vector<vtkPolyData*> collection;

	//vtkAppendPolyData* append = vtkAppendPolyData::New();
	//while (angle < 360)
	//{
	//	vtkTransform* trans = vtkTransform::New();
	//	trans->RotateZ(delta);
	//	trans->Update();

	//	vtkTransformPolyDataFilter* transform = vtkTransformPolyDataFilter::New();;
	//	transform->SetInputData(planeData);
	//	transform->SetTransform(trans);
	//	transform->Update();
	//	planeData = transform->GetOutput();
	//	collection.push_back(planeData);
	//	append->AddInputData(planeData);

	//	angle += delta;
	//}
	//append->Update();

	//vtkPoints* resamplePoints = vtkPoints::New();
	//for (int j = 0; j < collection.size(); j++)
	//{
	//	vtkSmartPointer<vtkOBBTree> tree =
	//		vtkSmartPointer<vtkOBBTree>::New();
	//	tree->SetDataSet(collection[j]);
	//	tree->BuildLocator();

	//	for (int i = 0; i < points->GetNumberOfPoints() - 1; i++)
	//	{
	//		double p1[3];
	//		double p2[3];
	//		double tolerance = 0.001;
	//		double t;
	//		double x[3];
	//		double pcoords[3];
	//		int subId;
	//		points->GetPoint(i, p1);
	//		points->GetPoint(i + 1, p2);
	//		tree->IntersectWithLine(p1, p2, tolerance, t, x, pcoords, subId);
	//		resamplePoints->InsertNextPoint(x);
	//	}
	//}
	//
	//
	//vtkAppendPolyData* spheres = vtkAppendPolyData::New();
	//for (int i = 0; i < resamplePoints->GetNumberOfPoints(); i++)
	//{
	//
	//	double center[3];
	//	resamplePoints->GetPoint(i, center);
	//	vtkSphereSource* sphere = vtkSphereSource::New();
	//	sphere->SetCenter(center);
	//	sphere->SetRadius(0.1);
	//	sphere->Update();
	//	spheres->AddInputData(sphere->GetOutput());
	//	
	//}
	//spheres->Update();

	//Actor actor2;
	//actor2.SetInput(spheres->GetOutput());
	//actor2.SetRandomColorOn();
	////actor2.SetWireFrame();

	//Actor actor3;
	//actor3.SetInput(append->GetOutput());
	//actor3.SetRandomColorOn();


	//Window win;
	//win.DisplayPrintPlatform(true);
	//win.DisplayCoordinateSystem(true);
	//win.AddActor(actor2.GetActor());
	////win.AddActor(actor3.GetActor());
	//win.SetBackgroundColor(1, 1, 1);
	//win.Start();


	//-------------------------------------测试顶点平滑-----------------------------------
	/*int NPts = 1500;
	vtkMath* math;
	math->RandomSeed(31415);
	vtkNew<vtkPoints> pts;
	pts->SetNumberOfPoints(NPts);

	vtkNew<vtkCellArray> verts;
	
	vtkNew<vtkFloatArray> scalars;
	scalars->SetNumberOfComponents(1);
	scalars->SetNumberOfTuples(NPts);

	vtkNew<vtkFloatArray> tensors;
	tensors->SetNumberOfComponents(6);
	tensors->SetNumberOfTuples(NPts);
	
	for (int i = 0; i < NPts; i++)
	{
		pts->SetPoint(i, math->Random(-1, 1), math->Random(-1, 1), 0);
		vtkIdType id[1];
		id[0] = i;
		verts->InsertNextCell(1, id);
		scalars->SetTuple1(i, math->Random(2, 5));
		tensors->SetTuple6(i, math->Random(1, 3), math->Random(-1, 1), math->Random(-1, 1),
			math->Random(1, 3), math->Random(-1, 1), 1);
	}

	vtkNew<vtkPolyData> pdata;
	pdata->SetPoints(pts);
	pdata->SetVerts(verts);
	pdata->GetPointData()->SetScalars(scalars);
	pdata->GetPointData()->SetTensors(tensors);

	vtkNew<vtkSphereSource> sph;
	sph->SetRadius(0.5);
	sph->SetCenter(0, 0, 0);
	sph->Update();

	vtkNew<vtkPointSmoothingFilter> smooth0;
	smooth0->SetInputData(pdata);
	smooth0->SetSmoothingModeToScalars();
	smooth0->SetNumberOfIterations(80);
	smooth0->SetNumberOfSubIterations(20);
	smooth0->EnableConstraintsOff();
	smooth0->SetMaximumStepSize(0.01);
	smooth0->SetNeighborhoodSize(20);
	smooth0->SetFixedAngle(50);
	smooth0->SetBoundaryAngle(100);
	smooth0->GenerateConstraintScalarsOn();
	smooth0->SetPackingFactor(1.5);
	smooth0->Update();
	
	vtkNew<vtkGlyph3D> glyph0;
	glyph0->SetInputData(smooth0->GetOutput());
	glyph0->SetSourceConnection(sph->GetOutputPort());
	glyph0->SetScaleModeToDataScalingOff();

	for (int i = 0; i < 10; i++)
	{
		double p[3];
		pts->GetPoint(i, p);
		cout << "x:" << p[0] << " y:" << p[1] << " z:" << p[2] << endl;
	}
	cout << endl;
	vtkPoints* newps = smooth0->GetOutput()->GetPoints();
	for (int i = 0; i < 10; i++)
	{
		double p[3];
		newps->GetPoint(i, p);
		cout << "x:" << p[0] << " y:" << p[1] << " z:" << p[2] << endl;
	}

	Actor actor;
	actor.SetInput(pdata);
	actor.SetRandomColorOn();
	
	Window win;
	win.AddActor(actor.GetActor());
	win.DisplayPrintPlatform();
	win.SetBackgroundColor(1, 1, 1);
	win.Start();*/


	


	

}






#endif

//支撑结构研究
#if 0

#include<iostream>
#include <deque>
#include <vector>
#include <vtkPlane.h>
#include <vtkPoints.h>
#include <vtkFeatureEdges.h>
#include <vtkPolyDataConnectivityFilter.h>
#include <vtkAppendPolyData.h>
#include <vtkTubeFilter.h>
#include <vtkConeSource.h>
#include <vtkTupleInterpolator.h>
#include <vtkVectorText.h>
#include <vtkTransformFilter.h>
#include <vtkCurvatures.h>

#include "Actor.h"
#include "Window.h"
#include "FileReader.h"
#include "Utility.h"
#include "IsoContourFilter.h"
#include "GeodeticFieldFilter.h"
#include "GeneratePathFilter.h"
#include "SupportStructureColumn.h"
#include "SupportStructurePlane.h"
#include "Animation.h"
#include "PlaneSlicer.h"
#include "PathPlanningFilter.h"
#include "GcodeWriter.h"
#include "SupportStructureGrid.h"

Utility* u = Utility::GetInstance();
vtkPolyData* layer = vtkPolyData::New();
vtkPolyData* printing;
vtkPolyData* Planner(vtkPolyData* layer)
{
	//------------------------边界模式----------------------
	cout << "提取边界" << endl;
	vtkFeatureEdges* boundary = vtkFeatureEdges::New();
	boundary->SetInputData(layer);
	boundary->SetBoundaryEdges(true);
	boundary->SetFeatureEdges(false);
	boundary->SetManifoldEdges(false);
	boundary->SetNonManifoldEdges(false);
	boundary->Update();
	vtkPolyDataConnectivityFilter* connect = vtkPolyDataConnectivityFilter::New();
	connect->SetInputData(boundary->GetOutput());
	connect->SetExtractionModeToLargestRegion();
	connect->Update();
	//-------------------------Y轴模式----------------------
	//平面的起点
	double* center = layer->GetCenter();
	//法向量中心点向Y轴方向
	double normal[3] = { 0,center[1],0 };
	//创建切割平面
	vtkNew<vtkPlane> plane;
	plane->SetOrigin(center);
	plane->SetNormal(normal);
	//计算模型与平面的交线
	vtkCutter* cutter = vtkCutter::New();
	cutter->SetCutFunction(plane);
	cutter->SetInputData(layer);
	cutter->SetGenerateTriangles(true);
	cutter->Update();
	cout << "完成X轴模式参考点计算" << endl;
	layer = u->ModifyVertices(layer, cutter->GetOutput());
	cout << "计算测地距离场" << endl;
	GeodeticFieldFilter geodetic;
	geodetic.SetComputeModeToCGAL();
	geodetic.Filter(layer, connect->GetOutput()); //cutter->GetOutput()   connect->GetOutput()

	cout << "计算等高线" << endl;
	IsoContourFilter contour;
	contour.Filter(geodetic.GetOutputData(), geodetic.getGeodeticField());

	cout << "完成路径规划" << endl;

	GeneratePathFilter gpath;
	gpath.isVisualizeThePath(false);
	vtkPolyData* path = gpath.GenerateLinkedPath(contour, 0);

	//生成网格支撑结构
	SupportStructureGrid support;
	support.SetInterval(3);
	support.SetLayer(layer);
	support.GenerateSupportStructure();


	//cout << "开始生成支撑结构" << endl;
	//SupportStructurePlane support;
	//support.SetLayer(layer);
	//support.SetGenerateBoundarySupport(true);
	//support.GenerateSupportStructure();

	cout << "开始支撑结构切片" << endl;
	PlaneSlicer planeSlicer;
	planeSlicer.SetSliceModeToContour();
	planeSlicer.Filter(support.GetSupportStructure());
	cout << "完成支撑结构切片" << endl;

	Paths curvePaths;
	curvePaths.push_back(gpath.GetPrintPath());

	cout << "开始输出Gcode" << endl;
	GcodeWriter gcoder;
	gcoder.SetFilepath("D://test.gcode");
	gcoder.SetNozzleTemperature(0);
	gcoder.SetPlaneSpeed(720);
	gcoder.SetCurveSpeed(900);
	//gcoder.SetVariableSpeedContorl(true);
	gcoder.SetExtrudeScale(1.0);
	gcoder.GenerateGcode(curvePaths/*,planeSlicer.GetPlanPaths()*/);
	cout << "完成输出Gcode" << endl;
	return path;
}

int main()
{
	Utility* u = Utility::GetInstance();

	FileReader reader;
	reader.SetFileName("D://Layer_3.stl");
	reader.StlRead();
	vtkPolyData* polyData = reader.GetPolyData();

	vtkTransform* s = vtkTransform::New();
	s->Scale(0.5, 0.5, 0.5);
	s->Update();
	vtkTransformPolyDataFilter* scale = vtkTransformPolyDataFilter::New();
	scale->SetInputData(polyData);
	scale->SetTransform(s);
	scale->Update();
	polyData = scale->GetOutput();
	layer->DeepCopy(reader.GetPolyData());

	vtkPolyData* path = u->RemeshByVCG(polyData); //路径规划前remesh应该可选
	
	vtkPolyData* supportStructure = Planner(path);
	
	vtkAppendPolyData* append = vtkAppendPolyData::New();
	////显示顶点标签
	//for (int i = 0; i < supportStructure->GetNumberOfPoints(); i++)
	//{
	//	vtkVectorText* text = vtkVectorText::New();
	//	text->SetText(to_string(i).c_str());
	//	text->Update();
	//	vtkTransform* t = vtkTransform::New();
	//	double p[3];
	//	supportStructure->GetPoint(i, p);
	//	t->Translate(p);
	//	t->Scale(0.25, 0.25, 0.25);
	//	t->Update();
	//	vtkTransformFilter* tf = vtkTransformFilter::New();
	//	tf->SetTransform(t);
	//	tf->SetInputConnection(text->GetOutputPort());
	//	tf->Update();
	//	append->AddInputConnection(tf->GetOutputPort());
	//}
	//append->Update();

	/*Actor tactor;
	tactor.SetInput(append->GetOutput());*/

	Actor actor;
	actor.SetInput(supportStructure);
	actor.SetRandomColorOn();
	//actor.SetWireFrame();

	/*reader.SetOutputFileName("D://SupportStructure.stl");
	reader.StlWrite(supportStructure);*/


	

	char gcodename[] = "D://test.gcode";
	FileReader gcodereader;
	gcodereader.SetFileName(gcodename);
	gcodereader.GcodeRead();

	vtkPoints* inputPoints = gcodereader.GetGcodePoints();
	vtkDoubleArray* inputRotates = gcodereader.GetGcodeRotates();


	double start = 0;
	double step = 1;
	vtkMath* math;
	vtkPoints* points = vtkPoints::New();
	vtkCellArray* cells = vtkCellArray::New();
	for (int i = 0; i < inputRotates->GetNumberOfTuples(); i++)
	{
		double ab[2];
		inputRotates->GetTuple(i, ab);
		vtkIdType pid[1];
		ab[0] = ab[0] / math->Pi() * 180;
		ab[1] = ab[1] / math->Pi() * 180;
		//检查每一个顶点是否超出45度角，修正旋转角度
		if (ab[0] < -45 || ab[0]>45 || ab[1] < -45 || ab[1]>45)
		{
			double p[3] = { ab[0],ab[1],0 };
			double o[3] = { 0,0,0 };
			double length = sqrt(math->Distance2BetweenPoints(p, o));
			double a = 45 / length;
			double vec[3];
			math->Subtract(p, o, vec);
			math->MultiplyScalar(vec, a);
			ab[0] = vec[0];
			ab[1] = vec[1];
		}
		pid[0] = points->InsertNextPoint(ab[0], ab[1], start);
		cells->InsertNextCell(1, pid);
		start += step;
	}

	vtkLineSource* line = vtkLineSource::New();
	line->SetPoints(points);
	line->Update();

	vtkAppendPolyData* tags = vtkAppendPolyData::New();

	//----------------------------------滑动窗口控制打印速度------------------------------------
	deque<vtkIdType> que;
	int id = 10;
	int cap = 5;
	double total = 0;
	//找出参考值
	while (id < points->GetNumberOfPoints())
	{
		//填满滑动窗口剩余一个空位
		if (que.size() < cap - 1)
		{
			que.push_back(id++);
			continue;
		}
		//尾部加入元素填满滑动窗口
		que.push_back(id);
		//获取滑动窗口中间元素的id号
		//计算窗口内的AB轴变化量，然后记录最大值
		double temp_total = 0;
		for (int i = 1; i < que.size(); i++)
		{
			double abi[2];
			inputRotates->GetTuple(que[i], abi);
			abi[0] = abi[0] / math->Pi() * 180;
			abi[1] = abi[1] / math->Pi() * 180;
			double abj[2];
			inputRotates->GetTuple(que[i - 1], abj);
			abj[0] = abj[0] / math->Pi() * 180;
			abj[1] = abj[1] / math->Pi() * 180;
			temp_total += abs(abi[0] - abj[0]);
			temp_total += abs(abi[1] - abj[1]);
		}
		if (temp_total > total)	//求最大值
		{
			total = temp_total;
		}
		//退出首部元素留出一个位置
		que.pop_front();
		id++;
	}
	id = 10;
	que.clear();
	//对每个点的速度处理
	while (id < points->GetNumberOfPoints())
	{
		//填满滑动窗口剩余一个空位
		if (que.size() < cap - 1)
		{
			que.push_back(id++);
			continue;
		}
		//尾部加入元素填满滑动窗口
		que.push_back(id);
		//获取滑动窗口中间元素的id号
		int mid = que[int(floor(que.size() / 2))];
		//计算窗口内的AB轴变化量，然后记录最大值
		double temp_total = 0;
		for (int i = 1; i < que.size(); i++)
		{
			double abi[2];
			inputRotates->GetTuple(que[i], abi);
			abi[0] = abi[0] / math->Pi() * 180;
			abi[1] = abi[1] / math->Pi() * 180;
			double abj[2];
			inputRotates->GetTuple(que[i - 1], abj);
			abj[0] = abj[0] / math->Pi() * 180;
			abj[1] = abj[1] / math->Pi() * 180;
			temp_total += abs(abi[0] - abj[0]);
			temp_total += abs(abi[1] - abj[1]);
		}
		double radius = (temp_total / total);
		if (radius < 0.333) radius = 0.333;
		vtkSphereSource* tag = vtkSphereSource::New();
		tag->SetCenter(points->GetPoint(mid));
		tag->SetRadius(2 * radius);
		tags->AddInputConnection(tag->GetOutputPort());

		//退出首部元素留出一个位置
		que.pop_front();
		id++;
	}
	tags->Update();

	Actor tagActor;
	tagActor.SetInput(tags->GetOutput());
	tagActor.SetRandomColorOn();

	Actor actor1;
	actor1.SetInput(line->GetOutput());
	actor1.GetActor()->GetProperty()->SetLineWidth(4);
	actor1.SetRandomColorOn();

	Window win;
	win.AddActor(actor1.GetActor());
	win.AddRenderer(actor.GetActor());
	win.AddActor(tagActor.GetActor());
	win.DisplayPrintPlatform();
	win.DisplayCoordinateSystem(true);
	win.SetBackgroundColor(1, 1, 1);
	win.Start();

	Animation anim;
	//anim.SetWindow(&win);
	//anim.SetFrameRate(60);
	anim.SetPoints(inputPoints, inputRotates);
	anim.Start();
}

#endif


//悬浮打印
#if 0
#include <iostream>
#include "FileReader.h"
#include "Actor.h"
#include "Window.h"
#include "PathPlanningFilter.h"
#include "GcodeWriter.h"

Utility* u = Utility::GetInstance();
vtkPolyData* Planner(vtkPolyData* layer)
{
	//-------------------------Y轴模式----------------------
	//平面的起点
	double* center = layer->GetCenter();
	//法向量中心点向Y轴方向
	double normal[3] = { 0,center[1],0 };
	//创建切割平面
	vtkNew<vtkPlane> plane;
	plane->SetOrigin(center);
	plane->SetNormal(normal);
	//计算模型与平面的交线
	vtkCutter* cutter = vtkCutter::New();
	cutter->SetCutFunction(plane);
	cutter->SetInputData(layer);
	cutter->SetGenerateTriangles(true);
	cutter->Update();
	cout << "完成X轴模式参考点计算" << endl;
	layer = u->ModifyVertices(layer, cutter->GetOutput());
	cout << "计算测地距离场" << endl;
	GeodeticFieldFilter geodetic;
	geodetic.SetComputeModeToVTK();
	
	geodetic.Filter(layer, cutter->GetOutput());

	cout << "计算等高线" << endl;
	IsoContourFilter contour;
	contour.SetDiameter(0.62);
	contour.Filter(geodetic.GetOutputData(), geodetic.getGeodeticField());

	cout << "完成路径规划" << endl;

	GeneratePathFilter gpath;
	vtkPolyData* path = gpath.GenerateLinkedPath(contour, 1);

	Paths curvePaths;
	curvePaths.push_back(gpath.GetPrintPath());

	cout << "开始输出Gcode" << endl;
	GcodeWriter gcoder;
	gcoder.SetFilepath("D://test.gcode");
	gcoder.GenerateHoverGcode(curvePaths);
	cout << "完成输出Gcode" << endl;

	return path;
}

int main()
{
	FileReader reader;
	reader.SetFileName("D://Layer_3.stl");
	reader.StlRead();
	vtkPolyData* polyData = reader.GetPolyData();

	double* bounds = polyData->GetBounds();
	double x = (bounds[1] - bounds[0]);
	double y = (bounds[3] - bounds[2]);

	vtkTransform* t = vtkTransform::New();
	t->Scale(0.3, 0.3, 0.3);
	t->Translate(x, y, 0);
	t->Update();

	vtkTransformPolyDataFilter* trans = vtkTransformPolyDataFilter::New();
	trans->SetInputData(polyData);
	trans->SetTransform(t);
	trans->Update();
	polyData = trans->GetOutput();

	polyData = u->RemeshByVCG(polyData); //路径规划前remesh应该可选

	polyData = Planner(polyData);

	Actor actor1;
	actor1.SetInput(polyData);
	actor1.SetRandomColorOn();
	
	Window win;
	win.AddActor(actor1.GetActor());
	win.SetBackgroundColor(1, 1, 1);
	win.Start();
}

#endif