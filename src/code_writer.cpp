#include <unordered_map>
#include <unordered_set>
#include <filesystem>
#include "code_writer.h"
#include "unique_label.h"

CodeWriter::CodeWriter(const std::string& outFile, const std::string& outDbgFile) : out(outFile), outDbg(outDbgFile) {
    if (!out) {
        throw std::runtime_error("Error opening file"+outFile);
    }

    // write filename
    size_t lastSlash = outFile.find_last_of("/\\");
    std::string name = (lastSlash == std::string::npos) ? outFile : outFile.substr(lastSlash + 1);
    size_t dot = name.find_last_of('.');
    fileName = (dot == std::string::npos) ? name : name.substr(0, dot);

    //inizializza SP
    comment("//init SP at 256");
    emit("@256");
    emit("D=A");
    emit("@SP");
    emit("M=D");

    writeCall("Sys.init", 0);

}

UniqueLabel uniqueLabel;

void CodeWriter::writeDbg(std::string fileName, int vmLine, int asmStart, int asmEnd) {
    if(!outDbg) return;
    // asm start == -1 nei label per inserirli nella mappa
    if (asmStart > asmEnd && asmStart != -1) return;
    
    std::filesystem::path p(fileName);
    std::string baseName = p.stem().string();
    outDbg << baseName << " " << vmLine << " " << asmStart << " " << asmEnd << "\n";
}

void CodeWriter::emit(const std::string& s) {
    out << s << "\n";
    asmLine++;
}

void CodeWriter::comment(const std::string& s) {
    out << s << "\n";
}

void CodeWriter::SubToD() {
    emit("@SP");
    emit("AM=M-1");
    emit("D=M");
    emit("A=A-1");
    emit("D=M-D");
}

void CodeWriter::writeArithmetic(const std::string& command) {
    if(command == "add") {
        comment("\n//add top two elements of stack");
        emit("@SP");
        emit("AM=M-1");
        emit("D=M");
        emit("A=A-1");
        emit("M=M+D");
    } else if(command == "sub") {
        comment("\n//sub top two elements of stack");
        emit("@SP");
        emit("AM=M-1");
        emit("D=M");
        emit("A=A-1");
        emit("M=M-D");
    } else if(command == "neg") {
        comment("\n//negate top element of stack");
        emit("@SP");
        emit("A=M-1");
        emit("M=-M");
    } else if(command == "eq") {
        comment("\n//if top1 == top2 push -1, else push 0");
        std::string labelNum = uniqueLabel.eq_count();
        SubToD();
        emit("@EQ_TRUE_" + labelNum + "");
        emit("D;JEQ");

        emit("@SP");
        emit("A=M-1");
        emit("M=0");

        emit("@EQ_END_" + labelNum + "");
        emit("0;JMP");
        emit("(EQ_TRUE_" + labelNum + ")");
        
        emit("@SP");
        emit("A=M-1");
        emit("M=-1");

        emit("(EQ_END_" + labelNum + ")");
    } else if(command == "gt") {
        comment("\n//if top1 > top2 push -1, else push 0");
        std::string labelNum = uniqueLabel.gt_count();
        SubToD();
        emit("@GT_TRUE_" + labelNum + "");
        emit("D;JGT");

        emit("@SP");
        emit("A=M-1");
        emit("M=0");

        emit("@GT_END_" + labelNum + "");
        emit("0;JMP");
        emit("(GT_TRUE_" + labelNum + ")");

        emit("@SP");
        emit("A=M-1");
        emit("M=-1");

        emit("(GT_END_" + labelNum + ")");
    } else if(command == "lt") {
        comment("\n//if top1 < top2 push -1, else push 0");
        std::string labelNum = uniqueLabel.lt_count();
        SubToD();
        emit("@LT_TRUE_" + labelNum + "");
        emit("D;JLT");

        emit("@SP");
        emit("A=M-1");
        emit("M=0");

        emit("@LT_END_" + labelNum + "");
        emit("0;JMP");
        emit("(LT_TRUE_" + labelNum + ")");

        emit("@SP");
        emit("A=M-1");
        emit("M=-1");
        
        emit("(LT_END_" + labelNum + ")");
    } else if(command == "and") {
        comment("\n//bitwise and of top two elements of stack");
        emit("@SP");
        emit("AM=M-1");
        emit("D=M");
        emit("A=A-1");
        emit("M=M&D");
    } else if(command == "or") {
        comment("\n//bitwise or of top two elements of stack");
        emit("@SP");
        emit("AM=M-1");
        emit("D=M");
        emit("A=A-1");
        emit("M=M|D");
    } else if(command == "not") {
        comment("\n//bitwise not of top element of stack");
        emit("@SP");
        emit("A=M-1");
        emit("M=!M");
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
    emit("@SP");
    emit("A=M");
    emit("M=D");
    emit("@SP");
    emit("M=M+1");
}

void CodeWriter::writePush(const std::string& segment, int index) {
    comment("\n//push " + segment + " " + std::to_string(index));

    if(segment == "constant") {
        bool negate = false;
        if(index < 0) {
            index = -index;
            negate = true;
        }
        emit("@" + std::to_string(index));
        emit("D=A");
        if(negate) {
            emit("D=-D");
        }
        pushDToStack();

    } else if(segment == "temp") {
        if(index < 0 || index > 7) {
            throw std::runtime_error("\""+std::to_string(index)+"\" is not a valid temp index");
        }
        emit("@" + std::to_string(5+index));
        emit("D=M");
        pushDToStack();

    } else if(segment == "pointer") {
        if (index < 0 || index > 1) {
            throw std::runtime_error("\""+std::to_string(index)+"\" is not a valid pointer index");
        }
        emit("@" + std::to_string(3+index));
        emit("D=M");
        pushDToStack();

    } else if(segment == "static") {
        std::string varName = fileName + "." + std::to_string(index);
        emit("@" + varName);
        emit("D=M");
        pushDToStack();

    } else if(segment == "out") {
        throw std::runtime_error("Cannot push out segment");
    } else if(segment == "keyboard") {
        emit("@KBD");
        emit("D=M");
        pushDToStack();
    } else {
        auto it = segments.find(segment);
        if(it != segments.end()) {
            emit("@" + it->second);
            emit("D=M");
            emit("@" + std::to_string(index));
            emit("A=D+A");
            emit("D=M");
            pushDToStack();

        } else {
            throw std::runtime_error("\""+segment+"\" is not a valid segment");
        }
    }
}



void CodeWriter::popStackToD() {
    emit("@SP");
    emit("AM=M-1");
    emit("D=M");
}

void CodeWriter::writePop(const std::string& segment, int index) {
    comment("\n//pop " + segment + " " + std::to_string(index));

    if(segment == "constant") {
        throw std::runtime_error("Cannot pop to constant segment");
    }  else if(segment == "keyboard") {
        throw std::runtime_error("Cannot pop to keyboard segment");
    } else if(segment == "temp") {
        if(index < 0 || index > 7) {
            throw std::runtime_error("\""+std::to_string(index)+"\" is not a valid temp index");
        }
        popStackToD();
        emit("@" + std::to_string(5+index));
        emit("M=D");

    } else if(segment == "pointer") {
        if (index < 0 || index > 1) {
            throw std::runtime_error("\""+std::to_string(index)+"\" is not a valid pointer index");
        }
        popStackToD();
        emit("@" + std::to_string(3+index));
        emit("M=D");

    } else if(segment == "static") {
        std::string varName = fileName + "." + std::to_string(index);
        popStackToD();
        emit("@" + varName);
        emit("M=D");

    } else if(segment == "out") {
        popStackToD();
        emit("@STDOUT");
        emit("M=D");
    } else {
        auto it = segments.find(segment);
        if(it != segments.end()) {
            emit("@" + it->second);
            emit("D=M");
            emit("@" + std::to_string(index));
            emit("D=D+A");
            emit("@R13");
            emit("M=D");
            popStackToD();
            emit("@R13");
            emit("A=M");
            emit("M=D");

        } else {
            throw std::runtime_error("\""+segment+"\" is not a valid segment");
        }
    }
}


void CodeWriter::writeInc(const std::string& segment, int index) {
    comment("\n//Inc " + segment + " " + std::to_string(index));
    if(segment == "constant") {
        throw std::runtime_error("Cannot inc constant segment");
    } else if(segment == "temp") {
        if(index < 0 || index > 7) {
            throw std::runtime_error("\""+std::to_string(index)+"\" is not a valid temp index");
        }
        emit("@" + std::to_string(5+index));
        emit("M=M+1");

    } else if(segment == "pointer") {
        if (index < 0 || index > 1) {
            throw std::runtime_error("\""+std::to_string(index)+"\" is not a valid pointer index");
        }
        emit("@" + std::to_string(3+index));
        emit("M=M+1");

    } else if(segment == "static") {
        std::string varName = fileName + "." + std::to_string(index);
        emit("@" + varName);
        emit("M=M+1");

    } else if(segment == "out") {
        emit("@STDOUT");
        emit("M=M+1");

    } else if(segment == "keyboard") {
        throw std::runtime_error("Cannot inc keyboard segment");

    } else {
        auto it = segments.find(segment);
        if(it != segments.end()) {
            emit("@" + it->second);
            emit("D=M");
            emit("@" + std::to_string(index));
            emit("A=D+A");
            emit("M=M+1");

        } else {
            throw std::runtime_error("\""+segment+"\" is not a valid segment");
        }
    }
}

void CodeWriter::writeDec(const std::string& segment, int index) {
    comment("\n//Dec " + segment + " " + std::to_string(index));
        if(segment == "constant") {
        throw std::runtime_error("Cannot dec constant segment");
    } else if(segment == "temp") {
        if(index < 0 || index > 7) {
            throw std::runtime_error("\""+std::to_string(index)+"\" is not a valid temp index");
        }
        emit("@" + std::to_string(5+index));
        emit("M=M-1");

    } else if(segment == "pointer") {
        if (index < 0 || index > 1) {
            throw std::runtime_error("\""+std::to_string(index)+"\" is not a valid pointer index");
        }
        emit("@" + std::to_string(3+index));
        emit("M=M-1");

    } else if(segment == "static") {
        std::string varName = fileName + "." + std::to_string(index);
        emit("@" + varName);
        emit("M=M-1");

    } else if(segment == "out") {
        emit("@STDOUT");
        emit("M=M-1");

    } else if(segment == "keyboard") {
        throw std::runtime_error("Cannot dec keyboard segment");

    } else {
        auto it = segments.find(segment);
        if(it != segments.end()) {
            emit("@" + it->second);
            emit("D=M");
            emit("@" + std::to_string(index));
            emit("A=D+A");
            emit("M=M-1");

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

    comment("(" + symbol + ")");
}

void CodeWriter::writeGoto(const std::string& symbol) {
    emit("@" + symbol);
    emit("0;JMP");
}

void CodeWriter::writeIfGoto(const std::string& symbol) {
    comment("");
    popStackToD();
    emit("@" + symbol);
    emit("D;JNE");
}

void CodeWriter::writeFunction(const std::string& f, int nVars) {
    if(nVars < 0) {
        throw std::runtime_error("Negative number of vars");
    }

    comment("\n// function " + f + "" + std::to_string(nVars));
    writeLabel(f);

    emit("D=0");
    for(int i = 0; i < nVars; i++) {
        pushDToStack();
    }
}

void CodeWriter::writeCall(const std::string& f, int nArgs) {
    if(nArgs < 0) {
        throw std::runtime_error("Negative number of args");
    }

    comment("\n// call function " + f + "" + std::to_string(nArgs));
    std::string labelNum = uniqueLabel.ret_count();
    emit("@RET_" + labelNum);
    emit("D=A");
    pushDToStack();

    comment("\n// push LCL ARG THIS THAT");
    const std::string segments[] = {"LCL", "ARG", "THIS", "THAT"};
    for (auto s : segments) {
        emit("@" + s);
        emit("D=M");
        pushDToStack();
    }

    // ARG = SP - nArgs - 5
    emit("@SP");
    emit("D=M");
    emit("@" + std::to_string(nArgs+5));
    emit("D=D-A");
    emit("@ARG");
    emit("M=D");

    // LCL = SP
    emit("@SP");
    emit("D=M");
    emit("@LCL");
    emit("M=D");
    
    // goto function
    emit("@" + f);
    emit("0;JMP");

    // return label
    writeLabel("RET_"+labelNum);
}

void CodeWriter::writeReturn() {
    comment("\n// return");
    // FRAME (R13) = LCL
    emit("@LCL");
    emit("D=M");
    emit("@R13");
    emit("M=D");
    
    // RET (R14) = *(FRAME-5)
    emit("@5");
    emit("A=D-A");
    emit("D=M");
    emit("@R14");
    emit("M=D");
    
    // *ARG = pop()
    popStackToD();
    emit("@ARG");
    emit("A=M");
    emit("M=D");
    
    // SP = ARG + 1
    emit("@ARG");
    emit("D=M+1");
    emit("@SP");
    emit("M=D");

    // restore THAT, THIS, ARG, LCL
    const std::string segments[] = {"THAT", "THIS", "ARG", "LCL"};
    for(int i = 0; i < 4; i++) {
        emit("@R13");
        emit("D=M");
        emit("@" + std::to_string(i+1));
        emit("A=D-A");
        emit("D=M");
        emit("@" + segments[i]);
        emit("M=D");
    }
    
    emit("@R14");
    emit("A=M");
    emit("0;JMP");
}