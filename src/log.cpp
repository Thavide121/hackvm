#include <iostream>
#include "log.h"

#define RESET   "\033[0m"
#define RED     "\033[31m"
#define YELLOW  "\033[33m"
#define GREEN   "\033[32m"
#define BLUE    "\033[34m"

void error(const std::string& msg, int index) {
    std::cerr << RED << "Error (line " << index << "): " << msg << RESET << std::endl;
}

void warning(const std::string& msg, int index) {
    std::cerr << YELLOW << "Warning (line " << index << "): " << msg << RESET << std::endl;
}

void success(const std::string& msg) {
    std::cerr << GREEN << msg << RESET << std::endl;
}