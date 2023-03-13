#include "QWaitting.h"
#include <QGridLayout>

QWaitting::QWaitting(QWidget* parent) :QDialog(parent)
{
	label = new QLabel();
	label->setContentsMargins(0, 0, 0, 0);

	QGridLayout* layout = new QGridLayout();
	layout->addWidget(label);
	setLayout(layout);

	setWindowOpacity(0.5);
	setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
	setWindowFlag(Qt::WindowStaysOnTopHint);
	setAttribute(Qt::WA_TranslucentBackground);
	setContentsMargins(0, 0, 0, 0);
	setWindowModality(Qt::ApplicationModal);
	setFixedSize(200, 200);

	movie = new QMovie(":/MainWindow/images/Loading.gif");
	label->setMovie(movie);
	movie->start();
}

QWaitting::~QWaitting()
{
	delete movie;
	delete label;
}

