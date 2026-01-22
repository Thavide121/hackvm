#include <unordered_map>
#include <unordered_set>
#include "code_writer.h"
#include "unique_label.h"

CodeWriter::CodeWriter(const std::string& outFile) : out(outFile)  {
    if (!out) {
        throw std::runtime_error("Error opening file"+outFile);
    }

    // write filename
    size_t lastSlash = outFile.find_last_of("/\\");
    std::string name = (lastSlash == std::string::npos) ? outFile : outFile.substr(lastSlash + 1);
    size_t dot = name.find_last_of('.');
    fileName = (dot == std::string::npos) ? name : name.substr(0, dot);

    //inizializza SP
    out << "//initialize stack pointer at index 256\n";
    out << "@256\n";
    out << "D=A\n";
    out << "@SP\n";
    out << "M=D\n";

    writeCall("Sys.init", 0);

    
}


UniqueLabel uniqueLabel;

void CodeWriter::SubToD() {
    out << "@SP\n";
    out << "AM=M-1\n";
    out << "D=M\n";
    out << "A=A-1\n";
    out << "D=M-D\n";
}

void CodeWriter::writeArithmetic(const std::string& command) {
    if(command == "add") {
        out << "\n//add top two elements of stack\n";
        out << "@SP\n";
        out << "AM=M-1\n";
        out << "D=M\n";
        out << "A=A-1\n";
        out << "M=M+D\n";
    } else if(command == "sub") {
        out << "\n//sub top two elements of stack\n";
        out << "@SP\n";
        out << "AM=M-1\n";
        out << "D=M\n";
        out << "A=A-1\n";
        out << "M=M-D\n";
    } else if(command == "neg") {
        out << "\n//negate top element of stack\n";
        out << "@SP\n";
        out << "A=M-1\n";
        out << "M=-M\n";
    } else if(command == "eq") {
        out << "\n//if top1 == top2 push -1, else push 0\n";
        std::string labelNum = uniqueLabel.eq_count();
        SubToD();
        out << "@EQ_TRUE_" << labelNum << "\n";
        out << "D;JEQ\n";

        out << "@SP\n";
        out << "A=M-1\n";
        out << "M=0\n";

        out << "@EQ_END_" << labelNum << "\n";
        out << "0;JMP\n";
        out << "(EQ_TRUE_" << labelNum << ")\n";
        
        out << "@SP\n";
        out << "A=M-1\n";
        out << "M=-1\n";

        out << "(EQ_END_" << labelNum << ")\n";
    } else if(command == "gt") {
        out << "\n//if top1 > top2 push -1, else push 0\n";
        std::string labelNum = uniqueLabel.gt_count();
        SubToD();
        out << "@GT_TRUE_" << labelNum << "\n";
        out << "D;JGT\n";

        out << "@SP\n";
        out << "A=M-1\n";
        out << "M=0\n";

        out << "@GT_END_" << labelNum << "\n";
        out << "0;JMP\n";
        out << "(GT_TRUE_" << labelNum << ")\n";

        out << "@SP\n";
        out << "A=M-1\n";
        out << "M=-1\n";

        out << "(GT_END_" << labelNum << ")\n";
    } else if(command == "lt") {
        out << "\n//if top1 < top2 push -1, else push 0\n";
        std::string labelNum = uniqueLabel.lt_count();
        SubToD();
        out << "@LT_TRUE_" << labelNum << "\n";
        out << "D;JLT\n";

        out << "@SP\n";
        out << "A=M-1\n";
        out << "M=0\n";

        out << "@LT_END_" << labelNum << "\n";
        out << "0;JMP\n";
        out << "(LT_TRUE_" << labelNum << ")\n";

        out << "@SP\n";
        out << "A=M-1\n";
        out << "M=-1\n";
        
        out << "(LT_END_" << labelNum << ")\n";
    } else if(command == "and") {
        out << "\n//bitwise and of top two elements of stack\n";
        out << "@SP\n";
        out << "AM=M-1\n";
        out << "D=M\n";
        out << "A=A-1\n";
        out << "M=M&D\n";
    } else if(command == "or") {
        out << "\n//bitwise or of top two elements of stack\n";
        out << "@SP\n";
        out << "AM=M-1\n";
        out << "D=M\n";
        out << "A=A-1\n";
        out << "M=M|D\n";
    } else if(command == "not") {
        out << "\n//bitwise not of top element of stack\n";
        out << "@SP\n";
        out << "A=M-1\n";
        out << "M=!M\n";
    } else {
        throw std::runtime_error("\""+command+"\" is not a valid arithmetic command");
    }
}



static const std::unordered_map<std::string, std::string> segments = {
    {"local", "LCL"},
    {"argument", "ARG"},
    {"this", "THIS"},
    {"that", "THAT"},
};



void CodeWriter::pushDToStack() {
    out << "@SP\n";
    out << "A=M\n";
    out << "M=D\n";
    out << "@SP\n";
    out << "M=M+1\n";
}

void CodeWriter::writePush(const std::string& segment, int index) {
    out << "\n//push " << segment << " " << std::to_string(index) << "\n";

    if(segment == "constant") {
        bool negate = false;
        if(index < 0) {
            index = -index;
            negate = true;
        }
        out << "@" << index << "\n";
        out << "D=A\n";
        if(negate) {
            out << "D=-D\n";
        }
        pushDToStack();

    } else if(segment == "temp") {
        if(index < 0 || index > 7) {
            throw std::runtime_error("\""+std::to_string(index)+"\" is not a valid temp index");
        }
        out << "@" << 5+index << "\n";
        out << "D=M\n";
        pushDToStack();

    } else if(segment == "pointer") {
        if (index < 0 || index > 1) {
            throw std::runtime_error("\""+std::to_string(index)+"\" is not a valid pointer index");
        }
        out << "@" << 3+index << "\n";
        out << "D=M\n";
        pushDToStack();

    } else if(segment == "static") {
        std::string varName = fileName + "." + std::to_string(index);
        out << "@" << varName << "\n";
        out << "D=M\n";
        pushDToStack();

    } else if(segment == "out") {
        throw std::runtime_error("Cannot push out segment");
    } else if(segment == "keyboard") {
        out << "@KBD\n";
        out << "D=M\n";
        pushDToStack();
    } else {
        auto it = segments.find(segment);
        if(it != segments.end()) {
            out << "@" << it->second << "\n";
            out << "D=M\n";
            out << "@" << index << "\n";
            out << "A=D+A\n";
            out << "D=M\n";
            pushDToStack();

        } else {
            throw std::runtime_error("\""+segment+"\" is not a valid segment");
        }
    }
}



void CodeWriter::popStackToD() {
    out << "@SP\n";
    out << "AM=M-1\n";
    out << "D=M\n";
}

void CodeWriter::writePop(const std::string& segment, int index) {
    out << "\n//pop " << segment << " " << std::to_string(index) << "\n";

    if(segment == "constant") {
        throw std::runtime_error("Cannot pop to constant segment");
    }  else if(segment == "keyboard") {
        throw std::runtime_error("Cannot pop to keyboard segment");
    } else if(segment == "temp") {
        if(index < 0 || index > 7) {
            throw std::runtime_error("\""+std::to_string(index)+"\" is not a valid temp index");
        }
        popStackToD();
        out << "@" << 5+index << "\n";
        out << "M=D\n";

    } else if(segment == "pointer") {
        if (index < 0 || index > 1) {
            throw std::runtime_error("\""+std::to_string(index)+"\" is not a valid pointer index");
        }
        popStackToD();
        out << "@" << 3+index << "\n";
        out << "M=D\n";

    } else if(segment == "static") {
        std::string varName = fileName + "." + std::to_string(index);
        popStackToD();
        out << "@" << varName << "\n";
        out << "M=D\n";

    } else if(segment == "out") {
        popStackToD();
        out << "@STDOUT\n";
        out << "M=D\n";
    } else {
        auto it = segments.find(segment);
        if(it != segments.end()) {
            out << "@" << it->second << "\n";
            out << "D=M\n";
            out << "@" << index << "\n";
            out << "D=D+A\n";
            out << "@R13\n";
            out << "M=D\n";
            popStackToD();
            out << "@R13\n";
            out << "A=M\n";
            out << "M=D\n";

        } else {
            throw std::runtime_error("\""+segment+"\" is not a valid segment");
        }
    }
}


void CodeWriter::writeInc(const std::string& segment, int index) {
    out << "\n//Inc " << segment << " " << std::to_string(index) << "\n";
    if(segment == "constant") {
        std::runtime_error("Cannot inc constant segment");
    } else if(segment == "temp") {
        if(index < 0 || index > 7) {
            throw std::runtime_error("\""+std::to_string(index)+"\" is not a valid temp index");
        }
        out << "@" << 5+index << "\n";
        out << "M=M+1\n";

    } else if(segment == "pointer") {
        if (index < 0 || index > 1) {
            throw std::runtime_error("\""+std::to_string(index)+"\" is not a valid pointer index");
        }
        out << "@" << 3+index << "\n";
        out << "M=M+1\n";

    } else if(segment == "static") {
        std::string varName = fileName + "." + std::to_string(index);
        out << "@" << varName << "\n";
        out << "M=M+1\n";

    } else if(segment == "out") {
        out << "@STDOUT\n";
        out << "M=M+1\n";

    } else if(segment == "keyboard") {
        throw std::runtime_error("Cannot inc keyboard segment");

    } else {
        auto it = segments.find(segment);
        if(it != segments.end()) {
            out << "@" << it->second << "\n";
            out << "D=M\n";
            out << "@" << index << "\n";
            out << "A=D+A\n";
            out << "M=M+1\n";

        } else {
            throw std::runtime_error("\""+segment+"\" is not a valid segment");
        }
    }
}

void CodeWriter::writeDec(const std::string& segment, int index) {
    out << "\n//Dec " << segment << " " << std::to_string(index) << "\n";
        if(segment == "constant") {
        std::runtime_error("Cannot dec constant segment");
    } else if(segment == "temp") {
        if(index < 0 || index > 7) {
            throw std::runtime_error("\""+std::to_string(index)+"\" is not a valid temp index");
        }
        out << "@" << 5+index << "\n";
        out << "M=M-1\n";

    } else if(segment == "pointer") {
        if (index < 0 || index > 1) {
            throw std::runtime_error("\""+std::to_string(index)+"\" is not a valid pointer index");
        }
        out << "@" << 3+index << "\n";
        out << "M=M-1\n";

    } else if(segment == "static") {
        std::string varName = fileName + "." + std::to_string(index);
        out << "@" << varName << "\n";
        out << "M=M-1\n";

    } else if(segment == "out") {
        out << "@STDOUT\n";
        out << "M=M-1\n";

    } else if(segment == "keyboard") {
        throw std::runtime_error("Cannot dec keyboard segment");

    } else {
        auto it = segments.find(segment);
        if(it != segments.end()) {
            out << "@" << it->second << "\n";
            out << "D=M\n";
            out << "@" << index << "\n";
            out << "A=D+A\n";
            out << "M=M-1\n";

        } else {
            throw std::runtime_error("\""+segment+"\" is not a valid segment");
        }
    }
}

static const std::unordered_set<std::string> protectedLabels = {
    "EQ_TRUE_", "EQ_END_", "LT_TRUE_", "LT_END_", "GT_TRUE_", "GT_END_"
};


void CodeWriter::writeLabel(const std::string& symbol) {
    for(const auto& prefix : protectedLabels) {
        if(symbol.find(prefix) == 0) {
            throw std::runtime_error("\""+symbol + "\" is a protected label");
        }
    }

    out << "\n(" << symbol << ")\n";
}

void CodeWriter::writeGoto(const std::string& symbol) {
    out << "\n@" << symbol << "\n";
    out << "0;JMP\n";
}

void CodeWriter::writeIfGoto(const std::string& symbol) {
    out << "\n";
    popStackToD();
    out << "@" << symbol << "\n";
    out << "D;JNE\n";
}

void CodeWriter::writeFunction(const std::string& f, int nVars) {
    if(nVars < 0) {
        throw std::runtime_error("Negative number of vars");
    }

    out << "\n// function " << f << "" << nVars;
    writeLabel(f);

    out << "D=0\n";
    for(int i = 0; i < nVars; i++) {
        pushDToStack();
    }
}

void CodeWriter::writeCall(const std::string& f, int nArgs) {
    if(nArgs < 0) {
        throw std::runtime_error("Negative number of args");
    }

    out << "\n// call function " << f << "" << nArgs << "\n";
    std::string labelNum = uniqueLabel.ret_count();
    out << "@RET_" << labelNum << "\n";
    out << "D=A\n";
    pushDToStack();

    out << "\n// push LCL ARG THIS THAT\n";
    const char* segments[] = {"LCL", "ARG", "THIS", "THAT"};
    for (auto s : segments) {
        out << "@" << s << "\n";
        out << "D=M\n";
        pushDToStack();
    }

    out << "\n// ARG = SP - nArgs - 5\n";
    out << "@SP\n";
    out << "D=M\n";
    out << "@" << (nArgs+5) << "\n";
    out << "D=D-A\n";
    out << "@ARG\n";
    out << "M=D\n";

    out << "\n// LCL = SP\n";
    out << "@SP\n";
    out << "D=M\n";
    out << "@LCL\n";
    out << "M=D\n";
    
    out << "\n// goto function \n";
    out << "@" << f << "\n";
    out << "0;JMP\n";

    out << "\n// return label \n";
    writeLabel("RET_"+labelNum);
}

void CodeWriter::writeReturn() {
    out << "\n// return \n";
    // FRAME (R13) = LCL
    out << "@LCL\n";
    out << "D=M\n";
    out << "@R13\n";
    out << "M=D\n";
    
    // RET (R14) = *(FRAME-5)
    out << "@5\n";
    out << "A=D-A\n";
    out << "D=M\n";
    out << "@R14\n";
    out << "M=D\n";
    
    // *ARG = pop()
    popStackToD();
    out << "@ARG\n";
    out << "A=M\n";
    out << "M=D\n";
    
    // SP = ARG + 1
    out << "@ARG\n";
    out << "D=M+1\n";
    out << "@SP\n";
    out << "M=D\n";

    // restore THAT, THIS, ARG, LCL
    const char* segments[] = {"THAT", "THIS", "ARG", "LCL"};
    for(int i = 0; i < 4; i++) {
        out << "@R13\n";
        out << "D=M\n";
        out << "@" << (i+1) << "\n";
        out << "A=D-A\n";
        out << "D=M\n";
        out << "@" << segments[i] << "\n";
        out << "M=D\n";
    }
    
    out << "@R14\n";
    out << "A=M\n";
    out << "0;JMP\n";
}