#include <qapplication.h>
#include "MainWindow.h"

#include <vtkGenericOpenGLRenderWindow.h>
#include <QVTKOpenGLNativeWidget.h>
#include <vtkFileOutputWindow.h>
#include <vtkOutputWindow.h>
#include <QSurfaceFormat>
#include <QSplashScreen>

int main(int argc, char** argv)
{
	vtkNew<vtkFileOutputWindow> fileOutputWindow;
	fileOutputWindow->SetFileName("output.txt");
	vtkOutputWindow::SetInstance(fileOutputWindow);

	// Needed to ensure appropriate OpenGL context is created for VTK rendering.
	QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat()); 

	QApplication app(argc, argv);
	
	//¼ÓÔØ»­Ãæ
	QPixmap pix(":/MainWindow/images/logo1.png");
	QSplashScreen* splash = new QSplashScreen();
	splash->showMessage("Loading...", Qt::AlignBottom, Qt::black);
	splash->setPixmap(pix);
	splash->show();

	MainWindow w;
	w.setWindowTitle("CLFDM");
	w.show();

	splash->finish(&w);
	delete splash;
	app.exec();
	return EXIT_SUCCESS;
}
