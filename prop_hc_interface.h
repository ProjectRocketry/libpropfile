#pragma once
#include <vector>
#include <optional>
#include <unordered_map>
#include <string>
#include <cstdint>
#include <variant>
#include <unordered_set>
#include <map>
static constexpr uint64_t ENTRY_FUNCTION_ID = 0xFFFFFFFFFFFFFFFFull;
enum class ValueType : uint8_t {
	Null=0x00,
	String=0x01,
	Int=0x02,
	Float=0x03,
	Bool=0x04,
	UInt=0x05,
	Number=0xF6,
	Any=0xF7,
	Entry=0xFF,
};
const std::vector<ValueType> ValueTypesUsedAtRuntime={
	ValueType::String,
	ValueType::Int,
	ValueType::Float,
	ValueType::Bool,
	ValueType::UInt,
	ValueType::Null
};
const std::unordered_map<const ValueType, std::string> ValueTypeAsString={
	{ ValueType::Null, "void" },
	{ ValueType::String, "string"},
	{ ValueType::Int, "int"},
	{ ValueType::Float, "float"},
	{ ValueType::Bool, "bool"},
	{ ValueType::UInt, "uint"},
	{ ValueType::Any,  "any"}
};
struct Value {
	ValueType type;
	std::variant<std::monostate, std::string, int64_t, double, bool, uint64_t> value;
};
struct RawInstruction {
	Value operand;
	uint8_t opcode;
};
struct UnlinkedPropFunction {
	std::string name;
	ValueType returnType; 
	std::vector<ValueType> args;
	std::vector<RawInstruction> code;
};
struct DirectiveStore {
	std::vector<std::string> wantedFiles;
};
struct PropellantObject {
	std::vector<UnlinkedPropFunction> functions;
	DirectiveStore dirs;
};
struct UnlinkedPropellant {
	std::vector<PropellantObject> objects;
};
struct LinkedInstruction {
    uint64_t operand;
    uint32_t extra;
    uint16_t reserved;
    uint8_t  opcode;
    uint8_t  flags;
};
static_assert(sizeof(LinkedInstruction)==16, "sizeof(LinkedInstruction)!=16");
struct LinkedPropFunction {
	ValueType returnType; 
	std::vector<ValueType> args;
	std::vector<LinkedInstruction> code;
};
struct DebugData {
	std::string functionName;
	std::map<uint64_t, std::string> varNames;
	std::map<uint64_t, std::string> labelNames;
	std::map<uint64_t, std::string> callNames;
	std::map<uint64_t, std::string> callNativeNames;
};
struct ABIEntry {
	ValueType returnType;
	std::string name;
	std::vector<ValueType> argTypes;
};
using ABITable = std::vector<ABIEntry>;
struct LinkContext {
	std::map<uint64_t,std::string> stringTable;
	std::unordered_map<std::string,uint64_t> functionIdTable;
	bool entryFuncFound=false;
	ABITable callNativeTable;
	std::map<uint64_t,DebugData> symbols;
};
struct LinkFnContext {
	DebugData debug;
	std::unordered_set<std::string> usedLabels;
	LinkContext& ctx;
};
// struct FSEntryLocation {
// 	uint16_t 
// }
struct EmbeddedFilesystem {
// 	std::map<uint64_t,FSEntryLocation> entries;
};
struct LinkedPropellant {
	std::map<uint64_t,LinkedPropFunction> functions;
	std::map<uint64_t,DebugData> symbols;
	std::map<uint64_t,std::string> stringTable;
	std::optional<EmbeddedFilesystem> fs;
};
struct StrippedPropellant {
	std::map<uint64_t,LinkedPropFunction> functions;
	std::map<uint64_t,std::string> stringTable;
	std::optional<EmbeddedFilesystem> fs;
};