#include "IsoContourFilter.h"

IsoContourFilter::IsoContourFilter()
{
    diameter = 0.4; //0.5mm
}

void IsoContourFilter::Filter(vtkPolyData* input, vtkDoubleArray* field)
{
    this->polyData = input;
    //polyData->GetPointData()->SetActiveScalars("FMMDist");
    //polyData->GetPointData()->SetActiveScalars("GeodesicDistance");
    vtkSmartPointer<vtkBandedPolyDataContourFilter> contour = vtkSmartPointer<vtkBandedPolyDataContourFilter>::New();
    contour->SetInputData(this->polyData);
    contour->SetScalarModeToIndex();
    contour->SetClipping(true);
    contour->GenerateContourEdgesOn();
    this->range = field->GetRange();
    //根据喷头直径设置等高线的具体值
    vtkIdType index = 0;
    double value = range[0]+this->diameter/2;
    while (value < range[1])
    {
        contour->SetValue(index++, value);
        value = value + this->diameter;
    }
    contour->Update();
    //将各个顶点的标量属性值插入到contourEdgeOutput中
    contour->GetOutput(1)->GetPointData()->SetScalars(contour->GetOutput()->GetPointData()->GetScalars());
    this->nContours = contour->GetNumberOfContours();
    this->nLines = contour->GetOutput(1)->GetNumberOfLines();
    this->nPoints = contour->GetOutput(1)->GetNumberOfPoints();
    this->values = contour->GetValues();
    // Color actor
    vtkNew<vtkPolyDataMapper> colorMapper;
    colorMapper->SetInputConnection(contour->GetOutputPort(0));
    colorMapper->SetScalarRange(range);

    vtkActor* colorActor = vtkActor::New();
    colorActor->SetMapper(colorMapper);

    // Edge actor
    vtkNew<vtkPolyDataMapper> edgeMapper;
    edgeMapper->SetInputData(contour->GetContourEdgesOutput());
    edgeMapper->SetScalarRange(range);

    vtkActor* edgeActor = vtkActor::New();
    edgeActor->SetMapper(edgeMapper);
    edgeActor->GetProperty()->SetLineWidth(1);

    //返回数据
    //this->outputData = this->SmoothPath(contour->GetOutput(1));
    this->outputData = contour->GetOutput(0);
    this->contourEdgeOutput = contour->GetOutput(1);
    this->colorActor = colorActor;
    this->edgeActor = edgeActor;
}


void IsoContourFilter::PrintInfomation()
{
    cout << "------------等高线信息---------------" << endl;
    cout << "等高线的数量：" << this->nContours << endl;
    cout << "线段的数量： " << this->nLines << endl;
    cout << "等高线顶点总数：" << this->nPoints << endl;
    cout << "设定的喷头直径：" << this->diameter << endl;
    cout << "-------------------------------------" << endl;
}

vtkPolyData* IsoContourFilter::GetContourEdgePolyData()
{
    return this->contourEdgeOutput;
    
}

vtkPolyData* IsoContourFilter::DIYFIlter(vtkPolyData* input, vtkDoubleArray* field)
{
    list<Node> contour;
    vector<_Edge> edges;
    double *range = field->GetRange();
    vtkIdType numOfCells = input->GetNumberOfCells();
    //存储所有边信息
    for (vtkIdType i = 0; i < numOfCells; i++)
    {
        vtkCell* cell = input->GetCell(i);
        vtkIdList* pts = cell->GetPointIds();
        for (int j = 0; j < 3; j++)
        {
            _Edge edge;
            edge.cellId = i;
            edge.edgePt1 = pts->GetId(j);
            edge.edgePt2 = pts->GetId((j + 1) % 3);
            edges.push_back(edge);
        }
    }
    double value = range[0] + this->diameter / 2;
    //遍历所有边，找出符合条件的边
    vector<_Edge> seeds;
    vtkPoints* points = vtkPoints::New();
    vtkCellArray* vertices = vtkCellArray::New();
    vtkIdType index = 0;
    for (auto iter = edges.cbegin(); iter != edges.cend(); iter++)
    {
        double dist1 = field->GetTuple1(iter->edgePt1);
        double dist2 = field->GetTuple1(iter->edgePt2);
        if (dist1 >= value && dist2 < value) {
            seeds.push_back(*iter);
            double d = (value - dist2) / (dist1 - dist2);
            double interpolation[3];
            double p1[3];
            double p2[3];
            input->GetPoint(iter->edgePt1, p1);
            input->GetPoint(iter->edgePt2, p2);
            interpolation[0] = p2[0] + d * (p1[0] - p2[0]);
            interpolation[1] = p2[1] + d * (p1[1] - p2[1]);
            interpolation[2] = p2[2] + d * (p1[2] - p2[2]);
            vtkIdType pid[1];
            pid[0] = points->InsertNextPoint(interpolation);
            vertices->InsertNextCell(1, pid);
        }
        else if (dist1 < value && dist2 >= value) {
            seeds.push_back(*iter);
            double d = (value - dist1) / (dist2 - dist1);
            double interpolation[3];
            double p1[3];
            double p2[3];
            input->GetPoint(iter->edgePt1, p1);
            input->GetPoint(iter->edgePt2, p2);
            interpolation[0] = p1[0] + d * (p2[0] - p1[0]);
            interpolation[1] = p1[1] + d * (p2[1] - p1[1]);
            interpolation[2] = p1[2] + d * (p2[2] - p1[2]);
            vtkIdType pid[1];
            pid[0] = points->InsertNextPoint(interpolation);
            vertices->InsertNextCell(1, pid);
        }
    }
   
    vtkPolyData* pathpoints = vtkPolyData::New();
    pathpoints->SetPoints(points);
    pathpoints->SetVerts(vertices);

    return pathpoints;
}

void IsoContourFilter::SetDiameter(double t)
{
    this->diameter = t;
}

double IsoContourFilter::GetDiameter()
{
    return this->diameter;
}

double* IsoContourFilter::GetRange()
{
    return this->range;
}

vtkIdType IsoContourFilter::GetNumberofContours()
{
    return this->nContours;
}

double* IsoContourFilter::GetValues()
{
    return this->values;
}

vtkActor* IsoContourFilter::GetColorActor()
{
    return this->colorActor;
}

vtkActor* IsoContourFilter::GetEdgeActor()
{
    return this->edgeActor;
}

vtkPolyData* IsoContourFilter::GetPolyData()
{
    return this->polyData;
}

//TODO:未实现
vtkPolyData* IsoContourFilter::SmoothPath(vtkPolyData* input)
{
    double value = range[0] + this->diameter / 2;
    //遍历等高值
    //while (value < range[1])
    
        //取出单条等高线
        vtkThreshold* threshold = vtkThreshold::New();
        threshold->SetAllScalars(true);
        //threshold->ThresholdBetween(value, value);
        threshold->SetLowerThreshold(value);
        threshold->SetUpperThreshold(value);
        threshold->SetInputArrayToProcess(0, 0, 0,
            vtkDataObject::FIELD_ASSOCIATION_POINTS_THEN_CELLS,
            vtkDataSetAttributes::SCALARS);
        threshold->SetInputData(input);
        threshold->Update();
        vtkUnstructuredGrid* ug = threshold->GetOutput();

        vtkDataSetSurfaceFilter* surfaceFilter =
            vtkDataSetSurfaceFilter::New();
        surfaceFilter->SetInputData(ug);
        surfaceFilter->Update();

        vtkPoints* ps = vtkPoints::New();
        double a[3] = { 0,0,0 };
        ps->InsertNextPoint(a);
        double b[3] = { 1,0,0 };
        ps->InsertNextPoint(b);
        double c[3] = { 1,1,0 };
        ps->InsertNextPoint(c);
        double d[3] = { 0,1,0 };
        ps->InsertNextPoint(d);
        vtkNew<vtkPolyData> pointData;
        pointData->SetPoints(ps);

        vtkPolyData* out = surfaceFilter->GetOutput();

        if(1 == 1)
        { 
            cout << "开始平滑" << endl;
            //ResamplePolyLine：并不会平滑
           /* vtkCardinalSpline* spline = vtkCardinalSpline::New();
            spline->SetLeftConstraint(2);
            spline->SetLeftValue(0.0);
            spline->SetRightConstraint(2);
            spline->SetRightValue(0.0);

            vtkSplineFilter* splineFilter = vtkSplineFilter::New();
            splineFilter->SetInputData(out);
            splineFilter->SetNumberOfSubdivisions(out->GetNumberOfPoints() * 10);
            splineFilter->SetSpline(spline);
            splineFilter->Update();
            out = splineFilter->GetOutput();*/

            //vtkKochanekSpline：能够平滑，输入点集必须有序
            vtkNew<vtkKochanekSpline> xSpline;
            vtkNew<vtkKochanekSpline> ySpline;
            vtkNew<vtkKochanekSpline> zSpline;

            vtkNew<vtkParametricSpline> spline;
            spline->SetXSpline(xSpline);
            spline->SetYSpline(ySpline);
            spline->SetZSpline(zSpline);
            spline->SetPoints(ps);

            vtkParametricFunctionSource* functionSource = vtkParametricFunctionSource::New();
            functionSource->SetParametricFunction(spline);
            functionSource->SetUResolution(50 * ps->GetNumberOfPoints());
            functionSource->SetVResolution(50 * ps->GetNumberOfPoints());
            functionSource->SetWResolution(50 * ps->GetNumberOfPoints());
            functionSource->Update();
            out = functionSource->GetOutput();
            cout << "Origin Number:" << ps->GetNumberOfPoints() << endl;
            cout << "Modify Number:" << out->GetNumberOfPoints() << endl;

           /* vtkNew<vtkParametricSpline> spline;
            spline->SetPoints(ps);

           vtkParametricFunctionSource* functionSource= vtkParametricFunctionSource::New();
            functionSource->SetParametricFunction(spline);
            functionSource->SetUResolution(50 * ps->GetNumberOfPoints());
            functionSource->SetVResolution(50 * ps->GetNumberOfPoints());
            functionSource->SetWResolution(50 * ps->GetNumberOfPoints());
            functionSource->Update();
            out = functionSource->GetOutput();*/

            //直线对顶点按序相连
          /*  vtkNew<vtkSCurveSpline> xSpline;
            vtkNew<vtkSCurveSpline> ySpline;
            vtkNew<vtkSCurveSpline> zSpline;

            vtkNew<vtkParametricSpline> spline;
            spline->SetXSpline(xSpline);
            spline->SetYSpline(ySpline);
            spline->SetZSpline(zSpline);
            spline->SetPoints(ps);

            vtkParametricFunctionSource* functionSource = vtkParametricFunctionSource::New();
            functionSource->SetParametricFunction(spline);
            functionSource->Update();
            out = functionSource->GetOutput();*/

            //vtkCardinalSpline也是非常弯曲了
            /*vtkSmartPointer<vtkCardinalSpline> xSpline = vtkSmartPointer<vtkCardinalSpline>::New();
            vtkSmartPointer<vtkCardinalSpline> ySpline = vtkSmartPointer<vtkCardinalSpline>::New();
            vtkSmartPointer<vtkCardinalSpline> zSpline = vtkSmartPointer<vtkCardinalSpline>::New();

            vtkSmartPointer<vtkParametricSpline> spline =
                vtkSmartPointer<vtkParametricSpline>::New();
            spline->SetXSpline(xSpline);
            spline->SetYSpline(ySpline);
            spline->SetZSpline(zSpline);
            spline->SetPoints(ps);

            vtkParametricFunctionSource* functionSource =
                vtkParametricFunctionSource::New();
            functionSource->SetParametricFunction(spline);
            functionSource->SetUResolution(50 * ps->GetNumberOfPoints());
            functionSource->SetVResolution(50 * ps->GetNumberOfPoints());
            functionSource->SetWResolution(50 * ps->GetNumberOfPoints());
            functionSource->Update();*/
            //out = functionSource->GetOutput();
        }
        
        return out;
}
