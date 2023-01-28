# CLFDM

## 项目更改记录

#### 2023年1月28日
1. 在Editor文件夹中新增QAnimationPlayer.h和QAnimationPlayer.cpp两个文件，用于多线程
2. 将Animation.h和Animation.cpp两个文件从根目录移动到Editor文件夹中，需要在VS的资源管理器中重新添加这两个文件
3. 在Editor文件夹中新增QGcodePathReader.h和QGcodePathReader.cpp两个文件，用于多线程

## 项目开发记录

#### 2023年1月28日
1. 在Gcode编辑器中新增即时生成路径模型的功能。
2. 更新了Gcode编辑器中的多线程实现方式，从QtConcurrent更改为moveToThread的方式，优点是更方便管理线程。
 