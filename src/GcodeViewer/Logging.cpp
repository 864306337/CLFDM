#include "Logging.h"
#include "MainWindow.h"

static MainWindow* mw;

void logging_init(MainWindow* mwin)
{
	mw = mwin;
}

void LOG(QString str)
{
	Logger* logger = Logger::GetInstance();
	logger->Logging(str);
}


void ProgressBar(int val)
{
	Logger* logger = Logger::GetInstance();
	logger->Progressing(val);
}

int GetProgressValue()
{
	return mw->GetProgress();
}

void Logger::Logging(QString text)
{
	QObject::disconnect(this, SIGNAL(updateLog(QString)), mw, SLOT(updateLogSlot(QString)));
	QObject::connect(this, SIGNAL(updateLog(QString)), mw, SLOT(updateLogSlot(QString)));
	emit updateLog(text);
}

void Logger::Progressing(double value)
{
	QObject::disconnect(this, SIGNAL(updateProgressBar(double)), mw, SLOT(updateProgressBarSlot(double)));
	QObject::connect(this, SIGNAL(updateProgressBar(double)), mw, SLOT(updateProgressBarSlot(double)));
	emit updateProgressBar(value);
}
