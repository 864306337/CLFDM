# CLFDM

## 项目开发记录

#### 2023年1月30日
1.Editor文件夹中新增了EditorManager的h和cpp文件
2.Functions文件夹中新增了SliceStrategy文件夹，里面新增了SliceStrategy的h和cpp文件
3.分别将SliceFilter和VariableSliceFilter的h和cpp文件迁移到了Functions/SliceStrategy文件夹中，需要在VS的资源管理器中重新添加这四个文件
4.对软件中Editor编辑器使用简单工厂模式更改。
5.对曲面切片功能中的切片算法选择更改为策略模式管理。



#### 2023年1月28日
1. 在Editor文件夹中新增QAnimationPlayer.h和QAnimationPlayer.cpp两个文件，用于多线程
2. 将Animation.h和Animation.cpp两个文件从根目录移动到Editor文件夹中，需要在VS的资源管理器中重新添加这两个文件
3. 在Editor文件夹中新增QGcodePathReader.h和QGcodePathReader.cpp两个文件，用于多线程。
4. 在Gcode编辑器中新增即时生成路径模型的功能。
5. 更新了Gcode编辑器中的多线程实现方式，从QtConcurrent更改为moveToThread的方式，优点是更方便管理线程。
 