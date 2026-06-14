#include "metadata.hpp"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <cstring>
#include <ctime>
#include <sys/stat.h>
#include <map>


namespace fs = std::filesystem;

//Helper funcs

static std::string humanSize(uint64_t b) {
    if (b < 1024)              return std::to_string(b) + " B";
    if (b < 1024*1024)         return std::to_string(b/1024) + " KB";
    if (b < 1024ULL*1024*1024) return std::to_string(b/(1024*1024)) + " MB";
    return std::to_string(b/(1024ULL*1024*1024)) + " GB";
}

static std::string fmtTime(time_t t) {
    char buf[32];
    struct tm* tm = localtime(&t);
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", tm);
    return buf;
}

static void addStat(Metadata& m, const std::string& path) {
    struct stat st{};
    if (::stat(path.c_str(), &st) != 0) return;
    m.fields.push_back({ "Modified", fmtTime(st.st_mtime) });
    m.fields.push_back({ "Created",  fmtTime(st.st_ctime) });
    #ifndef _WIN32
    m.fields.push_back({ "Mode", [&]{
        std::string s;
        const char* rwx = "rwxrwxrwx";
        for (int i = 8; i >= 0; i--)
            s += (st.st_mode & (1<<i)) ? rwx[8-i] : '-';
        return s;
    }() });
    m.fields.push_back({ "Owner UID", std::to_string(st.st_uid) });
    #endif
}

static std::string ext(const std::string& path) {
    auto p = fs::path(path);
    std::string e = p.extension().string();
    if (!e.empty() && e[0] == '.') e = e.substr(1);
    for (auto& c : e) c = (char)tolower((unsigned char)c);
    return e;
}

static std::vector<uint8_t> readBytes(const std::string& path, size_t n) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return {};
    std::vector<uint8_t> buf(n);
    f.read((char*)buf.data(), (std::streamsize)n);
    buf.resize((size_t)f.gcount());
    return buf;
}

static bool startsWith(const std::vector<uint8_t>& b, std::initializer_list<uint8_t> magic) {
    if (b.size() < magic.size()) return false;
    size_t i = 0;
    for (uint8_t m : magic) if (b[i++] != m) return false;
    return true;
}

//you can't understand this code, can you?

static void parsePng(Metadata& m, const std::string& path) {
    auto b = readBytes(path, 24);
    if (b.size() < 24) return;
    if (!startsWith(b, {0x89,'P','N','G','\r','\n',0x1a,'\n'})) return;
    uint32_t w = (b[16]<<24)|(b[17]<<16)|(b[18]<<8)|b[19];
    uint32_t h = (b[20]<<24)|(b[21]<<16)|(b[22]<<8)|b[23];
    m.fields.push_back({ "Dimensions", std::to_string(w) + "×" + std::to_string(h) });
    uint8_t depth = b[24 < b.size() ? 24 : 0];
    (void)depth;
    m.fields.push_back({ "Format", "PNG" });
}

static void parseJpeg(Metadata& m, const std::string& path) {
    // Scan for SOF0/SOF2 marker that contains dimensions
    std::ifstream f(path, std::ios::binary);
    if (!f) return;
    std::vector<uint8_t> buf(65536);
    f.read((char*)buf.data(), (std::streamsize)buf.size());
    size_t n = (size_t)f.gcount();
    m.fields.push_back({ "Format", "JPEG" });
    for (size_t i = 0; i + 8 < n; i++) {
        if (buf[i] == 0xFF && (buf[i+1] == 0xC0 || buf[i+1] == 0xC2)) {
            uint32_t h = (buf[i+5]<<8)|buf[i+6];
            uint32_t w = (buf[i+7]<<8)|buf[i+8];
            m.fields.push_back({ "Dimensions", std::to_string(w) + "×" + std::to_string(h) });
        break;
        }
    }
}

static void parseGif(Metadata& m, const std::string& path) {
    auto b = readBytes(path, 10);
    if (b.size() < 10) return;
    if (b[0]!='G'||b[1]!='I'||b[2]!='F') return;
    uint16_t w = b[6]|(b[7]<<8);
    uint16_t h = b[8]|(b[9]<<8);
    m.fields.push_back({ "Format", "GIF" });
    m.fields.push_back({ "Dimensions", std::to_string(w) + "×" + std::to_string(h) });
}

static void parseBmp(Metadata& m, const std::string& path) {
    auto b = readBytes(path, 26);
    if (b.size() < 26 || b[0]!='B' || b[1]!='M') return;
    int32_t w, h;
    memcpy(&w, b.data()+18, 4);
    memcpy(&h, b.data()+22, 4);
    if (h < 0) h = -h;
    m.fields.push_back({ "Format", "BMP" });
    m.fields.push_back({ "Dimensions", std::to_string(w) + "×" + std::to_string(h) });
}

//webp- EUGH
static void parseWebp(Metadata& m, const std::string& path) {
    auto b = readBytes(path, 30);
    if (b.size() < 12) return;
    if (b[0]!='R'||b[1]!='I'||b[2]!='F'||b[3]!='F') return;
    if (b[8]!='W'||b[9]!='E'||b[10]!='B'||b[11]!='P') return;
    m.fields.push_back({ "Format", "WebP" });
    // VP8 lossy: bytes 20-23 contain width/height
    if (b.size() >= 30 && b[12]=='V'&&b[13]=='P'&&b[14]=='8'&&b[15]==' ') {
    // 14-bit width/height in VP8 bitstream
    if (b[20]==0x9d&&b[21]==0x01&&b[22]==0x2a) {
    uint16_t w = (b[23]|(b[24]<<8)) & 0x3FFF;
    uint16_t h = (b[25]|(b[26]<<8)) & 0x3FFF;
    m.fields.push_back({ "Dimensions", std::to_string(w) + "×" + std::to_string(h) });
        }
    }
}

//ID3v2

static std::string readId3String(const std::vector<uint8_t>& buf, size_t off, size_t len) {
    if (off + len > buf.size() || len == 0) return "";
    // Skip encoding byte
    size_t start = off + 1;
    size_t end   = off + len;
    // Strip null terminators
    while (end > start && buf[end-1] == 0) end--;
    return std::string(buf.begin() + (std::ptrdiff_t)start,
    buf.begin() + (std::ptrdiff_t)end);
}

static void parseId3(Metadata& m, const std::string& path) {
    std::vector<uint8_t> buf(10240);
    std::ifstream f(path, std::ios::binary);
    if (!f) return;
    f.read((char*)buf.data(), (std::streamsize)buf.size());
    size_t n = (size_t)f.gcount();
    if (n < 10 || buf[0]!='I'||buf[1]!='D'||buf[2]!='3') return;

    // ID3v2 header: bytes 6-9 are syncsafe size
    uint32_t tagSize = ((buf[6]&0x7f)<<21)|((buf[7]&0x7f)<<14)|
    ((buf[8]&0x7f)<<7)|(buf[9]&0x7f);
    size_t pos = 10;
    bool hasUnsync = (buf[5] & 0x80) != 0;
    (void)hasUnsync;

    std::map<std::string,std::string>* dummy = nullptr; (void)dummy;

    int framesParsed = 0;
    while (pos + 10 < n && pos < (size_t)tagSize + 10 && framesParsed < 20) {
        std::string id(buf.begin()+(std::ptrdiff_t)pos, buf.begin()+(std::ptrdiff_t)pos+4);
        if (id[0] == 0) break;
        uint32_t sz = ((uint32_t)buf[pos+4]<<24)|((uint32_t)buf[pos+5]<<16)|
        ((uint32_t)buf[pos+6]<<8)|(uint32_t)buf[pos+7];
        size_t dataOff = pos + 10;
        if (sz == 0 || dataOff + sz > n) { pos++; continue; }

        if      (id=="TIT2") m.fields.push_back({"Title",  readId3String(buf,dataOff,sz)});
        else if (id=="TPE1") m.fields.push_back({"Artist", readId3String(buf,dataOff,sz)});
        else if (id=="TALB") m.fields.push_back({"Album",  readId3String(buf,dataOff,sz)});
        else if (id=="TDRC"||id=="TYER") m.fields.push_back({"Year", readId3String(buf,dataOff,sz)});
        else if (id=="TRCK") m.fields.push_back({"Track",  readId3String(buf,dataOff,sz)});
        else if (id=="TCON") m.fields.push_back({"Genre",  readId3String(buf,dataOff,sz)});
        else if (id=="TLEN") {
            std::string ms = readId3String(buf,dataOff,sz);
            try {
                long millis = std::stol(ms);
                long secs = millis/1000;
                m.fields.push_back({"Duration",
                    std::to_string(secs/60)+":"+
                    (secs%60<10?"0":"")+std::to_string(secs%60)});
            } catch(...) {}
        }

        pos = dataOff + sz;
        framesParsed++;
    }
}

static void parseOgg(Metadata& m, const std::string& path) {
    std::vector<uint8_t> buf(8192);
    std::ifstream f(path, std::ios::binary);
    if (!f) return;
    f.read((char*)buf.data(), (std::streamsize)buf.size());
    size_t n = (size_t)f.gcount();
    if (n < 4 || buf[0]!='O'||buf[1]!='g'||buf[2]!='g'||buf[3]!='S') return;
    m.fields.push_back({"Format","OGG"});
    // Search for vorbis comment header (0x03 + "vorbis")
    for (size_t i = 0; i+6 < n; i++) {
        if (buf[i]==0x03 && buf[i+1]=='v' && buf[i+2]=='o' &&
            buf[i+3]=='r' && buf[i+4]=='b' && buf[i+5]=='i' && buf[i+6]=='s') {
            // Vendor string length
            size_t p = i + 7;
        if (p+4 > n) break;
        uint32_t vlen; memcpy(&vlen, buf.data()+p, 4); p+=4;
            p += vlen;
            if (p+4 > n) break;
            uint32_t ncomments; memcpy(&ncomments, buf.data()+p, 4); p+=4;
            for (uint32_t c = 0; c < ncomments && c < 10 && p+4 <= n; c++) {
                uint32_t clen; memcpy(&clen, buf.data()+p, 4); p+=4;
                if (p+clen > n) break;
                std::string comment(buf.begin()+(std::ptrdiff_t)p,
                                    buf.begin()+(std::ptrdiff_t)(p+clen));
                p += clen;
                auto eq = comment.find('=');
                if (eq != std::string::npos) {
                    std::string k = comment.substr(0, eq);
                    std::string v = comment.substr(eq+1);
                    for (auto& ch : k) ch = (char)toupper((unsigned char)ch);
                    if (k=="TITLE"||k=="ARTIST"||k=="ALBUM"||k=="DATE"||k=="TRACKNUMBER")
                        m.fields.push_back({k[0]+std::string(k.begin()+1,k.end()).substr(0,
                            k.size()-1).append(""), v});
                        // Capitalise first letter only
                        if (!m.fields.empty()) {
                            auto& last = m.fields.back().key;
                            if (!last.empty()) {
                                last[0] = (char)toupper((unsigned char)last[0]);
                                for (size_t j=1;j<last.size();j++)
                                    last[j]=(char)tolower((unsigned char)last[j]);
                            }
                        }
                }
            }
            break;
            }
    }
}

static void parseFlac(Metadata& m, const std::string& path) {
    std::vector<uint8_t> buf(16384);
    std::ifstream f(path, std::ios::binary);
    if (!f) return;
    f.read((char*)buf.data(), (std::streamsize)buf.size());
    size_t n = (size_t)f.gcount();
    if (n < 4 || memcmp(buf.data(),"fLaC",4)!=0) return;
    m.fields.push_back({"Format","FLAC"});
    // STREAMINFO block: byte 4 is block type (0 = STREAMINFO)
    if (n >= 22 && (buf[4]&0x7f) == 0) {
        // Sample rate: 20 bits starting at bit 80 (byte 14 + bits)
        uint32_t sampleRate = ((uint32_t)buf[14]<<12)|((uint32_t)buf[15]<<4)|((buf[16]>>4)&0xF);
        // bits per sample: 5 bits
        uint8_t bps = (((buf[16]&0x1)<<4)|((buf[17]>>4)&0xF)) + 1;
        m.fields.push_back({"Sample rate", std::to_string(sampleRate)+" Hz"});
        m.fields.push_back({"Bit depth",   std::to_string(bps)});
    }
}

static void parseElf(Metadata& m, const std::string& path) {
    auto b = readBytes(path, 64);
    if (b.size() < 16) return;
    if (b[0]!=0x7f||b[1]!='E'||b[2]!='L'||b[3]!='F') return;

    const char* cls   = b[4]==1?"32-bit":"64-bit";
    const char* endian= b[5]==1?"Little-endian":"Big-endian";

    uint16_t etype; memcpy(&etype, b.data()+16, 2);
    uint16_t emach; memcpy(&emach, b.data()+18, 2);

    const char* type = "Unknown";
    switch(etype) {
        case 1: type="Relocatable"; break;
        case 2: type="Executable";  break;
        case 3: type="Shared lib";  break;
        case 4: type="Core dump";   break;
    }
    const char* arch = "Unknown";
    switch(emach) {
        case 0x03: arch="x86";      break;
        case 0x3e: arch="x86-64";   break;
        case 0x28: arch="ARM";      break;
        case 0xb7: arch="AArch64";  break;
        case 0xf3: arch="RISC-V";   break;
        case 0x08: arch="MIPS";     break;
        case 0x15: arch="PowerPC";  break;
        case 0x16: arch="PPC64";    break;
    }

    m.fields.push_back({"Format",  std::string("ELF ") + cls});
    m.fields.push_back({"Type",    type});
    m.fields.push_back({"Arch",    arch});
    m.fields.push_back({"Endian",  endian});
}

static void parsePdf(Metadata& m, const std::string& path) {
    auto b = readBytes(path, 8);
    if (b.size() < 5 || b[0]!='%'||b[1]!='P'||b[2]!='D'||b[3]!='F'||b[4]!='-') return;

    std::string ver(b.begin()+5, b.end());
    m.fields.push_back({"Format", "PDF"});
    m.fields.push_back({"Version", ver});

    // Scan first 64KB for /Title and /Author in document info dictionary
    std::vector<uint8_t> head = readBytes(path, 65536);
    std::string text(head.begin(), head.end());

    auto extract = [&](const std::string& key) -> std::string {
        // Look for /Key (value) or /Key <hex>
        size_t p = text.find("/" + key);
        if (p == std::string::npos) return "";
        p += key.size() + 1;
        while (p < text.size() && (text[p]==' '||text[p]=='\n'||text[p]=='\r')) p++;
        if (p >= text.size()) return "";
        if (text[p] == '(') {
            size_t end = text.find(')', p+1);
            if (end == std::string::npos) return "";
            return text.substr(p+1, end-p-1);
        }
        return "";
    };

    std::string title  = extract("Title");
    std::string author = extract("Author");
    std::string creat  = extract("Creator");
    if (!title.empty())  m.fields.push_back({"Title",   title});
    if (!author.empty()) m.fields.push_back({"Author",  author});
    if (!creat.empty())  m.fields.push_back({"Creator", creat});
}

static void parseText(Metadata& m, const std::string& path) {
    std::ifstream f(path);
    if (!f) return;
    size_t lines = 0, words = 0, bytes = 0;
    std::string line;
    while (std::getline(f, line)) {
        lines++;
        bytes += line.size() + 1;
        std::istringstream iss(line);
        std::string w;
        while (iss >> w) words++;
        if (bytes > 1024*1024) { m.fields.push_back({"Lines","1M+ (truncated)"}); return; }
    }
    m.fields.push_back({"Lines", std::to_string(lines)});
    m.fields.push_back({"Words", std::to_string(words)});
}

static void parseZip(Metadata& m, const std::string& path) {
    auto b = readBytes(path, 4);
    if (b.size() < 4) return;
    if (b[0]==0x50&&b[1]==0x4b&&b[2]==0x03&&b[3]==0x04)
        m.fields.push_back({"Format","ZIP archive"});
    else if (b[0]==0x50&&b[1]==0x4b&&b[2]==0x05&&b[3]==0x06)
        m.fields.push_back({"Format","ZIP (empty)"});
}

static void parseGz(Metadata& m, const std::string& path) {
    auto b = readBytes(path, 10);
    if (b.size()<3||b[0]!=0x1f||b[1]!=0x8b) return;
    m.fields.push_back({"Format","gzip"});
    const char* os = "Unknown";
    if (b.size()>=10) switch(b[9]) {
        case 0:  os="FAT"; break;  case 3: os="Unix"; break;
        case 7:  os="Mac"; break;  case 11: os="NTFS"; break;
    }
    m.fields.push_back({"OS",os});
}

static void parseDir(Metadata& m, const std::string& path) {
    size_t files = 0, dirs = 0;
    try {
        for (const auto& e : fs::directory_iterator(path,
            fs::directory_options::skip_permission_denied)) {
            if (e.is_directory()) dirs++;
            else                  files++;
            }
    } catch (...) {}
    m.fields.push_back({"Files",       std::to_string(files)});
    m.fields.push_back({"Subdirs",     std::to_string(dirs)});
}

Metadata loadMetadata(const std::string& path, bool isDir, uint64_t size) {
    Metadata m;
    m.fields.push_back({"Size", humanSize(size)});

    addStat(m, path);

    if (isDir) {
        parseDir(m, path);
        m.loaded = true;
        return m;
    }

    std::string e = ext(path);

    if (e=="png")                        parsePng(m, path);
    else if (e=="jpg"||e=="jpeg")        parseJpeg(m, path);
    else if (e=="gif")                   parseGif(m, path);
    else if (e=="bmp")                   parseBmp(m, path);
    else if (e=="webp")                  parseWebp(m, path);
    else if (e=="mp3")                   parseId3(m, path);
    else if (e=="ogg")                   parseOgg(m, path);
    else if (e=="flac")                  parseFlac(m, path);
    else if (e=="pdf")                   parsePdf(m, path);
    else if (e=="elf"||e=="so"||e=="o"||e=="out") parseElf(m, path);
    else if (e=="zip"||e=="apk"||e=="jar") parseZip(m, path);
    else if (e=="gz"||e=="tgz")          parseGz(m, path);
    else if (e=="txt"||e=="md"||e=="rst"||e=="log"||
        e=="c"||e=="cpp"||e=="h"||e=="hpp"||
        e=="py"||e=="js"||e=="ts"||e=="rs"||e=="go"||
        e=="sh"||e=="lua"||e=="rb"||e=="java"||
        e=="cs"||e=="kt"||e=="swift"||e=="zig")
        parseText(m, path);

    if (m.fields.size() <= 3) {
        auto b = readBytes(path, 4);
        if (b.size()==4 && b[0]==0x7f&&b[1]=='E'&&b[2]=='L'&&b[3]=='F')
            parseElf(m, path);
    }

    m.loaded = true;
    return m;
}
