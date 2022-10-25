#pragma once
#include <string>

class MainWindow;

extern int progressValue;
extern bool renderUpdate;

void logging_init(MainWindow* mwin);

void LOG(std::string str);

void setProgressBar(int value);

