#include <qapplication.h>
#include "MainWindow.h"

#include <vtkGenericOpenGLRenderWindow.h>
#include <QVTKOpenGLNativeWidget.h>
#include <vtkFileOutputWindow.h>
#include <vtkOutputWindow.h>
#include <QSurfaceFormat>

int main(int argc, char** argv)
{
	vtkNew<vtkFileOutputWindow> fileOutputWindow;
	fileOutputWindow->SetFileName("output.txt");
	vtkOutputWindow::SetInstance(fileOutputWindow);

	// Needed to ensure appropriate OpenGL context is created for VTK rendering.
	QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());  //这句是必须的

	QApplication app(argc, argv);

	MainWindow w;
	w.setWindowTitle("5Axis-CLFDM");
	w.show();
	app.exec();
	return EXIT_SUCCESS;
}
