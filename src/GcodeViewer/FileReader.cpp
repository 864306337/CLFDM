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

bool FileReader::write()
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


/************************ STLReader *****************************/

STLReader::STLReader()
{
	fileName = "";
}

STLReader::STLReader(std::string fileName)
{
	this->fileName = fileName;
	stlReader = vtkSTLReader::New();
	stlWriter = vtkSTLWriter::New();
}

bool STLReader::read()
{
	LOG("读取STL文件");
	stlReader->SetFileName(fileName.c_str());
	stlReader->Update();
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

/************************ OBJReader *****************************/

OBJReader::OBJReader()
{
	this->fileName = "";
}

OBJReader::OBJReader(std::string fileName)
{
	this->fileName = fileName;
	objReader = vtkOBJReader::New();
	objWriter = vtkOBJWriter::New();
}

bool OBJReader::read()
{
	objReader->SetFileName(fileName.c_str());
	objReader->Update();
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


/************************ PLYReader *****************************/

PLYReader::PLYReader()
{
	this->fileName = "";
}

PLYReader::PLYReader(std::string fileName)
{
	this->fileName = fileName;
	plyReader = vtkPLYReader::New();
	plyWriter = vtkPLYWriter::New();
}

bool PLYReader::read()
{
	plyReader->SetFileName(fileName.c_str());
	plyReader->Update();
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
