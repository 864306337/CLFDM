#pragma once
#include <string>
#include <QWidget>
class MainWindow;

extern int progressValue;
extern bool renderUpdate;

void logging_init(MainWindow* mwin);

void LOG(QString str);

void ProgressBar(int value);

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