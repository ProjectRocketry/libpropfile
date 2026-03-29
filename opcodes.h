#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include <unordered_map>
#include <array>
#include <cstdio>
#include <cstdlib>
#include "prop_hc_interface.h"
enum class OperandType : uint8_t { None, String, Int, Float, Bool, UInt, StringLiteral };
// Helper: strips outer parens so (a, b) becomes a, b inside braces
#define UNPACK(...) __VA_ARGS__

//           name         code   str           optype               aliases     poptypes                          pushtypes
#define OPCODE_LIST(X) \
    X(LoadInt,      0x10, "loadint",     OperandType::Int,    (),       (),                                        (ValueType::Int))    \
    X(LoadString,   0x11, "loadstring",  OperandType::StringLiteral, (),       (),                                        (ValueType::String)) \
    X(LoadFloat,    0x12, "loadfloat",   OperandType::Float,  (),       (),                                        (ValueType::Float))  \
    X(LoadVar,      0x13, "loadvar",     OperandType::String, (),       (),                                        (ValueType::Any))    \
    X(LoadArg,      0x14, "loadarg",     OperandType::UInt,   (),       (),                                        (ValueType::Any))    \
    X(LoadBool,     0x15, "loadbool",    OperandType::Bool,   (),       (),                                        (ValueType::Bool))   \
    X(LoadUInt,     0x16, "loaduint",    OperandType::UInt,   (),       (),                                        (ValueType::UInt))   \
    X(LoadNull,     0x17, "loadnull",    OperandType::None,   (),       (),                                        (ValueType::Null))   \
    X(SaveVar,      0x20, "savevar",     OperandType::String, (),       (ValueType::Any),                          ())                  \
    X(Clone,        0x21, "clone",       OperandType::None,   (),       (ValueType::Any),                          (ValueType::Any, ValueType::Any)) \
    X(Pop,          0x22, "pop",         OperandType::None,   (),       (ValueType::Any),                          ())                  \
    X(Incr,         0x23, "incr",        OperandType::String, ("++"),   (),                                        ())                  \
    X(Decr,         0x24, "decr",        OperandType::String, ("--"),   (),                                        ())                  \
    X(Top,          0x25, "top",         OperandType::UInt,   (),       (),                                        ())                  \
    X(CloneToTop,   0x26, "clonetotop",  OperandType::UInt,   (),       (),                                        ())                  \
    X(JumpLabel,    0x30, "jumplabel",   OperandType::String, (),       (),                                        ())                  \
    X(Jump,         0x31, "jump",        OperandType::String, (),       (),                                        ())                  \
    X(JumpIfTrue,   0x32, "jumpiftrue",  OperandType::String, (),       (ValueType::Bool),                         ())                  \
    X(JumpIfFalse,  0x33, "jumpiffalse", OperandType::String, (),       (ValueType::Bool),                         ())                  \
    X(Call,         0x34, "call",        OperandType::String, (),       (),                                        (ValueType::Null))   \
    X(CallNative,   0x35, "callnative",  OperandType::String, (),       (),                                        (ValueType::Null))   \
    X(Return,       0x36, "return",      OperandType::None,   (),       (ValueType::Any),                          (ValueType::Null))   \
    X(Exit,         0x37, "exit",        OperandType::None,   (),       (ValueType::Int),                          (ValueType::Null))   \
    X(Add,          0x40, "add",         OperandType::None,   ("+"),    (ValueType::Number, ValueType::Number),    (ValueType::Number)) \
    X(Sub,          0x41, "sub",         OperandType::None,   ("-"),    (ValueType::Number, ValueType::Number),    (ValueType::Number)) \
    X(Mult,         0x42, "mult",        OperandType::None,   ("*"),    (ValueType::Number, ValueType::Number),    (ValueType::Number)) \
    X(Div,          0x43, "div",         OperandType::None,   ("/"),    (ValueType::Number, ValueType::Number),    (ValueType::Number)) \
    X(Mod,          0x44, "mod",         OperandType::None,   ("%"),    (ValueType::Number, ValueType::Number),    (ValueType::Number)) \
    X(Eq,           0x60, "eq",          OperandType::None,   ("=="),   (ValueType::Any, ValueType::Any),          (ValueType::Bool))   \
    X(Ne,           0x61, "ne",          OperandType::None,   ("!="),   (ValueType::Any, ValueType::Any),          (ValueType::Bool))   \
    X(Lt,           0x62, "lt",          OperandType::None,   ("<"),    (ValueType::Number, ValueType::Number),    (ValueType::Bool))   \
    X(Le,           0x63, "le",          OperandType::None,   ("<="),   (ValueType::Number, ValueType::Number),    (ValueType::Bool))   \
    X(Gt,           0x64, "gt",          OperandType::None,   (">"),    (ValueType::Number, ValueType::Number),    (ValueType::Bool))   \
    X(Ge,           0x65, "ge",          OperandType::None,   (">="),   (ValueType::Number, ValueType::Number),    (ValueType::Bool))   \
    X(Not,          0x70, "not",         OperandType::None,   ("!"),    (ValueType::Any),                          (ValueType::Bool))    \
    X(And,          0x71, "and",         OperandType::None,   ("&&"),   (ValueType::Bool, ValueType::Bool),        (ValueType::Bool))   \
    X(Or,           0x72, "or",          OperandType::None,   ("||"),   (ValueType::Bool, ValueType::Bool),        (ValueType::Bool))   \
    X(Coerce,       0x80, "coerce",      OperandType::String, ("cast"), (ValueType::Any),                          (ValueType::Any))    \
    X(Typeof,       0x81, "typeof",      OperandType::None,   (),       (ValueType::Any),                          (ValueType::String)) \
    X(IsNull,       0x82, "isnull",      OperandType::None,   (),       (ValueType::Any),                          (ValueType::Bool))

/* Enum */
enum class Opcode : uint8_t {
#define X(name, code, str, optype, aliases, poptypes, pushtype) name = code,
    OPCODE_LIST(X)
#undef X
};

/* OpcodeEntry */
struct OpcodeEntry {
    uint8_t opcode;
    const char* primary;
    std::vector<const char*> aliases;
    OperandType optype;
    std::vector<ValueType> popTypes;
    std::vector<ValueType> pushTypes;
};

/* Opcode table */
static const std::vector<OpcodeEntry> OPCODES = {
#define X(name, code, str, optype, aliases, poptypes, pushtype) \
    {code, str, {UNPACK aliases}, optype, {UNPACK poptypes}, {UNPACK pushtype}},
    OPCODE_LIST(X)
#undef X
};

/* Fast opcode -> operand type lookup O(1) */
namespace detail {
    struct OpcodeMeta {
        std::array<OperandType, 256> operandTypes{};
        OpcodeMeta() {
            operandTypes.fill(OperandType::None);
#define X(name, code, str, optype, aliases, poptypes, pushtype) \
            operandTypes[code] = optype;
            OPCODE_LIST(X)
#undef X
        }
    };
    inline const OpcodeMeta& meta() { static OpcodeMeta d; return d; }
} // namespace detail

inline OperandType operandTypeFor(uint8_t opcode) {
    return detail::meta().operandTypes[opcode];
}

/* Opcode -> OpcodeEntry lookup O(1) */
namespace detail {
    struct OpcodeEntryLookup {
        std::unordered_map<uint8_t, OpcodeEntry> entries;
        OpcodeEntryLookup() {
#define X(name, code, str, optype, aliases, poptypes, pushtype) \
            entries[code] = OpcodeEntry{code, str, {UNPACK aliases}, optype, {UNPACK poptypes}, {UNPACK pushtype}};
            OPCODE_LIST(X)
#undef X
        }
    };
    inline const OpcodeEntryLookup& entryLookup() { static OpcodeEntryLookup d; return d; }
} // namespace detail

inline const OpcodeEntry& opcodeEntryFor(Opcode opcode) {
    return detail::entryLookup().entries.at(static_cast<uint8_t>(opcode));
}

/* Mnemonic -> opcode lookup (compiler only) */
namespace detail {
    struct MnemonicLookup {
        struct Meta { uint8_t opcode; OperandType optype; };
        std::unordered_map<std::string, Meta> table;
        MnemonicLookup() {
#define X(name, code, str, optype, aliases, poptypes, pushtype) \
            table[str] = {code, optype}; \
            for (const char* alias : std::vector<const char*>{UNPACK aliases}) \
                table[alias] = {code, optype};
            OPCODE_LIST(X)
#undef X
        }
    };
    inline const MnemonicLookup& lookup() { static MnemonicLookup d; return d; }
} // namespace detail

inline uint8_t opcodeFor(const std::string& mnemonic) {
    const auto& table = detail::lookup().table;
    auto it = table.find(mnemonic);
    if (it != table.end()) return it->second.opcode;
    std::fprintf(stderr, "Unknown mnemonic: %s\n", mnemonic.c_str());
    std::exit(1);
}