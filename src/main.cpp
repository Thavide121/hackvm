
#include<iostream>
#include "command_type.h"
#include "parser.h"
#include "code_writer.h"
#include "log.h"
using namespace std;

// TODO controlla vmdbg, devi togliere gli spazi dall asm credo
// TODO vmdbg è di uno indietro nel count dell'asm
// TODO cosa fare con le prime 52 righe di bootstrap

int main(int argc, char* argv[]) {
    // controllo parametri
    if(argc < 2) {
        cerr << "Uso: hackvm <input> [other_inputs] [-o output] [-dbg] \n";
        return 1;
    }

    string outputFile = "output";
    bool debug = false;

    // cerca -o tra gli argomenti
    int outArgIndex = argc;
    for(int i = 2; i < argc; ++i) {
        string arg = argv[i];
        if(arg == "-o" && i+1 < argc) {
            outArgIndex = i;
            outputFile = argv[i+1];
            i++;
        }
        if(arg == "-dbg") {
            debug = true;
        }
    }

    CodeWriter codeWriter(outputFile+".asm", !debug ? "" : outputFile+".vmdbg");
    
    for(int i = 1; i < outArgIndex; i++) {
        string inputFile = argv[i];
        VMParser vmParser(inputFile+".vm");

        try {
            vmParser.advance();
            if(!vmParser.hasMoreCommands()) {
                cout << "Input file empty";
                continue;
            }

            do {
                if(vmParser.lineEmpty()) {
                    vmParser.advance();
                    continue;
                }

                int vmLine = vmParser.currentLineIndex();
                int beginLineAsm = codeWriter.getCurrentAsmLine();

                VMCommandType commandType = vmParser.commandType();
                switch (commandType)
                {
                    case VMCommandType::ARITHMETIC:
                        codeWriter.writeArithmetic(vmParser.keyword());
                        break;
                    case VMCommandType::PUSH:
                        codeWriter.writePush(vmParser.arg1(), vmParser.arg2());
                        break;
                    case VMCommandType::POP:
                        codeWriter.writePop(vmParser.arg1(), vmParser.arg2());
                        break;
                    case VMCommandType::INC:
                        codeWriter.writeInc(vmParser.arg1(), vmParser.arg2());
                        break;
                    case VMCommandType::DEC:
                        codeWriter.writeDec(vmParser.arg1(), vmParser.arg2());
                        break;
                    case VMCommandType::LABEL:
                        codeWriter.writeLabel(vmParser.arg1());
                        codeWriter.writeDbg(inputFile, vmLine, -1, -1);
                        break;
                    case VMCommandType::GOTO:
                        codeWriter.writeGoto(vmParser.arg1());
                        break;
                    case VMCommandType::IF_GOTO:
                        codeWriter.writeIfGoto(vmParser.arg1());
                        break;
                    case VMCommandType::FUNCTION:
                        codeWriter.writeFunction(vmParser.arg1(), vmParser.arg2());
                        break;
                    case VMCommandType::CALL:
                        codeWriter.writeCall(vmParser.arg1(), vmParser.arg2());
                        break;
                    case VMCommandType::RETURN:
                        codeWriter.writeReturn();
                        break;
                }
                
                int endAsmLine = codeWriter.getCurrentAsmLine() - 1;
                codeWriter.writeDbg(inputFile, vmLine, beginLineAsm, endAsmLine);

                vmParser.advance();
            } while(vmParser.hasMoreCommands());

        } catch(const std::exception& e) {
            error(e.what(), vmParser.currentLineIndex());
            return 1;
        }
    }
    
    success("Program compiled successfully into "+outputFile+".asm");

    return 0;
}