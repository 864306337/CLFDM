#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_GcodeViewer.h"

#include "Actor.h"
#include "FileReader.h"
#include "Window.h"

namespace Ui {
    class GcodeViewer;
}

class GcodeViewer : public QMainWindow
{
    Q_OBJECT

public:
    GcodeViewer(QWidget *parent = Q_NULLPTR);
    ~GcodeViewer();



private:
    Ui:: ui;
};
