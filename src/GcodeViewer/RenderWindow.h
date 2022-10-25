#pragma once
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkRendererCollection.h>
#include <vtkCamera.h>
#include <vtkActor.h>
#include <vtkActorCollection.h>
#include <vtkProperty.h>

//渲染窗口类
class RenderWindow
{
public:
    RenderWindow();
    //内容控制功能
    void Init();
    bool Add(vtkRenderer* renderer);
    void Render();
    vtkGenericOpenGLRenderWindow* Get();
    //摄像机视角功能
    void FrontView();
    void LeftView();
    void TopView();
    void ResetView();
    void SetView(double* position);
    void SetView(double* position, double* up);
    //物体控制功能
    void DisplayWireframe();
    void DisplaySurface();

private:
    vtkRenderer* GetRenderer();

private:
    vtkGenericOpenGLRenderWindow* window;
    vtkRenderer* cur;
    int nRenderers;
};

