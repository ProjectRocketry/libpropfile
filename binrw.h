#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include <stdexcept>
#include <cstring>
#include <span>
#include <iostream>
struct SectionData {
    char name[4];
    size_t begin;
};
struct _SectionHeader {
    uint64_t offset;
    uint64_t size;
    char name[4];
};
constexpr size_t sectionSize=sizeof(uint64_t)*2+sizeof(char)*4;
static_assert(sectionSize==20);
struct BinaryWriter {
    std::vector<uint8_t> getData(){
        writeSectionHeaders();
        return std::move(data);
    }
    void write(const void* p, size_t n) {
        size_t old = data.size();
        data.resize(old + n);
        std::memcpy(data.data() + old, p, n);
    }
    template<typename T>
    void write(const T& v) {
        static_assert(std::is_trivially_copyable_v<T>);
        write(&v, sizeof(T));
    }
    const SectionData beginSection(const char (&name)[5]){
        SectionData s;
        s.begin=pos();
        std::memcpy(s.name, name, 4);
        return s;
    }
    void endSection(const SectionData& s){
        _SectionHeader h;
        size_t end=pos();
        h.size=end-s.begin;
        h.offset=s.begin;
        std::memcpy(h.name, s.name, 4);
        headers.push_back(h);
    }
    size_t pos() const {
        return data.size();
    }
    void setSectionTablePos(){
        if (sectionHeaderPos!=0){
            throw std::runtime_error("Tried to change location of section header");
        }
        sectionHeaderPos=pos();
    }
    void logData() {
        std::cout.write(reinterpret_cast<const char*>(data.data()), data.size());
    }
private:
    size_t sectionHeaderPos=0;
    void writeSectionHeaders(){
        size_t headSectionSize=headers.size()*sectionSize+sizeof(uint16_t);
        data.insert(data.begin()+sectionHeaderPos,headSectionSize,0);
        setAt(sectionHeaderPos,static_cast<uint16_t>(headers.size()));
        for (size_t i=0;i<headers.size();i++){
            _SectionHeader& h=headers[i];
            h.offset+=headSectionSize;
            writeSectionHeader(h,i*sectionSize+sectionHeaderPos+sizeof(uint16_t));
        }
        logData();
    }
    void writeSectionHeader(_SectionHeader& h,size_t offset){
        setAt(offset,h.name,4);
        setAt(offset+4,h.offset);
        setAt(offset+12,h.size);
    }
    bool headersWritten=false;
    std::vector<_SectionHeader> headers;
    std::vector<uint8_t> data;
    void setAt(size_t at, const void* p, size_t n){
        std::memcpy(data.data() + at, p, n);
    }
    template<typename T>
    void setAt(size_t at, const T& v) {
        setAt(at, &v, sizeof(T));
    }
    void writeAt(size_t offset, const void* p, size_t n) {
        const uint8_t* bytes = static_cast<const uint8_t*>(p);
        data.insert(data.begin()+offset,bytes,bytes+n);
    }
    template<typename T>
    void writeAt(size_t offset, const T& v) {
        static_assert(std::is_trivially_copyable_v<T>);
        writeAt(offset, &v, sizeof(T));
    }
};
struct BinaryReader {
    BinaryReader(std::span<const uint8_t> buf) : data(buf), pos(0) {}

    std::string string(uint32_t num){
        if (pos + num > data.size()){
            throw std::runtime_error("Not enough data to read");
        }

        std::string s(reinterpret_cast<const char*>(data.data() + pos), num);
        pos += num;
        return s;
    }

    uint8_t u8(){
        if (pos >= data.size()){
            throw std::runtime_error("Not enough data to read");
        }
        return data[pos++];
    }

    uint16_t u16(){
        uint16_t low = u8();
        uint16_t high = uint16_t(u8()) << 8;
        return low | high;
    }

    uint32_t u32(){
        uint32_t low = u16();
        uint32_t high = uint32_t(u16()) << 16;
        return low | high;
    }

    uint64_t u64(){
        uint64_t low = u32();
        uint64_t high = uint64_t(u32()) << 32;
        return low | high;
    }

    void seek(size_t to){
        if (to > data.size()){
            throw std::runtime_error("Seek out of range");
        }
        pos = to;
    }
    BinaryReader of(size_t offset,size_t length) const {
        if (offset + length > data.size()){
            throw std::runtime_error("Subreader out of range");
        }
        return BinaryReader(data.subspan(offset,length));
    }
    bool ended() const {
        return pos==data.size();
    }
    size_t tellpos() const {
        return pos;
    }
    size_t left() const {
        return data.size()-pos;
    }
private:
    std::span<const uint8_t> data;
    size_t pos;
};