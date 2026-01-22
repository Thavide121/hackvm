#include <iostream>

#ifndef LOG
#define LOG

void error(const std::string& msg, int index);
void warning(const std::string& msg, int index);
void success(const std::string& msg);

#endif