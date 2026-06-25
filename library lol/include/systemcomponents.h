#pragma once
#include "lmlibrarysys.h"

namespace LMSys {
	///
	//** variables and attributes **
	///
	extern int scrWidth;
	extern int scrHeight;
	class Book;
	extern std::vector<Book*> stock;

	///
	//** functions **
	///
	void windowSizeCallback(GLFWwindow* window, int width, int height);
	void mainInterface();
}
