#include "GcodeFunction.h"
#include "QtConcurrent/qtconcurrentrun.h"
#include "Logging.h"
#include <QObject>

GcodeFunction::GcodeFunction()
{
	gcode = new GcodeWriter;
	setting = Settings::GetInstance();
	SetTypeName("生成Gcode文件");
	SetFirstButtonName("生成Gcode");
	//填充类型，类型数为1时将不会被显示
	AddType("五轴AB型转台", ABGcode);
	AddType("五轴AC型转台", ACGcode);
	//初始化参数表
	SetIndex(0);
	AddParameter("喷嘴直径", 0.4, CLFDM::spinbox, 0.1, 0.6, 0.1);
	AddParameter("喷嘴温度", 220, CLFDM::spinbox, 50, 550, 1);
	AddParameter("喷嘴风扇转速", 100, CLFDM::spinbox, 0, 100, 1);
	AddParameter("平台风扇转速", 100, CLFDM::spinbox, 0, 100, 1);
	AddParameter("平台温度", 50, CLFDM::spinbox, 20, 150, 1);
	AddParameter("最大转角", 15, CLFDM::spinbox, 0, 45, 1);
	AddParameter("丝材直径", 1.75, CLFDM::spinbox, 1.0, 2.0, 0.01);
	AddParameter("回抽长度", 0, CLFDM::spinbox, 0, 10, 1);
	AddParameter("曲面打印速度", 4800, CLFDM::spinbox, 0, 10000, 10);
	AddParameter("平面打印速度", 4000, CLFDM::spinbox, 0, 10000, 10);
	AddParameter("调整因子", 1.05, CLFDM::spinbox, 0.5, 1.5, 0.01);
	AddParameter("X轴偏移量", 0, CLFDM::spinbox, -5.0, 5.0, 0.1);
	AddParameter("Y轴偏移量", 0, CLFDM::spinbox, -5.0, 5.0, 0.1);
	AddParameter("Z轴偏移量", 0, CLFDM::spinbox, -5.0, 5.0, 0.1);
	AddParameter("A轴偏移量", 0, CLFDM::spinbox, -5.0, 5.0, 0.1);
	AddParameter("B轴偏移量", 0, CLFDM::spinbox, -5.0, 5.0, 0.1);
	AddParameter("是否平滑旋转", 1, CLFDM::checkbox, 0, 0, 0);

	//初始化参数表
	SetIndex(1);
	AddParameter("喷嘴直径", 0.4, CLFDM::spinbox, 0.1, 0.6, 0.1);
	AddParameter("喷嘴温度", 220, CLFDM::spinbox, 50, 550, 1);
	AddParameter("喷嘴风扇转速", 100, CLFDM::spinbox, 0, 100, 1);
	AddParameter("平台风扇转速", 100, CLFDM::spinbox, 0, 100, 1);
	AddParameter("平台温度", 50, CLFDM::spinbox, 20, 150, 1);
	AddParameter("最大转角", 15, CLFDM::spinbox, 0, 45, 1);
	AddParameter("丝材直径", 1.75, CLFDM::spinbox, 1.0, 2.0, 0.01);
	AddParameter("回抽长度", 0, CLFDM::spinbox, 0, 10, 1);
	AddParameter("曲面打印速度", 4800, CLFDM::spinbox, 0, 10000, 10);
	AddParameter("平面打印速度", 4000, CLFDM::spinbox, 0, 10000, 10);
	AddParameter("调整因子", 1.05, CLFDM::spinbox, 0.5, 1.5, 0.01);
	AddParameter("X轴偏移量", 0, CLFDM::spinbox, -5.0, 5.0, 0.1);
	AddParameter("Y轴偏移量", 0, CLFDM::spinbox, -5.0, 5.0, 0.1);
	AddParameter("Z轴偏移量", 0, CLFDM::spinbox, -5.0, 5.0, 0.1);
	AddParameter("A轴偏移量", 0, CLFDM::spinbox, -5.0, 5.0, 0.1);
	AddParameter("B轴偏移量", 0, CLFDM::spinbox, -5.0, 5.0, 0.1);
	AddParameter("是否平滑旋转", 1, CLFDM::checkbox, 0, 0, 0);

	SetIndex(0);
	//加载动画
	waitting = new QWaitting();
	
	QObject::connect(&watcher, SIGNAL(started()), waitting, SLOT(show()));
	QObject::connect(&watcher, SIGNAL(finished()), waitting, SLOT(close()));
}

GcodeFunction::~GcodeFunction()
{
	delete gcode;
	delete waitting;
}

void GcodeFunction::Execute()
{
	ProgressBar(0);
	LOG("Begin Save Gcode File...");
	QString filename = QFileDialog::getSaveFileName(nullptr, QObject::tr("Save Gcode File"), "D:/", QObject::tr("Gcode(*.gcode)"));
	if (filename.isEmpty())
	{
		QMessageBox::warning(nullptr, "Warning!", "Failed to open file");
		return;
	}
	QByteArray mstr = filename.toLocal8Bit();
	string str = string(mstr);
	setting->add("Gcode文件路径", str);
	//使用QFuture的话会使得等待阻塞，改用信号与槽的方式来通知结果
	//QFuture<bool> res = QtConcurrent::run(this, &GcodeFunction::ExecuteGcodeWriter);
	//if (res.result())
	//{
	//	QMessageBox::warning(nullptr, "Success!", "Generate Gcode Done!");
	//}
	//else
	//{
	//	QMessageBox::warning(nullptr, "Error!", "Generate Gcode failed!");
	//}

	future = QtConcurrent::run(this, &GcodeFunction::ExecuteGcodeWriter);
	watcher.setFuture(future);
	setting->GcodeExecuteButtonDependency();
}

void GcodeFunction::Recover()
{
	setting->GcodeRecoverButtonDependency();
}

void GcodeFunction::UpdateParameter(int index, double value)
{
	BaseFunction::UpdateParameter(index, value);
}

//TODO:对错误情况进行判断，及时返回布尔
bool GcodeFunction::ExecuteGcodeWriter()
{
	polyDataStorage = PolyDataStorage::GetInstance();
	bool flag;
	switch (GetIndex())
	{
	case ABGcode:
	{
		gcode = new GcodeWriter();
		gcode->SetSettings(setting);

		if (polyDataStorage->GetPlaneData().size() == 0)
		{
			qDebug() << "生成仅仅曲面路径" << endl;
			flag = gcode->GenerateGcode(polyDataStorage->GetCurveData());
		}
		else
		{
			qDebug() << "生成平面+曲面路径" << endl;
			flag = gcode->GenerateGcode(polyDataStorage->GetCurveData(), polyDataStorage->GetPlaneData());
		}
		break;
	}
	case ACGcode:
	{
		gcode = new GcodeWriter();
		gcode->SetSettings(setting);

		if (polyDataStorage->GetPlaneData().size() == 0)
		{
			qDebug() << "生成仅仅曲面路径" << endl;
			PlanePath planeData;
			flag = gcode->GenerateACGcode(polyDataStorage->GetCurveData(), planeData);
		}
		else
		{
			qDebug() << "生成平面+曲面路径" << endl;
			flag = gcode->GenerateACGcode(polyDataStorage->GetCurveData(), polyDataStorage->GetPlaneData());
		}

		break;
	}
	default:
		break;
	}

	

	renderUpdate = true;
	LOG("Generate Gcode File Completed...");
	ProgressBar(100);
	return flag;
}
