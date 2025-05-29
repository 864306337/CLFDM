#include "FileReader.h"


FileReader::FileReader()
{
	fileName = "";
	polyData = vtkPolyData::New();
	actor = vtkActor::New();
	gcodeWriter = "";

	gcodePoints = nullptr;
	gcodeRotates = nullptr;
}

FileReader::FileReader(std::string fileName)
{
	this->fileName = fileName;
	polyData = vtkPolyData::New();
	actor = vtkActor::New();
	gcodeWriter = "";
}


FileReader::~FileReader()
{

}

void FileReader::SetFileName(std::string fileName)
{
	this->fileName = fileName;
}

void FileReader::SetOutputFileName(std::string fileName)
{
	this->outputFileName = fileName;
}

bool FileReader::read()
{
	cout << "Wrong File Fromat! Only Support .stl / .obj / .ply " << endl;

	return 0;
}

bool FileReader::write(vtkPolyData* poly)
{
	cout << "Wrong File Fromat! Only Support .stl / .obj / .ply " << endl;

	return 0;
}

bool FileReader::GcodeRead()
{
	//初始化数据缓存
	this->gcodePoints = vtkPoints::New();
	this->gcodeRotates = vtkDoubleArray::New();
	this->gcodeRotates->SetNumberOfComponents(2);

	fstream file;
	file.open(this->fileName, ios::in);
	if (!file.is_open())
	{
		std::cerr << "cannot open gcode file";
		return false;
	}
	char currentLine[1024];
	while (file.getline(currentLine, 1024))
	{

		char* line = currentLine;
		while (*line == ' ') line++;

		if (line[0] == ';') {
			continue;
		}
		else if (line[0] == 'G') {
			this->GCommands(line);
		}
		else {
			continue;
		}

	}

	file.close();
	return true;
}

vtkSmartPointer<vtkPolyData> FileReader::GcodeToModel()
{
	vtkPoints* gcodeXYZ = gcodePoints;
	vtkDoubleArray* gcodeAB = gcodeRotates;

	if (gcodeXYZ->GetNumberOfPoints() == 0)
	{
		vtkSmartPointer<vtkPolyData> r = vtkSmartPointer<vtkPolyData>::New();
		return r;
	}

	double x[3] = { 1,0,0 };
	double y[3] = { 0,1,0 };
	double z[3] = { 0,0,1 };
	//初始化模型顶点数据集
	vtkPoints* pathPoints = vtkPoints::New();
	vtkSmartPointer<vtkPolyData> tmpdata = vtkSmartPointer<vtkPolyData>::New();
	tmpdata->SetPoints(pathPoints);

	for (int i = 0; i < gcodeXYZ->GetNumberOfPoints(); i++)
	{

		double rotate[2];
		gcodeAB->GetTuple(i, rotate);
		double A = rotate[0];
		double B = rotate[1];

		if (i > 0)
		{
			double pre_rotate[2];
			gcodeAB->GetTuple(i - 1, pre_rotate);

			double pre_A = pre_rotate[0];
			double pre_B = pre_rotate[1];

			tmpdata = RotateModel(tmpdata, x, pre_A, y, pre_B, true);
			//tmpdata = RotateModel(tmpdata, x, pre_A, z, pre_B, true);
			
		}
		tmpdata = RotateModel(tmpdata, x, A, y, B);
		//tmpdata = RotateModel(tmpdata, x, A, z, B);
		
		double p[3];
		gcodeXYZ->GetPoint(i, p);
		tmpdata->GetPoints()->InsertNextPoint(p);
		tmpdata->Modified();
	}
	double pre_rotate[2];
	gcodeAB->GetTuple(gcodeAB->GetNumberOfTuples() - 1, pre_rotate);

	double pre_A = pre_rotate[0];
	double pre_B = pre_rotate[1];

	tmpdata = RotateModel(tmpdata, x, pre_A, y, pre_B, true);
	//tmpdata = RotateModel(tmpdata, x, pre_A, z, pre_B, true);
	//生成连线模型
	vtkSmartPointer<vtkLineSource> line = vtkSmartPointer<vtkLineSource>::New();
	line->SetPoints(tmpdata->GetPoints());
	line->Update();

	return line->GetOutput();
}

vtkPolyData* FileReader::GetPolyData()
{
	return polyData;
}

vtkActor* FileReader::GetActor()
{
	return actor;
}

vtkPoints* FileReader::GetGcodePoints()
{
	return this->gcodePoints;
}

vtkDoubleArray* FileReader::GetGcodeRotates()
{
	return this->gcodeRotates;
}

void FileReader::SetSupportStep(double input)
{
	this->step = input;
}

double FileReader::GetSupportStep()
{
	return this->step;
}

void FileReader::GCommands(char* command)
{
	double x = 0;
	double y = 0;
	double z = 0;
	double a = 0;
	double b = 0;

	int numcommand = atoi(command + 1);
	int lasernabled = 1;
	switch (numcommand)
	{
	case 0:
		lasernabled = 0;

	case 1:
	{
		while (*command != '\n' && *command && *command != ';')
		{
			switch (*command)
			{
			case 'X':
				x = strtod(command + 1, NULL);
				break;
			case 'Y':
				y = strtod(command + 1, NULL);
				break;
			case 'Z':
				z = strtod(command + 1, NULL);
				break;
			case 'A':
				a = strtod(command + 1, NULL);
				break;
			case 'B':
				b = strtod(command + 1, NULL);
				break;
			default:
				break;
			}
			command++;
		}
		if (a == 0 && b == 0)//跳过平面打印支撑的部分
		{
			break;
		}
		gcodePoints->InsertNextPoint(x, y, z);
		gcodeRotates->InsertNextTuple2(a, b);
		break;
	}
	default:
		break;
	}
}

vtkSmartPointer<vtkPolyData> FileReader::RotateModel(vtkPolyData* poly, double* axis1, double angle1, double* axis2, double angle2, bool isInverse)
{
	angle1 = (angle1 / vtkMath::Pi()) * 180;
	angle2 = (angle2 / vtkMath::Pi()) * 180;

	vtkSmartPointer<vtkTransform> retrans = vtkSmartPointer<vtkTransform>::New();
	retrans->RotateWXYZ(angle1, axis1);
	retrans->RotateWXYZ(angle2, axis2);
	retrans->Update();
	if (isInverse == true)
	{
		retrans->Inverse();
		retrans->Update();
	}

	vtkSmartPointer<vtkTransformPolyDataFilter> retransform = vtkSmartPointer<vtkTransformPolyDataFilter>::New();
	retransform->SetTransform(retrans);
	retransform->SetInputData(poly);
	retransform->Update();
	return retransform->GetOutput();
}


/************************ STLReader *****************************/

STLReader::STLReader()
{
	fileName = "";
}

STLReader::STLReader(std::string fileName)
{
	this->fileName = fileName;
}

bool STLReader::read()
{
	vtkNew<ErrorObserver> errorObserver;

	LOG("Load Model File...");
	stlReader = vtkSTLReader::New();
	stlReader->SetFileName(fileName.c_str());
	stlReader->AddObserver(vtkCommand::ErrorEvent, errorObserver);
	stlReader->Update();
	if (errorObserver->GetError())
	{
		return false;
	}
	//计算包围盒，然后位移，结果存入polyData
	vtkPolyData* temp = stlReader->GetOutput();
	double* bounds = temp->GetBounds();
	double x = bounds[0] + (bounds[1] - bounds[0]) / 2;
	double y = bounds[2] + (bounds[3] - bounds[2]) / 2;
	double z = bounds[4];
	double center[3] = { -x,-y,-z + this->GetSupportStep() };
	vtkTransform* trans = vtkTransform::New();
	trans->Translate(center);
	trans->Update();
	//平移到坐标原点
	vtkTransformPolyDataFilter* transFilter = vtkTransformPolyDataFilter::New();
	transFilter->SetInputData(temp);
	transFilter->SetTransform(trans);
	transFilter->Update();
	polyData = transFilter->GetOutput();
	return true;
}

bool STLReader::write(vtkPolyData* poly)
{
	stlWriter = vtkSTLWriter::New();
	stlWriter->SetInputData(poly);
	stlWriter->SetFileName(fileName.c_str());
	stlWriter->Update();
	stlWriter->Write();
	stlWriter->Delete();
	return true;
}

/************************ OBJReader *****************************/

OBJReader::OBJReader()
{
	this->fileName = "";
}

OBJReader::OBJReader(std::string fileName)
{
	this->fileName = fileName;
}

bool OBJReader::read()
{
	vtkNew<ErrorObserver> errorObserver;
	objReader = vtkOBJReader::New();
	objReader->SetFileName(fileName.c_str());
	objReader->AddObserver(vtkCommand::ErrorEvent, errorObserver);
	objReader->Update();
	if (errorObserver->GetError())
	{
		return false;
	}
	//计算包围盒，然后位移，结果存入polyData
	vtkPolyData* temp = objReader->GetOutput();
	double* bounds = temp->GetBounds();
	double x = bounds[0] + (bounds[1] - bounds[0]) / 2;
	double y = bounds[2] + (bounds[3] - bounds[2]) / 2;
	double z = bounds[4];
	double center[3] = { -x,-y,-z + this->GetSupportStep() };
	vtkTransform* trans = vtkTransform::New();
	trans->Translate(center);
	trans->Update();
	//平移到坐标原点
	vtkTransformPolyDataFilter* transFilter = vtkTransformPolyDataFilter::New();
	transFilter->SetInputData(temp);
	transFilter->SetTransform(trans);
	transFilter->Update();
	polyData = transFilter->GetOutput();
	return true;
}

bool OBJReader::write(vtkPolyData* poly)
{
	objWriter = vtkOBJWriter::New();
	objWriter->SetInputData(poly);
	objWriter->SetFileName(fileName.c_str());
	objWriter->Update();
	objWriter->Write();
	objWriter->Delete();
	return true;
}


/************************ PLYReader *****************************/

PLYReader::PLYReader()
{
	this->fileName = "";
}

PLYReader::PLYReader(std::string fileName)
{
	this->fileName = fileName;
}

bool PLYReader::read()
{
	vtkNew<ErrorObserver> errorObserver;
	plyReader = vtkPLYReader::New();
	plyReader->SetFileName(fileName.c_str());
	plyReader->AddObserver(vtkCommand::ErrorEvent, errorObserver);
	plyReader->Update();
	if (errorObserver->GetError())
	{
		return false;
	}
	//计算包围盒，然后位移，结果存入polyData
	vtkPolyData* temp = plyReader->GetOutput();
	double* bounds = temp->GetBounds();
	double x = bounds[0] + (bounds[1] - bounds[0]) / 2;
	double y = bounds[2] + (bounds[3] - bounds[2]) / 2;
	double z = bounds[4];
	double center[3] = { -x,-y,-z + this->GetSupportStep() };
	vtkTransform* trans = vtkTransform::New();
	trans->Translate(center);
	trans->Update();
	//平移到坐标原点
	vtkTransformPolyDataFilter* transFilter = vtkTransformPolyDataFilter::New();
	transFilter->SetInputData(temp);
	transFilter->SetTransform(trans);
	transFilter->Update();
	polyData = transFilter->GetOutput();
	return true;
}

bool PLYReader::write(vtkPolyData* poly)
{
	plyWriter = vtkPLYWriter::New();
	plyWriter->SetInputData(poly);
	plyWriter->SetFileName(fileName.c_str());
	plyWriter->Update();
	plyWriter->Write();
	plyWriter->Delete();
	return true;
}
