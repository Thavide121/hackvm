#include <fstream>
#include "command_type.h"

#ifndef VMPARSER
#define VMPARSER

class VMParser {
    private:
        std::ifstream code;
        bool _hasMoreCommands = true;
        int _currentLineIndex = 0;
        std::string _currentLine;
    public:
        VMParser(const std::string& file);

        bool hasMoreCommands();
        void advance();
        bool lineEmpty();
        int currentLineIndex();

        VMCommandType commandType();
        std::string keyword();
        std::string arg1();
        int arg2();   // solo per push/pop
};

#endif 