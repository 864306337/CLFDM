#pragma once
#include <string>
#include <QWidget>
class MainWindow;

extern bool renderUpdate;

void logging_init(MainWindow* mwin);
//主窗口日志栏添加信息
void LOG(QString str);
//设置主窗口进度条的数值
void ProgressBar(int value);
//获取主窗口进度条信息
int GetProgressValue();

//日志输出类
class Logger : public QObject
{
	Q_OBJECT
public:
	~Logger() {};
	static Logger* GetInstance()
	{
		static Logger logger;
		return &logger;
	}
	void Logging(QString text);
	void Progressing(double value);
signals:
	void updateLog(QString text);
	void updateProgressBar(double val);

};