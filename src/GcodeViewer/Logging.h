#pragma once
#include <string>
#include <QWidget>
class MainWindow;

extern int progressValue;
extern bool renderUpdate;

void logging_init(MainWindow* mwin);

void LOG(std::string str);

void setProgressBar(int value);
//
//class Logger : public QObject
//{
//	Q_OBJECT
//public:
//	Logger(QObject* parent = NULL);
//	~Logger();
//	static Logger* GetInstance();
//	static void Logging(QString text);
//	
//signals:
//	void updateLog(QString text);
//
//private:
//	static Logger logger;
//};