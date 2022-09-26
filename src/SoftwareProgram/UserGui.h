#pragma once
#include "FileReader.h"
#include "Decoder.h"

class UserGui {
public:
	UserGui();
	UserGui(FileReader* fileReader, Decoder* decoder);
	void DisplayGUI();
	void DisplayResult();
	void DisplayFileContext();
	
private:
	FileReader* fileReader;
	Decoder* decoder;

};