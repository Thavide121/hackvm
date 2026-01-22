
#ifndef VMCOMMANDTYPE
#define VMCOMMANDTYPE

enum class VMCommandType {
    PUSH,
    POP,
    ARITHMETIC,

    INC,
    DEC,

    LABEL,
    GOTO,
    IF_GOTO,

    FUNCTION,
    CALL,
    RETURN,
};

#endif