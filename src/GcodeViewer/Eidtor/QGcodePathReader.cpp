#include "QGcodePathReader.h"

QGcodePathReader::QGcodePathReader(QObject *parent)
{
	reader = new FileReader();
	actor = new Actor();
	window = new Window();
}


QGcodePathReader::~QGcodePathReader()
{
	delete reader;
	delete actor;
	delete window;
}

void QGcodePathReader::play(QString name)
{
	reader->SetFileName(name.toStdString());
	reader->GcodeRead();
	
	actor->SetInput(reader->GcodeToModel());
	actor->SetRandomColorOn();

	window->AddActor(actor->GetActor());
	window->DisplayPrintPlatform(true);
	window->SetBackgroundColor(1, 1, 1);
	window->Start();

	emit resultReady();
}