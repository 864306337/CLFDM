#include "Logging.h"

static MainWindow* mw;

void logging_init(MainWindow* mwin)
{
	mw = mwin;
}

void LOG(QString str)
{
	mw->LOG(str);
}

