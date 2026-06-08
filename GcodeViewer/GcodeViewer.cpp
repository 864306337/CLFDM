#include "GcodeViewer.h"

GcodeViewer::GcodeViewer(QWidget *parent)
    : QMainWindow(parent)
{
    ui.setupUi(this);

    //¿ªÊ¼
    FileReader reader;
    reader.SetFileName("D://Clip.stl");
    reader.StlRead();

    Actor actor;
    actor.SetInput(reader.GetPolyData());

    Window win;
    win.AddActor(actor.GetActor());
    win.Ready();

    vtkRenderWindow* rendererWindow = vtkRenderWindow::New();
    rendererWindow->SetParentId((HWND)this->winId());
    
}

GcodeViewer::~GcodeViewer()
{   
    
}
