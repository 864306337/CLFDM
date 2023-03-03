# CLFDM

## 项目开发记录

#### 2023年3月3日
1.完成了Gcode编辑器生成模型功能Debug和优化。

#### 2023年2月9日
1. 完成了保存和读取参数文件功能。
2. 完成了打印参数设置的UI设计和功能实现
3.  “增加了QPrinterSettings的ui文件，和对应的h和cpp文件"


#### 2023年2月3日
1. 完成了保存和另存为功能。
2. 完成了执行日志窗口功能。
3. 完成了关于本软件窗口功能。


#### 2023年2月2日
1. 完成了打开子窗口后禁用主窗口的功能。
2. 整理了按钮与功能页之间的激活逻辑，完成了逻辑实现。
3. 完成了新建项目功能。
4. 完成了打开最近文件功能。


#### 2023年1月31日
1. 完成了对信息栏输出和进度条的改造，改用信号与槽的方式通知MainWindow更新，解决了之前信息栏中的显示问题。
2. 完善了算法四个主要流程中的信息栏和进度条的输出内容。
3. 出现BUG：信息栏输出中文会乱码，通过信号与槽传递的QString内容，输出时更改编码后还是乱码，还需要解决。 


#### 2023年1月30日
1. Editor文件夹中新增了EditorManager的h和cpp文件。
2. Functions文件夹中新增了SliceStrategy文件夹，里面新增了SliceStrategy的h和cpp文件。
3. 分别将SliceFilter和VariableSliceFilter的h和cpp文件迁移到了Functions/SliceStrategy文件夹中，需要在VS的资源管理器中重新添加这四个文件。
4. 对软件中Editor编辑器使用简单工厂模式更改。
5. 对曲面切片功能中的切片算法选择更改为策略模式管理。


#### 2023年1月28日
1. 在Editor文件夹中新增QAnimationPlayer.h和QAnimationPlayer.cpp两个文件，用于多线程。
2. 将Animation.h和Animation.cpp两个文件从根目录移动到Editor文件夹中，需要在VS的资源管理器中重新添加这两个文件。
3. 在Editor文件夹中新增QGcodePathReader.h和QGcodePathReader.cpp两个文件，用于多线程。
4. 在Gcode编辑器中新增即时生成路径模型的功能。
5. 更新了Gcode编辑器中的多线程实现方式，从QtConcurrent更改为moveToThread的方式，优点是更方便管理线程。
 