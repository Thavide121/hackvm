#include <fstream>
#include "command_type.h"

#ifndef CODEWRITER
#define CODEWRITER
class CodeWriter {
    private:
        std::ofstream out;
        std::ofstream outDbg;
        std::string fileName;
        int asmLine = 1;
        void emit(const std::string& s);
        void comment(const std::string& s);
        void SubToD();
        void pushDToStack();
        void popStackToD();
    public:
        CodeWriter(const std::string& outFile, const std::string& outDbgFile);

        int getCurrentAsmLine() {return asmLine;}

        void writeDbg(std::string filename, int vmLine, int asmStart, int asmEnd);
        void writeArithmetic(const std::string& command);
        void writePush(const std::string& segment, int index);
        void writePop(const std::string& segment, int index);
        void writeInc(const std::string& segment, int index);
        void writeDec(const std::string& segment, int index);
        void writeLabel(const std::string& symbol);
        void writeGoto(const std::string& symbol);
        void writeIfGoto(const std::string& symbol);
        void writeFunction(const std::string& f, int nVars);
        void writeCall(const std::string& f, int nArgs);
        void writeReturn();
};
#endif