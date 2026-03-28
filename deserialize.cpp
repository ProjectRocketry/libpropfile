#include "prop_hc_interface.h"
#include "opcodes.h"
#include "binrw.h"
#include "flags.h"
#include <format>
#include <iomanip>
//string to uint32_t
constexpr uint32_t operator"" _tag(const char* s, size_t n) {
    static_assert(sizeof(uint32_t) == 4);
    return
        (uint32_t(s[0])      ) |
        (uint32_t(s[1]) <<  8) |
        (uint32_t(s[2]) << 16) |
        (uint32_t(s[3]) << 24);
}
std::array<char,5> tagChars(uint32_t tag){
    return {
        char(tag & 0xFF),
        char((tag >> 8) & 0xFF),
        char((tag >> 16) & 0xFF),
        char((tag >> 24) & 0xFF),
        0
    };
}
const uint64_t supportedVersion=1;
LinkedInstruction handleInstruction(BinaryReader& b){
	LinkedInstruction ret;
	ret.opcode=b.u8();
	ret.flags=b.u8();
	ret.reserved=b.u16();
	ret.extra=b.u32();
	ret.operand=b.u64();
	return ret;
}
std::pair<uint64_t,LinkedPropFunction> handleFunction(BinaryReader& b){
	LinkedPropFunction ret;
	uint64_t id=b.u64();
	ret.returnType=static_cast<ValueType>(b.u8());
	uint8_t argc=b.u8();
	for (uint8_t i=0;i<argc;i++){
		ret.args.push_back(static_cast<ValueType>(b.u8()));
	}
	uint64_t codeSize=b.u64();
	for (uint64_t i2=0;i2<codeSize;i2++){
		ret.code.push_back(handleInstruction(b));
	}
	return {id,ret};
}
std::map<uint64_t,LinkedPropFunction> handleFunctionData(BinaryReader& b){//never EVER call twice inside deserialize
	std::map<uint64_t,LinkedPropFunction> ret;
	uint64_t functionCount=b.u64();
	for (uint64_t i=0;i<functionCount;i++){
		ret.insert(handleFunction(b));
	}
	return ret;
}
std::string readString(BinaryReader& b){
	uint32_t size=b.u32();
	return b.string(size);
}
std::map<uint64_t,std::string> handleStringTable(BinaryReader& b){
	std::map<uint64_t,std::string> ret;
	uint64_t stringCount=b.u64();
	for (uint64_t i=0;i<stringCount;i++){
		uint64_t id=b.u64();
		ret[id]=readString(b);
	}
	return ret;
}
std::map<uint64_t, std::string> read_u64String_Map(BinaryReader& b) {
	std::map<uint64_t, std::string> ret;
    uint64_t size = b.u64();
    for (uint64_t i=0;i<size;i++) {
    	uint64_t key=b.u64();
        ret[key]=readString(b);
    }
    return ret;
}
std::map<uint64_t, DebugData> handleSymbols(BinaryReader& b){
	std::map<uint64_t, DebugData> ret;
	uint64_t size=b.u64();
	for (uint64_t i=0;i<size;i++){
		uint64_t fn_id=b.u64();
		DebugData& d=ret[fn_id];
		d.functionName=readString(b);
		d.varNames=read_u64String_Map(b);
		d.labelNames=read_u64String_Map(b);
		d.callNames=read_u64String_Map(b);
		d.callNativeNames=read_u64String_Map(b);
	}
	return ret;
}
struct SectionHeader {
	uint32_t nameAsNumber;
	uint64_t offset;
	uint64_t size;
};
using SectionList=std::vector<SectionHeader>;
SectionList getSectionList(BinaryReader& b){
	SectionList list;
	uint64_t size=b.u16();
	for (uint64_t i=0;i<size;i++){
		SectionHeader header;
		header.nameAsNumber=b.u32();
		header.offset=b.u64();
		header.size=b.u64();
		list.push_back(header);
	}
	return list;
}
void handleStrippedSection(StrippedPropellant& prop, const SectionHeader& header, BinaryReader b, uint8_t flags){
	switch (header.nameAsNumber){
		case "FUNC"_tag:
			prop.functions=handleFunctionData(b);
			break;
		case "DBUG"_tag:
			return;//ignore debug section
		case "STRN"_tag:
			prop.stringTable=handleStringTable(b);
			break;
		default:
			throw std::runtime_error(std::format("unable to handle section {} (0x{})",tagChars(header.nameAsNumber).data(),header.nameAsNumber));
	}
	if (!b.ended()) throw std::runtime_error(std::format("did not consume all of section {} (0x{})",tagChars(header.nameAsNumber).data(),header.nameAsNumber));
	return;
}
void handleSection(LinkedPropellant& prop, const SectionHeader& header, BinaryReader b, uint8_t flags){
	switch (header.nameAsNumber){
		case "FUNC"_tag:
			prop.functions=handleFunctionData(b);
			break;
		case "DBUG"_tag:
			prop.symbols=handleSymbols(b);
			break;
		case "STRN"_tag:
			prop.stringTable=handleStringTable(b);
			break;
		default:
			throw std::runtime_error(std::format("unable to handle section {} (0x{})",tagChars(header.nameAsNumber).data(),header.nameAsNumber));
	}
	if (!b.ended()) throw std::runtime_error(std::format("did not consume all of section {} (0x{})",tagChars(header.nameAsNumber).data(),header.nameAsNumber));
	return;
}
std::variant<LinkedPropellant, StrippedPropellant> deserialize(std::span<const uint8_t> propbin, bool forceStripped){
	BinaryReader b(propbin);
	if (b.u32()!="PROP"_tag){
		throw std::runtime_error("Magic was not PROP");
	}
	uint64_t propVersion=b.u64();
	if (propVersion!=supportedVersion){
		throw std::runtime_error(std::format("Unsupported version v{}",propVersion));
	}
	FlagStorage flags=b.u8();
	SectionList sList=getSectionList(b);
	if (getFlag<PropFlag::IsStripped>(flags) || forceStripped){
		StrippedPropellant prop;
		for (const SectionHeader& h : sList){
			handleStrippedSection(prop, h, b.of(h.offset,h.size), flags);
		}
		return prop;
	} else {
		LinkedPropellant prop;
		for (const SectionHeader& h : sList){
			handleSection(prop, h, b.of(h.offset,h.size), flags);
		}
		return prop;
	}
}