#pragma once
#include "FileReader.h"

class Decoder {
public:
	Decoder();
	Decoder(FileReader* fileReader);
	void CharacterNumber();
	void WordNumber();
	void LineNumber();

private:
	FileReader* fileReader;
	int characterNum;
	int wordNum;
	int lineNum;
};