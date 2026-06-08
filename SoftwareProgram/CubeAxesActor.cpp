#include "CubeAxesActor.h"

CubeAxesActor::CubeAxesActor()
{
	this->axes = vtkCubeAxesActor::New();
	//轴的设置
	this->axes->SetBounds(0, 10, 0, 10, 0, 10);
	this->axes->SetXAxisRange(0, 2000);
	this->axes->SetYAxisRange(0, 2000);
	this->axes->SetZAxisRange(0, 2000);
	//设置坐标轴线的宽度
	this->axes->GetXAxesLinesProperty()->SetLineWidth(0.5);
	this->axes->GetYAxesLinesProperty()->SetLineWidth(0.5);
	this->axes->GetZAxesLinesProperty()->SetLineWidth(0.5);
	//设置标题和标签文本的屏幕大小。默认值为10.0。
	this->axes->SetScreenSize(6);
	//指定标签与轴之间的距离。默认值为20.0。
	this->axes->SetLabelOffset(5);
	//显示坐标轴
	this->axes->SetVisibility(true);
	//指定一种模式来控制轴的绘制方式
	this->axes->SetFlyMode(0);
	//网格设置
	//开启x、y、z轴的网格线绘制
	this->axes->DrawXGridlinesOn();
	this->axes->DrawYGridlinesOn();
	this->axes->DrawZGridlinesOn();
	//设置x、y、z轴的内部网格线不绘制
	this->axes->SetDrawXInnerGridlines(false);
	this->axes->SetDrawYInnerGridlines(false);
	this->axes->SetDrawZInnerGridlines(false);
	//设置x、y、z轴网格线的颜色
	this->axes->GetXAxesGridlinesProperty()->SetColor(0.5, 0.5, 0.5);
	this->axes->GetYAxesGridlinesProperty()->SetColor(0.5, 0.5, 0.5);
	this->axes->GetZAxesGridlinesProperty()->SetColor(0.5, 0.5, 0.5);
	//指定网格线呈现的样式
	this->axes->SetGridLineLocation(2);
	//刻度的设置
	//不显示x、y、z轴的次刻度
	this->axes->XAxisMinorTickVisibilityOff();
	this->axes->YAxisMinorTickVisibilityOff();
	this->axes->ZAxisMinorTickVisibilityOff();
	//设置刻度标签的显示方式(参数1为false，刻度标签按0-200000显示；为true时，按0-200显示)
	this->axes->SetLabelScaling(false, 0, 0, 0);
	//设置刻度线显示的位置(内部、外部、两侧)
	this->axes->SetTickLocation(1);

}

void CubeAxesActor::SetCamera(vtkCamera* camera)
{
	this->axes->SetCamera(camera);
}

vtkCubeAxesActor* CubeAxesActor::GetCubeAxes()
{
	return this->axes;
}
