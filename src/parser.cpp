#include "parser.h"
#include <fstream>
#include <algorithm>
#include <unordered_set>
#include <sstream>

VMParser::VMParser(const std::string& fileName) : code(fileName) {
    if (!code) {
        throw std::runtime_error("Error opening file"+fileName);
    }
};



bool VMParser::hasMoreCommands() {
    return _hasMoreCommands;
}



void VMParser::advance() {
    if (getline(code, _currentLine)) {
        _hasMoreCommands = true;
    } else {
        _hasMoreCommands = false;
    }

    // trim
    size_t start = _currentLine.find_first_not_of(' ');
    size_t end = _currentLine.find_last_not_of(' ');
    _currentLine = (start == std::string::npos) ? "" : _currentLine.substr(start, end - start + 1);
    

    // remove comment if present
    size_t commentIndex = _currentLine.find('/');
    if(commentIndex != std::string::npos &&         // there is comment
        commentIndex != _currentLine.size()-1 &&    // slash is not at end pos
        _currentLine[commentIndex+1] == '/')        // another slash next
    {
        _currentLine = _currentLine.substr(0, commentIndex);
    }

    _currentLineIndex++;
}



int VMParser::currentLineIndex() {
    return _currentLineIndex;
}



bool VMParser::lineEmpty() {
    return _currentLine.empty();
}


static const std::unordered_set<std::string> arithmeticCommands = {
    "add", "sub", "neg", "eq", "gt", "lt", "and", "or", "not",
};

VMCommandType VMParser::commandType() {
    std::string str = keyword();

    if(str == "push") return VMCommandType::PUSH;
    else if(str == "pop") return VMCommandType::POP;
    else if(str == "inc") return VMCommandType::INC;
    else if(str == "dec") return VMCommandType::DEC;
    else if(str == "label") return VMCommandType::LABEL;
    else if(str == "goto") return VMCommandType::GOTO;
    else if(str == "if-goto") return VMCommandType::IF_GOTO;
    else if(str == "function") return VMCommandType::FUNCTION;
    else if(str == "call") return VMCommandType::CALL;
    else if(str == "return") return VMCommandType::RETURN;
    else if(arithmeticCommands.find(str) != arithmeticCommands.end()) return VMCommandType::ARITHMETIC;

    throw std::runtime_error("\""+str+"\" is not a valid command");
}


std::string VMParser::keyword() {
    std::istringstream iss(_currentLine);
    std::string keyword;

    if (iss >> keyword) { 
        return keyword;
    } else {
        throw std::runtime_error("No keyword");
    }
}


std::string VMParser::arg1() {
    std::istringstream iss(_currentLine);
    std::string keyword, argument1;

    if (iss >> keyword >> argument1) { 
        return argument1;
    } else {
        throw std::runtime_error("No arg1");
    }
}


int VMParser::arg2() {
    std::istringstream iss(_currentLine);
    std::string keyword, argument1, argument2;

    if (iss >> keyword >> argument1 >> argument2) {
        bool isNumeric = !argument2.empty() &&
           std::all_of(argument2.begin(), argument2.end(),
               [](unsigned char c) { return std::isdigit(c); });

        if(isNumeric) {
            return std::stoi(argument2);
        } else {
            std::runtime_error(argument2+" is not a valid arg");
        }
    } else {
        throw std::runtime_error("No arg2");
    }
    throw std::runtime_error("Error evaluating arg2");
}