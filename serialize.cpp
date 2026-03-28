#include "prop_hc_interface.h"
#include "opcodes.h"
#include "binrw.h"
#include <array>
#include <type_traits>
#include "flags.h"

#include <iostream>
#include <iomanip>

void printBytes(const std::vector<uint8_t>& data) {
    for (uint8_t b : data) {
        std::cout << std::hex << std::setw(2) << std::setfill('0')
                  << static_cast<int>(b) << " ";
    }
    std::cout << std::dec << "\n";
}

const uint64_t outputVersion=1;
void writeString(BinaryWriter& b, std::string str){
    uint32_t len=str.size();
    b.write(len);
    b.write(str.data(),len);
}
void writeInstruction(BinaryWriter& b, const LinkedInstruction& instr){
	b.write(instr.opcode);
	b.write(instr.flags);
	b.write(instr.reserved);
	b.write(instr.extra);
	b.write(instr.operand);
	return;
}
void writeFunction(BinaryWriter& b, uint64_t fn_id , const LinkedPropFunction& fn){
	b.write(fn_id);
	b.write(fn.returnType);
	b.write(static_cast<uint8_t>(fn.args.size()));
	for (const ValueType& v : fn.args){
		b.write(v);
	}
	b.write(static_cast<uint64_t>(fn.code.size()));
	for (const LinkedInstruction& instr : fn.code){
		writeInstruction(b,instr);
	}
	return;
}
template<typename T>
void writeValue(BinaryWriter& b, const T& val) {
    if constexpr (std::is_same_v<T, std::string>) {
        uint32_t len = val.size();
        b.write(len);
        b.write(val.data(), len);
    } else {
        b.write(val);
    }
}
template<typename K, typename V>
void writeMap(BinaryWriter& b, const std::unordered_map<K,V>& map) {
    uint64_t sz = map.size();
    b.write(sz);

    for (const auto& [key, val] : map) {
        writeValue(b, key);
        writeValue(b, val);
    }
}
template<typename K, typename V>
void writeMap(BinaryWriter& b, const std::map<K,V>& map) {
    uint64_t sz = map.size();
    b.write(sz);

    for (const auto& [key, val] : map) {
        writeValue(b, key);
        writeValue(b, val);
    }
}
void writeDebugSection(BinaryWriter& b, const LinkedPropellant& prop){
	auto section=b.beginSection("DBUG");
	b.write((uint64_t)prop.symbols.size());
	for (const auto& [id, sym] : prop.symbols){
		b.write(id);
		writeString(b,sym.functionName);
		writeMap(b,sym.varNames);
		writeMap(b,sym.labelNames);
		writeMap(b,sym.callNames);
		writeMap(b,sym.callNativeNames);
	}
	b.endSection(section);
}
void writeStringTableSection (BinaryWriter& b, const std::map<uint64_t,std::string>& stringTable){
	auto section=b.beginSection("STRN");
	b.write((uint64_t)stringTable.size());
	for (const auto&[id,string] : stringTable){
		b.write(id);
		writeString(b,string);
	}
	b.endSection(section);
}
void writeLinkedFunctionSection(BinaryWriter& b, const LinkedPropellant& prop){
	auto section = b.beginSection("FUNC");
	b.write(static_cast<uint64_t>(prop.functions.size()));
	for (const auto& [id, fn] : prop.functions){
		writeFunction(b,id,fn);
	}
	b.endSection(section);
}
void writeStrippedFunctionSection(BinaryWriter& b, const StrippedPropellant& prop){
	auto section = b.beginSection("FUNC");
	b.write(static_cast<uint64_t>(prop.functions.size()));
	for (const auto& [id, fn] : prop.functions){
		writeFunction(b,id,fn);
	}
	b.endSection(section);
}
void writeBinaryHeader(BinaryWriter& b, size_t prop_fn_size, uint8_t flags){
	b.write("PROP",4);
	b.write(outputVersion);
	b.write(flags);
}
std::vector<uint8_t> serialize(const LinkedPropellant& prop){
	BinaryWriter b;
	FlagStorage flags=0;
	setFlag<PropFlag::IsStripped>(flags,false);
	writeBinaryHeader(b, prop.functions.size(), flags);
	b.setSectionTablePos();
	writeLinkedFunctionSection(b, prop);
	writeStringTableSection(b,prop.stringTable);
	writeDebugSection(b,prop);
	// writeFS(prop,b);
	return b.getData();	
}
std::vector<uint8_t> serializeStripped(const StrippedPropellant& prop){
	BinaryWriter b;
	FlagStorage flags=0;
	setFlag<PropFlag::IsStripped>(flags,true);
	writeBinaryHeader(b, prop.functions.size(), flags);
	b.setSectionTablePos();
	writeStrippedFunctionSection(b, prop);
	writeStringTableSection(b,prop.stringTable);
	// writeFS(prop,b);
	return b.getData();	
}