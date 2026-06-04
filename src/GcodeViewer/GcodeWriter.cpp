#include "GcodeWriter.h"
#include "Logging.h"
#include <ppl.h>

GcodeWriter::GcodeWriter()
{
}

bool GcodeWriter::GenerateGcode(Paths input)
{
	this->paths = input;
	//创建Gcode文件
	ofstream gcoder;
	gcoder.open(this->filepath, ios::trunc); //trunc:如果文件存在，则把文件长度设置为0
	if (!gcoder)
	{
		return false;
	}
	gcoder.setf(ios::fixed, ios::floatfield);
	gcoder.precision(4); //设置显示的精度

	//生成Gcode头部信息
	this->GenerateHeadOfGcode(gcoder);

	//生成预打印信息
	this->GeneratePreProcess(gcoder);

	//生成Gcode路径信息
	//串行处理路径信息
	for (int i = 0; i < paths.size(); i++)
	{
		double safepoint[3] = { 0,0,75 };
		//G1(gcoder, safepoint, 0, 0, this->filament_length-this->retract_length, 7200);	//TEST:回抽在实际运行时不清楚是否如此靠减法生效
		gcoder << "G10" << endl;		//回抽
		G1(gcoder, 7200, safepoint);
		cout << "生成第" << i + 1 << "层曲面Gcode信息" << endl;
		string str = "Smooth the path of layer ";
		str += to_string(i + 1);
		LOG(QString::fromStdString(str));
		this->GeneratePrintPathGcode(gcoder, paths[i]);
		ProgressBar(double(i) / double(paths.size()) * 100);
	}
	//生成Gcode尾部信息
	this->GenerateTailOfGcode(gcoder);
	gcoder.close();
	return true;
}

bool GcodeWriter::GenerateGcode(Paths curve, PlanePath plane)
{
	this->planPaths = plane;
	this->paths = curve;
	//创建Gcode文件
	ofstream gcoder;
	gcoder.open(this->filepath, ios::trunc); //trunc:如果文件存在，则把文件长度设置为0
	if (!gcoder)
	{
		return false;
	}
	gcoder.setf(ios::fixed, ios::floatfield);
	gcoder.precision(4); //设置显示的精度
	//生成Gcode头部信息
	this->GenerateHeadOfGcode(gcoder);
	
	//生成预打印信息
	this->GeneratePreProcess(gcoder);

	//生成Gcode支撑结构平面路径信息
	cout << "生成支撑结构平面路径" << endl;
	for (int i = 0; i < planPaths.size(); i++)
	{
		double *p0 = planPaths[i][0][0].p;		//获取当前平面层的第一个点坐标
		p0[2] += 1;
		//G1(gcoder, filament_length - 2 > 0 ? filament_length - 2 : 0, 2400);	//回抽操作
		G1(gcoder, 7200, p0);		//新一层抬高一个1mm距离，防止移动时拉丝
		//G1(gcoder, filament_length, 2400);		//出丝操作
		this->GeneratePlanePathGcode(gcoder, planPaths[i]);
	}

	//生成Gcode曲面路径信息
	//并行处理路径信息
	//concurrency::parallel_for(size_t(0), paths.size(), [&](int i) {
	//	double safepoint[3] = { 0,0,75 };
	//	gcoder << "G10" << endl;		//回抽
	//	G1(gcoder, 7200, safepoint);
	//	cout << "生成第" << i + 1 << "层曲面Gcode信息" << endl;
	//	string str = "Smooth the path of layer ";
	//	str += to_string(i + 1);
	//	LOG(QString::fromStdString(str));
	//	this->GeneratePrintPathGcode(gcoder, paths[i]);
	//	ProgressBar(double(i) / double(paths.size()) * 100);
	//	});
	
	//串行处理路径信息

	for (int i = 0; i < paths.size(); i++)
	{
		cout << "这一层切片有" << paths[i].size() << "个顶点" << endl;
	}

	for (int i = 0; i < paths.size(); i++)
	{
		double safepoint[3] = { 0,0,75 };
		//G1(gcoder, safepoint, 0, 0, this->filament_length-this->retract_length, 7200);	//TEST:回抽在实际运行时不清楚是否如此靠减法生效
		//G1(gcoder, filament_length - 2 > 0 ? filament_length - 2 : 0, 2400);	//回抽操作
		G1(gcoder, 7200, safepoint);
		cout << "生成第" << i + 1 << "层曲面Gcode信息" << endl;
		string str = "Smooth the path of layer ";
		str += to_string(i + 1);
		LOG(QString::fromStdString(str));
		this->GeneratePrintPathGcode(gcoder, paths[i]);
		ProgressBar(double(i) / double(paths.size()) * 100);
	}

	//生成Gcode尾部信息
	this->GenerateTailOfGcode(gcoder);
	gcoder.close();
	return true;
}

//TODO:把AC生成代码改为子函数，平面部分做判断加输出，曲面角度加约束
bool GcodeWriter::GenerateACGcode(Paths curve, PlanePath plane)
{
	this->planPaths = plane;
	this->paths = curve;
	
	ofstream gcoder;
	gcoder.open(this->filepath, ios::trunc);
	if (!gcoder)
	{
		return false;
	}
	gcoder.setf(ios::fixed, ios::floatfield);
	gcoder.precision(4);

	//生成AC转台Gcode
	double x[3] = { 1,0,0 };
	double y[3] = { 0,1,0 };
	double z[3] = { 0,0,1 };
	
	for (int layer = 0; layer < this->paths.size(); layer++)
	{
		vtkPoints* printPoints = vtkPoints::New();
		vtkPoints* originPoints = vtkPoints::New();
		vtkPoints* rotateDegree = vtkPoints::New();
		vtkDoubleArray* normals = vtkDoubleArray::New();
		normals->SetNumberOfComponents(3);
		normals->SetName("Normals");

		double preC = 0;
		auto node = paths[layer];

		vector<vtkIdType> sgns;	//记录当前C角度是负号的id
		for (int i = 0; i < node.size(); i++)
		{
			auto point = node[i].corrdinate;
			auto normal = node[i].normal;
			originPoints->InsertNextPoint(point);
			normals->InsertNextTuple(normal);

			double a = 0;
			double c = 0;
			//计算AC转台旋转角
			a = vtkMath::DegreesFromRadians(vtkMath::SignedAngleBetweenVectors(normal, z, z));
			double r[3];
			vtkMath::Cross(normal, z, r);
			//vtkMath::Cross(temp_n, z, r);
			vtkMath::Normalize(r);

			c = vtkMath::DegreesFromRadians(vtkMath::SignedAngleBetweenVectors(r, x, z));

			//计算喷嘴运动坐标
			double p[3], n[3];
			vtkNew<vtkTransform> trans;
			trans->RotateX(a);
			trans->RotateZ(c);
			trans->Update();
			trans->TransformPoint(point, p);
			trans->TransformVector(normal, n);

			printPoints->InsertNextPoint(p);
			rotateDegree->InsertNextPoint(a, c, i);
		}

		//平滑处理
		vtkSmartPointer<vtkPolyData> out = vtkSmartPointer<vtkPolyData>::New();
		{
			vtkNew<vtkSCurveSpline> xSpline;
			vtkNew<vtkSCurveSpline> ySpline;
			vtkNew<vtkSCurveSpline> zSpline;

			vtkNew<vtkParametricSpline> spline;
			spline->SetXSpline(xSpline);
			spline->SetYSpline(ySpline);
			spline->SetZSpline(zSpline);
			spline->SetPoints(rotateDegree);

			vtkNew<vtkParametricFunctionSource> functionSource;
			functionSource->SetParametricFunction(spline);
			functionSource->SetUResolution(rotateDegree->GetNumberOfPoints() / 10);
			functionSource->SetVResolution(rotateDegree->GetNumberOfPoints() / 10);
			functionSource->SetWResolution(rotateDegree->GetNumberOfPoints() / 10);
			functionSource->Update();
			out = functionSource->GetOutput();
		}

		{
			vtkNew<vtkKochanekSpline> xSpline;
			vtkNew<vtkKochanekSpline> ySpline;
			vtkNew<vtkKochanekSpline> zSpline;

			vtkNew<vtkParametricSpline> spline;
			spline->SetXSpline(xSpline);
			spline->SetYSpline(ySpline);
			spline->SetZSpline(zSpline);
			spline->SetPoints(out->GetPoints());

			vtkNew<vtkParametricFunctionSource> functionSource;
			functionSource->SetParametricFunction(spline);
			functionSource->SetUResolution(5 * rotateDegree->GetNumberOfPoints());
			functionSource->SetVResolution(5 * rotateDegree->GetNumberOfPoints());
			functionSource->SetWResolution(5 * rotateDegree->GetNumberOfPoints());
			functionSource->Update();
			out = functionSource->GetOutput();
		}
		cout << "完成打印路径平滑" << endl;
		vtkPoints* resample = vtkPoints::New();
		double end = rotateDegree->GetPoint(rotateDegree->GetNumberOfPoints() - 1)[2];
		double start = 0;

		for (int i = 0; i < out->GetNumberOfPoints() - 1; i++)
		{
			double p[3], q[3];
			out->GetPoint(i, p);
			out->GetPoint(i + 1, q);
			if (p[2] == start)
			{
				resample->InsertNextPoint(p);
			}
			else if (q[2] == start)
			{
				resample->InsertNextPoint(q);
			}
			else if (p[2]<start && q[2]>start)
			{
				if ((start - p[2]) < (q[2] - start))
				{
					resample->InsertNextPoint(p);
				}
				else
				{
					resample->InsertNextPoint(q);
				}
			}
			else if (p[2] > start)
			{
				resample->InsertNextPoint(p);
			}
			else if (q[2] < start)
			{
				continue;
			}
			start += 1;
			if (start > end)
			{
				if (resample->GetNumberOfPoints() != rotateDegree->GetNumberOfPoints())
				{
					for (int j = resample->GetNumberOfPoints(); j < rotateDegree->GetNumberOfPoints(); j++)
					{
						double p[3];
						rotateDegree->GetPoint(j, p);
						resample->InsertNextPoint(p);
					}
				}
				break;
			}
		}

		vector<Gnode> gnodes;
		vtkPoints* newPoints = vtkPoints::New();
		vtkDoubleArray* newAngles = vtkDoubleArray::New();
		newAngles->SetNumberOfComponents(2);
		for (int i = 0; i < originPoints->GetNumberOfPoints(); i++)
		{
			double p[3], r[3], point[3];
			originPoints->GetPoint(i, p);
			resample->GetPoint(i, r);

			vtkNew<vtkTransform> trans;
			trans->RotateX(r[0]);
			trans->RotateZ(r[1]);
			trans->TransformPoint(p, point);

			if (isnan(p[0])) { continue; }   //旋转变换后可能出现数据出错
			if (i == 0)
			{
				this->filament_length += 0;
			}
			else
			{
				this->filament_length += delta_filament_length(node[i], node[i - 1]);
			}

			//生成Gnode点存储,可用于做点处理
			Gnode g;
			g.id = i;
			g.p = p;
			g.a = r[0];
			g.b = r[1];
			g.speed = curve_speed;
			g.length = filament_length;
			g.q = node[i].corrdinate;
			gnodes.push_back(g);

			//G1(gcoder, point, vtkMath::RadiansFromDegrees(r[0]), vtkMath::RadiansFromDegrees(r[1]), this->filament_length, this->curve_speed);
			newPoints->InsertNextPoint(point);
			newAngles->InsertNextTuple2(vtkMath::RadiansFromDegrees(r[0]), vtkMath::RadiansFromDegrees(r[1]));
		}

		//输出
		for (int i = 0; i < gnodes.size(); i++)
		{
			auto tag = gnodes[i].p;
			tag[0] += x_offset;
			tag[1] += y_offset;
			tag[2] += z_offset;

			double out_A = math->RadiansFromDegrees(gnodes[i].a) + a_offset;
			double out_B = math->RadiansFromDegrees(gnodes[i].b) + b_offset;

			if (i == 0)
			{
				G1(gcoder, tag, out_A, out_B, gnodes[i].length, 4200, 0);
			}
			else
			{
				G1(gcoder, tag, out_A, out_B, gnodes[i].length, gnodes[i].speed);
			}
		}
	}

	return true;
}

void GcodeWriter::SetSettings(Settings* setting)
{
	SetFilepath(setting->get<string>("Gcode文件路径"));
	SetFilamentDiameter(setting->get<double>("丝材直径"));
	SetNozzleDiameter(setting->get<double>("喷嘴直径"));
	SetExtrudeScale(setting->get<double>("调整因子"));
	SetRetractLength(setting->get<double>("回抽长度"));
	SetNozzleTemperature(setting->get<double>("喷嘴温度"));
	SetPlatformTemperature(setting->get<double>("平台温度"));
	SetCurveSpeed(setting->get<double>("曲面打印速度"));
	SetPlaneSpeed(setting->get<double>("平面打印速度"));
	SetThickness(setting->get<double>("曲面层厚"));
	SetPathWidth(setting->get<double>("路径宽度"));
	SetPlaneThicknee(setting->get<double>("平面层厚"));
	SetNozzleFanSpeed(setting->get<double>("喷嘴风扇转速"));
	SetPlatformFanSpeed(setting->get<double>("平台风扇转速"));
	SetPlatformMaxDegree(setting->get<double>("最大转角"));
	SetSupportStep(setting->get<double>("支撑垫高"));
	SetXOffset(setting->get<double>("X轴偏移量"));
	SetYOffset(setting->get<double>("Y轴偏移量"));
	SetZOffset(setting->get<double>("Z轴偏移量"));
	SetAOffset(setting->get<double>("A轴偏移量"));
	SetBOffset(setting->get<double>("B轴偏移量"));
	SetSmooth(setting->get<double>("是否平滑旋转"));
	SetPathAlgorithm(setting->get<double>("路径算法类型"));
	SetSliceAlgorithm(setting->get<double>("切片算法类型"));
}

void GcodeWriter::SetFilepath(string path)
{
	this->filepath = path;
}

void GcodeWriter::SetFilamentDiameter(float diameter)
{
	this->filament_diameter = diameter;
}

void GcodeWriter::SetNozzleDiameter(float diameter)
{
	this->nozzle_diameter = diameter;
}

void GcodeWriter::SetExtrudeScale(float scale)
{
	this->extrude_scale = scale;
}

void GcodeWriter::SetRetractLength(float length)
{
	this->retract_length = length;
}

void GcodeWriter::SetNozzleTemperature(unsigned int temperature)
{
	this->nozzle_temperature = temperature;
}

void GcodeWriter::SetPlatformTemperature(unsigned int temperature)
{
	this->platform_temperature = temperature;
}

void GcodeWriter::SetCurveSpeed(float speed)
{
	this->curve_speed = speed;
}

void GcodeWriter::SetPlaneSpeed(float speed)
{
	this->plane_speed = speed;
}

void GcodeWriter::SetThickness(float thickness)
{
	this->layer_height = thickness;
}

void GcodeWriter::SetPathWidth(float width)
{
	this->path_width = width;
}

void GcodeWriter::SetPlaneThicknee(float thickness)
{
	this->plane_height = thickness;
}

void GcodeWriter::SetVariableSpeedContorl(bool flag)
{
	this->isVariableSpeed = flag;
}

void GcodeWriter::SetNozzleFanSpeed(float value)
{
	this->nozzle_fan_speed = value;
}

void GcodeWriter::SetPlatformFanSpeed(float value)
{
	this->platform_fan_speed = value;
}

void GcodeWriter::SetPlatformMaxDegree(float degree)
{
	this->platform_max_degree = degree;
}

void GcodeWriter::SetSupportStep(double step)
{
	this->support_step = step;
}

void GcodeWriter::SetXOffset(double offset)
{
	this->x_offset = offset;
}

void GcodeWriter::SetYOffset(double offset)
{
	this->y_offset = offset;
}

void GcodeWriter::SetZOffset(double offset)
{
	z_offset = offset;
}

void GcodeWriter::SetAOffset(double offset)
{
	a_offset = vtkMath::RadiansFromDegrees(offset);
}

void GcodeWriter::SetBOffset(double offset)
{
	b_offset = vtkMath::RadiansFromDegrees(offset);
}

void GcodeWriter::SetSmooth(bool flag)
{
	isSmooth = flag;
}

void GcodeWriter::SetPathAlgorithm(int index)
{
	this->path_algorithm = index;
}

void GcodeWriter::SetSliceAlgorithm(int index)
{
	this->slice_algorithm = index;
}

//bool GcodeWriter::GenerateHeadOfGcode()
//{
//	ofstream gcoder;
//	gcoder.open(this->filepath, ios::app);
//	gcoder.setf(ios::fixed, ios::floatfield);
//	gcoder.precision(4);
//	if (!gcoder)
//	{
//		return false;
//	}
//
//	//输出Gcode头部注释信息
//	gcoder << "; This g-code file is written for test." << endl;
//	gcoder << "; The diameter of PLA filament is "<<this->filament_diameter<<"mm." << endl;
//	//TODO: 热床温度需要完善补充
//	gcoder << "; Begin of Gcode" << endl;
//	gcoder << "M104 S" << this->nozzle_temperature << endl; //设置喷嘴的温度
//	gcoder << "M105" << endl; //获取喷嘴的温度
//	gcoder << "M109 S" << this->nozzle_temperature << endl; //设置喷嘴温度并等待喷嘴升温至目标温度
//	gcoder << "M106 S255" << endl; //打开风扇，并设置温度为最大
//	gcoder << "M82" << endl; //设置喷嘴的坐标系统为绝对模式
//	gcoder << "G28" << endl; //移动喷嘴到原点
//	gcoder << "G1 F600 B0" << endl; //B轴复位
//	gcoder << "G1 F600 A0" << endl; //A轴复位
//	//Q：打印设备坐标系的单位是多少？移动速度的单位是多少？
//	gcoder << "G1 Z100 F1200" << endl; //以1200速度线性移动喷嘴到Z值为100单位处
//	gcoder << "G92 E0" << endl; //设置位置，当前丝材长度标记为0
//	gcoder << "G1 F600 E"<< this->retract_length << endl; //以600速度挤出一个回抽长度
//	gcoder << "G92 E0" << endl; //重新将当前丝材长度标记为0
//
//	this->filament_length = 0;
//
//	gcoder.close();
//	return true;
//}

bool GcodeWriter::GenerateHeadOfGcode(ofstream& gcoder)
{
	//输出Gcode头部注释信息
	gcoder << "; This g-code file is written for test." << endl;
	gcoder << "; The diameter of PLA filament is " << this->filament_diameter << "mm." << endl;
	gcoder << "; Begin of Gcode" << endl;
	gcoder << "M104 S" << this->nozzle_temperature << endl;			//设置喷嘴的温度
	gcoder << "M140 S" << this->platform_temperature << endl;		//设置热床温度
	//gcoder << ";M105" << endl;									//获取喷嘴的温度
	gcoder << "G28" << endl;										//移动喷嘴到原点
	gcoder << "M109 S" << this->nozzle_temperature << endl;			//设置喷嘴温度并等待喷嘴升温至目标温度
	//gcoder << ";M106 S255" << endl;								//打开风扇，并设置温度为最大
	gcoder << "M82" << endl;										//设置喷嘴的坐标系统为绝对模式
	gcoder << "G1 F1800 A0 B0" << endl;								//A、B轴复位
	//gcoder << ";G1 Z100 F1200" << endl;							//以1200速度线性移动喷嘴到Z值为100单位处
	gcoder << "G92 E0" << endl;										//设置位置，当前丝材长度标记为0
	gcoder << "G1 F360 Z100 E" << this->retract_length << endl;		//以600速度挤出一个回抽长度
	gcoder << "G92 E0" << endl;										//重新将当前丝材长度标记为0

	this->filament_length = 0;
	return true;
}

bool GcodeWriter::GeneratePreProcess(ofstream& gcoder)
{
	gcoder << ";PreProcess Clear Nozzle." << endl;
	gcoder << "G1 F720 X-60 Y-65 Z0.2" << endl;
	gcoder << ";M221 S300				 ;set flow is 300 %" << endl;
	gcoder << "G1 F200 X0 E8" << endl;
	gcoder << ";M221 T1 S100             ;reset flow is 100%" << endl;
	gcoder << "M82" << endl;
	gcoder << "G92 E0" << endl;
	gcoder << ";End PreProcess" << endl;
	return true;
}

//bool GcodeWriter::GenerateLayerOfGcode(vtkPolyDataCollection* layer)
//{
//	ofstream gcoder;
//	gcoder.open(this->filepath, ios::app);
//	gcoder.setf(ios::fixed, ios::floatfield);
//	gcoder.precision(4);
//	if (!gcoder)
//	{
//		return false;
//	}
//
//	//遍历该曲面层中的路径：测地距离按照从小到大将单条线保存保存在layer中
//	layer->InitTraversal();
//	vtkIdType nPaths = layer->GetNumberOfItems();
//	//从最大测地距离值开始向小取出单条路径	
//	//for (int i = nPaths - 1; i >= 0; i--)
//	for (int i = (nPaths - 1)/2; i >= 0; i--)
//	{
//		vtkPolyData* path = static_cast<vtkPolyData*>(layer->GetItemAsObject(i));
//		this->GeneratePathOfGcode(path);
//
//	}
//	gcoder.close();
//	return true;
//}
//
//bool GcodeWriter::GeneratePathOfGcode(vtkPolyData* path)
//{
//	Utility* u = Utility::GetInstance();
//	vtkMath *math;
//	ofstream gcoder;
//	gcoder.open(this->filepath, ios::app);
//	gcoder.setf(ios::fixed, ios::floatfield);
//	gcoder.precision(4);
//	if (!gcoder)
//	{
//		return false;
//	}
//
//	//获取存储顶点顺序的标量属性值
//	vtkIdTypeArray *order = static_cast<vtkIdTypeArray*>(path->GetPointData()->GetScalars());
//	//获取存储顶点法向量
//	vtkFloatArray* normals = static_cast<vtkFloatArray*>(path->GetPointData()->GetNormals());
//	//获取路径上顶点数量
//	vtkIdType nPoints = order->GetNumberOfTuples();
//	for (vtkIdType i = 0; i < nPoints; i++)
//	{
//		double z[3] = { 0,0,1 }; //Z轴向量
//		double x[3] = { 1,0,0 }; //X轴向量
//		double y[3] = { 0,1,0 }; //Y轴向量
//		//获取拓扑顺序的顶点索引
//		vtkIdType id = order->GetTuple1(i);
//		//取出该点的坐标和法向量
//		double p[3];
//		double n[3];
//		path->GetPoint(id, p);
//		normals->GetTuple(id, n);
//		
//		double *yoz = u->Normalize(0, n[1], n[2]); //法向量的YOZ平面投影向量
//		//根据顶点法向量计算A轴的旋转角度
//		double A = math->AngleBetweenVectors(yoz, z);
//		A = (A / math->Pi()) * 180; //弧度转换为角度
//		//根据A轴的旋转角度建立旋转矩阵
//		vtkNew<vtkTransform> transA;
//		transA->RotateWXYZ(A, x);
//		transA->Update();
//		transA->TransformPoint(n, n); //A轴旋转法向量
//		transA->TransformPoint(p, p); //A轴旋转坐标点
//		//根据B轴的旋转角度建立旋转矩阵
//		double *xoz = u->Normalize(n[0], 0, n[2]); //法向量的XOZ平面投影向量
//		double B = math->AngleBetweenVectors(xoz, z);
//		B = (B / math->Pi()) * 180; //弧度转换为角度
//		vtkNew<vtkTransform> transB;
//		transB->RotateWXYZ(-B, y);
//		transB->Update();
//		transB->TransformPoint(n, n); //B轴旋转法向量
//		transB->TransformPoint(p, p); //B轴旋转坐标点
//		//计算E值
//		//当前为路径第一个顶点
//		if(i == 0)
//		{
//			this->filament_length += 0;
//		}
//		else
//		{
//			float compensation_scale = 1.2;
//			vtkIdType preid = order->GetTuple1(i-1);
//			double prep[3];
//			path->GetPoint(preid, prep);
//			float len_of_segment = sqrt(math->Distance2BetweenPoints(prep, p));
//			this->filament_length += delta_filament_length(len_of_segment * layer_height);
//		}
//		//将变换后得到的XYZAB值输出到Gcode文件中
//		gcoder << "G1 F900 X" << p[0] << " Y" << p[1] << " Z" << p[2] << " A" << A << " B" << -B << " E" << this->filament_length << endl;
//	}
//
//	gcoder.close();
//	return true;
//}
//
//bool GcodeWriter::GenerateTailOfGcode()
//{
//	ofstream gcoder;
//	gcoder.open(this->filepath, ios::app);
//	gcoder.setf(ios::fixed, ios::floatfield);
//	gcoder.precision(4);
//	if (!gcoder)
//	{
//		return false;
//	}
//
//	gcoder << "M107" << endl;  //关闭风扇
//	gcoder << "M104 S0" << endl; //将喷嘴温度设置为0
//	gcoder << "M140 S0" << endl; //将热床温度快速设置为0
//	gcoder << "G92 E0" << endl; //将当前丝材长度标记为0
//	gcoder << "G1 F600 E" << -this->retract_length << endl; //回抽：以六百速度回抽一个回抽单位的丝材
//	gcoder << "G28" << endl; //喷嘴复位
//	gcoder << "G1 F600 B0" << endl; //B轴复位
//	gcoder << "G1 F600 A0" << endl; //A轴复位
//	gcoder << "M84" << endl; //设置空闲保持，步进器关闭 
//	gcoder << "M104 S0" << endl; //设置喷嘴温度为0
//
//	gcoder.close();
//	return true;
//}

bool GcodeWriter::GenerateTailOfGcode(ofstream& gcoder)
{
	//gcoder << "M107" << endl;  //关闭风扇
	gcoder << "G1 X0.0000 Y0.0000 Z100.0000 A0.0000 B0.0000" << endl;
	gcoder << "M104 S0" << endl; //将喷嘴温度设置为0
	gcoder << "M140 S0" << endl; //将热床温度快速设置为0
	//gcoder << "G92 E0" << endl; //将当前丝材长度标记为0
	//gcoder << "G1 F600 E" << -this->retract_length << endl; //回抽：以六百速度回抽一个回抽单位的丝材
	//gcoder << "G28" << endl; //喷嘴复位
	//gcoder << "G1 F600 A0 B0" << endl; //B轴复位
	//gcoder << "M84" << endl; //设置空闲保持，步进器关闭 
	//gcoder << "M104 S0" << endl; //设置喷嘴温度为0
	return true;
}

//bool GcodeWriter::GeneratePrintPathGcode(Path path)
//{
//	ofstream gcoder;
//	gcoder.open(this->filepath, ios::app);
//	gcoder.setf(ios::fixed, ios::floatfield);
//	gcoder.precision(4);
//	if (!gcoder)
//	{
//		return false;
//	}
//	//定义坐标系单位向量
//	double z[3] = { 0,0,1 }; //Z轴向量
//	double x[3] = { 1,0,0 }; //X轴向量
//	double y[3] = { 0,1,0 }; //Y轴向量
//	//遍历顶点
//	for (int i = 0; i < path.size(); i++)
//	{
//		auto p = path[i].corrdinate;
//		auto n = path[i].normal;
//
//		double* yoz = u->Normalize(0, n[1], n[2]); //法向量的YOZ平面投影向量
//		//根据顶点法向量计算A轴的旋转角度
//		double A = math->AngleBetweenVectors(yoz, z);
//		A = (A / math->Pi()) * 180; //弧度转换为角度
//		//根据A轴的旋转角度建立旋转矩阵
//		vtkNew<vtkTransform> transA;
//		transA->RotateWXYZ(A, x);
//		transA->Update();
//		transA->TransformPoint(n, n); //A轴旋转法向量
//		transA->TransformPoint(p, p); //A轴旋转坐标点
//		
//									  //根据B轴的旋转角度建立旋转矩阵
//		double* xoz = u->Normalize(n[0], 0, n[2]); //法向量的XOZ平面投影向量
//		double B = math->AngleBetweenVectors(xoz, z);
//		B = (B / math->Pi()) * 180; //弧度转换为角度
//		vtkNew<vtkTransform> transB;
//		transB->RotateWXYZ(-B, y);
//		transB->Update();
//		transB->TransformPoint(n, n); //B轴旋转法向量
//		transB->TransformPoint(p, p); //B轴旋转坐标点
//
//		//计算当前路径点坐标与前一个路径点坐标的距离
//		if (i == 0)
//		{
//			this->filament_length += 0;
//		}
//		else
//		{
//			float compensation_scale = 1.2;
//			auto prep = path[i - 1].corrdinate;
//			float len_of_segment = sqrt(math->Distance2BetweenPoints(prep, p));
//			this->filament_length += delta_filament_length(len_of_segment * layer_height);
//		}
//		//将变换后得到的XYZAB值输出到Gcode文件中
//		G1(gcoder, p, A, B, this->filament_length);
//	}
//	
//	gcoder.close();
//	return true;
//}

//设置是否对AB轴做平滑处理以使得五轴打印运动平滑(WITH_FIX_AB/WITHOUT_FIX_AB)
#ifndef WITH_FIX_AB
#define WITH_FIX_AB
#endif 

bool GcodeWriter::GeneratePrintPathGcode(ofstream& gcoder, Path path)
{
	gcoder << "G11" << endl;		//回抽恢复
	//定义坐标系单位向量
	double z[3] = { 0,0,1 }; //Z轴向量
	double x[3] = { 1,0,0 }; //X轴向量
	double y[3] = { 0,1,0 }; //Y轴向量
	//遍历顶点

	//不做AB旋转平滑处理，直接将转换结果输出，结果是节省时间但是会出现抖动
#ifdef WITHOUT_FIX_AB
	//处理支撑结构垫高
	for (int i = 0; i < path.size(); i++)
	{
		auto p = path[i].corrdinate;
		auto n = path[i].normal;
		//1.计算A、B方法一（自研计算公式）
		//double* yoz = u->Normalize(0, n[1], n[2]); //法向量的YOZ平面投影向量
		////根据顶点法向量计算A轴的旋转角度
		//double A = math->AngleBetweenVectors(yoz, z);
		//if (n[1] < 0)
		//{
		//	A = -A;
		//}
		//double out_A = A;
		//A = (A / math->Pi()) * 180; //弧度转换为角度
		////根据A轴的旋转角度建立旋转矩阵
		//vtkNew<vtkTransform> transA;
		//transA->RotateWXYZ(A, x);
		//transA->Update();
		//transA->TransformPoint(n, n); //A轴旋转法向量
		//transA->TransformPoint(p, p); //A轴旋转坐标点

		//							  //根据B轴的旋转角度建立旋转矩阵
		//double* xoz = u->Normalize(n[0], 0, n[2]); //法向量的XOZ平面投影向量
		//double B = math->AngleBetweenVectors(xoz, z);
		//if (n[0] > 0)
		//{
		//	B = -B;
		//}
		//double out_B = B;
		//B = (B / math->Pi()) * 180; //弧度转换为角度
		//vtkNew<vtkTransform> transB;
		//transB->RotateWXYZ(B, y);
		//transB->Update();
		//transB->TransformPoint(n, n); //B轴旋转法向量
		//transB->TransformPoint(p, p); //B轴旋转坐标点

		//2.计算A、B方法二（李良刚计算公式）
		double A = atan(n[1] / n[2]);
		double out_A = A;
		double B = atan(-n[0] / (sqrt(n[1] * n[1] + n[2] * n[2])));
		double out_B = B;
		A = math->DegreesFromRadians(A); //弧度转换为角度
		//根据A轴的旋转角度建立旋转矩阵
		//vtkNew<vtkTransform> transA;
		//transA->RotateWXYZ(A, x);
		//transA->Update();
		//transA->TransformPoint(n, n); //A轴旋转法向量
		//transA->TransformPoint(p, p); //A轴旋转坐标点

		B = math->DegreesFromRadians(B); //弧度转换为角度
		vtkNew<vtkTransform> transB;
		transB->RotateX(A);
		transB->RotateY(B);
		transB->Update();
		transB->TransformPoint(n, n); //B轴旋转法向量
		transB->TransformPoint(p, p); //B轴旋转坐标点

		//计算当前路径点坐标与前一个路径点坐标的距离
		if (i == 0)
		{
			this->filament_length += 0;
		}
		else
		{
			this->filament_length += delta_filament_length(path[i], path[i - 1]);
		}
		//将变换后得到的XYZAB值输出到Gcode文件中
		G1(gcoder, p, out_A, out_B, this->filament_length,600);
	}
#endif

	//做AB旋转平滑处理，会花费更多时间
#ifdef WITH_FIX_AB
	vtkPoints* resample = vtkPoints::New();
	vtkPoints* pts = vtkPoints::New();
	pts->SetNumberOfPoints(path.size());
	double start = 0;
	double step = 30;
	double scale = 1;
	//组织AB轴数据
	for (int i = 0; i < path.size(); i++)
	{
		auto n = path[i].normal;
		double A = atan(n[1] / n[2]);
		double B = atan(-n[0] / (sqrt(n[1] * n[1] + n[2] * n[2])));
		A = math->DegreesFromRadians(A);
		B = math->DegreesFromRadians(B);
		//检查每一个顶点是否超出最大角度，修正旋转角度
		if (A < -platform_max_degree || A>platform_max_degree || B < -platform_max_degree || B>platform_max_degree)
		{
			double p[3] = { A ,B ,0 };
			double o[3] = { 0,0,0 };
			double length = sqrt(math->Distance2BetweenPoints(p, o));
			double a = platform_max_degree / length;
			double vec[3];
			math->Subtract(p, o, vec);
			math->MultiplyScalar(vec, a);
			A = vec[0];
			B = vec[1];
		}
		pts->SetPoint(i, A * scale, B * scale, start);
		start += step;
	}
	if (this->isSmooth)
	{
		//利用样条对AB轴数据拟合并平滑
		cout << "开始打印路径平滑" << endl;

		vtkSmartPointer<vtkPolyData> out = vtkSmartPointer<vtkPolyData>::New();
		{
			vtkNew<vtkSCurveSpline> xSpline;
			vtkNew<vtkSCurveSpline> ySpline;
			vtkNew<vtkSCurveSpline> zSpline;

			vtkNew<vtkParametricSpline> spline;
			spline->SetXSpline(xSpline);
			spline->SetYSpline(ySpline);
			spline->SetZSpline(zSpline);
			spline->SetPoints(pts);

			vtkNew<vtkParametricFunctionSource> functionSource;
			functionSource->SetParametricFunction(spline);
			functionSource->SetUResolution(pts->GetNumberOfPoints() / 10);
			functionSource->SetVResolution(pts->GetNumberOfPoints() / 10);
			functionSource->SetWResolution(pts->GetNumberOfPoints() / 10);
			functionSource->Update();
			out = functionSource->GetOutput();
		}

		{
			vtkNew<vtkKochanekSpline> xSpline;
			vtkNew<vtkKochanekSpline> ySpline;
			vtkNew<vtkKochanekSpline> zSpline;

			vtkNew<vtkParametricSpline> spline;
			spline->SetXSpline(xSpline);
			spline->SetYSpline(ySpline);
			spline->SetZSpline(zSpline);
			spline->SetPoints(out->GetPoints());

			vtkNew<vtkParametricFunctionSource> functionSource;
			functionSource->SetParametricFunction(spline);
			functionSource->SetUResolution(5 * pts->GetNumberOfPoints());
			functionSource->SetVResolution(5 * pts->GetNumberOfPoints());
			functionSource->SetWResolution(5 * pts->GetNumberOfPoints());
			functionSource->Update();
			out = functionSource->GetOutput();
		}
		cout << "完成打印路径平滑" << endl;

		//结果out为平滑后的AB数据，需要进行重新取值存入resample中
		double end = pts->GetPoint(pts->GetNumberOfPoints() - 1)[2];
		start = 0;
		for (int i = 0; i < out->GetNumberOfPoints() - 1; i++)
		{
			double p[3], q[3];
			out->GetPoint(i, p);
			out->GetPoint(i + 1, q);
			if (p[2] == start)
			{
				resample->InsertNextPoint(p);
			}
			else if (q[2] == start)
			{
				resample->InsertNextPoint(q);
			}
			else if (p[2]<start && q[2]>start)
			{
				if ((start - p[2]) < (q[2] - start))
				{
					resample->InsertNextPoint(p);
				}
				else
				{
					resample->InsertNextPoint(q);
				}
			}
			else if (p[2] > start)
			{
				resample->InsertNextPoint(p);
			}
			else if (q[2] < start)
			{
				continue;
			}
			start += step;
			if (start > end)
			{
				if (resample->GetNumberOfPoints() != pts->GetNumberOfPoints())
				{
					for (int j = resample->GetNumberOfPoints(); j < pts->GetNumberOfPoints(); j++)
					{
						double p[3];
						pts->GetPoint(j, p);
						resample->InsertNextPoint(p);
					}
				}
				break;
			}
		}
	}
	else
	{
		for(int i = 0; i < pts->GetNumberOfPoints(); i++)
		{
			double ab[3];
			pts->GetPoint(i, ab);
			resample->InsertNextPoint(ab);
		}
	}
	//遍历resample数据(存的是角度值，需要变换回弧度值)，变换坐标轴生成G代码
	//----------------------先处理打印速度----------------------
	vector<Gnode> gnodes;
	for (int i = 0; i < path.size(); i++)
	{
		auto p = path[i].corrdinate;
		auto n = path[i].normal;
		double ab[3];
		if (i < resample->GetNumberOfPoints())
		{
			resample->GetPoint(i, ab);
		}
		else
		{
			pts->GetPoint(i, ab);
		}
		ab[0] /= scale;
		ab[1] /= scale;
		//PS:求解旋转矩阵的方式应该跟求AB夹角的方式对应（是一起求还是前后求需要对应）
		//vtkNew<vtkTransform> transA;
		//transA->RotateWXYZ(ab[0], x);
		//transA->Update();
		//transA->TransformPoint(n, n); //A轴旋转法向量
		//transA->TransformPoint(p, p); //A轴旋转坐标点
		//if (isnan(p[0])){continue;}   //旋转变换后可能出现数据出错
		vtkNew<vtkTransform> transB;
		transB->RotateX(ab[0]);
		transB->RotateY(ab[1]);
		transB->Update();
		transB->TransformPoint(n, n); //B轴旋转法向量
		transB->TransformPoint(p, p); //B轴旋转坐标点
		if (isnan(p[0])) { continue; }   //旋转变换后可能出现数据出错
		//计算当前路径点坐标与前一个路径点坐标的距离
		if (i == 0)
		{
			this->filament_length += 0;
		}
		else
		{
			this->filament_length += delta_filament_length(path[i], path[i - 1]);
		}
		//生成Gnode点存储,可用于做点处理
		Gnode g;
		g.id = i;
		g.p = p;
		g.a = ab[0];
		g.b = ab[1];
		g.speed = curve_speed;
		g.length = filament_length;
		g.q = path[i].corrdinate;
		gnodes.push_back(g);
	}
	
	//处理完打印速度后输出Gcode信息
	for (int i = 0; i < gnodes.size(); i++)
	{
		//处理速度
		double radio = 1;
		if (isVariableSpeed == true && i > 1)
		{
			auto cur_g = gnodes[i - 1];
			auto pre_g = gnodes[i - 2];
			double delta_xyz = math->Distance2BetweenPoints(cur_g.p, pre_g.p);
			double delta_a = (math->RadiansFromDegrees(cur_g.a) - math->RadiansFromDegrees(pre_g.a))
				* (math->RadiansFromDegrees(cur_g.a) - math->RadiansFromDegrees(pre_g.a));
			double delta_b = (math->RadiansFromDegrees(cur_g.b) - math->RadiansFromDegrees(pre_g.b))
				* (math->RadiansFromDegrees(cur_g.b) - math->RadiansFromDegrees(pre_g.b));
			double delta_e = (cur_g.length - pre_g.length) * (cur_g.length - pre_g.length);
			radio = sqrt(delta_xyz + delta_a + delta_b + delta_e) / sqrt(delta_xyz);
			radio = math->ClampValue<double>(radio, 1.0, 2.0);
		}
		double out_A = math->RadiansFromDegrees(gnodes[i].a) + a_offset;
		double out_B = math->RadiansFromDegrees(gnodes[i].b) + b_offset;;
		//将变换后得到的XYZAB值输出到Gcode文件中
		if (i == 0)
		{
			double location[3];
			location[0] = gnodes[i].p[0] + x_offset;
			location[1] = gnodes[i].p[1] + y_offset;
			location[2] = gnodes[i].p[2] + z_offset;
			G1(gcoder, location, out_A, out_B, gnodes[i].length, 7200, 0);
		}
		else
		{
			double distance = sqrt(math->Distance2BetweenPoints(gnodes[i].q, gnodes[i - 1].q));
			double location[3];
			location[0] = gnodes[i].p[0] + x_offset;
			location[1] = gnodes[i].p[1] + y_offset;
			location[2] = gnodes[i].p[2] + z_offset;
			G1(gcoder, location, out_A, out_B, gnodes[i].length, floor(gnodes[i].speed * radio));
		}
	}

	pts->Delete();
	resample->Delete();
	gnodes.clear();
#endif
	return true;
}

bool GcodeWriter::GeneratePlanePathGcode(ofstream& gcoder, vector<vector<PlaneNode>> path)
{
	double* tag = new double[3];	//记录当前行进的顶点坐标
	int flag = 0;					//控制输出方向
	for (int i = 0; i < path.size(); i++)
	{
		if (flag == 0)				//从起点向终点遍历输出
		{
			//----------------输出每个点------------------
			for (int j = 0; j < path[i].size(); j++)
			{
				tag = path[i][j].p;
				tag[0] += x_offset;
				tag[1] += y_offset;
				tag[2] += z_offset;
				if (j == 0)
				{
					//G1(gcoder, filament_length - 2.0 > 0 ? filament_length - 2.0 : 0, 2400);	//回抽操作
					G1(gcoder, 7200, tag, 0 + a_offset, 0 + b_offset);
					//G1(gcoder, filament_length, 2400);		//出丝操作
				}
				else if (j > 0)
				{
					this->filament_length += delta_filament_length(path[i][j], path[i][j - 1]);
					G1(gcoder, tag, 0 + a_offset, 0 + b_offset, this->filament_length, plane_speed);
				}
				
			}
		}
		else if(flag == 1)			//从终点向起点遍历输出
		{
			//--------------输出每个点-------------------
			for (int j = path[i].size() - 1; j >= 0; j--)
			{
				tag = path[i][j].p;
				tag[0] += x_offset;
				tag[1] += y_offset;
				tag[2] += z_offset;
				if (j == path[i].size() - 1)
				{
					//G1(gcoder, filament_length - 2.0 > 0 ? filament_length - 2.0 : 0, 2400);	//回抽操作
					G1(gcoder, 7200, tag, 0 + a_offset, 0 + b_offset);
					//G1(gcoder, filament_length, 2400);		//出丝操作
				}
				else if (j < path[i].size() - 1)
				{
					this->filament_length += delta_filament_length(path[i][j], path[i][j + 1]);
					G1(gcoder, tag, 0 + a_offset, 0 + b_offset, this->filament_length, plane_speed);
				}
				
			}
		}
		
		if (i < path.size() - 1)
		{
			double a = math->Distance2BetweenPoints(path[i + 1][0].p, tag);							//计算当前点与下一条路径起点的距离
			double b = math->Distance2BetweenPoints(path[i + 1][path[i + 1].size() - 1].p, tag);	//计算当前点与下一条路径终点的距离
			if (a < b)
			{
				flag = 0;
			}
			else
			{
				flag = 1;
			}
		}
		
	}
	return true;
}

float GcodeWriter::delta_filament_length(float area)
{
	vtkMath* math;
	return  (area * nozzle_diameter) /
		(0.25 * math->Pi() * filament_diameter * filament_diameter);
}

//从b到a的给丝量计算，TODO：还需要修改等厚的出丝计算逻辑
double GcodeWriter::delta_filament_length(pathNode a, pathNode b)
{
	double* p = a.corrdinate;
	double* q = b.corrdinate;
	if (isnan(p[0]) || isnan(q[0]))
	{
		return 0;
	}
	double e = 0;

	//if (a.width == -1)	//========================等厚度等宽度处理==========================
	if(slice_algorithm == 0 && path_algorithm == 0)
	{
		if (a.scalar == b.scalar)    //同一条路径的顶点
		{
			double distance = sqrt(math->Distance2BetweenPoints(p, q));
			//e = extrude_scale * (layer_height * nozzle_diameter * distance) / (math->Pi() * 0.25 * (filament_diameter) * (filament_diameter));
			e = extrude_scale * (layer_height * path_width * distance) / (math->Pi() * 0.25 * (filament_diameter) * (filament_diameter));
		}
		else                         //不同路径的顶点
		{
			//需要判断两个顶点的距离是否超过阈值，没超过可以挤丝，超过则要停止挤，阈值先设定为10倍的喷头直径
			double distance = sqrt(math->Distance2BetweenPoints(p, q));
			if (distance < 0)
			{
				return 0;
			}
			if (distance > 10 * this->nozzle_diameter)
			{
				e = 0;
			}
			else
			{
				//e = extrude_scale * (layer_height * nozzle_diameter * distance) / (math->Pi() * 0.25 * (filament_diameter) * (filament_diameter));
				e = extrude_scale * (0.25 * vtkMath::Pi() * layer_height * path_width * distance) / (math->Pi() * 0.25 * (filament_diameter) * (filament_diameter));
			}
		}
	}
	else   //==========================变厚度变宽度处理====================================
	{
		auto thickness1 = a.thickness;
		auto width1 = a.width;
		//cout << "thickness:" << thickness1 << "   width:" << width1 << endl;
		if (a.scalar != b.scalar)
		{
			e = 0;
		}
		else
		{
			auto thickness2 = b.thickness;
			auto width2 = b.width;
			double distance = sqrt(vtkMath::Distance2BetweenPoints(p, q));
			double s1 = thickness1 * width1;
			double s2 = thickness2 * width2;
			cout << thickness1 << "=====" << width1 << endl;
			double V = (2 * width1 * thickness1 + width1 * thickness2 + width2 * thickness1 + 2 * width2 * thickness2) * distance / 6;
			//e = ((s1 + sqrt(s1 * s2) + s2) / 3 * distance) / (vtkMath::Pi() * 0.25 * 1.75 * 1.75);
			//e = V / (vtkMath::Pi() * 0.25 * 1.75 * 1.75);
			e = (distance * thickness1 * width1) / (math->Pi() * 0.25 * (filament_diameter) * (filament_diameter));
			e = e * extrude_scale * 0.25 * vtkMath::Pi();
		}
	}
	return e;
}

double GcodeWriter::delta_filament_length(PlaneNode a, PlaneNode b)
{
	double e = 0;
	double* p = a.p;
	double* q = b.p;
	double distance = sqrt(math->Distance2BetweenPoints(p, q));
	e = (extrude_scale * 0.25 * vtkMath::Pi() * plane_height * nozzle_diameter * distance) / (math->Pi() * 0.25 * (filament_diameter) * (filament_diameter));
	return e;
}

void GcodeWriter::G1(ofstream &gcoder, double* location, double rotate, double yaw, double length, double speed)
{
	//E值对应耗材线轴的位置，单位是毫米mm，如果将E轴移动10毫米，就会有10mm的耗材被推向喷嘴。由于喷嘴直径通常远小于丝材直径，因此将10毫米的
	//丝材推入喷嘴可能会产生数百毫米长的挤出。(因此文件中看到的E值通常非常小)。
	//F值用于高速打印机使用什么速度进行移动，此速度必须始终以mm/min为单位指定，因此即使在切片软件中使用mm/s，在对打印机发送命令时仍然需要使用mm/min 
	gcoder << "G1 F"<<speed<<" X" << location[0] << " Y" << location[1] << " Z" << location[2] << " A" << rotate << " B" << yaw << " E " << length << endl;
}

void GcodeWriter::G1(ofstream& gcoder, double* location, double length, double speed)
{
	gcoder << "G1 F" << speed << " X" << location[0] << " Y" << location[1] << " Z" << location[2] << " E " << length << endl;
}

void GcodeWriter::G1(ofstream& gcoder, double length, double speed)
{
	gcoder << "G1 F" << speed << " E " << length << endl;
}

void GcodeWriter::G1(ofstream& gcoder, double speed, double* location, double rotate, double yaw)
{
	gcoder << "G1 F" << speed << " X" << location[0] << " Y" << location[1] << " Z" << location[2] << " A" << rotate << " B" << yaw << endl;
}

void GcodeWriter::G1(ofstream& gcoder, double speed, double* location)
{
	gcoder << "G1 F" << speed << " X" << location[0] << " Y" << location[1] << " Z" << location[2] << endl;
}

void GcodeWriter::G1(ofstream& gcoder, double* location, double rotate, double yaw, double length, double speed, double distance)
{
	gcoder << "G1 F" << speed << " X" << location[0] << " Y" << location[1] << " Z" << location[2] << " A" << rotate << " B" << yaw << " E " << length <<" L" << distance << endl;
}

void GcodeWriter::Command(ofstream& gcoder, string command)
{
	gcoder << ";" << command << endl;
}

void GcodeWriter::SpeedProcessByAngle(vector<Gnode>& gnodes)
{
	//----------------------------------生成曲线-----------------------------------
	double start = 0;
	double step = 1;
	vtkPoints* points = vtkPoints::New();
	for (int i = 0; i < gnodes.size(); i++)
	{
		points->InsertNextPoint(gnodes[i].a, gnodes[i].b, start);
		start += step;
	}

	//----------------------------------滑动窗口控制打印速度------------------------------------
	deque<vtkIdType> que;
	int id = 0;
	int cap = 11;
	bool speedSwitch = false;//速度开关，true代表减速	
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
		//提取前中后三个点的点坐标
		double p[3], m[3], q[3];
		points->GetPoint(que.front(), p);
		points->GetPoint(mid, m);
		points->GetPoint(que.back(), q);
		//计算两个向量之间的夹角
		double v1[3], v2[3];
		math->Subtract(m, p, v1);
		math->Subtract(q, m, v2);
		double angle = math->DegreesFromRadians(math->AngleBetweenVectors(v1, v2));
		//如果角度变化较大则减慢速度，直至角度变化变小
		if (speedSwitch == false)
		{
			if (angle > 15)
			{
				speedSwitch = true;
			}
		}
		else if (speedSwitch == true)
		{
			if (angle < 15)
			{
				speedSwitch = false;
			}
			gnodes[mid].speed = 600;
		}

		//退出首部元素留出一个位置
		que.pop_front();
		id++;
	}
}

void GcodeWriter::SpeedProcessByDelta(vector<Gnode>& gnodes)
{
	//---------------------计算最大变化量---------------------
	deque<vtkIdType> que;
	int id = 10;
	int cap = 5;
	double total = 0;
	while (id < gnodes.size())
	{
		//填满滑动窗口剩余一个空位
		if (que.size() < cap - 1)
		{
			que.push_back(id++);
			continue;
		}
		//尾部加入元素填满滑动窗口
		que.push_back(id);
		//计算窗口内的AB轴变化量，然后记录最大值
		double temp_total = 0;
		for (int i = 1; i < que.size(); i++)
		{
			temp_total += abs(gnodes[que[i]].a - gnodes[que[i - 1]].a);
			temp_total += abs(gnodes[que[i]].b - gnodes[que[i - 1]].b);
		}
		if (temp_total > total)
		{
			total = temp_total;
		}
		//退出首部元素留出一个位置
		que.pop_front();
		id++;
	}
	//----------------开始等比例缩放打印速度------------------
	id = 10;
	que.clear();
	while (id < gnodes.size())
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
			temp_total += abs(gnodes[que[i]].a - gnodes[que[i - 1]].a);
			temp_total += abs(gnodes[que[i]].b - gnodes[que[i - 1]].b);
		}
		//等比例缩放速度后存入mid点中
		double alpha = (temp_total / total);
		if (alpha < 0.3){alpha = 0.3;}
		gnodes[mid].speed = gnodes[mid].speed * alpha;
		//退出首部元素留出一个位置
		que.pop_front();
		id++;
	}
}


