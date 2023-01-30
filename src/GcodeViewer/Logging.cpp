#include "Logging.h"
#include "MainWindow.h"

static MainWindow* mw;

void logging_init(MainWindow* mwin)
{
	mw = mwin;
}

void LOG(string str)
{
	mw->LOG(str);
}


void setProgressBar(int val)
{
	progressValue = val;
}

Logger* Logger::GetInstance()
{
	return &logger;
}

void Logger::Logging(QString text)
{
	QObject::connect(&logger, SIGNAL(updateLog(QString)), mw, SLOT(updateLogSlot(QString)));

	emit updateLog(text);
}
