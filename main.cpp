#include "raylib.h"
#include "raymath.h"
#include "filesystem.hpp"
#include "metadata.hpp"
#include "fileops.hpp"
#include "editmode.hpp"
#include <filesystem>
#include <vector>
#include <string>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <cctype>
#include <map>
#include <cstdio>

namespace fs = std::filesystem;

// Le catergories

enum FileCategory {
    CAT_DIR, CAT_BINARY, CAT_DOCUMENT, CAT_IMAGE, CAT_AUDIO,
    CAT_VIDEO, CAT_ARCHIVE, CAT_CONFIG, CAT_CODE, CAT_UNKNOWN
};

static std::string toLower(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

static FileCategory classify(const std::string& name, bool isDir) {
    if (isDir) return CAT_DIR;
    auto dot = name.rfind('.');
    if (dot == std::string::npos) return CAT_BINARY;
    std::string e = toLower(name.substr(dot + 1));

    // Will need to extend this later, possibly also make it better...
    // I   n e e d   m o r e

    if (e=="out"||e=="elf"||e=="so"||e=="dll"||e=="exe"||
        e=="bin"||e=="o"||e=="a") return CAT_BINARY;

    if (e=="txt"||e=="md"||e=="pdf"||e=="doc"||e=="docx"||
        e=="odt"||e=="rtf"||e=="rst"||e=="org"||e=="tex"||
        e=="man"||e=="0"||e=="1st"||e=="600"||e=="602"||e=="abw"||
        e=="acl"||e=="afp"||e=="ami"||e=="ans"||e=="asc"||e=="aww"||
        e=="bbeb"||e=="ccf"||e=="csv"||e=="cwk"||e=="dbk"||e=="dita"||
        e=="dot"||e=="dotx"||e=="dwd"||e=="egt"||e=="epub"||e=="evtx"||
        e=="ezw"||e=="fdx"||e=="ftm"||e=="ftx"||e=="gdoc"||e=="guide"||
        e=="html"||e=="htm"||e=="hwp"||e=="hwpml"||e=="kpub"||e=="log"||
        e=="lwp"||e=="mbp"||e=="me"||e=="mcw"||e=="mobi"||e=="nb"||
        e=="nbp"||e=="neis"||e=="nt"||e=="nq"||e=="odm"||e=="odoc"||
        e=="osheet"||e=="ott"||e=="omm"||e=="pages"||e=="pap"||
        e=="per"||e=="pdr"||e=="pdax"||e=="protondoc"||e=="quox"||e=="rtp"||
        e=="sdw"||e=="se"||e=="stw"||e=="sxw"||e=="tmdx"||
        e=="info"||e=="troff"||e=="uof"||e=="uoml"||e=="via"||e=="wpd"||
        e=="wps"||e=="wrd"||e=="wri"||e=="wrix"||e=="xhtml"||e=="xml"||
        e=="xps") return CAT_DOCUMENT;

        if (e=="png"||e=="jpg"||e=="jpeg"||e=="gif"||e=="bmp"||
            e=="svg"||e=="tga"||e=="tiff"||e=="webp"||
            e=="xcf"||e=="psd"|| e=="art"||e=="avif"||e=="blp"||
            e=="bti"||e=="c4"||e=="cals"||e=="cd5"||e=="cit"||
            e=="cpt"||e=="clip"||e=="cpl"||e=="dds"||e=="dib"||
            e=="djvu"||e=="egt"||e=="exif"||e=="flif"||e=="gifv"||
            e=="grf"||e=="icns"||e=="ico"||e=="iff"||e=="jng"||
            e=="jp2"||e=="jai"||e=="jaic"||e=="jd"||e=="jfm"||e=="jls"||
            e=="jpp"||e=="jps"||e=="jsy"||e=="jxl"||e=="kra"||e=="lbm"||
            e=="max"||e=="miff"||e=="mng"||e=="msp"||e=="nef"||e=="nitf"||
            e=="otb"||e=="pbm"||e=="pict"||e=="pnj"||e=="pns"||e=="ppn"||
            e=="ppm"||e=="pns"||e=="procreate"||e=="psb"||e=="psp"||
            e=="px"||e=="pxm"||e=="pxr"||e=="qfx"||e=="qoi"||e=="rle"||
            e=="sct"||e=="sgi"||e=="tga"||e=="tiff"||e=="vtf"||
            e=="xbm"||e=="xpm"||e=="zif") return CAT_IMAGE;

            if (e=="mp3"||e=="ogg"||e=="wav"||e=="flac"||e=="aac"||
                e=="m4a"||e=="opus"||e=="mid") return CAT_AUDIO;

    if (e=="mp4"||e=="mkv"||e=="avi"||e=="mov"||e=="webm"||
        e=="flv"||e=="wmv"||e=="ogv"||e=="als"||e=="alc"||
        e=="atmos"||e=="aup"||e=="aup3"||e=="band"||e=="cel"||
        e=="cel"||e=="cau"||e=="cpr"||e=="cwp"||e=="drm"||e=="dwp"||
        e=="dmkit"||e=="ens"||e=="flp"||e=="fls"||e=="flm"||e=="grir"||
        e=="logic"||e=="mmp"||e=="mmr"||e=="omf"||e=="omfi"||e=="ptx"||
        e=="ptf"||e=="pts"||e=="rin"||e=="rpp"||e=="ses"||e=="sfk"||
        e=="sng"||e=="snd"||e=="midi"||e=="syn"||e=="svp"||e=="ust"||
        e=="vsq"||e=="vsqx") return CAT_VIDEO;

    if (e=="zip"||e=="tar"||e=="gz"||e=="bz2"||e=="xz"||
        e=="7z"||e=="rar"||e=="zst"||e=="lz4"||e=="deb"||
        e=="rpm"||e=="apk"||e=="ace"||e=="arc"||e=="arj"||
        e=="cab"||e=="egg"||e=="egt"||e=="ecab"||e=="ezip"||
        e=="ess"||e=="fun"||e=="g3fc"||
        e=="lbr"||e=="lzma"||e=="lzx"||e=="pak"||e=="pkg"||
        e=="sitx"||e=="wax"||e=="z"||e=="zoo"||
        e=="dmg"||e=="hpkg"||e=="aab"||e=="msi"||e=="sis"||
        e=="ipg"||e=="appx"||e=="app"||e=="xap") return CAT_ARCHIVE;

    if (e=="cfg"||e=="conf"||e=="ini"||e=="toml"||e=="yaml"||
        e=="yml"||e=="json"||e=="xml"||e=="env"||
        e=="properties"||e=="plist") return CAT_CONFIG;

    if (e=="c"||e=="cpp"||e=="cc"||e=="cxx"||e=="h"||
        e=="hpp"||e=="hh"||e=="py"||e=="js"||e=="ts"||
        e=="jsx"||e=="tsx"||e=="rs"||e=="zig"||
        e=="lua"||e=="rb"||e=="java"||e=="jar"||e=="kt"||e=="cs"||
        e=="fs"||e=="ml"||e=="sh"||e=="bat"||
        e=="zsh"||e=="fish"||e=="cmake"||e=="make"||e=="mk"||
        e=="pl"||e=="php"||e=="swift" ||e=="asm" ||e=="s" ||
        e=="bf" ||e=="jcl" ||e=="cob"||e=="cs"||e=="csproj"||
        e=="c3"||e=="c3l"||e=="clj"||e=="cljs"||e=="cls"||
        e=="cmd"||e=="command"||e=="coffee"||e=="dart"||e=="d"||
        e=="dba"||e=="ebuild"||e=="erb"||e=="egt"||e=="e"||e=="efs"||
        e=="el"||e=="for"||e=="ftn"||e=="f"||e=="f77"||
        e=="f99"||e=="frm"||e=="frx"||e=="fth"||e=="go"||e=="ged"||
        e=="gd"||e=="gm6"||e=="gmd"||e=="gmk"||e=="gml"||e=="hc"||
        e=="hta"||e=="hx"||e=="hxml"||e=="hxx"||e=="hs"||e=="i"||
        e=="ibi"||e=="ijs"||e=="inc"||e=="ino"||e=="ipynb"||e=="itcl"||
        e=="jsfl"||e=="l"||e=="lisp"||e=="m"||
        e=="mm"||e=="m4"||e=="map"||e=="n"||e=="msqr"||e=="nb"||
        e=="ncf"||e=="nqp"||e=="nuc"||e=="nud"||e=="nut"||e=="p"||
        e=="pas"||e=="pli"||e=="prg"||e=="pro"||e=="pol"||e=="pde"||
        e=="pm"||e=="ps1"||e=="ps1xml"||e=="psc1"||e=="psd1"||
        e=="pyc"||e=="pyo"||e=="r"||e=="raku"||e=="rdp"||
        e=="red"||e=="rex"||e=="rexx"||e=="reds"||e=="resx"||e=="rc"||
        e=="rkt"||e=="rktl"||e=="scala"||e=="sci"||e=="scm"||e=="skd"||
        e=="sprite3"||e=="spwn"||e=="svelte"||e=="vb"||e=="torch"||e=="vue"||
        e=="vbs"||e=="vi"||e=="wasm"||e=="wat"||e=="xaml"||e=="spl"||
        e=="xq"||e=="xsl"||e=="y"||e=="sql") return CAT_CODE;

        //if (e=="jar"||e=="java") return CAT_EVIL;
        //if (e=="wad") return CAT_DOOM;
        //if (e=="ass") return CAT_HALO;
        //if (e=="nes"||e=="snes"||e=="n64"||e=="gbc"||e=="gba"||e=="nds"||
        //    e=="gb"||e=="3ds"||) return CAT_GAMES;
        return CAT_UNKNOWN;
}

static Color categoryColor(FileCategory cat) {
    switch (cat) {
        case CAT_DIR:      return {  30,  90, 200, 255 };
        case CAT_BINARY:   return {   0, 160, 255, 255 };
        case CAT_DOCUMENT: return {  40, 200,  80, 255 };
        case CAT_IMAGE:    return { 180,  60, 220, 255 };
        case CAT_AUDIO:    return { 230, 130,   0, 255 };
        case CAT_VIDEO:    return { 220,  50,  50, 255 };
        case CAT_ARCHIVE:  return { 180, 150,  20, 255 };
        case CAT_CONFIG:   return { 160, 160, 155, 255 };
        case CAT_CODE:     return {   0, 210, 190, 255 };
        default:           return { 120, 120, 120, 255 };
    }
}
static Color categoryColorDark(FileCategory cat) {
    Color c = categoryColor(cat);
    return { (unsigned char)(c.r*.45f),(unsigned char)(c.g*.45f),(unsigned char)(c.b*.45f),220 };
}
static const char* catName(FileCategory c) {
    switch(c) {
        case CAT_DIR:      return "Directory";
        case CAT_BINARY:   return "Binary";
        case CAT_DOCUMENT: return "Document";
        case CAT_IMAGE:    return "Image";
        case CAT_AUDIO:    return "Audio";
        case CAT_VIDEO:    return "Video";
        case CAT_ARCHIVE:  return "Archive";
        case CAT_CONFIG:   return "Config";
        case CAT_CODE:     return "Source code";
        default:           return "Unknown";
    }
}
// objects
// I could probs add this to it's own .hpp file
struct Block {
    Vector3 pos, dims;
    Color color, wireColor;
    std::string label;
    std::string fullPath;
    std::string parentDirPath;
    FileCategory cat;
    uint64_t size;
    bool isDir;
    int depth;
    mutable Metadata meta;
    mutable bool metaLoaded = false;
};

struct Plane {
    Vector3 pos;
    float width, depth_sz;
    Color color, wireColor;
    std::string label;
    std::string dirPath;
    int nestDepth;
};

struct StringLine { Vector3 from, to; };

static std::vector<Block>      gBlocks;
static std::vector<Plane>      gPlanes;
static std::vector<StringLine> gStrings;
static int gSelected = -1;


static const float BLOCK_HEIGHT  = 1.8f;
static const float PLANE_SLAB    = 0.3f;
static const float FILE_GAP      = 1.4f;
static const float DIR_GAP       = 6.0f;
static const float PLANE_PADDING = 2.5f;

struct Footprint { float w, d; };

static float fileBlockScale(uint64_t sz) {
    float s = (float)std::log2((double)sz / 50000.0 + 2.0) * 0.9f;
    return std::max(0.6f, std::min(s, 3.5f));
}

static Footprint measureNode(const Node& node);

static Footprint measureDir(const Node& node) {
    std::vector<int> fileIdx, dirIdx;
    for (int i = 0; i < (int)node.children.size(); i++)
        (node.children[i].isDir ? dirIdx : fileIdx).push_back(i);

    float filesW = 0, filesD = 0;
    if (!fileIdx.empty()) {
        int cols = (int)std::ceil(std::sqrt((float)fileIdx.size()));
        int rows = ((int)fileIdx.size() + cols - 1) / cols;
        float mc = 0;
        for (int i : fileIdx) mc = std::max(mc, fileBlockScale(node.children[i].size));
        filesW = cols * mc + (cols-1) * FILE_GAP;
        filesD = rows * mc + (rows-1) * FILE_GAP;
    }
    float dirsW = 0, dirsMaxD = 0;
    for (int i : dirIdx) {
        Footprint fp = measureNode(node.children[i]);
        if (dirsW > 0) dirsW += DIR_GAP;
        dirsW += fp.w;  dirsMaxD = std::max(dirsMaxD, fp.d);
    }
    float cW = std::max(filesW, dirsW);
    float cD = (filesD > 0 && dirsMaxD > 0)
             ? filesD + DIR_GAP + dirsMaxD : filesD + dirsMaxD;
    return { cW + PLANE_PADDING*2, cD + PLANE_PADDING*2 };
}

static Footprint measureNode(const Node& node) {
    if (!node.isDir || node.children.empty()) {
        float s = fileBlockScale(node.size);
        return { s, s };
    }
    return measureDir(node);
}

static void placeNode(const Node& node, float cx, float cz,
                      float baseY, int depth,
                      float parentPlaneTopY, bool hasParent);

static void placeDir(const Node& node, float cx, float cz,
                     float baseY, int depth,
                     float parentPlaneTopY, bool hasParent) {
    Footprint fp = measureDir(node);
    float planeTop = baseY + PLANE_SLAB;

    std::vector<int> fileIdx, dirIdx;
    for (int i=0;i<(int)node.children.size();i++)
        (node.children[i].isDir ? dirIdx : fileIdx).push_back(i);

    float filesAreaW=0, filesAreaD=0;
    if (!fileIdx.empty()) {
        int cols=(int)std::ceil(std::sqrt((float)fileIdx.size()));
        float mc=0;
        for (int i:fileIdx) mc=std::max(mc,fileBlockScale(node.children[i].size));
        int rows=((int)fileIdx.size()+cols-1)/cols;
        filesAreaW=cols*mc+(cols-1)*FILE_GAP;
        filesAreaD=rows*mc+(rows-1)*FILE_GAP;
        float startX=cx-filesAreaW*.5f+mc*.5f;
        float startZ=(cz-fp.d*.5f+PLANE_PADDING)+mc*.5f;
        for (int ii=0;ii<(int)fileIdx.size();ii++) {
            int i=fileIdx[ii];
            int col=ii%cols, row=ii/cols;
            float bx=startX+col*(mc+FILE_GAP);
            float bz=startZ+row*(mc+FILE_GAP);
            FileCategory cat=classify(node.children[i].name,false);
            float s=fileBlockScale(node.children[i].size);
            Block b;
            b.pos={bx,planeTop+BLOCK_HEIGHT*.5f,bz};
            b.dims={s,BLOCK_HEIGHT,s};
            b.color=categoryColor(cat);
            b.wireColor=categoryColorDark(cat);
            b.label=node.children[i].name;
            b.fullPath=node.children[i].fullPath;
            b.parentDirPath=node.fullPath;
            b.cat=cat; b.size=node.children[i].size;
            b.isDir=false; b.depth=depth;
            gBlocks.push_back(b);
        }
    }

    if (!dirIdx.empty()) {
        std::vector<Footprint> childFP(dirIdx.size());
        float totalDirsW=0;
        for (int ii=0;ii<(int)dirIdx.size();ii++) {
            childFP[ii]=measureNode(node.children[dirIdx[ii]]);
            if (ii>0) totalDirsW+=DIR_GAP;
            totalDirsW+=childFP[ii].w;
        }
        float dirRowZ=(filesAreaD>0)
            ?(cz-fp.d*.5f+PLANE_PADDING+filesAreaD+DIR_GAP)
            :(cz-fp.d*.5f+PLANE_PADDING);
        float curX=cx-totalDirsW*.5f;
        for (int ii=0;ii<(int)dirIdx.size();ii++) {
            float childCX=curX+childFP[ii].w*.5f;
            float childCZ=dirRowZ+childFP[ii].d*.5f;
            curX+=childFP[ii].w+DIR_GAP;
            StringLine sl;
            sl.from={cx,planeTop,cz};
            sl.to={childCX,baseY+PLANE_SLAB,childCZ};
            gStrings.push_back(sl);
            placeNode(node.children[dirIdx[ii]],childCX,childCZ,
                      planeTop,depth+1,planeTop,true);
        }
    }

    float tint=1.0f-depth*.11f;
    Color pc=categoryColor(CAT_DIR);
    pc.r=(unsigned char)(pc.r*tint);
    pc.g=(unsigned char)(pc.g*tint);
    pc.b=(unsigned char)(pc.b*tint);
    pc.a=210;

    Plane p;
    p.pos={cx,baseY+PLANE_SLAB*.5f,cz};
    p.width=fp.w; p.depth_sz=fp.d;
    p.color=pc; p.wireColor={10,40,120,255};
    p.label=node.name;
    p.dirPath=node.fullPath;
    p.nestDepth=depth;
    gPlanes.push_back(p);
}

static void placeNode(const Node& node, float cx, float cz,
                      float baseY, int depth,
                      float parentPlaneTopY, bool hasParent) {
    if (!node.isDir || node.children.empty()) {
        FileCategory cat=classify(node.name,node.isDir);
        float s=fileBlockScale(node.size);
        Block b;
        b.pos={cx,baseY+PLANE_SLAB+BLOCK_HEIGHT*.5f,cz};
        b.dims={s,BLOCK_HEIGHT,s};
        b.color=categoryColor(cat);
        b.wireColor=categoryColorDark(cat);
        b.label=node.name;
        b.fullPath=node.fullPath;
        b.parentDirPath=(node.fullPath.rfind('/')!=std::string::npos)
            ? node.fullPath.substr(0,node.fullPath.rfind('/')) : ".";
        b.cat=cat; b.size=node.size;
        b.isDir=node.isDir; b.depth=depth;
        gBlocks.push_back(b);
        return;
    }
    placeDir(node,cx,cz,baseY,depth,parentPlaneTopY,hasParent);
}

// Helper funcs

struct AppArgs {
    std::string dir = ".";
    bool allowRecursiveRoot = false;  // -arr OR --allow-recursive-root
    bool allowRecursiveHome = false;  // -arh OR --allow-recursive-home
    bool ibmMode            = false;  // -IBM
    bool helpOnly           = false;  // -help
};

static AppArgs parseArgs(int argc, char** argv) {
    AppArgs a;
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if ((arg == "--dir") && i + 1 < argc) {
            a.dir = argv[++i];
        } else if (arg == "-arr" || arg == "--allow-recursive-root") {
            a.allowRecursiveRoot = true;
        } else if (arg == "-arh" || arg == "--allow-recursive-home") {
            a.allowRecursiveHome = true;
        } else if (arg == "-IBM") {
            a.ibmMode = true;
        } else if (arg == "-help" || arg == "--help" || arg == "-h") {
            a.helpOnly = true;
        }
    }
    return a;
}

static void printHelp(const char* prog) {
    printf("fsvE - File System View EVOLVED\n");
    printf("Usage: %s [options]\n\n", prog);
    printf("Options:\n");
    printf("  --dir <path>               Directory to visualise (default: .)\n");
    printf("  -arr, --allow-recursive-root\n");
    printf("                             Recursive scan from / or a root-level dir.\n");
    printf("                             WARNING: may freeze on large trees.\n");
    printf("  -arh, --allow-recursive-home\n");
    printf("                             Recursive scan of home / /home.\n");
    printf("                             Same freeze warning applies here, careful.\n");
    printf("  -IBM                       Render blocks as the old IBM machines:\n");
    printf("                                   models/IBM1401.glb  small files\n");
    printf("                                   models/IBM1311.glb  medium files\n");
    printf("                                   models/IBM2314.glb  large files\n");
    printf("                             Must be in ./models/ (falls back to cubes).\n");
    printf("  -help, --help, -h          Show this lol.\n\n");
    printf("Controls:\n");
    printf("  W/A/S/D or Arrows          Pan camera\n");
    printf("  Mouse wheel                Zoom\n");
    printf("  RMB / MMB drag             Orbit\n");
    printf("  Left-click                 Select block\n");
    printf("  E                          Toggle edit mode (drag files between dirs)\n");
    printf("  M                          Menu: [1/R] Rename  [2/D] Delete  [3/P] Props\n");
    printf("  Esc                        Exit\n\n");
    printf("Examples:\n");
    printf("  %s --dir /home/user/foldername\n", prog);
    printf("  %s --dir / -arr\n", prog);
    printf("  %s --dir ~ -arh -IBM\n", prog);
}

static std::string homeDir() {
    const char* h = getenv("HOME");
    return h ? std::string(h) : "/root";
}

static bool isRootOrRootChild(const std::string& path) {
    fs::path p = fs::weakly_canonical(fs::path(path));
    return p == fs::path("/") || p.parent_path() == fs::path("/");
}

static bool isHomeLike(const std::string& path) {
    fs::path p   = fs::weakly_canonical(fs::path(path));
    fs::path hm  = fs::weakly_canonical(fs::path(homeDir()));
    fs::path slh = fs::path("/home");
    return p == hm || p == slh;
}

// Decide scan depth based on path and flags.
// Returns -1 (unlimited), 1 (shallow: list top-level entries only).
static int scanDepth(const std::string& path, const AppArgs& args) {
    if (isRootOrRootChild(path) && !args.allowRecursiveRoot) return 1;
    if (isHomeLike(path)        && !args.allowRecursiveHome) return 1;
    return -1; // unlimited as default
}
static std::string humanSize(uint64_t b) {
    if (b<1024)            return std::to_string(b)+" B";
    if (b<1024*1024)       return std::to_string(b/1024)+" KB";
    if (b<1024ULL*1024*1024) return std::to_string(b/(1024*1024))+" MB";
    return std::to_string(b/(1024ULL*1024*1024))+" GB";
}

// UI
static void drawRoundBox(int x,int y,int w,int h,Color fill,Color border) {
    DrawRectangle(x,y,w,h,fill);
    DrawRectangleLines(x,y,w,h,border);
}

static bool textInputTick(char* buf, int maxLen) {
    int key = GetCharPressed();
    bool changed = false;
    while (key > 0) {
        int len = (int)strlen(buf);
        if (len < maxLen-1 && key >= 32 && key < 127) {
            buf[len]=(char)key; buf[len+1]=0; changed=true;
        }
        key = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE)) {
        int len=(int)strlen(buf);
        if (len>0) { buf[len-1]=0; changed=true; }
    }
    return changed;
}

static int planeAt(float px, float pz) {
    // Prefer deepest
    int best = -1;
    int bestDepth = -1;
    for (int i=0;i<(int)gPlanes.size();i++) {
        const Plane& p = gPlanes[i];
        float hw = p.width*.5f, hd = p.depth_sz*.5f;
        if (px >= p.pos.x-hw && px <= p.pos.x+hw &&
            pz >= p.pos.z-hd && pz <= p.pos.z+hd) {
            if (p.nestDepth > bestDepth) {
                bestDepth = p.nestDepth;
                best = i;
            }
        }
    }
    return best;
}

// Unproject mouse to Y=planeY plane
static Vector2 mouseToPlane(const Camera3D& cam, float planeY) {
    Ray ray = GetMouseRay(GetMousePosition(), cam);
    // t = (planeY - ray.position.y) / ray.direction.y
    if (fabsf(ray.direction.y) < 1e-6f) return {ray.position.x, ray.position.z};
    float t = (planeY - ray.position.y) / ray.direction.y;
    return { ray.position.x + t*ray.direction.x,
             ray.position.z + t*ray.direction.z };
}

struct LegendEntry { FileCategory cat; const char* label; };
static const LegendEntry LEGEND[] = {
    {CAT_BINARY,"Binary"},{CAT_CODE,"Code"},{CAT_DOCUMENT,"Document"},
    {CAT_IMAGE,"Image"},{CAT_AUDIO,"Audio"},{CAT_VIDEO,"Video"},
    {CAT_ARCHIVE,"Archive"},{CAT_CONFIG,"Config"},{CAT_UNKNOWN,"Unknown"},
};

int main(int argc,char** argv) {
    SetConfigFlags(FLAG_MSAA_4X_HINT|FLAG_WINDOW_RESIZABLE);
    InitWindow(1280,720,"fsvE");
    SetTargetFPS(60);

    Camera3D cam={};
    cam.position={0.0f,40.0f,50.0f};
    cam.target={0.0f,0.0f,0.0f};
    cam.up={0.0f,1.0f,0.0f};
    cam.fovy=45.0f;
    cam.projection=CAMERA_PERSPECTIVE;

    AppArgs args=parseArgs(argc,argv);

    if (args.helpOnly) {
        printHelp(argv[0]);
        return 0;
    }

    std::string dir=args.dir;

    // Determine safe scan depth of the tree
    int depth=scanDepth(dir,args);
    bool warnRecursive=(depth==1);
    bool warnForced=((isRootOrRootChild(dir)&&args.allowRecursiveRoot)||
                     (isHomeLike(dir)&&args.allowRecursiveHome));

    // Load vintage IBM hardware models from ./models/
    // IBM1401 (1959), IBM1311 (1962) and IBM2314 (1965)

    // !!! Fallback to cubes if any model is missing !!!
    Model ibmSmall  = {0};
    Model ibmMedium = {0};
    Model ibmLarge  = {0};
    bool  ibmLoaded = false;

    // Stuff i forgor
    struct IbmModelInfo {
        float  normScale = 1.0f;  // 1 / max(sizeX, sizeZ)
        float  yRatio    = 1.0f;  // sizeY / max(sizeX, sizeZ)
        Vector3 centreOff = {0};  // XZ centre + Y bottom offset
    };
    IbmModelInfo ibmInfoS, ibmInfoM, ibmInfoL;

    auto normScale = [](Model& m, IbmModelInfo& info) {
        BoundingBox bb = GetMeshBoundingBox(m.meshes[0]);
        for (int mi = 1; mi < m.meshCount; mi++) {
            BoundingBox mb = GetMeshBoundingBox(m.meshes[mi]);
            bb.min.x = std::min(bb.min.x, mb.min.x);
            bb.min.y = std::min(bb.min.y, mb.min.y);
            bb.min.z = std::min(bb.min.z, mb.min.z);
            bb.max.x = std::max(bb.max.x, mb.max.x);
            bb.max.y = std::max(bb.max.y, mb.max.y);
            bb.max.z = std::max(bb.max.z, mb.max.z);
        }
        float sizeX = bb.max.x - bb.min.x;
        float sizeY = bb.max.y - bb.min.y;
        float sizeZ = bb.max.z - bb.min.z;
        float maxXZ = std::max(sizeX > 1e-6f ? sizeX : 0.f,
                               sizeZ > 1e-6f ? sizeZ : 0.f);
        if (maxXZ < 1e-6f) maxXZ = 1.0f;
        info.normScale  = 1.0f / maxXZ;
        info.yRatio     = (sizeY > 1e-6f) ? (sizeY / maxXZ) : 1.0f;
        info.centreOff  = {
            -(bb.min.x + sizeX * 0.5f) * info.normScale,
            -(bb.min.y)                * info.normScale,
            -(bb.min.z + sizeZ * 0.5f) * info.normScale
        };
    };

    if (args.ibmMode) {
        ibmSmall  = LoadModel("models/IBM1401.glb");
        ibmMedium = LoadModel("models/IBM1311.glb");
        ibmLarge  = LoadModel("models/IBM2314.glb");
        ibmLoaded = (ibmSmall.meshCount  > 0) &&
                    (ibmMedium.meshCount > 0) &&
                    (ibmLarge.meshCount  > 0);
        if (ibmLoaded) {
            normScale(ibmSmall,  ibmInfoS);
            normScale(ibmMedium, ibmInfoM);
            normScale(ibmLarge,  ibmInfoL);
        } else {
            // If at least one model fails to load, unload whatever was loaded and use cubes
            if (ibmSmall.meshCount  > 0) UnloadModel(ibmSmall);
            if (ibmMedium.meshCount > 0) UnloadModel(ibmMedium);
            if (ibmLarge.meshCount  > 0) UnloadModel(ibmLarge);
        }
    }

    Node root=scanPath(dir,depth);
    placeNode(root,0.0f,0.0f,0.0f,0,0.0f,false);

    Vector3 camTarget=cam.target;
    bool smoothFollow=false;
    Vector2 lastMouse={0};
    bool panning=false;

    EditState ed;

    while (!WindowShouldClose()) {
        float dt=GetFrameTime();
        ed.statusTimer=std::max(0.0f,ed.statusTimer-dt);

        int sw=GetScreenWidth(), sh=GetScreenHeight();
        bool menuOpen=(ed.mode==AppMode::MENU);
        bool editMode=(ed.mode==AppMode::EDIT);
        bool inputConsumed=menuOpen; // block camera when menu = open

        // modes
        if (!menuOpen) {
            if (IsKeyPressed(KEY_E)) {
                ed.mode = (ed.mode==AppMode::EDIT) ? AppMode::NORMAL : AppMode::EDIT;
                ed.dragging=false; ed.dragIdx=-1;
            }
            if (IsKeyPressed(KEY_M) && gSelected>=0 && ed.mode==AppMode::NORMAL) {
                ed.mode=AppMode::MENU;
                ed.menuAction=MenuAction::NONE;
                ed.lastError.clear();
                ed.renameActive=false;
                memset(ed.renameBuffer,0,sizeof(ed.renameBuffer));
            }
            if (IsKeyPressed(KEY_ESCAPE)) {
                gSelected=-1; ed.mode=AppMode::NORMAL;
                ed.dragging=false; ed.dragIdx=-1;
            }
        }

        // manu input
        if (menuOpen && gSelected>=0) {
            Block& b=gBlocks[gSelected];

            if (ed.menuAction==MenuAction::NONE) {
                if (IsKeyPressed(KEY_ESCAPE)) { ed.mode=AppMode::NORMAL; }
                if (IsKeyPressed(KEY_ONE)||IsKeyPressed(KEY_R)) {
                    ed.menuAction=MenuAction::RENAME;
                    ed.renameActive=true;
                    strncpy(ed.renameBuffer,b.label.c_str(),sizeof(ed.renameBuffer)-1);
                }
                if (IsKeyPressed(KEY_TWO)||IsKeyPressed(KEY_D)) {
                    ed.menuAction=MenuAction::DELETE;
                }
                if (IsKeyPressed(KEY_THREE)||IsKeyPressed(KEY_P)) {
                    ed.menuAction=MenuAction::PROPERTIES;
                    if (!b.metaLoaded) {
                        b.meta=loadMetadata(b.fullPath,b.isDir,b.size);
                        b.metaLoaded=true;
                    }
                }
            } else if (ed.menuAction==MenuAction::RENAME && ed.renameActive) {
                textInputTick(ed.renameBuffer,256);
                if (IsKeyPressed(KEY_ENTER)) {
                    std::string newName(ed.renameBuffer);
                    if (newName.empty()||newName==b.label) {
                        ed.mode=AppMode::NORMAL;
                    } else {
                        auto res=fileRename(b.fullPath,newName);
                        if (res.ok) {

                            b.fullPath=(fs::path(b.fullPath).parent_path()/newName).string();
                            b.label=newName;
                            ed.statusMsg="Renamed to '"+newName+"'";
                            ed.statusTimer=3.0f;
                            ed.mode=AppMode::NORMAL;
                        } else {
                            ed.lastError=res.error;
                        }
                    }
                }
                if (IsKeyPressed(KEY_ESCAPE)) {
                    ed.mode=AppMode::NORMAL;
                }
            } else if (ed.menuAction==MenuAction::DELETE) {
                // Wait for Y/N
                if (IsKeyPressed(KEY_Y)) {
                    auto res=fileDelete(b.fullPath,b.isDir);
                    if (res.ok) {
                        ed.statusMsg="Deleted '"+b.label+"'";
                        ed.statusTimer=3.0f;
                        gBlocks.erase(gBlocks.begin()+gSelected);
                        gSelected=-1;
                        ed.mode=AppMode::NORMAL;
                    } else {
                        ed.lastError=res.error;
                        ed.mode=AppMode::NORMAL;
                    }
                }
                if (IsKeyPressed(KEY_N)||IsKeyPressed(KEY_ESCAPE))
                    ed.mode=AppMode::NORMAL;
            } else if (ed.menuAction==MenuAction::PROPERTIES) {
                if (IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_ENTER)||
                    IsKeyPressed(KEY_M)||IsKeyPressed(KEY_P))
                    ed.mode=AppMode::NORMAL;
            }
            inputConsumed=true;
        }

        // Drag in edit mode
        if (editMode && !inputConsumed) {
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                Ray ray=GetMouseRay(GetMousePosition(),cam);
                float closest=1e9f; int hit=-1;
                for (int i=0;i<(int)gBlocks.size();i++) {
                    const auto& blk=gBlocks[i];
                    RayCollision col;
                    if (args.ibmMode && ibmLoaded) {
                        bool isS = blk.dims.x < 1.5f, isM = !isS && blk.dims.x < 2.5f;
                        Model& mdl2 = isS ? ibmSmall : (isM ? ibmMedium : ibmLarge);
                        IbmModelInfo& inf2 = isS ? ibmInfoS : (isM ? ibmInfoM : ibmInfoL);
                        float sc2 = blk.dims.x * inf2.normScale;
                        Vector3 dp2 = {
                            blk.pos.x + inf2.centreOff.x * blk.dims.x,
                            blk.pos.y - blk.dims.y*.5f + inf2.centreOff.y * blk.dims.x,
                            blk.pos.z + inf2.centreOff.z * blk.dims.z
                        };
                        BoundingBox mb = GetModelBoundingBox(mdl2);
                        BoundingBox wb = {
                            {dp2.x + mb.min.x*sc2, dp2.y + mb.min.y*sc2*inf2.yRatio, dp2.z + mb.min.z*sc2},
                            {dp2.x + mb.max.x*sc2, dp2.y + mb.max.y*sc2*inf2.yRatio, dp2.z + mb.max.z*sc2}
                        };
                        col = GetRayCollisionBox(ray, wb);
                    } else {
                        BoundingBox box={
                            {blk.pos.x-blk.dims.x*.5f,blk.pos.y-blk.dims.y*.5f,blk.pos.z-blk.dims.z*.5f},
                            {blk.pos.x+blk.dims.x*.5f,blk.pos.y+blk.dims.y*.5f,blk.pos.z+blk.dims.z*.5f}
                        };
                        col = GetRayCollisionBox(ray,box);
                    }
                    if (col.hit&&col.distance<closest){closest=col.distance;hit=i;}
                }
                if (hit>=0) { gSelected=hit; ed.dragIdx=hit; ed.dragging=true; }
            }
            if (ed.dragging && ed.dragIdx>=0) {
                Block& blk=gBlocks[ed.dragIdx];
                float dragY=blk.pos.y;
                Vector2 wp=mouseToPlane(cam,dragY);
                blk.pos.x=wp.x; blk.pos.z=wp.y;
            }
            if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && ed.dragging && ed.dragIdx>=0) {
                Block& blk=gBlocks[ed.dragIdx];
                int pi=planeAt(blk.pos.x,blk.pos.z);
                if (pi>=0 && gPlanes[pi].dirPath!=blk.parentDirPath) {
                    auto res=fileMove(blk.fullPath,gPlanes[pi].dirPath);
                    if (res.ok) {

                        blk.parentDirPath=gPlanes[pi].dirPath;
                        blk.fullPath=(fs::path(gPlanes[pi].dirPath)/blk.label).string();
                        ed.statusMsg="Moved to "+gPlanes[pi].label;
                        ed.statusTimer=3.0f;
                    } else {
                        ed.lastError=res.error;
                        int origPi=-1;
                        for (int i=0;i<(int)gPlanes.size();i++)
                            if (gPlanes[i].dirPath==blk.parentDirPath){origPi=i;break;}
                        if (origPi>=0)
                            blk.pos={gPlanes[origPi].pos.x,blk.pos.y,gPlanes[origPi].pos.z};
                    }
                }
                ed.dragging=false; ed.dragIdx=-1;
            }
            inputConsumed=true;
        }

        // Cam
        if (!inputConsumed || ed.mode==AppMode::NORMAL) {
            float wheel=GetMouseWheelMove();
            if (wheel!=0.0f) {
                Vector3 d=Vector3Subtract(cam.target,cam.position);
                float dist=Vector3Length(d);
                dist-=wheel*3.0f; dist=Clamp(dist,5.0f,300.0f);
                cam.position=Vector3Subtract(cam.target,Vector3Scale(Vector3Normalize(d),dist));
            }
            float spd=18.0f*dt;
            Vector3 fwd=Vector3Normalize(Vector3Subtract(cam.target,cam.position));
            Vector3 right=Vector3Normalize(Vector3CrossProduct(fwd,cam.up));
            Vector3 flatF=Vector3Normalize({fwd.x,0,fwd.z});
            auto pan_=[&](Vector3 d3){
                cam.position=Vector3Add(cam.position,d3);
                cam.target=Vector3Add(cam.target,d3);
                smoothFollow=false;
            };
            if (IsKeyDown(KEY_W)||IsKeyDown(KEY_UP))    pan_(Vector3Scale(flatF, spd));
            if (IsKeyDown(KEY_S)||IsKeyDown(KEY_DOWN))  pan_(Vector3Scale(flatF,-spd));
            if (IsKeyDown(KEY_A)||IsKeyDown(KEY_LEFT))  pan_(Vector3Scale(right,-spd));
            if (IsKeyDown(KEY_D)||IsKeyDown(KEY_RIGHT)) pan_(Vector3Scale(right, spd));

            if (IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)||
                IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
                { lastMouse=GetMousePosition(); panning=true; }
            if (IsMouseButtonReleased(MOUSE_BUTTON_MIDDLE)||
                IsMouseButtonReleased(MOUSE_BUTTON_RIGHT)) panning=false;
            if (panning) {
                Vector2 cur=GetMousePosition();
                float dx=cur.x-lastMouse.x, dy=cur.y-lastMouse.y;
                lastMouse=cur;
                float angH=-dx*.3f*DEG2RAD;
                Vector3 off=Vector3Subtract(cam.position,cam.target);
                float ca=cosf(angH),sa=sinf(angH);
                off={off.x*ca+off.z*sa,off.y,-off.x*sa+off.z*ca};
                Vector3 r2=Vector3CrossProduct(Vector3Normalize(off),cam.up);
                Vector3 newOff=Vector3Transform(off,MatrixRotate(r2,dy*.3f*DEG2RAD));
                Vector3 newPos=Vector3Add(cam.target,newOff);
                if (newPos.y>1.5f&&newPos.y<220.0f) cam.position=newPos;
            }
        }

        // Click selection in normal mode
        if (!inputConsumed && ed.mode==AppMode::NORMAL &&
            IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Ray ray=GetMouseRay(GetMousePosition(),cam);
            float closest=1e9f; gSelected=-1;
            for (int i=0;i<(int)gBlocks.size();i++) {
                const auto& b=gBlocks[i];
                RayCollision col;
                if (args.ibmMode && ibmLoaded) {
                    bool isS = b.dims.x < 1.5f, isM = !isS && b.dims.x < 2.5f;
                    Model& mdl2 = isS ? ibmSmall : (isM ? ibmMedium : ibmLarge);
                    IbmModelInfo& inf2 = isS ? ibmInfoS : (isM ? ibmInfoM : ibmInfoL);
                    float sc2 = b.dims.x * inf2.normScale;
                    Vector3 dp2 = {
                        b.pos.x + inf2.centreOff.x * b.dims.x,
                        b.pos.y - b.dims.y*.5f + inf2.centreOff.y * b.dims.x,
                        b.pos.z + inf2.centreOff.z * b.dims.z
                    };
                    BoundingBox mb = GetModelBoundingBox(mdl2);
                    BoundingBox wb = {
                        {dp2.x + mb.min.x*sc2, dp2.y + mb.min.y*sc2*inf2.yRatio, dp2.z + mb.min.z*sc2},
                        {dp2.x + mb.max.x*sc2, dp2.y + mb.max.y*sc2*inf2.yRatio, dp2.z + mb.max.z*sc2}
                    };
                    col = GetRayCollisionBox(ray, wb);
                } else {
                    BoundingBox box={
                        {b.pos.x-b.dims.x*.5f,b.pos.y-b.dims.y*.5f,b.pos.z-b.dims.z*.5f},
                        {b.pos.x+b.dims.x*.5f,b.pos.y+b.dims.y*.5f,b.pos.z+b.dims.z*.5f}
                    };
                    col = GetRayCollisionBox(ray, box);
                }
                if (col.hit&&col.distance<closest){closest=col.distance;gSelected=i;smoothFollow=true;camTarget=b.pos;}
            }
        }

        if (smoothFollow) {
            float a=1.0f-powf(0.02f,dt);
            Vector3 delta=Vector3Subtract(camTarget,cam.target);
            cam.target=Vector3Add(cam.target,Vector3Scale(delta,a));
            cam.position=Vector3Add(cam.position,Vector3Scale(delta,a));
        }

        BeginDrawing();
        ClearBackground({8,10,18,255});
        BeginMode3D(cam);

        std::vector<int> planeOrder(gPlanes.size());
        for (int i=0;i<(int)planeOrder.size();i++) planeOrder[i]=i;
        std::sort(planeOrder.begin(),planeOrder.end(),
            [](int a,int b){return gPlanes[a].nestDepth>gPlanes[b].nestDepth;});
        for (int pi:planeOrder) {
            const Plane& p=gPlanes[pi];
            Color pc=p.color;
            if (editMode) {
                Vector2 wp=mouseToPlane(cam,p.pos.y+PLANE_SLAB*.5f);
                float hw=p.width*.5f,hd=p.depth_sz*.5f;
                if (wp.x>=p.pos.x-hw&&wp.x<=p.pos.x+hw&&
                    wp.y>=p.pos.z-hd&&wp.y<=p.pos.z+hd) {
                    pc.r=std::min(255,(int)pc.r+40);
                    pc.g=std::min(255,(int)pc.g+40);
                    pc.b=std::min(255,(int)pc.b+40);
                }
            }
            DrawCube(p.pos,p.width,PLANE_SLAB,p.depth_sz,pc);
            DrawCubeWires(p.pos,p.width+.05f,PLANE_SLAB+.05f,p.depth_sz+.05f,p.wireColor);
        }

        // Strings, could've used the original ones in SGI's FSV but this looks cooler
        for (const auto& sl:gStrings) {
            float midY=std::max(sl.from.y,sl.to.y)+2.5f;
            Vector3 m1={sl.from.x,midY,sl.from.z},m2={sl.to.x,midY,sl.to.z};
            Color sc={180,200,255,140};
            DrawLine3D(sl.from,m1,sc); DrawLine3D(m1,m2,sc); DrawLine3D(m2,sl.to,sc);
            DrawSphere(sl.from,.18f,{100,140,255,180});
            DrawSphere(sl.to,.18f,{100,140,255,180});
        }

        for (int i=0;i<(int)gBlocks.size();i++) {
            const auto& b=gBlocks[i];
            Color col=b.color;
            if (i==gSelected)       col={255,230,50,255};   // selected = yellow
            else if (editMode)      { col.r=(col.r+200)/2;col.g=(col.g+120)/2;col.b=col.b/2; } // amber tint in edit mode
            if (editMode&&i==ed.dragIdx) col={255,200,0,255};

            if (args.ibmMode && ibmLoaded) {
                // smol: scale < 1.5 : IBM 1401: tape drive
                // mid : scale < 2.5 : IBM 1311: disk drive
                // BIG : scale >= 2.5: IBM 2314: disk pack array?
                bool isSmall  = (b.dims.x < 1.5f);
                bool isMedium = !isSmall && (b.dims.x < 2.5f);
                Model&       mdl  = isSmall ? ibmSmall  : (isMedium ? ibmMedium  : ibmLarge);
                IbmModelInfo& inf = isSmall ? ibmInfoS  : (isMedium ? ibmInfoM   : ibmInfoL);

                float sc    = b.dims.x * inf.normScale;
                float scaleX = sc;
                float scaleY = sc * inf.yRatio;  // proportional
                float scaleZ = sc;

                Vector3 drawPos = {
                    b.pos.x + inf.centreOff.x * b.dims.x,
                    b.pos.y - b.dims.y * 0.5f + inf.centreOff.y * b.dims.x,
                    b.pos.z + inf.centreOff.z * b.dims.z
                };

                // Apply category color to everything
                for (int mi = 0; mi < mdl.materialCount; mi++)
                    mdl.materials[mi].maps[MATERIAL_MAP_DIFFUSE].color = col;

                DrawModelEx(mdl, drawPos, {0.f,1.f,0.f}, 0.f,
                            {scaleX, scaleY, scaleZ}, col);

                // Model wireframe outline, I think I should make this cleaner?
                // I mean...it's a really basic wireframe that outlines every vert, don't want that, need
                // something more simpler.
                Color wCol = (i==gSelected) ? WHITE : b.wireColor;
                DrawModelWiresEx(mdl, drawPos, {0.f,1.f,0.f}, 0.f,
                                 {scaleX, scaleY, scaleZ}, wCol);
            } else {
                // cube fallback
                DrawCube(b.pos,b.dims.x,b.dims.y,b.dims.z,col);
                DrawCubeWires(b.pos,b.dims.x+.05f,b.dims.y+.05f,b.dims.z+.05f,
                              (i==gSelected)?WHITE:b.wireColor);
            }
        }

        EndMode3D();

        for (int i=0;i<(int)gBlocks.size();i++) {
            const Block& b=gBlocks[i];
            Vector3 lw={b.pos.x,b.pos.y-b.dims.y*.5f-0.1f,b.pos.z};
            Vector2 sc=GetWorldToScreen(lw,cam);
            if (sc.x<-100||sc.x>sw+100||sc.y<-20||sc.y>sh+20) continue;
            float dist=Vector3Length(Vector3Subtract(cam.position,b.pos));
            if (dist>55.0f) continue;
            int fs=Clamp((int)(280.f/dist),7,18);
            unsigned char alpha=(dist>35.f)?(unsigned char)(255*(1.f-(dist-35.f)/20.f)):255;
            Color tc=(i==gSelected)?YELLOW:Color{200,200,200,alpha};
            int tw=MeasureText(b.label.c_str(),fs);
            DrawText(b.label.c_str(),(int)sc.x-tw/2,(int)sc.y+2,fs,tc);
        }
        for (const auto& p:gPlanes) {
            Vector3 lw={p.pos.x,p.pos.y+PLANE_SLAB*.5f+0.1f,p.pos.z};
            Vector2 sc=GetWorldToScreen(lw,cam);
            if (sc.x<-100||sc.x>sw+100||sc.y<-20||sc.y>sh+20) continue;
            float dist=Vector3Length(Vector3Subtract(cam.position,p.pos));
            if (dist>80.0f) continue;
            int fs=Clamp((int)(350.f/dist),8,20);
            int tw=MeasureText(p.label.c_str(),fs);
            DrawText(p.label.c_str(),(int)sc.x-tw/2,(int)sc.y-fs-2,fs,{120,180,255,200});
        }

        if (gSelected>=0&&gSelected<(int)gBlocks.size()&&!menuOpen) {
            const Block& b=gBlocks[gSelected];
            // Lazy-load metadata on first selection
            if (!b.metaLoaded) {
                b.meta=loadMetadata(b.fullPath,b.isDir,b.size);
                b.metaLoaded=true;
            }
            int panH=28+(int)b.meta.fields.size()*16+8;
            drawRoundBox(14,14,300,panH,{0,0,0,185},{70,70,80,200});
            DrawText(b.label.c_str(),24,22,16,YELLOW);
            DrawText(catName(b.cat),24,38,12,categoryColor(b.cat));
            int py=54;
            for (const auto& f:b.meta.fields) {
                std::string line=f.key+": "+f.value;
                DrawText(line.c_str(),24,py,11,{190,190,190,220});
                py+=15;
            }
            if (ed.mode==AppMode::NORMAL) {
                DrawText("[M] menu  [E] edit mode",24,py+2,10,{100,100,120,180});
            }
        }

        if (!ed.lastError.empty()) {
            int tw=MeasureText(ed.lastError.c_str(),13);
            drawRoundBox(sw/2-tw/2-10,sh-50,tw+20,24,{60,0,0,200},{180,50,50,255});
            DrawText(ed.lastError.c_str(),sw/2-tw/2,sh-46,13,{255,100,100,255});
            // Clear after short delay (use input to dismiss)
            if (IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_ENTER))
                ed.lastError.clear();
        }
        if (ed.statusTimer>0.0f&&!ed.statusMsg.empty()) {
            int tw=MeasureText(ed.statusMsg.c_str(),13);
            float a=std::min(1.0f,ed.statusTimer)*255.0f;
            drawRoundBox(sw/2-tw/2-10,sh-50,tw+20,24,{0,40,0,(unsigned char)a},{50,180,50,255});
            DrawText(ed.statusMsg.c_str(),sw/2-tw/2,sh-46,13,{100,255,100,(unsigned char)a});
        }

        if (editMode) {
            const char* msg="— EDIT MODE —  Drag files between planes   [E] exit";
            int tw=MeasureText(msg,14);
            drawRoundBox(sw/2-tw/2-12,8,tw+24,22,{80,50,0,200},{220,160,0,255});
            DrawText(msg,sw/2-tw/2,12,14,{255,200,50,255});
        }

        if (menuOpen && gSelected>=0) {
            Block& b=gBlocks[gSelected];
            int mx=sw/2-180, my=sh/2-120, mw=360, mh=240;
            drawRoundBox(mx,my,mw,mh,{12,14,28,240},{80,100,180,255});
            DrawText(b.label.c_str(),mx+16,my+14,15,YELLOW);
            DrawLine(mx+10,my+34,mx+mw-10,my+34,{60,70,100,255});

            if (ed.menuAction==MenuAction::NONE) {
                DrawText("[1] / [R]  Rename",            mx+20,my+48,14,WHITE);
                DrawText("[2] / [D]  Delete",            mx+20,my+72,14,{255,100,100,255});
                DrawText("[3] / [P]  Properties",        mx+20,my+96,14,{150,200,255,255});
                DrawText("[Esc] Close",                  mx+20,my+130,12,{130,130,130,255});
            } else if (ed.menuAction==MenuAction::RENAME) {
                DrawText("New name:",mx+20,my+52,13,LIGHTGRAY);
                // Text field
                drawRoundBox(mx+20,my+70,mw-40,28,{20,22,40,255},{100,120,200,255});
                DrawText(ed.renameBuffer,mx+28,my+78,14,WHITE);
                // Blinking cursor
                if ((int)(GetTime()*2)%2==0) {
                    int cx_=mx+28+MeasureText(ed.renameBuffer,14);
                    DrawLine(cx_,my+74,cx_,my+94,WHITE);
                }
                DrawText("[Enter] confirm   [Esc] cancel",mx+20,my+112,11,{120,120,140,220});
                if (!ed.lastError.empty())
                    DrawText(ed.lastError.c_str(),mx+20,my+132,11,{255,100,100,255});
            } else if (ed.menuAction==MenuAction::DELETE) {
                DrawText("Really delete?",mx+20,my+52,14,{255,160,60,255});
                DrawText(b.label.c_str(),mx+30,my+74,13,WHITE);
                if (b.isDir) DrawText("(directory + all contents)",mx+30,my+92,11,{255,100,100,220});
                DrawText("[Y] Yes, delete   [N] / [Esc] Cancel",mx+20,my+120,12,LIGHTGRAY);
            } else if (ed.menuAction==MenuAction::PROPERTIES) {
                if (!b.metaLoaded){b.meta=loadMetadata(b.fullPath,b.isDir,b.size);b.metaLoaded=true;}
                int py2=my+48;
                for (const auto& f:b.meta.fields) {
                    std::string line=f.key+":";
                    DrawText(line.c_str(),mx+20,py2,12,{160,180,220,255});
                    DrawText(f.value.c_str(),mx+140,py2,12,WHITE);
                    py2+=16;
                    if (py2>my+mh-30) break;
                }
                DrawText("[Esc] Close",mx+20,my+mh-22,11,{100,100,120,200});
            }
        }

        int lx=sw-130,ly=14;
        int nc=(int)(sizeof(LEGEND)/sizeof(LEGEND[0]));
        drawRoundBox(lx-4,ly-4,128,nc*18+8,{0,0,0,160},{50,50,60,200});
        for (int i=0;i<nc;i++) {
            DrawRectangle(lx,ly+i*18,12,12,categoryColor(LEGEND[i].cat));
            DrawText(LEGEND[i].label,lx+16,ly+i*18-1,12,{200,200,200,220});
        }

        DrawText("fsvE",14,sh-28,13,{80,80,80,200});
        DrawText("WASD:pan  Scroll:zoom  RMB/MMB:orbit  Click:select  E:edit  M:menu",
                 14,sh-14,10,{60,60,60,180});

        // Warninh label stuff
        if (warnForced) {
            const char* wmsg =
                "WARNING: Allowing recursive on root/home may freeze the program, "
                "not recommended. If it crashes: Alt+F4 or Ctrl+C and run without these flags!";
            int ww = MeasureText(wmsg, 11);
            const char* line1 = "WARNING: Allowing recursive on root/home may freeze the program,";
            const char* line2 = "not recommended. If it crashes: Alt+F4 or Ctrl+C, run without -arr/-arh.";
            int lw1 = MeasureText(line1, 11);
            int lw2 = MeasureText(line2, 11);
            int bw  = std::max(lw1, lw2) + 20;
            int bx  = sw/2 - bw/2;
            drawRoundBox(bx, 6, bw, 34, {80,0,0,220}, {220,30,30,255});
            DrawText(line1, sw/2 - lw1/2, 10, 11, {255,100,100,255});
            DrawText(line2, sw/2 - lw2/2, 22, 11, {255,140,140,255});
        } else if (warnRecursive) {
            const char* wmsg = "Shallow scan: root/home detected. Use -arr or -arh to scan recursively.";
            int ww = MeasureText(wmsg, 11);
            drawRoundBox(sw/2-ww/2-8, 6, ww+16, 20, {50,40,0,200}, {180,140,0,255});
            DrawText(wmsg, sw/2-ww/2, 9, 11, {255,210,60,255});
        }

        // IBM mode indicator
        if (args.ibmMode) {
            if (ibmLoaded) {
                const char* ibmtag = "IBM MODE";
                int tw = MeasureText(ibmtag, 11);
                drawRoundBox(sw-tw-18, sh-28, tw+14, 18, {0,30,0,180}, {0,160,80,220});
                DrawText(ibmtag, sw-tw-11, sh-25, 11, {80,255,160,255});
            } else {
                const char* ibmwarn = "-IBM: models not found in ./models/ - using plain cubes";
                int tw = MeasureText(ibmwarn, 11);
                drawRoundBox(sw/2-tw/2-8, sh-50, tw+16, 18, {50,20,0,200}, {200,100,0,255});
                DrawText(ibmwarn, sw/2-tw/2, sh-47, 11, {255,180,60,255});
            }
        }

        EndDrawing();
    }

    // Unload IBM models on exit so GPU doesn't kill itself
    if (args.ibmMode && ibmLoaded) {
        UnloadModel(ibmSmall);
        UnloadModel(ibmMedium);
        UnloadModel(ibmLarge);
    }

    CloseWindow();
    return 0; //returns 0
}
