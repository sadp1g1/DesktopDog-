#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <vector>

namespace config {
constexpr double walkSpeed = 45;
constexpr double runSpeed = 190;
constexpr double gravity = 1800;
constexpr double taskbarSnapDistance = 40;
constexpr int spriteW = 60;
constexpr int spriteH = 36;
constexpr int padX = 8;
constexpr int padTop = 32;
constexpr int canvasW = spriteW + padX * 2;
constexpr int canvasH = spriteH + padTop;
}

struct Color { char symbol; uint32_t rgb; };
struct Palette { const Color* colors; int count; };
struct Layer { int x, y, w, h; const char* pixels; };
enum class Neck { collar, bandana, ribbon };
struct Frame { const Layer* body; const Layer* head; const Layer* bareHead; int headX, headY; bool showsNeck; };
struct Animation { const Frame* frames; int count; };
struct Dog {
    const wchar_t* name;
    Palette palette;
    const Layer* necks[3];
    const Layer* straps;
    int hatY;
    Animation sit, pant, blink, happy, sleep, walk, run, held;
};
struct Hat {
    const wchar_t* name;
    const Layer* layers[2];
    int layerCount;
    Palette palette;
    Neck neck;
    bool hidesEars;
};

static const Layer dachshundHeadOpen = {-8, 0, 24, 16,
    ".....kkkkkkkk..........."
    "...kkggggggggkk........."
    "..kggggggggggggk........"
    ".kggggggggggiiggk......."
    ".kgkkkkggggihhigk......."
    "kkdddddkgggihuigggkk...."
    "kddddddkgggiuuiggggkkk.."
    "kdddddddkgggiigggggggkbk"
    "kdddddddkgggggwwwwwwwbbk"
    "kdddddddkggwwwwwwwwwwwk."
    "kdddddddkgwwwwwwbbbbbk.."
    "kdddddddkggwwwwwwwwwk..."
    "kddddddkkkkwwwwkkkkk...."
    "kddddddk...kkkk........."
    ".kddddk................."
    "..kkkk.................."};

static const Layer dachshundHeadClosed = {-8, 0, 24, 16,
    ".....kkkkkkkk..........."
    "...kkggggggggkk........."
    "..kggggggggggggk........"
    ".kggggggggggwwggk......."
    ".kgkkkkgggggggggk......."
    "kkdddddkggggggggggkk...."
    "kddddddkgggiggiggggkkk.."
    "kdddddddkgggiigggggggkbk"
    "kdddddddkgggggwwwwwwwbbk"
    "kdddddddkggwwwwwwwwwwwk."
    "kdddddddkgwwwwwwbbbbbk.."
    "kdddddddkggwwwwwwwwwk..."
    "kddddddkkkkwwwwkkkkk...."
    "kddddddk...kkkk........."
    ".kddddk................."
    "..kkkk.................."};

static const Layer dachshundHeadHappy = {-8, 0, 24, 16,
    ".....kkkkkkkk..........."
    "...kkggggggggkk........."
    "..kggggggggggggk........"
    ".kggggggggggwwggk......."
    ".kgkkkkgggggggggk......."
    "kkdddddkggggiiggggkk...."
    "kddddddkgggiggiggggkkk.."
    "kdddddddkggggggggggggkbk"
    "kdddddddkgggggwwwwwwwbbk"
    "kdddddddkggwwwwwwwwwwwk."
    "kdddddddkgwwwwwwbbbbbk.."
    "kdddddddkggwwkppkwwwk..."
    "kddddddkkkkwwkpokkkk...."
    "kddddddk...kkkppk......."
    ".kddddk.......kk........"
    "..kkkk.................."};

static const Layer dachshundHeadPant = {-8, 0, 24, 16,
    ".....kkkkkkkk..........."
    "...kkggggggggkk........."
    "..kggggggggggggk........"
    ".kggggggggggiiggk......."
    ".kgkkkkggggihhigk......."
    "kkdddddkgggihuigggkk...."
    "kddddddkgggiuuiggggkkk.."
    "kdddddddkgggiigggggggkbk"
    "kdddddddkgggggwwwwwwwbbk"
    "kdddddddkggwwwwwwwwwwwk."
    "kdddddddkgwwwwwwbbbbbk.."
    "kdddddddkggwwkppkwwwk..."
    "kddddddkkkkwwkpokkkk...."
    "kddddddk...kkkppk......."
    ".kddddk.......kk........"
    "..kkkk.................."};

static const Layer dachshundCollar = {-6, 11, 15, 6,
    ".kkkkkkkkkkkkk."
    "kccccccccccccck"
    "kcccccckkccccck"
    ".kkkkkkyykkkkk."
    "......kyyk....."
    ".......kk......"};

static const Layer dachshundBandana = {-6, 11, 15, 10,
    ".kkkkkkkkkkkkk."
    "krrrrrrrrrrrrrk"
    "krrrRrrrrRrrrrk"
    ".krrrrrrrrrrrk."
    "..krrrrRrrRrk.."
    "...krRrrrrrk..."
    "....krrrrrk...."
    ".....krrrk....."
    "......krk......"
    ".......k......."};

static const Layer dachshundRibbon = {-3, 12, 9, 8,
    ".kkk.kkk."
    "kvvvkvvvk"
    "kvVvvvVvk"
    ".kkvvvkk."
    ".kvvkvvk."
    ".kvVkVvk."
    "kvvk.kvvk"
    ".kk...kk."};

static const Layer dachshundStraps = {-1, 0, 4, 14,
    ".kk."
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    ".kk."};

static const Layer dachshundBodyWalk0 = {0, 9, 46, 27,
    "..k..........................................."
    ".kgk.........................................."
    ".kgk.........................................."
    "kgggk........................................."
    "kgggk........................................."
    "kgggk........................................."
    "kgggk................................k........"
    "kgggk..............................kkgkk......"
    ".kgggk............................kgggggk....."
    ".kgggk..kkkkkkkkkkkkkkkkkkkkkkkkkkgggggggk...."
    "..kggkkkgggggggggggggggggggggggggkgggggggwk..."
    "..kgkgggggggggggggggggggggggggggkggggggggwwk.."
    "..kkgggggggggggggggggggggggggggggkgggggggwwkk."
    "...kggggggggggggggggggggggggggggggkkkkkkkkkgk."
    "...kgggggggggggggggggggggggggggggggggggggggkwk"
    "..kgggggggggggggggggggggggggggggggggggggwwwwkk"
    "...kggggggggggggggggggggggggggggggggggggwwwkwk"
    "...kggggggggggggggggggggggggggggggggggggwwwwk."
    "...kkggggkggggggggggggggggggggggggggggkggggkkk"
    "....kggggkggggggggggggggggggggggggggggkggggkdk"
    "....kggggkggggggggggggggggggggggggggggkggggkdk"
    "....kggggkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkggggkdk"
    "....kggggkdddk........................kggggkdk"
    "....kggggkwwwk........................kggggkwk"
    "....kwwwwkwwk.........................kwwwwkk."
    ".....kwwk.kk...........................kwwkk.."
    "......kk................................kk...."};

static const Layer dachshundBodyWalk1 = {1, 8, 45, 28,
    "....k........................................"
    "...kgk......................................."
    "..kggk......................................."
    "..kggk......................................."
    ".kggk........................................"
    ".kggk........................................"
    "kgggk........................................"
    "kgggk...............................k........"
    ".kgggk............................kkgkk......"
    ".kgggk.kkkkkkkkkkkkkkkkkkkkkkkkkkkgggggk....."
    ".kggkkkgggggggggggggggggggggggggkgggggggkk..."
    ".kgkggggggggggggggggggggggggggggkgggggggwkk.."
    "..kggggggggggggggggggggggggggggkggggggggwwkk."
    "..kgggggggggggggggggggggggggggggkkkkkkkkkkgk."
    "..kgggggggggggggggggggggggggggggggggggggggkwk"
    ".kgggggggggggggggggggggggggggggggggggggwwwwkk"
    "..kggggggggggggggggggggggggggggggggggggwwwkwk"
    "..kggggggggggggggggggggggggggggggggggggwwwwk."
    ".kggggkggggggggggggggggggggggggggggggggkggggk"
    ".kggggkggggggggggggggggggggggggggggggggkggggk"
    ".kggggkggggggggggggggggggggggggggggggggkggggk"
    ".kggggkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkggggk"
    ".kggggk..kddddk......................kdkggggk"
    ".kggggk..kddddk......................kdkggggk"
    ".kggggk..kddddk......................kdkggggk"
    ".kwwwwk..kwwwwk......................kwkwwwwk"
    "..kwwk....kwwk........................kwkwwk."
    "...kk......kk..........................kkkk.."};

static const Layer dachshundBodyWalk2 = {0, 9, 46, 27,
    "..k..........................................."
    ".kgk.........................................."
    ".kgk.........................................."
    "kgggk........................................."
    "kgggk........................................."
    "kgggk........................................."
    "kgggk................................k........"
    "kgggk..............................kkgkk......"
    ".kgggk............................kgggggk....."
    ".kgggk..kkkkkkkkkkkkkkkkkkkkkkkkkkgggggggk...."
    "..kggkkkgggggggggggggggggggggggggkgggggggwk..."
    "..kgkgggggggggggggggggggggggggggkggggggggwwk.."
    "..kkgggggggggggggggggggggggggggggkgggggggwwkk."
    "...kggggggggggggggggggggggggggggggkkkkkkkkkgk."
    "...kgggggggggggggggggggggggggggggggggggggggkwk"
    "..kgggggggggggggggggggggggggggggggggggggwwwwkk"
    "...kggggggggggggggggggggggggggggggggggggwwwkwk"
    "...kggggggggggggggggggggggggggggggggggggwwwwk."
    "...kkggggkggggggggggggggggggggggggggggkggggkkk"
    "....kggggkggggggggggggggggggggggggggggkggggkdk"
    "....kggggkggggggggggggggggggggggggggggkggggkdk"
    "....kggggkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkggggkdk"
    "....kggggkdddk........................kggggkdk"
    "....kwwwwkdddk........................kwwwwkdk"
    ".....kwwkwwwwk.........................kwwkwwk"
    "......kk.kwwk...........................kkwwk."
    "..........kk..............................kk.."};

static const Layer dachshundBodyWalk3 = {-2, 9, 50, 27,
    ".k................................................"
    "kgk..............................................."
    "kggk.............................................."
    "kggk.............................................."
    ".kggk............................................."
    ".kggk............................................."
    ".kgggk.................................k.........."
    "..kgggk..............................kkgkk........"
    "..kggggk..kkkkkkkkkkkkkkkkkkkkkkkkkkkgggggk......."
    "...kgggkkkgggggggggggggggggggggggggkgggggggkk....."
    "...kggkggggggggggggggggggggggggggggkgggggggwkk...."
    "....kkggggggggggggggggggggggggggggkggggggggwwkk..."
    ".....kgggggggggggggggggggggggggggggkkkkkkkkkkgk..."
    ".....kgggggggggggggggggggggggggggggggggggggggkwk.."
    "....kgggggggggggggggggggggggggggggggggggggwwwwkk.."
    ".....kggggggggggggggggggggggggggggggggggggwwwkwk.."
    ".....kggggggggggggggggggggggggggggggggggggwwwwkdk."
    ".....kggkggggkggggggggggggggggggggggggkggggkwwkddk"
    "......kgkggggkggggggggggggggggggggggggkggggkwkdddk"
    ".......kkggggkggggggggggggggggggggggggkggggkkddddk"
    "........kggggkkkkkkkkkkkkkkkkkkkkkkkkkkggggkkddddk"
    "........kggggk........................kggggkkddddk"
    "........kggggk........................kggggkkddddk"
    "........kggggk........................kggggkkddddk"
    "........kwwwwk........................kwwwwkkwwwwk"
    ".........kwwk..........................kwwk..kwwk."
    "..........kk............................kk....kk.."};

static const Frame dachshundWalkFrames[] = {
    {&dachshundBodyWalk0, &dachshundHeadOpen, &dachshundHeadOpen, 38, 8, true},
    {&dachshundBodyWalk1, &dachshundHeadOpen, &dachshundHeadOpen, 38, 7, true},
    {&dachshundBodyWalk2, &dachshundHeadOpen, &dachshundHeadOpen, 38, 8, true},
    {&dachshundBodyWalk3, &dachshundHeadOpen, &dachshundHeadOpen, 38, 7, true},
};

static const Frame dachshundRunFrames[] = {
    {&dachshundBodyWalk0, &dachshundHeadPant, &dachshundHeadPant, 38, 8, true},
    {&dachshundBodyWalk1, &dachshundHeadPant, &dachshundHeadPant, 38, 7, true},
    {&dachshundBodyWalk2, &dachshundHeadPant, &dachshundHeadPant, 38, 8, true},
    {&dachshundBodyWalk3, &dachshundHeadPant, &dachshundHeadPant, 38, 7, true},
};

static const Layer dachshundBodySit0 = {2, 14, 36, 22,
    "...........................kkkkk...."
    "..........................kgggggk..."
    ".........................kgggggggk.."
    ".......................kkgggwwwwwgk."
    ".....................kkggggwwwwwwwgk"
    "..................kkkggggggwwwwwwwgk"
    ".k.............kkkgggggggggwwwwwwwgk"
    "kgk........kkkkgggggggggggwwwwwwwwwk"
    "kggk.....kkgggggggggggggggwwwwwwwwwk"
    "kggk....kgggggggggggggggggwwwwwwwwwk"
    ".kggk..kggggggggggggggggggwwwwwwwwwk"
    ".kggk.kgggggggggggggggggggwwwwwwwwwk"
    ".kgggkkgggggggggdddggggggkggkwwkggkk"
    "..kgggkggggggggggggdggggkggggkkggggk"
    "..kggkggggggggggggggdgggkggggkkggggk"
    "...kggkgggggggggggggggggkggggkkggggk"
    "...kggkggggggggggggggdggkggggkkggggk"
    "....kgkgggggggggkkkkkkggkggggkkggggk"
    ".....kgkgggggggkwwwwwwkgkggggkkggggk"
    ".....kggkgggggkwwwwwwwwkkwwwwkkwwwwk"
    "......kkkkkggggkwwwwwwkggkwwkggkwwk."
    "...........kkkkkkkkkkkkkkkkkkkkkkk.."};

static const Layer dachshundBodySit1 = {4, 14, 34, 22,
    ".........................kkkkk...."
    "........................kgggggk..."
    ".......................kgggggggk.."
    ".....................kkgggwwwwwgk."
    "...................kkggggwwwwwwwgk"
    "..k.............kkkggggggwwwwwwwgk"
    ".kgk.........kkkgggggggggwwwwwwwgk"
    ".kgk.....kkkkgggggggggggwwwwwwwwwk"
    "kgggk..kkgggggggggggggggwwwwwwwwwk"
    "kgggk.kgggggggggggggggggwwwwwwwwwk"
    "kgggkkggggggggggggggggggwwwwwwwwwk"
    "kgggkgggggggggggggggggggwwwwwwwwwk"
    "kgggkgggggggggdddggggggkggkwwkggkk"
    ".kggkggggggggggggdggggkggggkkggggk"
    ".kgkggggggggggggggdgggkggggkkggggk"
    "..kgkgggggggggggggggggkggggkkggggk"
    "..kgkggggggggggggggdggkggggkkggggk"
    "..kgkgggggggggkkkkkkggkggggkkggggk"
    "...kgkgggggggkwwwwwwkgkggggkkggggk"
    "...kggkgggggkwwwwwwwwkkwwwwkkwwwwk"
    "....kkkkkggggkwwwwwwkggkwwkggkwwk."
    ".........kkkkkkkkkkkkkkkkkkkkkkk.."};

static const Layer dachshundBodySit2 = {5, 14, 33, 22,
    "........................kkkkk...."
    ".......................kgggggk..."
    "......................kgggggggk.."
    "....................kkgggwwwwwgk."
    "..................kkggggwwwwwwwgk"
    "....k..........kkkggggggwwwwwwwgk"
    "...kgk......kkkgggggggggwwwwwwwgk"
    "..kggk..kkkkgggggggggggwwwwwwwwwk"
    "..kggkkkgggggggggggggggwwwwwwwwwk"
    ".kggkkgggggggggggggggggwwwwwwwwwk"
    ".kggkggggggggggggggggggwwwwwwwwwk"
    "kggkgggggggggggggggggggwwwwwwwwwk"
    "kggkgggggggggdddggggggkggkwwkggkk"
    ".kgkggggggggggggdggggkggggkkggggk"
    ".kkggggggggggggggdgggkggggkkggggk"
    ".kgkgggggggggggggggggkggggkkggggk"
    ".kgkggggggggggggggdggkggggkkggggk"
    "..kkgggggggggkkkkkkggkggggkkggggk"
    "..kgkgggggggkwwwwwwkgkggggkkggggk"
    "..kggkgggggkwwwwwwwwkkwwwwkkwwwwk"
    "...kkkkkggggkwwwwwwkggkwwkggkwwk."
    "........kkkkkkkkkkkkkkkkkkkkkkk.."};

static const Frame dachshundSitFrames[] = {
    {&dachshundBodySit0, &dachshundHeadOpen, &dachshundHeadOpen, 32, 5, true},
    {&dachshundBodySit1, &dachshundHeadOpen, &dachshundHeadOpen, 32, 5, true},
    {&dachshundBodySit2, &dachshundHeadOpen, &dachshundHeadOpen, 32, 5, true},
    {&dachshundBodySit1, &dachshundHeadOpen, &dachshundHeadOpen, 32, 5, true},
};

static const Frame dachshundPantFrames[] = {
    {&dachshundBodySit0, &dachshundHeadPant, &dachshundHeadPant, 32, 5, true},
    {&dachshundBodySit1, &dachshundHeadPant, &dachshundHeadPant, 32, 5, true},
    {&dachshundBodySit2, &dachshundHeadPant, &dachshundHeadPant, 32, 5, true},
    {&dachshundBodySit1, &dachshundHeadPant, &dachshundHeadPant, 32, 5, true},
};

static const Frame dachshundBlinkFrames[] = {
    {&dachshundBodySit1, &dachshundHeadClosed, &dachshundHeadClosed, 32, 5, true},
};

static const Frame dachshundHappyFrames[] = {
    {&dachshundBodySit0, &dachshundHeadHappy, &dachshundHeadHappy, 32, 5, true},
    {&dachshundBodySit1, &dachshundHeadHappy, &dachshundHeadHappy, 32, 5, true},
    {&dachshundBodySit2, &dachshundHeadHappy, &dachshundHeadHappy, 32, 5, true},
    {&dachshundBodySit1, &dachshundHeadHappy, &dachshundHeadHappy, 32, 5, true},
};

static const Layer dachshundBodySleep0 = {1, 25, 52, 11,
    "........kkkkkkkkkkkkkkkkkkkkkkkkkkk................."
    "......kkgggggggggggggggggggggggggggkk..............."
    ".....kgggggggggggggggggggggggggggggggk.............."
    "....kgggggdddddgggggggggggggggggggggggk............."
    ".k..kgggddgggggddgggggggggggggggggggggk............."
    "kgkkggggdgggggggdggggggggggggggggggggggk............"
    "kggkkggdgggggggggdggggggggggggggggggggkkkkkkkkkkkk.."
    "kgggkggdgggggggggdgggggggggggggggggggkwwwwwwwwwwwwk."
    "kggggkgdgggggggggdggggggggggggggggggkwwwwwwwwwwwwwwk"
    ".kggkkkkgggggggggggggggggggggggggggkkkwwwwwwwwwwwwk."
    "..kk....kkkkkkkkkkkkkkkkkkkkkkkkkkk...kkkkkkkkkkkk.."};

static const Layer dachshundBodySleep1 = {1, 24, 52, 12,
    "..........kkkkkkkkkkkkkkkkkkkkkkk..................."
    ".......kkkgggggggggggggggggggggggkkk................"
    "......kgggggggggggggggggggggggggggggk..............."
    ".....kgggggggggggggggggggggggggggggggk.............."
    "....kgggggdddddgggggggggggggggggggggggk............."
    ".k..kgggddgggggddgggggggggggggggggggggk............."
    "kgk.kgggdgggggggdgggggggggggggggggggggk............."
    "kggkkggdgggggggggdggggggggggggggggggggkkkkkkkkkkkk.."
    "kggggkgdgggggggggdgggggggggggggggggggkwwwwwwwwwwwwk."
    "kgggggkdgggggggggdggggggggggggggggggkwwwwwwwwwwwwwwk"
    ".kggkkkkkkgggggggggggggggggggggggkkk.kwwwwwwwwwwwwk."
    "..kk......kkkkkkkkkkkkkkkkkkkkkkk.....kkkkkkkkkkkk.."};

static const Frame dachshundSleepFrames[] = {
    {&dachshundBodySleep0, &dachshundHeadClosed, &dachshundHeadClosed, 35, 18, false},
    {&dachshundBodySleep1, &dachshundHeadClosed, &dachshundHeadClosed, 35, 18, false},
};

static const Layer dachshundBodyHeld0 = {19, 15, 23, 21,
    ".........kkkkk........."
    "......kkkwwwwwkkk......"
    "..k..kggwwwwwwwggk....."
    ".kgkkgggwwwwwwwgggk...."
    ".kgkkgggwwwwwwwgggkk..."
    "kgkgkgggwwwwwwwgggkgk.."
    "kkgggkggwwwwwwwggkgggk."
    "kgggggkgwwwwwwwgkgggggk"
    "kgggggkgwwwwwwwgkgggggk"
    "kgggggkgwwwwwwwgkgggggk"
    "kgggggkgwwwwwwwgkgggggk"
    "kgggggkgwwwwwwwgkgggggk"
    ".kwwwkkgwwwwwwwgkkwwwk."
    "..kwkkgkwwwwwwwkgkkwk.."
    "..kkkgggkwwwwwkgggkk..."
    "...kgggggkgggkgggggk..."
    "...kgggggkgggkgggggk..."
    "...kgggggkkkkkgggggk..."
    "....kwwwk.....kwwwk...."
    ".....kwk.......kwk....."
    "......k.........k......"};

static const Frame dachshundHeldFrames[] = {
    {&dachshundBodyHeld0, &dachshundHeadOpen, &dachshundHeadOpen, 29, 7, true},
};

static const Color dachshundColors[] = {
    {'k', 0x3B1A14}, {'g', 0x934A2B}, {'w', 0xDD9557}, {'d', 0x6B2F1E}, {'q', 0x934A2B},
    {'e', 0xB87443}, {'b', 0x24120F}, {'i', 0x24120F}, {'u', 0x24120F}, {'h', 0xFFFFFF},
    {'p', 0xFF8C9A}, {'o', 0xE56B7D}, {'m', 0x6B2F1E}, {'c', 0x3FA7A0}, {'y', 0xFFD45A},
    {'v', 0x8DA046}, {'V', 0x687A2C}, {'r', 0xE2383F}, {'R', 0xFFE3DA},
};

static const Layer creamHeadOpen = {-9, 0, 25, 18,
    "......kkkkkkkk..........."
    "....kkggggggggkk........."
    "...kggggggggggggk........"
    "..kggggggggggiigggk......"
    "..kdkkkkggggihhigk......."
    ".kdddeddkgggihuigggkk...."
    ".kdeddddkgggiuuiggggkkk.."
    ".kdedddedkgggiigggggggkbk"
    "kddedddedkgggggwwwwwwwbbk"
    "kdeddedddkggwwwwwwwwwwwk."
    "kdeddeddekgwwwwwwbbbbbk.."
    "kddedddedkggwwwwwwwwwk..."
    "kdedddeddkkkwwwwkkkkk...."
    "kdeddeddek..kkkk........."
    "kdedkeddk................"
    ".kedkdek................."
    ".kkdkkk.................."
    "...k....................."};

static const Layer creamHeadClosed = {-9, 0, 25, 18,
    "......kkkkkkkk..........."
    "....kkggggggggkk........."
    "...kggggggggggggk........"
    "..kgggggggggggggggk......"
    "..kdkkkkgggggggggk......."
    ".kdddeddkggggggggggkk...."
    ".kdeddddkgggiggiggggkkk.."
    ".kdedddedkgggiigggggggkbk"
    "kddedddedkgggggwwwwwwwbbk"
    "kdeddedddkggwwwwwwwwwwwk."
    "kdeddeddekgwwwwwwbbbbbk.."
    "kddedddedkggwwwwwwwwwk..."
    "kdedddeddkkkwwwwkkkkk...."
    "kdeddeddek..kkkk........."
    "kdedkeddk................"
    ".kedkdek................."
    ".kkdkkk.................."
    "...k....................."};

static const Layer creamHeadHappy = {-9, 0, 25, 18,
    "......kkkkkkkk..........."
    "....kkggggggggkk........."
    "...kggggggggggggk........"
    "..kgggggggggggggggk......"
    "..kdkkkkgggggggggk......."
    ".kdddeddkggggiiggggkk...."
    ".kdeddddkgggiggiggggkkk.."
    ".kdedddedkggggggggggggkbk"
    "kddedddedkgggggwwwwwwwbbk"
    "kdeddedddkggwwwwwwwwwwwk."
    "kdeddeddekgwwwwwwbbbbbk.."
    "kddedddedkggwwkppkwwwk..."
    "kdedddeddkkkwwkpokkkk...."
    "kdeddeddek..kkkppk......."
    "kdedkeddk......kk........"
    ".kedkdek................."
    ".kkdkkk.................."
    "...k....................."};

static const Layer creamHeadPant = {-9, 0, 25, 18,
    "......kkkkkkkk..........."
    "....kkggggggggkk........."
    "...kggggggggggggk........"
    "..kggggggggggiigggk......"
    "..kdkkkkggggihhigk......."
    ".kdddeddkgggihuigggkk...."
    ".kdeddddkgggiuuiggggkkk.."
    ".kdedddedkgggiigggggggkbk"
    "kddedddedkgggggwwwwwwwbbk"
    "kdeddedddkggwwwwwwwwwwwk."
    "kdeddeddekgwwwwwwbbbbbk.."
    "kddedddedkggwwkppkwwwk..."
    "kdedddeddkkkwwkpokkkk...."
    "kdeddeddek..kkkppk......."
    "kdedkeddk......kk........"
    ".kedkdek................."
    ".kkdkkk.................."
    "...k....................."};

static const Layer creamCollar = {-6, 11, 15, 6,
    ".kkkkkkkkkkkkk."
    "kccccccccccccck"
    "kcccccckkccccck"
    ".kkkkkkyykkkkk."
    "......kyyk....."
    ".......kk......"};

static const Layer creamBandana = {-6, 11, 15, 10,
    ".kkkkkkkkkkkkk."
    "krrrrrrrrrrrrrk"
    "krrrRrrrrRrrrrk"
    ".krrrrrrrrrrrk."
    "..krrrrRrrRrk.."
    "...krRrrrrrk..."
    "....krrrrrk...."
    ".....krrrk....."
    "......krk......"
    ".......k......."};

static const Layer creamRibbon = {-3, 12, 9, 8,
    ".kkk.kkk."
    "kvvvkvvvk"
    "kvVvvvVvk"
    ".kkvvvkk."
    ".kvvkvvk."
    ".kvVkVvk."
    "kvvk.kvvk"
    ".kk...kk."};

static const Layer creamStraps = {-1, 0, 4, 14,
    ".kk."
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    "kVvk"
    ".kk."};

static const Layer creamBodyWalk0 = {-1, 8, 47, 28,
    "...k..........................................."
    "..kgk.........................................."
    ".kgggk........................................."
    ".kgggk........................................."
    ".kgggk........................................."
    ".kwggk........................................."
    "kwwgggk........................................"
    "kwwgggk...............................k........"
    "kwwgggk.............................kkgkk......"
    ".kwggggk...........................kgggggk....."
    ".kwggggk.kkkkkkkkkkkkkkkkkkkkkkkkkkgggggggk...."
    "..kgggkkkgggggggggggggggggggggggggkgggggggwk..."
    "...kgkgggggggggggggggggggggggggggkggggggggwwk.."
    "...kkgggggggggggggggggggggggggggggkgggggggwwkk."
    "....kggggggggggggggggggggggggggggggkkkkkkkkkgk."
    "....kgggggggggggggggggggggggggggggggggggggggkwk"
    "...kgggggggggggggggggggggggggggggggggggggwwwwkk"
    "....kggggggggggggggggggggggggggggggggggggwwwkwk"
    "....kggggggggggggggggggggggggggggggggggggwwwwk."
    "....kkggggkggwwggwwggwwggwwggwwggwwggwwkggggkkk"
    ".....kggggkwwwwwwwwwwwwwwwwwwwwwwwwwwwwkggggkdk"
    ".....kggggkwwwwwwwwwwwwwwwwwwwwwwwwwwwwkggggkdk"
    ".....kggggkkkwwkkwwkkwwkkwwkkwwkkwwkkwwkggggkdk"
    ".....kggggkddkk..kk..kk..kk..kk..kk..kkkggggkdk"
    ".....kggggkwwwk........................kggggkwk"
    ".....kwwwwkwwk.........................kwwwwkk."
    "......kwwk.kk...........................kwwkk.."
    ".......kk................................kk...."};

static const Layer creamBodyWalk1 = {0, 7, 46, 29,
    ".....k........................................"
    "....kgk......................................."
    "...kgggk......................................"
    "..kgggk......................................."
    "..kgggk......................................."
    ".kwgggk......................................."
    "kwwgggk......................................."
    "kwwgggk......................................."
    "kwwgggk..............................k........"
    ".kwgggk............................kkgkk......"
    ".kwgggk.kkkkkkkkkkkkkkkkkkkkkkkkkkkgggggk....."
    ".kwggkkkgggggggggggggggggggggggggkgggggggkk..."
    "..kgkggggggggggggggggggggggggggggkgggggggwkk.."
    "..kkggggggggggggggggggggggggggggkggggggggwwkk."
    "...kgggggggggggggggggggggggggggggkkkkkkkkkkgk."
    "...kgggggggggggggggggggggggggggggggggggggggkwk"
    "..kgggggggggggggggggggggggggggggggggggggwwwwkk"
    "...kggggggggggggggggggggggggggggggggggggwwwkwk"
    "...kggggggggggggggggggggggggggggggggggggwwwwk."
    "..kggggkwwggwwggwwggwwggwwggwwggwwggwwggkggggk"
    "..kggggkwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwkggggk"
    "..kggggkwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwkggggk"
    "..kggggkwwkkwwkkwwkkwwkkwwkkwwkkwwkkwwkkkggggk"
    "..kggggkkkkdkkdkkk..kk..kk..kk..kk..kkkdkggggk"
    "..kggggk..kddddk......................kdkggggk"
    "..kggggk..kddddk......................kdkggggk"
    "..kwwwwk..kwwwwk......................kwkwwwwk"
    "...kwwk....kwwk........................kwkwwk."
    "....kk......kk..........................kkkk.."};

static const Layer creamBodyWalk2 = {-1, 8, 47, 28,
    "...k..........................................."
    "..kgk.........................................."
    ".kgggk........................................."
    ".kgggk........................................."
    ".kgggk........................................."
    ".kwggk........................................."
    "kwwgggk........................................"
    "kwwgggk...............................k........"
    "kwwgggk.............................kkgkk......"
    ".kwggggk...........................kgggggk....."
    ".kwggggk.kkkkkkkkkkkkkkkkkkkkkkkkkkgggggggk...."
    "..kgggkkkgggggggggggggggggggggggggkgggggggwk..."
    "...kgkgggggggggggggggggggggggggggkggggggggwwk.."
    "...kkgggggggggggggggggggggggggggggkgggggggwwkk."
    "....kggggggggggggggggggggggggggggggkkkkkkkkkgk."
    "....kgggggggggggggggggggggggggggggggggggggggkwk"
    "...kgggggggggggggggggggggggggggggggggggggwwwwkk"
    "....kggggggggggggggggggggggggggggggggggggwwwkwk"
    "....kggggggggggggggggggggggggggggggggggggwwwwk."
    "....kkggggkggwwggwwggwwggwwggwwggwwggwwkggggkkk"
    ".....kggggkwwwwwwwwwwwwwwwwwwwwwwwwwwwwkggggkdk"
    ".....kggggkwwwwwwwwwwwwwwwwwwwwwwwwwwwwkggggkdk"
    ".....kggggkkkwwkkwwkkwwkkwwkkwwkkwwkkwwkggggkdk"
    ".....kggggkddkk..kk..kk..kk..kk..kk..kkkggggkdk"
    ".....kwwwwkdddk........................kwwwwkdk"
    "......kwwkwwwwk.........................kwwkwwk"
    ".......kk.kwwk...........................kkwwk."
    "...........kk..............................kk.."};

static const Layer creamBodyWalk3 = {-3, 8, 51, 28,
    "..k................................................"
    ".kgk..............................................."
    "kgggk.............................................."
    ".kgggk............................................."
    ".kgggk............................................."
    ".kwwggk............................................"
    ".kwwgggk..........................................."
    ".kwwgggk................................k.........."
    ".kwwggggk.............................kkgkk........"
    "..kwggggk..kkkkkkkkkkkkkkkkkkkkkkkkkkkgggggk......."
    "...kggggkkkgggggggggggggggggggggggggkgggggggkk....."
    "....kggkggggggggggggggggggggggggggggkgggggggwkk...."
    ".....kkggggggggggggggggggggggggggggkggggggggwwkk..."
    ".....kkgggggggggggggggggggggggggggggkkkkkkkkkkgk..."
    "......kgggggggggggggggggggggggggggggggggggggggkwk.."
    ".....kgggggggggggggggggggggggggggggggggggggwwwwkk.."
    "......kggggggggggggggggggggggggggggggggggggwwwkwk.."
    "......kggggggggggggggggggggggggggggggggggggwwwwkdk."
    "......kggkggggkwwggwwggwwggwwggwwggwwggkggggkwwkddk"
    ".......kgkggggkwwwwwwwwwwwwwwwwwwwwwwwwkggggkwkdddk"
    "........kkggggkwwwwwwwwwwwwwwwwwwwwwwwwkggggkkddddk"
    ".........kggggkwwkkwwkkwwkkwwkkwwkkwwkkkggggkkddddk"
    ".........kggggkkk..kk..kk..kk..kk..kk..kggggkkddddk"
    ".........kggggk........................kggggkkddddk"
    ".........kggggk........................kggggkkddddk"
    ".........kwwwwk........................kwwwwkkwwwwk"
    "..........kwwk..........................kwwk..kwwk."
    "...........kk............................kk....kk.."};

static const Frame creamWalkFrames[] = {
    {&creamBodyWalk0, &creamHeadOpen, &creamHeadOpen, 38, 8, true},
    {&creamBodyWalk1, &creamHeadOpen, &creamHeadOpen, 38, 7, true},
    {&creamBodyWalk2, &creamHeadOpen, &creamHeadOpen, 38, 8, true},
    {&creamBodyWalk3, &creamHeadOpen, &creamHeadOpen, 38, 7, true},
};

static const Frame creamRunFrames[] = {
    {&creamBodyWalk0, &creamHeadPant, &creamHeadPant, 38, 8, true},
    {&creamBodyWalk1, &creamHeadPant, &creamHeadPant, 38, 7, true},
    {&creamBodyWalk2, &creamHeadPant, &creamHeadPant, 38, 8, true},
    {&creamBodyWalk3, &creamHeadPant, &creamHeadPant, 38, 7, true},
};

static const Layer creamBodySit0 = {1, 14, 37, 22,
    "............................kkkkk...."
    "...........................kgggggk..."
    "..........................kgggggggk.."
    "........................kkgggwwwewgk."
    "......................kkggggwwwwwwwgk"
    "..k................kkkggggggwwwewwwgk"
    ".kgk............kkkgggggggggewwwwewgk"
    "kgggk.......kkkkgggggggggggwwwwwwwwwk"
    ".kgggk....kkgggggggggggggggewwwwewwwk"
    ".kgggk...kgggggggggggggggggwwewwwwewk"
    ".kwwggk.kggggggggggggggggggwwwwwwwwwk"
    ".kwwgggkgggggggggggggggggggwewwwwewwk"
    ".kwwgggkgggggggggdddggggggkggkewkggkk"
    ".kwwgggkggggggggggggdggggkggggkkggggk"
    "..kwggkggggggggggggggdgggkggggkkggggk"
    "...kgggkgggggggggggggggggkggggkkggggk"
    "....kggkggggggggggggggdggkggggkkggggk"
    ".....kgkgggggggggkkkkkkggkggggkkggggk"
    ".....kggkgggggggkwwwwwwkgkggggkkggggk"
    "......kggkgggggkwwwwwwwwkkwwwwkkwwwwk"
    ".......kkkkkggggkwwwwwwkggkwwkggkwwk."
    "............kkkkkkkkkkkkkkkkkkkkkkk.."};

static const Layer creamBodySit1 = {3, 14, 35, 22,
    "..........................kkkkk...."
    ".........................kgggggk..."
    "........................kgggggggk.."
    "......................kkgggwwwewgk."
    "...k................kkggggwwwwwwwgk"
    "..kgk............kkkggggggwwwewwwgk"
    ".kgggk........kkkgggggggggewwwwewgk"
    ".kgggk....kkkkgggggggggggwwwwwwwwwk"
    ".kgggk..kkgggggggggggggggewwwwewwwk"
    ".kwggk.kgggggggggggggggggwwewwwwewk"
    "kwwgggkggggggggggggggggggwwwwwwwwwk"
    "kwwggkgggggggggggggggggggwewwwwewwk"
    "kwwggkgggggggggdddggggggkggkewkggkk"
    ".kwggkggggggggggggdggggkggggkkggggk"
    ".kwgkggggggggggggggdgggkggggkkggggk"
    "..kggkgggggggggggggggggkggggkkggggk"
    "...kgkggggggggggggggdggkggggkkggggk"
    "...kgkgggggggggkkkkkkggkggggkkggggk"
    "....kgkgggggggkwwwwwwkgkggggkkggggk"
    "....kggkgggggkwwwwwwwwkkwwwwkkwwwwk"
    ".....kkkkkggggkwwwwwwkggkwwkggkwwk."
    "..........kkkkkkkkkkkkkkkkkkkkkkk.."};

static const Layer creamBodySit2 = {4, 14, 34, 22,
    ".........................kkkkk...."
    "........................kgggggk..."
    ".......................kgggggggk.."
    ".....................kkgggwwwewgk."
    ".....k.............kkggggwwwwwwwgk"
    "....kgk.........kkkggggggwwwewwwgk"
    "...kgggk.....kkkgggggggggewwwwewgk"
    "..kgggk..kkkkgggggggggggwwwwwwwwwk"
    "..kgggkkkgggggggggggggggewwwwewwwk"
    ".kwgggkgggggggggggggggggwwewwwwewk"
    "kwwggkggggggggggggggggggwwwwwwwwwk"
    "kwwgkgggggggggggggggggggwewwwwewwk"
    "kwwgkgggggggggdddggggggkggkewkggkk"
    ".kwgkggggggggggggdggggkggggkkggggk"
    ".kwkggggggggggggggdgggkggggkkggggk"
    ".kwgkgggggggggggggggggkggggkkggggk"
    "..kgkggggggggggggggdggkggggkkggggk"
    "..kgkgggggggggkkkkkkggkggggkkggggk"
    "...kgkgggggggkwwwwwwkgkggggkkggggk"
    "...kggkgggggkwwwwwwwwkkwwwwkkwwwwk"
    "....kkkkkggggkwwwwwwkggkwwkggkwwk."
    ".........kkkkkkkkkkkkkkkkkkkkkkk.."};

static const Frame creamSitFrames[] = {
    {&creamBodySit0, &creamHeadOpen, &creamHeadOpen, 32, 5, true},
    {&creamBodySit1, &creamHeadOpen, &creamHeadOpen, 32, 5, true},
    {&creamBodySit2, &creamHeadOpen, &creamHeadOpen, 32, 5, true},
    {&creamBodySit1, &creamHeadOpen, &creamHeadOpen, 32, 5, true},
};

static const Frame creamPantFrames[] = {
    {&creamBodySit0, &creamHeadPant, &creamHeadPant, 32, 5, true},
    {&creamBodySit1, &creamHeadPant, &creamHeadPant, 32, 5, true},
    {&creamBodySit2, &creamHeadPant, &creamHeadPant, 32, 5, true},
    {&creamBodySit1, &creamHeadPant, &creamHeadPant, 32, 5, true},
};

static const Frame creamBlinkFrames[] = {
    {&creamBodySit1, &creamHeadClosed, &creamHeadClosed, 32, 5, true},
};

static const Frame creamHappyFrames[] = {
    {&creamBodySit0, &creamHeadHappy, &creamHeadHappy, 32, 5, true},
    {&creamBodySit1, &creamHeadHappy, &creamHeadHappy, 32, 5, true},
    {&creamBodySit2, &creamHeadHappy, &creamHeadHappy, 32, 5, true},
    {&creamBodySit1, &creamHeadHappy, &creamHeadHappy, 32, 5, true},
};

static const Layer creamBodySleep0 = {1, 25, 52, 11,
    "........kkkkkkkkkkkkkkkkkkkkkkkkkkk................."
    "......kkgggggggggggggggggggggggggggkk..............."
    ".....kgggggggggggggggggggggggggggggggk.............."
    "....kgggggdddddgggggggggggggggggggggggk............."
    ".k..kgggddgggggddgggggggggggggggggggggk............."
    "kgkkggggdgggggggdggggggggggggggggggggggk............"
    "kggkkggdgggggggggdggggggggggggggggggggkkkkkkkkkkkk.."
    "kgggkggdgggggggggdgggggggggggggggggggkwwwwwwwwwwwwk."
    "kggggkgdgggggggggdggggggggggggggggggkwwwwwwwwwwwwwwk"
    ".kggkkkkgggggggggggggggggggggggggggkkkwwwwwwwwwwwwk."
    "..kk....kkkkkkkkkkkkkkkkkkkkkkkkkkk...kkkkkkkkkkkk.."};

static const Layer creamBodySleep1 = {1, 24, 52, 12,
    "..........kkkkkkkkkkkkkkkkkkkkkkk..................."
    ".......kkkgggggggggggggggggggggggkkk................"
    "......kgggggggggggggggggggggggggggggk..............."
    ".....kgggggggggggggggggggggggggggggggk.............."
    "....kgggggdddddgggggggggggggggggggggggk............."
    ".k..kgggddgggggddgggggggggggggggggggggk............."
    "kgk.kgggdgggggggdgggggggggggggggggggggk............."
    "kggkkggdgggggggggdggggggggggggggggggggkkkkkkkkkkkk.."
    "kggggkgdgggggggggdgggggggggggggggggggkwwwwwwwwwwwwk."
    "kgggggkdgggggggggdggggggggggggggggggkwwwwwwwwwwwwwwk"
    ".kggkkkkkkgggggggggggggggggggggggkkk.kwwwwwwwwwwwwk."
    "..kk......kkkkkkkkkkkkkkkkkkkkkkk.....kkkkkkkkkkkk.."};

static const Frame creamSleepFrames[] = {
    {&creamBodySleep0, &creamHeadClosed, &creamHeadClosed, 35, 18, false},
    {&creamBodySleep1, &creamHeadClosed, &creamHeadClosed, 35, 18, false},
};

static const Layer creamBodyHeld0 = {18, 15, 24, 21,
    "..........kkkkk........."
    "...k...kkkwwwwwkkk......"
    "..kgk.kggwwwwwwwggk....."
    ".kgggkgggwwwwwwwgggk...."
    ".kggkkgggwwwwwwwgggkk..."
    ".kgkgkgggwwwwwwwgggkgk.."
    ".kkgggkggwwwwwwwggkgggk."
    "kkgggggkgwwwwwwwgkgggggk"
    "kkgggggkgwwwwwwwgkgggggk"
    "kkgggggkgwwwwwwwgkgggggk"
    ".kgggggkgwwwwwwwgkgggggk"
    ".kgggggkgwwwwwwwgkgggggk"
    "..kwwwkkgwwwwwwwgkkwwwk."
    "...kwkkgkwwwwwwwkgkkwk.."
    "...kkkgggkwwwwwkgggkk..."
    "....kgggggkgggkgggggk..."
    "....kgggggkgggkgggggk..."
    "....kgggggkkkkkgggggk..."
    ".....kwwwk.....kwwwk...."
    "......kwk.......kwk....."
    ".......k.........k......"};

static const Frame creamHeldFrames[] = {
    {&creamBodyHeld0, &creamHeadOpen, &creamHeadOpen, 29, 7, true},
};

static const Color creamColors[] = {
    {'k', 0x8A5A38}, {'g', 0xEDC58F}, {'w', 0xFFF0D8}, {'d', 0xF3D5A6}, {'q', 0xEDC58F},
    {'e', 0xD9A96C}, {'b', 0x3A2420}, {'i', 0x1E1614}, {'u', 0x1E1614}, {'h', 0xFFFFFF},
    {'p', 0xFF9AA5}, {'o', 0xE8707F}, {'m', 0xD9A96C}, {'c', 0xE8798F}, {'y', 0xFFD45A},
    {'v', 0x8DA046}, {'V', 0x687A2C}, {'r', 0xE2383F}, {'R', 0xFFE3DA},
};

static const Layer huskyHeadOpen = {-11, 0, 23, 21,
    "...k...............k..."
    "..kgk.............kgk.."
    "..kggk...........kggk.."
    ".kggpgk.........kgpggk."
    ".kgppgk.........kgppgk."
    ".kgpppgkkkkkkkkkgpppgk."
    ".kgppgggggggggggggppgk."
    ".kgggggggggggggggggggk."
    ".kggggggwgggggwggggggk."
    "kgggwwwwwgggggwwwwwgggk"
    "kggwwiiwwwgggwwwiiwwggk"
    "kggwihhiwwgggwwihhiwggk"
    "kgwwihuiwwgggwwihuiwwgk"
    "kwwwiuuiwwwgwwwiuuiwwwk"
    "kwwwwiiwwwbbbwwwiiwwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    ".kwwwwwwwwwbwwwwwwwwwk."
    ".kkwwwwwbwwbwwbwwwwwkk."
    "..kwwwwwwbbwbbwwwwwwk.."
    "...kkwwwwwwwwwwwwwkk..."
    ".....kkkkkkkkkkkkk....."};

static const Layer huskyHeadClosed = {-11, 0, 23, 21,
    "...k...............k..."
    "..kgk.............kgk.."
    "..kggk...........kggk.."
    ".kggpgk.........kgpggk."
    ".kgppgk.........kgppgk."
    ".kgpppgkkkkkkkkkgpppgk."
    ".kgppgggggggggggggppgk."
    ".kgggggggggggggggggggk."
    ".kggggggwgggggwggggggk."
    "kgggwwwwwgggggwwwwwgggk"
    "kggwwwwwwwgggwwwwwwwggk"
    "kggwwwwwwwgggwwwwwwwggk"
    "kgwwwwwwwwgggwwwwwwwwgk"
    "kwwwiwwiwwwgwwwiwwiwwwk"
    "kwwwwiiwwwbbbwwwiiwwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    ".kwwwwwwwwwbwwwwwwwwwk."
    ".kkwwwwwbwwbwwbwwwwwkk."
    "..kwwwwwwbbwbbwwwwwwk.."
    "...kkwwwwwwwwwwwwwkk..."
    ".....kkkkkkkkkkkkk....."};

static const Layer huskyHeadHappy = {-11, 0, 23, 23,
    "...k...............k..."
    "..kgk.............kgk.."
    "..kggk...........kggk.."
    ".kggpgk.........kgpggk."
    ".kgppgk.........kgppgk."
    ".kgpppgkkkkkkkkkgpppgk."
    ".kgppgggggggggggggppgk."
    ".kgggggggggggggggggggk."
    ".kggggggwgggggwggggggk."
    "kgggwwwwwgggggwwwwwgggk"
    "kggwwwwwwwgggwwwwwwwggk"
    "kggwwwwwwwgggwwwwwwwggk"
    "kgwwwiiwwwgggwwwiiwwwgk"
    "kwwwiwwiwwwgwwwiwwiwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    ".kwwwwwwwwwbwwwwwwwwwk."
    ".kkwwwwwbwwbwwbwwwwwkk."
    "..kwwwwwwkpppkwwwwwwk.."
    "...kkwwwwkpopkwwwwkk..."
    ".....kkkkkpopkkkkk....."
    ".........kpppk........."
    "..........kkk.........."};

static const Layer huskyHeadPant = {-11, 0, 23, 23,
    "...k...............k..."
    "..kgk.............kgk.."
    "..kggk...........kggk.."
    ".kggpgk.........kgpggk."
    ".kgppgk.........kgppgk."
    ".kgpppgkkkkkkkkkgpppgk."
    ".kgppgggggggggggggppgk."
    ".kgggggggggggggggggggk."
    ".kggggggwgggggwggggggk."
    "kgggwwwwwgggggwwwwwgggk"
    "kggwwiiwwwgggwwwiiwwggk"
    "kggwihhiwwgggwwihhiwggk"
    "kgwwihuiwwgggwwihuiwwgk"
    "kwwwiuuiwwwgwwwiuuiwwwk"
    "kwwwwiiwwwbbbwwwiiwwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    ".kwwwwwwwwwbwwwwwwwwwk."
    ".kkwwwwwbwwbwwbwwwwwkk."
    "..kwwwwwwkpppkwwwwwwk.."
    "...kkwwwwkpopkwwwwkk..."
    ".....kkkkkpopkkkkk....."
    ".........kpppk........."
    "..........kkk.........."};

static const Layer huskyHeadOpenHat = {-11, 5, 23, 16,
    "......kkkkkkkkkkk......"
    "....kkgggggggggggkk...."
    "..kkgggggggggggggggkk.."
    ".kggggggwgggggwggggggk."
    "kgggwwwwwgggggwwwwwgggk"
    "kggwwiiwwwgggwwwiiwwggk"
    "kggwihhiwwgggwwihhiwggk"
    "kgwwihuiwwgggwwihuiwwgk"
    "kwwwiuuiwwwgwwwiuuiwwwk"
    "kwwwwiiwwwbbbwwwiiwwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    ".kwwwwwwwwwbwwwwwwwwwk."
    ".kkwwwwwbwwbwwbwwwwwkk."
    "..kwwwwwwbbwbbwwwwwwk.."
    "...kkwwwwwwwwwwwwwkk..."
    ".....kkkkkkkkkkkkk....."};

static const Layer huskyHeadClosedHat = {-11, 5, 23, 16,
    "......kkkkkkkkkkk......"
    "....kkgggggggggggkk...."
    "..kkgggggggggggggggkk.."
    ".kggggggwgggggwggggggk."
    "kgggwwwwwgggggwwwwwgggk"
    "kggwwwwwwwgggwwwwwwwggk"
    "kggwwwwwwwgggwwwwwwwggk"
    "kgwwwwwwwwgggwwwwwwwwgk"
    "kwwwiwwiwwwgwwwiwwiwwwk"
    "kwwwwiiwwwbbbwwwiiwwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    ".kwwwwwwwwwbwwwwwwwwwk."
    ".kkwwwwwbwwbwwbwwwwwkk."
    "..kwwwwwwbbwbbwwwwwwk.."
    "...kkwwwwwwwwwwwwwkk..."
    ".....kkkkkkkkkkkkk....."};

static const Layer huskyHeadHappyHat = {-11, 5, 23, 18,
    "......kkkkkkkkkkk......"
    "....kkgggggggggggkk...."
    "..kkgggggggggggggggkk.."
    ".kggggggwgggggwggggggk."
    "kgggwwwwwgggggwwwwwgggk"
    "kggwwwwwwwgggwwwwwwwggk"
    "kggwwwwwwwgggwwwwwwwggk"
    "kgwwwiiwwwgggwwwiiwwwgk"
    "kwwwiwwiwwwgwwwiwwiwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    ".kwwwwwwwwwbwwwwwwwwwk."
    ".kkwwwwwbwwbwwbwwwwwkk."
    "..kwwwwwwkpppkwwwwwwk.."
    "...kkwwwwkpopkwwwwkk..."
    ".....kkkkkpopkkkkk....."
    ".........kpppk........."
    "..........kkk.........."};

static const Layer huskyHeadPantHat = {-11, 5, 23, 18,
    "......kkkkkkkkkkk......"
    "....kkgggggggggggkk...."
    "..kkgggggggggggggggkk.."
    ".kggggggwgggggwggggggk."
    "kgggwwwwwgggggwwwwwgggk"
    "kggwwiiwwwgggwwwiiwwggk"
    "kggwihhiwwgggwwihhiwggk"
    "kgwwihuiwwgggwwihuiwwgk"
    "kwwwiuuiwwwgwwwiuuiwwwk"
    "kwwwwiiwwwbbbwwwiiwwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    ".kwwwwwwwwwbwwwwwwwwwk."
    ".kkwwwwwbwwbwwbwwwwwkk."
    "..kwwwwwwkpppkwwwwwwk.."
    "...kkwwwwkpopkwwwwkk..."
    ".....kkkkkpopkkkkk....."
    ".........kpppk........."
    "..........kkk.........."};

static const Layer huskyCollar = {-8, 19, 17, 6,
    ".kkkkkkkkkkkkkkk."
    "kccccccccccccccck"
    "kccccccckkcccccck"
    ".kkkkkkkyykkkkkk."
    ".......kyyk......"
    "........kk......."};

static const Layer huskyBandana = {-8, 19, 17, 10,
    ".kkkkkkkkkkkkkkk."
    "krrrrrrrrrrrrrrrk"
    "krrrrRrrrrRrrrrrk"
    ".krrrrrrrrrrrrrk."
    "..krrrrrRrrRrrk.."
    "...krrRrrrrrrk..."
    "....krrrrrrrk...."
    ".....krrrrrk....."
    "......krrrk......"
    ".......kkk......."};

static const Layer huskyRibbon = {-4, 20, 9, 8,
    ".kkk.kkk."
    "kvvvkvvvk"
    "kvVvvvVvk"
    ".kkvvvkk."
    ".kvvkvvk."
    ".kvVkVvk."
    "kvvk.kvvk"
    ".kk...kk."};

static const Layer huskyStraps = {-11, 9, 23, 11,
    "kvV.................Vvk"
    "kvV.................Vvk"
    "kvV.................Vvk"
    "kvV.................Vvk"
    "kvV.................Vvk"
    "kvV.................Vvk"
    "kvV.................Vvk"
    ".kvV...............Vvk."
    ".kvV...............Vvk."
    "..kvV.............Vvk.."
    "...kvV...........Vvk..."};

static const Layer huskyBodyWalk0 = {6, 4, 36, 32,
    "....kkkkkkk........................."
    "..kkwwwwwwwk........................"
    ".kwwwwwwwwwk........................"
    ".kwwwwwwwwwk........................"
    "kwwwwwwwwwk........................."
    "kwwwwwwwkk.........................."
    "kgggggggk..........................."
    "kgggggggk..........................."
    "kgggggggk..........................."
    "kgggggggk..........................."
    "kgggggggk..........................."
    ".kggggggk..kkkkkkkkkkkkkkkkkkk......"
    ".kggggggkkkqqqqqqqqqqqqqqqggggkkk..."
    "..kggggkqqqqqqqqqqqqqqqqqqgggggggk.."
    "...kggkqqqqqqqqqqqqqqqqqqqggggggggk."
    "....kgkqggqqqggqqqggqqqggqggggggggk."
    ".....kkgggggggggggggggggggggggggggk."
    ".....kgggggggggggggggggggggggggggggk"
    ".....kgggggggggggggggggggggggwwwwwwk"
    ".....kgggggggggggggggggggggggwwwwwwk"
    "......kggggggggggggggggggggggwwwwwk."
    "......kgwwwwwwggwwggwwggwwggwwwwwwk."
    "......kkwwwwkwwwwwwwwwwwwwwwkwwwwkkk"
    ".......kwwwwkwwwwwwwwwwwwwwwkwwwwkek"
    ".......kwwwwkwwwwwwwwwwwwwwwkwwwwkek"
    ".......kwwwwkkkkkkkkkkkkkkkkkwwwwkek"
    ".......kwwwwkeeek...........kwwwwkek"
    ".......kwwwwkeeek...........kwwwwkek"
    ".......kwwwwkeeek...........kwwwwkek"
    ".......kwwwwkeek............kwwwwkk."
    "........kwwk.kk..............kwwkk.."
    ".........kk...................kk...."};

static const Layer huskyBodyWalk1 = {7, 3, 35, 33,
    ".....kk............................"
    "...kkwwkkkkk......................."
    "..kwwwwwwwwwk......................"
    "..kwwwwwwwwwk......................"
    ".kwwwwwwwwwwk......................"
    ".kwwwwwwwwkk......................."
    ".kggggggkk........................."
    ".kggggggk.........................."
    ".kggggggk.........................."
    ".kggggggk.........................."
    "kgggggggk.........................."
    ".kggggggk.kkkkkkkkkkkkkkkkkkk......"
    ".kgggggkkkqqqqqqqqqqqqqqqggggkkk..."
    "..kgggkqqqqqqqqqqqqqqqqqqgggggggk.."
    "..kggkqqqqqqqqqqqqqqqqqqqggggggggk."
    "...kgkqggqqqggqqqggqqqggqggggggggk."
    "....kkgggggggggggggggggggggggggggk."
    "....kgggggggggggggggggggggggggggggk"
    "....kgggggggggggggggggggggggwwwwwwk"
    "....kgggggggggggggggggggggggwwwwwwk"
    ".....kggggggggggggggggggggggwwwwwk."
    ".....kwwwggwwggwwggwwggwwggwwwwwwk."
    "....kwwwwkwwwwwwwwwwwwwwwwwwwkwwwwk"
    "....kwwwwkwwwwwwwwwwwwwwwwwwwkwwwwk"
    "....kwwwwkwwwwwwwwwwwwwwwwwwwkwwwwk"
    "....kwwwwkkkkkkkkkkkkkkkkkkkkkwwwwk"
    "....kwwwwk..keeeek.........kekwwwwk"
    "....kwwwwk..keeeek.........kekwwwwk"
    "....kwwwwk..keeeek.........kekwwwwk"
    "....kwwwwk..keeeek.........kekwwwwk"
    "....kwwwwk..keeeek.........kekwwwwk"
    ".....kwwk....keek...........kekwwk."
    "......kk......kk.............kkkk.."};

static const Layer huskyBodyWalk2 = {6, 4, 36, 32,
    "....kkkkkkk........................."
    "..kkwwwwwwwk........................"
    ".kwwwwwwwwwk........................"
    ".kwwwwwwwwwk........................"
    "kwwwwwwwwwk........................."
    "kwwwwwwwkk.........................."
    "kgggggggk..........................."
    "kgggggggk..........................."
    "kgggggggk..........................."
    "kgggggggk..........................."
    "kgggggggk..........................."
    ".kggggggk..kkkkkkkkkkkkkkkkkkk......"
    ".kggggggkkkqqqqqqqqqqqqqqqggggkkk..."
    "..kggggkqqqqqqqqqqqqqqqqqqgggggggk.."
    "...kggkqqqqqqqqqqqqqqqqqqqggggggggk."
    "....kgkqggqqqggqqqggqqqggqggggggggk."
    ".....kkgggggggggggggggggggggggggggk."
    ".....kgggggggggggggggggggggggggggggk"
    ".....kgggggggggggggggggggggggwwwwwwk"
    ".....kgggggggggggggggggggggggwwwwwwk"
    "......kggggggggggggggggggggggwwwwwk."
    "......kgwwwwwwggwwggwwggwwggwwwwwwk."
    "......kkwwwwkwwwwwwwwwwwwwwwkwwwwkkk"
    ".......kwwwwkwwwwwwwwwwwwwwwkwwwwkek"
    ".......kwwwwkwwwwwwwwwwwwwwwkwwwwkek"
    ".......kwwwwkkkkkkkkkkkkkkkkkwwwwkek"
    ".......kwwwwkeeek...........kwwwwkek"
    ".......kwwwwkeeek...........kwwwwkek"
    ".......kwwwwkeeek...........kwwwwkek"
    "........kwwkeeeek............kwwkeek"
    ".........kk.keek..............kkeek."
    ".............kk.................kk.."};

static const Layer huskyBodyWalk3 = {4, 3, 40, 33,
    ".......kkk.............................."
    "....kkkwwwk............................."
    "..kkwwwwwwk............................."
    ".kwwwwwwwwk............................."
    ".kwwwwwwwk.............................."
    "kwwwwwwwk..............................."
    ".kggggggk..............................."
    ".kggggggk..............................."
    ".kggggggk..............................."
    ".kggggggk..............................."
    ".kgggggggk.............................."
    ".kgggggggk...kkkkkkkkkkkkkkkkkkk........"
    "..kgggggggkkkqqqqqqqqqqqqqqqggggkkk....."
    "..kggggggkqqqqqqqqqqqqqqqqqqgggggggk...."
    "...kggggkqqqqqqqqqqqqqqqqqqqggggggggk..."
    "....kkggkqggqqqggqqqggqqqggqggggggggk..."
    "......kgkgggggggggggggggggggggggggggk..."
    ".......kgggggggggggggggggggggggggggggk.."
    ".......kgggggggggggggggggggggggwwwwwwk.."
    ".......kgggggggggggggggggggggggwwwwwwk.."
    "........kggggggggggggggggggggggwwwwwkk.."
    "........kgwwwwwwggwwggwwggwwgwwwwwwwkek."
    "........kwwkwwwwkwwwwwwwwwwwkwwwwkwwkeek"
    ".........kwkwwwwkwwwwwwwwwwwkwwwwkwkeeek"
    "..........kkwwwwkwwwwwwwwwwwkwwwwkkeeeek"
    "...........kwwwwkkkkkkkkkkkkkwwwwkkeeeek"
    "...........kwwwwk...........kwwwwkkeeeek"
    "...........kwwwwk...........kwwwwkkeeeek"
    "...........kwwwwk...........kwwwwkkeeeek"
    "...........kwwwwk...........kwwwwkkeeeek"
    "...........kwwwwk...........kwwwwkkeeeek"
    "............kwwk.............kwwk..keek."
    ".............kk...............kk....kk.."};

static const Frame huskyWalkFrames[] = {
    {&huskyBodyWalk0, &huskyHeadOpen, &huskyHeadOpenHat, 40, 6, true},
    {&huskyBodyWalk1, &huskyHeadOpen, &huskyHeadOpenHat, 40, 5, true},
    {&huskyBodyWalk2, &huskyHeadOpen, &huskyHeadOpenHat, 40, 6, true},
    {&huskyBodyWalk3, &huskyHeadOpen, &huskyHeadOpenHat, 40, 5, true},
};

static const Frame huskyRunFrames[] = {
    {&huskyBodyWalk0, &huskyHeadPant, &huskyHeadPantHat, 40, 6, true},
    {&huskyBodyWalk1, &huskyHeadPant, &huskyHeadPantHat, 40, 5, true},
    {&huskyBodyWalk2, &huskyHeadPant, &huskyHeadPantHat, 40, 6, true},
    {&huskyBodyWalk3, &huskyHeadPant, &huskyHeadPantHat, 40, 5, true},
};

static const Layer huskyBodySit0 = {5, 14, 32, 22,
    ".......................kkkkk...."
    ".......kkk............kqqqqqk..."
    "....kkkwwwk..........kqqqqqqqk.."
    "..kkwwwwwwk.........kqqqwwwwwqk."
    ".kwwwwwwwwk........kqqqwwwwwwwqk"
    ".kwwwwwwwk........kqqqgwwwwwwwgk"
    "kwwwwwwwk.......kkqqqggwwwwwwwgk"
    ".kggggggk.....kkqqqqggwwwwwwwwwk"
    ".kggggggk...kkqqqqqgggwwwwwwwwwk"
    ".kggggggk..kqqqqqgggggwwwwwwwwwk"
    ".kggggggk.kqqqqgggggggwwwwwwwwwk"
    ".kgggggggkqqqgggggggggwwwwwwwwwk"
    ".kgggggggkqqggggggdddkwwkwwkwwkk"
    "..kggggggkqgggggggggkwwwwkkwwwwk"
    "..kgggggkqqgggggggggkwwwwkkwwwwk"
    "...kgggggkqgggggggggkwwwwkkwwwwk"
    "....kkgggkggggggggggkwwwwkkwwwwk"
    "......kggkqgggggggkkkwwwwkkwwwwk"
    ".......kggkggggggkwwkwwwwkkwwwwk"
    "........kkgkggggkwwwkwwwwkkwwwwk"
    "..........k.kkgggkwwwkwwkggkwwk."
    "..............kkkkkkkkkkkkkkkk.."};

static const Layer huskyBodySit1 = {7, 14, 30, 22,
    ".....................kkkkk...."
    "....kkkkkkk.........kqqqqqk..."
    "..kkwwwwwwwk.......kqqqqqqqk.."
    ".kwwwwwwwwwk......kqqqwwwwwqk."
    ".kwwwwwwwwwk.....kqqqwwwwwwwqk"
    "kwwwwwwwwwk.....kqqqgwwwwwwwgk"
    "kwwwwwwwkk....kkqqqggwwwwwwwgk"
    "kgggggggk...kkqqqqggwwwwwwwwwk"
    "kgggggggk.kkqqqqqgggwwwwwwwwwk"
    "kgggggggkkqqqqqgggggwwwwwwwwwk"
    "kgggggggkqqqqgggggggwwwwwwwwwk"
    "kggggggkqqqgggggggggwwwwwwwwwk"
    ".kgggggkqqggggggdddkwwkwwkwwkk"
    ".kgggggkqgggggggggkwwwwkkwwwwk"
    "..kgggkqqgggggggggkwwwwkkwwwwk"
    "...kgggkqgggggggggkwwwwkkwwwwk"
    "....kggkggggggggggkwwwwkkwwwwk"
    ".....kgkqgggggggkkkwwwwkkwwwwk"
    ".....kggkggggggkwwkwwwwkkwwwwk"
    "......kkgkggggkwwwkwwwwkkwwwwk"
    "........k.kkgggkwwwkwwkggkwwk."
    "............kkkkkkkkkkkkkkkk.."};

static const Layer huskyBodySit2 = {8, 14, 29, 22,
    "....................kkkkk...."
    ".....kk............kqqqqqk..."
    "...kkwwkkkkk......kqqqqqqqk.."
    "..kwwwwwwwwwk....kqqqwwwwwqk."
    "..kwwwwwwwwwk...kqqqwwwwwwwqk"
    ".kwwwwwwwwwwk..kqqqgwwwwwwwgk"
    ".kwwwwwwwwkk.kkqqqggwwwwwwwgk"
    ".kggggggkk.kkqqqqggwwwwwwwwwk"
    ".kggggggkkkqqqqqgggwwwwwwwwwk"
    ".kggggggkqqqqqgggggwwwwwwwwwk"
    ".kgggggkqqqqgggggggwwwwwwwwwk"
    "kgggggkqqqgggggggggwwwwwwwwwk"
    ".kggggkqqggggggdddkwwkwwkwwkk"
    ".kggggkqgggggggggkwwwwkkwwwwk"
    "..kggkqqgggggggggkwwwwkkwwwwk"
    "..kgggkqgggggggggkwwwwkkwwwwk"
    "...kggkggggggggggkwwwwkkwwwwk"
    "....kgkqgggggggkkkwwwwkkwwwwk"
    ".....kgkggggggkwwkwwwwkkwwwwk"
    "......kgkggggkwwwkwwwwkkwwwwk"
    ".......k.kkgggkwwwkwwkggkwwk."
    "...........kkkkkkkkkkkkkkkk.."};

static const Frame huskySitFrames[] = {
    {&huskyBodySit0, &huskyHeadOpen, &huskyHeadOpenHat, 31, 3, true},
    {&huskyBodySit1, &huskyHeadOpen, &huskyHeadOpenHat, 31, 3, true},
    {&huskyBodySit2, &huskyHeadOpen, &huskyHeadOpenHat, 31, 3, true},
    {&huskyBodySit1, &huskyHeadOpen, &huskyHeadOpenHat, 31, 3, true},
};

static const Frame huskyPantFrames[] = {
    {&huskyBodySit0, &huskyHeadPant, &huskyHeadPantHat, 31, 3, true},
    {&huskyBodySit1, &huskyHeadPant, &huskyHeadPantHat, 31, 3, true},
    {&huskyBodySit2, &huskyHeadPant, &huskyHeadPantHat, 31, 3, true},
    {&huskyBodySit1, &huskyHeadPant, &huskyHeadPantHat, 31, 3, true},
};

static const Frame huskyBlinkFrames[] = {
    {&huskyBodySit1, &huskyHeadClosed, &huskyHeadClosedHat, 31, 3, true},
};

static const Frame huskyHappyFrames[] = {
    {&huskyBodySit0, &huskyHeadHappy, &huskyHeadHappyHat, 31, 3, true},
    {&huskyBodySit1, &huskyHeadHappy, &huskyHeadHappyHat, 31, 3, true},
    {&huskyBodySit2, &huskyHeadHappy, &huskyHeadHappyHat, 31, 3, true},
    {&huskyBodySit1, &huskyHeadHappy, &huskyHeadHappyHat, 31, 3, true},
};

static const Layer huskyBodySleep0 = {8, 22, 45, 14,
    "........kkkkkkkkkkkkkkkkkk..................."
    ".....kkkqqqqqqqqqqqqqqqgggkkk................"
    "....kqqqqqqqqqqqqqqqqqqggggggk..............."
    "...kqqqqqqqqqqqqqqqqqqqgggggggk.............."
    "..kqkqqqqqqqqqqqqqqqqqqggggggggk............."
    "..kkgkgggggggggggggggggggggggggk............."
    "..kgggkggggggggggggggggggggggggk............."
    ".kgggggkkkkkkkgggggggggggggggggk............."
    ".kgggggggggggwkkkkgggggggggggggk............."
    "kggggggggggggwwwwwkgkkkkkkkkgggkkkkkkkkkkkk.."
    "kggggggggggggwwwwwwkwwwwwwwwkwkwwwwwwwwwwwwk."
    "kggggggggggggwwwwwkwwwwwwwwwwkwwwwwwwwwwwwwwk"
    ".kgggggggggggwkkkkwkwwwwwwwwk.kwwwwwwwwwwwwk."
    "..kkkkkkkkkkkkkkkkkkkkkkkkkk...kkkkkkkkkkkk.."};

static const Layer huskyBodySleep1 = {8, 21, 45, 15,
    "........kkkkkkkkkkkkkkkkkk..................."
    ".....kkkqqqqqqqqqqqqqqqgggkkk................"
    "....kqqqqqqqqqqqqqqqqqqggggggk..............."
    "...kqqqqqqqqqqqqqqqqqqqgggggggk.............."
    "..kqqqqqqqqqqqqqqqqqqqqggggggggk............."
    "..kgkggggggggggggggggggggggggggk............."
    "..kkgkgggggggggggggggggggggggggk............."
    ".kkgggkgggggggggggggggggggggggggk............"
    ".kgggggkkkkkkkgggggggggggggggggk............."
    ".kgggggggggggwkkkkgggggggggggggk............."
    "kggggggggggggwwwwwkgkkkkkkkkgggkkkkkkkkkkkk.."
    "kggggggggggggwwwwwwkwwwwwwwwkwkwwwwwwwwwwwwk."
    "kggggggggggggwwwwwkwwwwwwwwwwkwwwwwwwwwwwwwwk"
    ".kgggggggggggwkkkkwkwwwwwwwwk.kwwwwwwwwwwwwk."
    "..kkkkkkkkkkkkkkkkkkkkkkkkkk...kkkkkkkkkkkk.."};

static const Frame huskySleepFrames[] = {
    {&huskyBodySleep0, &huskyHeadClosed, &huskyHeadClosedHat, 37, 14, false},
    {&huskyBodySleep1, &huskyHeadClosed, &huskyHeadClosedHat, 37, 14, false},
};

static const Layer huskyBodyHeld0 = {16, 13, 26, 23,
    "....kkkkkkk..............."
    "..kkwwwwwwwk.............."
    ".kwwwwwwwwwkkkkkk........."
    ".kwwwwwwwkkkwwwwwkkk......"
    "kwwwwwwwkggwwwwwwwggk....."
    "kwwwwwwkgggwwwwwwwgggk...."
    "kgggggkkgggwwwwwwwgggkk..."
    "kggggkwkgggwwwwwwwgggkwk.."
    "kgggkwwwkggwwwwwwwggkwwwk."
    "kggkwwwwwkgwwwwwwwgkwwwwwk"
    "kggkwwwwwkgwwwwwwwgkwwwwwk"
    ".kgkwwwwwkgwwwwwwwgkwwwwwk"
    ".kgkwwwwwkgwwwwwwwgkwwwwwk"
    "..kkwwwwwkgwwwwwwwgkwwwwwk"
    "...kkwwwkwkwwwwwwwkwkwwwk."
    "....kkwkwwwkwwwwwkwwwkwk.."
    ".....kkwwwwwkgggkwwwwwk..."
    ".....kkwwwwwkgggkwwwwwk..."
    "......kwwwwwkkkkkwwwwwk..."
    "......kwwwwwk...kwwwwwk..."
    ".......kwwwk.....kwwwk...."
    "........kwk.......kwk....."
    ".........k.........k......"};

static const Frame huskyHeldFrames[] = {
    {&huskyBodyHeld0, &huskyHeadOpen, &huskyHeadOpenHat, 30, 2, true},
};

static const Color huskyColors[] = {
    {'k', 0x343A48}, {'g', 0x8D97A8}, {'w', 0xFFFFFF}, {'d', 0x6E788A}, {'q', 0x6E788A},
    {'e', 0xC6CEDA}, {'b', 0x23262F}, {'i', 0x23262F}, {'u', 0x4FB6F2}, {'h', 0xFFFFFF},
    {'p', 0xFF9DAA}, {'o', 0xE8788A}, {'m', 0x6E788A}, {'c', 0xD8434E}, {'y', 0xFFD45A},
    {'v', 0x8DA046}, {'V', 0x687A2C}, {'r', 0xE2383F}, {'R', 0xFFE3DA},
};

static const Layer akitaHeadOpen = {-11, 0, 23, 21,
    "....kk...........kk...."
    "...kggk.........kggk..."
    "..kgppgk.......kgppgk.."
    "..kgpppgkkkkkkkgpppgk.."
    ".kggppgggggggggggppggk."
    ".kgggggggggggggggggggk."
    "kgggggggggggggggggggggk"
    "kgggggwwwgggggwwwgggggk"
    "kgggggwwwgggggwwwgggggk"
    "kggggiigggggggggiiggggk"
    "kgggihhigggwgggihhigggk"
    "kgggihuiggwwwggihuigggk"
    "kwwgiuuigwwwwwgiuuigwwk"
    "kwwwwiiwwwwwwwwwiiwwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    ".kwwwwwwwwbbbwwwwwwwwk."
    ".kwwwwwwwwwbwwwwwwwwwk."
    "..kwwwwwbwwbwwbwwwwwk.."
    "...kwwwwwbbwbbwwwwwk..."
    "....kkwwwwwwwwwwwkk...."
    "......kkkkkkkkkkk......"};

static const Layer akitaHeadClosed = {-11, 0, 23, 21,
    "....kk...........kk...."
    "...kggk.........kggk..."
    "..kgppgk.......kgppgk.."
    "..kgpppgkkkkkkkgpppgk.."
    ".kggppgggggggggggppggk."
    ".kgggggggggggggggggggk."
    "kgggggggggggggggggggggk"
    "kgggggwwwgggggwwwgggggk"
    "kgggggwwwgggggwwwgggggk"
    "kgggggggggggggggggggggk"
    "kggggggggggwggggggggggk"
    "kgggggggggwwwgggggggggk"
    "kwwgiggigwwwwwgiggigwwk"
    "kwwwwiiwwwwwwwwwiiwwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    ".kwwwwwwwwbbbwwwwwwwwk."
    ".kwwwwwwwwwbwwwwwwwwwk."
    "..kwwwwwbwwbwwbwwwwwk.."
    "...kwwwwwbbwbbwwwwwk..."
    "....kkwwwwwwwwwwwkk...."
    "......kkkkkkkkkkk......"};

static const Layer akitaHeadHappy = {-11, 0, 23, 23,
    "....kk...........kk...."
    "...kggk.........kggk..."
    "..kgppgk.......kgppgk.."
    "..kgpppgkkkkkkkgpppgk.."
    ".kggppgggggggggggppggk."
    ".kgggggggggggggggggggk."
    "kgggggggggggggggggggggk"
    "kgggggwwwgggggwwwgggggk"
    "kgggggwwwgggggwwwgggggk"
    "kgggggggggggggggggggggk"
    "kggggggggggwggggggggggk"
    "kggggiigggwwwgggiiggggk"
    "kwwgiggigwwwwwgiggigwwk"
    "kwwwwwwwwwwwwwwwwwwwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    ".kwwwwwwwwbbbwwwwwwwwk."
    ".kwwwwwwwwwbwwwwwwwwwk."
    "..kwwwwwbwwbwwbwwwwwk.."
    "...kwwwwwkpppkwwwwwk..."
    "....kkwwwkpopkwwwkk...."
    "......kkkkpopkkkk......"
    ".........kpppk........."
    "..........kkk.........."};

static const Layer akitaHeadPant = {-11, 0, 23, 23,
    "....kk...........kk...."
    "...kggk.........kggk..."
    "..kgppgk.......kgppgk.."
    "..kgpppgkkkkkkkgpppgk.."
    ".kggppgggggggggggppggk."
    ".kgggggggggggggggggggk."
    "kgggggggggggggggggggggk"
    "kgggggwwwgggggwwwgggggk"
    "kgggggwwwgggggwwwgggggk"
    "kggggiigggggggggiiggggk"
    "kgggihhigggwgggihhigggk"
    "kgggihuiggwwwggihuigggk"
    "kwwgiuuigwwwwwgiuuigwwk"
    "kwwwwiiwwwwwwwwwiiwwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    ".kwwwwwwwwbbbwwwwwwwwk."
    ".kwwwwwwwwwbwwwwwwwwwk."
    "..kwwwwwbwwbwwbwwwwwk.."
    "...kwwwwwkpppkwwwwwk..."
    "....kkwwwkpopkwwwkk...."
    "......kkkkpopkkkk......"
    ".........kpppk........."
    "..........kkk.........."};

static const Layer akitaHeadOpenHat = {-11, 3, 23, 18,
    "......kkkkkkkkkkk......"
    "....kkgggggggggggkk...."
    "..kkgggggggggggggggkk.."
    "kgggggggggggggggggggggk"
    "kgggggwwwgggggwwwgggggk"
    "kgggggwwwgggggwwwgggggk"
    "kggggiigggggggggiiggggk"
    "kgggihhigggwgggihhigggk"
    "kgggihuiggwwwggihuigggk"
    "kwwgiuuigwwwwwgiuuigwwk"
    "kwwwwiiwwwwwwwwwiiwwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    ".kwwwwwwwwbbbwwwwwwwwk."
    ".kwwwwwwwwwbwwwwwwwwwk."
    "..kwwwwwbwwbwwbwwwwwk.."
    "...kwwwwwbbwbbwwwwwk..."
    "....kkwwwwwwwwwwwkk...."
    "......kkkkkkkkkkk......"};

static const Layer akitaHeadClosedHat = {-11, 3, 23, 18,
    "......kkkkkkkkkkk......"
    "....kkgggggggggggkk...."
    "..kkgggggggggggggggkk.."
    "kgggggggggggggggggggggk"
    "kgggggwwwgggggwwwgggggk"
    "kgggggwwwgggggwwwgggggk"
    "kgggggggggggggggggggggk"
    "kggggggggggwggggggggggk"
    "kgggggggggwwwgggggggggk"
    "kwwgiggigwwwwwgiggigwwk"
    "kwwwwiiwwwwwwwwwiiwwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    ".kwwwwwwwwbbbwwwwwwwwk."
    ".kwwwwwwwwwbwwwwwwwwwk."
    "..kwwwwwbwwbwwbwwwwwk.."
    "...kwwwwwbbwbbwwwwwk..."
    "....kkwwwwwwwwwwwkk...."
    "......kkkkkkkkkkk......"};

static const Layer akitaHeadHappyHat = {-11, 3, 23, 20,
    "......kkkkkkkkkkk......"
    "....kkgggggggggggkk...."
    "..kkgggggggggggggggkk.."
    "kgggggggggggggggggggggk"
    "kgggggwwwgggggwwwgggggk"
    "kgggggwwwgggggwwwgggggk"
    "kgggggggggggggggggggggk"
    "kggggggggggwggggggggggk"
    "kggggiigggwwwgggiiggggk"
    "kwwgiggigwwwwwgiggigwwk"
    "kwwwwwwwwwwwwwwwwwwwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    ".kwwwwwwwwbbbwwwwwwwwk."
    ".kwwwwwwwwwbwwwwwwwwwk."
    "..kwwwwwbwwbwwbwwwwwk.."
    "...kwwwwwkpppkwwwwwk..."
    "....kkwwwkpopkwwwkk...."
    "......kkkkpopkkkk......"
    ".........kpppk........."
    "..........kkk.........."};

static const Layer akitaHeadPantHat = {-11, 3, 23, 20,
    "......kkkkkkkkkkk......"
    "....kkgggggggggggkk...."
    "..kkgggggggggggggggkk.."
    "kgggggggggggggggggggggk"
    "kgggggwwwgggggwwwgggggk"
    "kgggggwwwgggggwwwgggggk"
    "kggggiigggggggggiiggggk"
    "kgggihhigggwgggihhigggk"
    "kgggihuiggwwwggihuigggk"
    "kwwgiuuigwwwwwgiuuigwwk"
    "kwwwwiiwwwwwwwwwiiwwwwk"
    "kwwwwwwwwwbbbwwwwwwwwwk"
    ".kwwwwwwwwbbbwwwwwwwwk."
    ".kwwwwwwwwwbwwwwwwwwwk."
    "..kwwwwwbwwbwwbwwwwwk.."
    "...kwwwwwkpppkwwwwwk..."
    "....kkwwwkpopkwwwkk...."
    "......kkkkpopkkkk......"
    ".........kpppk........."
    "..........kkk.........."};

static const Layer akitaCollar = {-8, 19, 17, 6,
    ".kkkkkkkkkkkkkkk."
    "kccccccccccccccck"
    "kccccccckkcccccck"
    ".kkkkkkkyykkkkkk."
    ".......kyyk......"
    "........kk......."};

static const Layer akitaBandana = {-8, 19, 17, 10,
    ".kkkkkkkkkkkkkkk."
    "krrrrrrrrrrrrrrrk"
    "krrrrRrrrrRrrrrrk"
    ".krrrrrrrrrrrrrk."
    "..krrrrrRrrRrrk.."
    "...krrRrrrrrrk..."
    "....krrrrrrrk...."
    ".....krrrrrk....."
    "......krrrk......"
    ".......kkk......."};

static const Layer akitaRibbon = {-4, 20, 9, 8,
    ".kkk.kkk."
    "kvvvkvvvk"
    "kvVvvvVvk"
    ".kkvvvkk."
    ".kvvkvvk."
    ".kvVkVvk."
    "kvvk.kvvk"
    ".kk...kk."};

static const Layer akitaStraps = {-11, 9, 23, 11,
    "kvV.................Vvk"
    "kvV.................Vvk"
    "kvV.................Vvk"
    "kvV.................Vvk"
    "kvV.................Vvk"
    "kvV.................Vvk"
    ".kvV...............Vvk."
    ".kvV...............Vvk."
    "..kvV.............Vvk.."
    "...kvV...........Vvk..."
    "....kvV.........Vvk...."};

static const Layer akitaBodyWalk0 = {11, 7, 31, 29,
    ".....kkk......................."
    "...kkgggkk....................."
    "..kgggggggk...................."
    ".kggggwggggk..................."
    ".kgggwwwwggk..................."
    "kgggwwwwwwggk.................."
    "kggwwwgdwwwgk.................."
    "kgggwgddwwwgk.................."
    ".kgggddgwwgkkkkkkkkkkkkkk......"
    ".kgggggwwwgkgggggggggggggkkk..."
    "..kgggggwgkgggggggggggggggggk.."
    ".kgkgggggkgggggggggggggggggggk."
    ".kggkgggkggggggggggggggggggggk."
    ".kgggkgkgggggggggggggggggggggk."
    "kgggggkggggggggggggggggwwwwwwwk"
    "kggggggggggggggggggggggwwwwwwwk"
    "kggggggggggggggggggggggwwwwwwwk"
    ".kgggggggggggggggggggggwwwwwwk."
    ".kgwwwwwgggggggggggggggwwwwwwk."
    ".kkwwwwwkwwwwwwwwwwwwwkwwwwwkkk"
    "..kwwwwwkwwwwwwwwwwwwwkwwwwwkek"
    "..kwwwwwkwwwwwwwwwwwwwkwwwwwkek"
    "..kwwwwwkkkkkkkkkkkkkkkwwwwwkek"
    "..kwwwwwkeeek.........kwwwwwkek"
    "..kwwwwwkeeek.........kwwwwwkek"
    "..kwwwwwkeeek.........kwwwwwkek"
    "..kwwwwwkeek..........kwwwwwkk."
    "...kwwwkkkk............kwwwkk.."
    "....kkk.................kkk...."};

static const Layer akitaBodyWalk1 = {11, 6, 31, 30,
    "......kkk......................"
    "....kkgggkk...................."
    "...kgggggggk..................."
    "..kggggwggggk.................."
    "..kgggwwwwggk.................."
    ".kgggwwwwwwggk................."
    ".kggwwwgdwwwgk................."
    ".kgggwgddwwwgk................."
    ".kggggddgwwgkkkkkkkkkkkkk......"
    ".kggggggwwwgkggggggggggggkkk..."
    "..kggggggwgkggggggggggggggggk.."
    ".kgkgggggkkggggggggggggggggggk."
    ".kggkgggkggggggggggggggggggggk."
    ".kgggkgkgggggggggggggggggggggk."
    "kgggggkggggggggggggggggwwwwwwwk"
    "kggggggggggggggggggggggwwwwwwwk"
    "kggggggggggggggggggggggwwwwwwwk"
    ".kgggggggggggggggggggggwwwwwwk."
    ".kwwwwgggggggggggggggggwwwwwwk."
    "kwwwwwkwwwwwwwwwwwwwwwwwkwwwwwk"
    "kwwwwwkwwwwwwwwwwwwwwwwwkwwwwwk"
    "kwwwwwkwwwwwwwwwwwwwwwwwkwwwwwk"
    "kwwwwwkkkkkkkkkkkkkkkkkkkwwwwwk"
    "kwwwwwk.keeeeek.......kekwwwwwk"
    "kwwwwwk.keeeeek.......kekwwwwwk"
    "kwwwwwk.keeeeek.......kekwwwwwk"
    "kwwwwwk.keeeeek.......kekwwwwwk"
    "kwwwwwk.keeeeek.......kekwwwwwk"
    ".kwwwk...keeek.........kekwwwk."
    "..kkk.....kkk...........kkkkk.."};

static const Layer akitaBodyWalk2 = {11, 7, 31, 29,
    ".....kkk......................."
    "...kkgggkk....................."
    "..kgggggggk...................."
    ".kggggwggggk..................."
    ".kgggwwwwggk..................."
    "kgggwwwwwwggk.................."
    "kggwwwgdwwwgk.................."
    "kgggwgddwwwgk.................."
    ".kgggddgwwgkkkkkkkkkkkkkk......"
    ".kgggggwwwgkgggggggggggggkkk..."
    "..kgggggwgkgggggggggggggggggk.."
    ".kgkgggggkgggggggggggggggggggk."
    ".kggkgggkggggggggggggggggggggk."
    ".kgggkgkgggggggggggggggggggggk."
    "kgggggkggggggggggggggggwwwwwwwk"
    "kggggggggggggggggggggggwwwwwwwk"
    "kggggggggggggggggggggggwwwwwwwk"
    ".kgggggggggggggggggggggwwwwwwk."
    ".kgwwwwwgggggggggggggggwwwwwwk."
    ".kkwwwwwkwwwwwwwwwwwwwkwwwwwkkk"
    "..kwwwwwkwwwwwwwwwwwwwkwwwwwkek"
    "..kwwwwwkwwwwwwwwwwwwwkwwwwwkek"
    "..kwwwwwkkkkkkkkkkkkkkkwwwwwkek"
    "..kwwwwwkeeek.........kwwwwwkek"
    "..kwwwwwkeeek.........kwwwwwkek"
    "..kwwwwwkeeek.........kwwwwwkek"
    "...kwwwkeeeek..........kwwwkeek"
    "....kkkkeeek............kkkeek."
    "........kkk...............kkk.."};

static const Layer akitaBodyWalk3 = {10, 6, 34, 30,
    ".....kkk.........................."
    "...kkgggkk........................"
    "..kgggggggk......................."
    ".kggggwggggk......................"
    ".kgggwwwwggk......................"
    "kgggwwwwwwggk....................."
    "kggwwwgdwwwgk....................."
    "kgggwgddwwwgk....................."
    ".kgggddgwwgkkkkkkkkkkkkkkk........"
    ".kgggggwwwgkggggggggggggggkkk....."
    "..kgggggwgkggggggggggggggggggk...."
    "..kkkgggggkgggggggggggggggggggk..."
    "..kggkgggkggggggggggggggggggggk..."
    "..kgggkgkgggggggggggggggggggggk..."
    ".kgggggkggggggggggggggggwwwwwwwk.."
    ".kggggggggggggggggggggggwwwwwwwk.."
    ".kggggggggggggggggggggggwwwwwwwk.."
    "..kgggggggggggggggggggggwwwwwwkk.."
    "..kgggwwwwwgggggggggggwwwwwwwwkek."
    "..kwwkwwwwwkwwwwwwwwwkwwwwwkwwkeek"
    "...kwkwwwwwkwwwwwwwwwkwwwwwkwkeeek"
    "....kkwwwwwkwwwwwwwwwkwwwwwkkeeeek"
    ".....kwwwwwkkkkkkkkkkkwwwwwkeeeeek"
    ".....kwwwwwk.........kwwwwwkeeeeek"
    ".....kwwwwwk.........kwwwwwkeeeeek"
    ".....kwwwwwk.........kwwwwwkeeeeek"
    ".....kwwwwwk.........kwwwwwkeeeeek"
    ".....kwwwwwk.........kwwwwwkeeeeek"
    "......kwwwk...........kwwwk.keeek."
    ".......kkk.............kkk...kkk.."};

static const Frame akitaWalkFrames[] = {
    {&akitaBodyWalk0, &akitaHeadOpen, &akitaHeadOpenHat, 40, 6, true},
    {&akitaBodyWalk1, &akitaHeadOpen, &akitaHeadOpenHat, 40, 5, true},
    {&akitaBodyWalk2, &akitaHeadOpen, &akitaHeadOpenHat, 40, 6, true},
    {&akitaBodyWalk3, &akitaHeadOpen, &akitaHeadOpenHat, 40, 5, true},
};

static const Frame akitaRunFrames[] = {
    {&akitaBodyWalk0, &akitaHeadPant, &akitaHeadPantHat, 40, 6, true},
    {&akitaBodyWalk1, &akitaHeadPant, &akitaHeadPantHat, 40, 5, true},
    {&akitaBodyWalk2, &akitaHeadPant, &akitaHeadPantHat, 40, 6, true},
    {&akitaBodyWalk3, &akitaHeadPant, &akitaHeadPantHat, 40, 5, true},
};

static const Layer akitaBodySit0 = {7, 14, 30, 22,
    ".....................kkkkk...."
    ".....kkk............kgggggk..."
    "...kkgggkk.........kgggggggk.."
    "..kgggggggk.......kgggwwwwwgk."
    ".kggggwggggk.....kgggwwwwwwwgk"
    ".kgggwwwwggk....kggggwwwwwwwgk"
    "kgggwwwwwwggk.kkgggggwwwwwwwgk"
    "kggwwwgdwwwkkkggggggwwwwwwwwwk"
    "kgggwgddwwkgggggggggwwwwwwwwwk"
    ".kgggddgwkggggggggggwwwwwwwwwk"
    ".kgggggwkgggggggggggwwwwwwwwwk"
    "..kggggkggggggggggggwwwwwwwwwk"
    "...kkgkgggggggggdddkwwkwwkwwkk"
    ".....kkgggggggggggkwwwwkkwwwwk"
    "......kgggggggggggkwwwwkkwwwwk"
    "......kgggggggggggkwwwwkkwwwwk"
    "......kgggggggggggkwwwwkkwwwwk"
    ".......kggggggggkkkwwwwkkwwwwk"
    "........kggggggkwwkwwwwkkwwwwk"
    ".........kggggkwwwkwwwwkkwwwwk"
    "..........kggggkwwwkwwkggkwwk."
    "...........kkkkkkkkkkkkkkkkk.."};

static const Layer akitaBodySit1 = {8, 14, 29, 22,
    "....................kkkkk...."
    ".....kkk...........kgggggk..."
    "...kkgggkk........kgggggggk.."
    "..kgggggggk......kgggwwwwwgk."
    ".kggggwggggk....kgggwwwwwwwgk"
    ".kgggwwwwggk...kggggwwwwwwwgk"
    "kgggwwwwwwggkkkgggggwwwwwwwgk"
    "kggwwwgdwwkkkggggggwwwwwwwwwk"
    "kgggwgddwkgggggggggwwwwwwwwwk"
    ".kgggddgkggggggggggwwwwwwwwwk"
    ".kgggggkgggggggggggwwwwwwwwwk"
    "..kgggkggggggggggggwwwwwwwwwk"
    "...kgkgggggggggdddkwwkwwkwwkk"
    "....kkgggggggggggkwwwwkkwwwwk"
    ".....kgggggggggggkwwwwkkwwwwk"
    ".....kgggggggggggkwwwwkkwwwwk"
    ".....kgggggggggggkwwwwkkwwwwk"
    "......kggggggggkkkwwwwkkwwwwk"
    ".......kggggggkwwkwwwwkkwwwwk"
    "........kggggkwwwkwwwwkkwwwwk"
    ".........kggggkwwwkwwkggkwwk."
    "..........kkkkkkkkkkkkkkkkk.."};

static const Layer akitaBodySit2 = {9, 14, 28, 22,
    "...................kkkkk...."
    ".....kkk..........kgggggk..."
    "...kkgggkk.......kgggggggk.."
    "..kgggggggk.....kgggwwwwwgk."
    ".kggggwggggk...kgggwwwwwwwgk"
    ".kgggwwwwggk..kggggwwwwwwwgk"
    "kgggwwwwwwggkkgggggwwwwwwwgk"
    "kggwwwgdwkkkggggggwwwwwwwwwk"
    "kgggwgddkgggggggggwwwwwwwwwk"
    "kggggddkggggggggggwwwwwwwwwk"
    "kgggggkgggggggggggwwwwwwwwwk"
    ".kgggkggggggggggggwwwwwwwwwk"
    "..kgkgggggggggdddkwwkwwkwwkk"
    "...kkgggggggggggkwwwwkkwwwwk"
    "....kgggggggggggkwwwwkkwwwwk"
    "....kgggggggggggkwwwwkkwwwwk"
    "....kgggggggggggkwwwwkkwwwwk"
    ".....kggggggggkkkwwwwkkwwwwk"
    "......kggggggkwwkwwwwkkwwwwk"
    ".......kggggkwwwkwwwwkkwwwwk"
    "........kggggkwwwkwwkggkwwk."
    ".........kkkkkkkkkkkkkkkkk.."};

static const Frame akitaSitFrames[] = {
    {&akitaBodySit0, &akitaHeadOpen, &akitaHeadOpenHat, 31, 3, true},
    {&akitaBodySit1, &akitaHeadOpen, &akitaHeadOpenHat, 31, 3, true},
    {&akitaBodySit2, &akitaHeadOpen, &akitaHeadOpenHat, 31, 3, true},
    {&akitaBodySit1, &akitaHeadOpen, &akitaHeadOpenHat, 31, 3, true},
};

static const Frame akitaPantFrames[] = {
    {&akitaBodySit0, &akitaHeadPant, &akitaHeadPantHat, 31, 3, true},
    {&akitaBodySit1, &akitaHeadPant, &akitaHeadPantHat, 31, 3, true},
    {&akitaBodySit2, &akitaHeadPant, &akitaHeadPantHat, 31, 3, true},
    {&akitaBodySit1, &akitaHeadPant, &akitaHeadPantHat, 31, 3, true},
};

static const Frame akitaBlinkFrames[] = {
    {&akitaBodySit1, &akitaHeadClosed, &akitaHeadClosedHat, 31, 3, true},
};

static const Frame akitaHappyFrames[] = {
    {&akitaBodySit0, &akitaHeadHappy, &akitaHeadHappyHat, 31, 3, true},
    {&akitaBodySit1, &akitaHeadHappy, &akitaHeadHappyHat, 31, 3, true},
    {&akitaBodySit2, &akitaHeadHappy, &akitaHeadHappyHat, 31, 3, true},
    {&akitaBodySit1, &akitaHeadHappy, &akitaHeadHappyHat, 31, 3, true},
};

static const Layer akitaBodySleep0 = {8, 14, 45, 22,
    ".....kkk....................................."
    "...kkgggkk..................................."
    "..kgggggggk.................................."
    ".kggggwggggk................................."
    ".kgggwwwwggk................................."
    "kgggwwwwwwggk................................"
    "kggwwwgdwwwgk................................"
    "kgggwgddwwwgk................................"
    ".kgggddgwwgkkkkkkkkkkkkkkk..................."
    ".kgggggwwwgkggggggggggggggkkk................"
    "..kgggggwgkggggggggggggggggggk..............."
    "...kgggggkggggggggggggggggggggk.............."
    "..kgkgggkggggggggggggggggggggggk............."
    "..kggkgkgggggggggggggggggggggggk............."
    "..kgggkgdddddggggggggggggggggggk............."
    "..kgggddgggggddggggggggggggggggk............."
    "..kgggdgggggggdggggggggggggggggk............."
    "..kggdgggggggggdggggkkkkkkkkgggkkkkkkkkkkkk.."
    "...kwdwwwwwwwwwdwwwkwwwwwwwwkwkwwwwwwwwwwwwk."
    "....kdwwwwwwwwwdwwkwwwwwwwwwwkwwwwwwwwwwwwwwk"
    ".....kkkwwwwwwwwwwwkwwwwwwwwk.kwwwwwwwwwwwwk."
    "........kkkkkkkkkkkkkkkkkkkk...kkkkkkkkkkkk.."};

static const Layer akitaBodySleep1 = {8, 13, 45, 23,
    ".....kkk....................................."
    "...kkgggkk..................................."
    "..kgggggggk.................................."
    ".kggggwggggk................................."
    ".kgggwwwwggk................................."
    "kgggwwwwwwggk................................"
    "kggwwwgdwwwgk................................"
    "kgggwgddwwwgk................................"
    ".kgggddgwwgkkkkkkkkkkkkkkk..................."
    ".kgggggwwwgkggggggggggggggkkk................"
    "..kgggggwgkggggggggggggggggggk..............."
    "...kgggggkggggggggggggggggggggk.............."
    "..kgkgggkggggggggggggggggggggggk............."
    "..kggkgkgggggggggggggggggggggggk............."
    "..kgggkggggggggggggggggggggggggk............."
    ".kggggggdddddgggggggggggggggggggk............"
    "..kgggddgggggddggggggggggggggggk............."
    "..kgggdgggggggdggggggggggggggggk............."
    "..kggdgggggggggdggggkkkkkkkkgggkkkkkkkkkkkk.."
    "...kwdwwwwwwwwwdwwwkwwwwwwwwkwkwwwwwwwwwwwwk."
    "....kdwwwwwwwwwdwwkwwwwwwwwwwkwwwwwwwwwwwwwwk"
    ".....kkkwwwwwwwwwwwkwwwwwwwwk.kwwwwwwwwwwwwk."
    "........kkkkkkkkkkkkkkkkkkkk...kkkkkkkkkkkk.."};

static const Frame akitaSleepFrames[] = {
    {&akitaBodySleep0, &akitaHeadClosed, &akitaHeadClosedHat, 37, 14, false},
    {&akitaBodySleep1, &akitaHeadClosed, &akitaHeadClosedHat, 37, 14, false},
};

static const Layer akitaBodyHeld0 = {18, 15, 24, 21,
    "..........kkkkk........."
    ".......kkkwwwwwkkk......"
    "......kggwwwwwwwggk....."
    ".....kgggwwwwwwwgggk...."
    "...kkkgggwwwwwwwgggkk..."
    "..kkwkgggwwwwwwwgggkwk.."
    ".kkwwwkggwwwwwwwggkwwwk."
    ".kwwwwwkgwwwwwwwgkwwwwwk"
    "kkwwwwwkgwwwwwwwgkwwwwwk"
    "kkwwwwwkgwwwwwwwgkwwwwwk"
    "kkwwwwwkgwwwwwwwgkwwwwwk"
    ".kwwwwwkgwwwwwwwgkwwwwwk"
    ".kkwwwkwkwwwwwwwkwkwwwk."
    "..kkwkwwwkwwwwwkwwwkwk.."
    "...kkwwwwwkgggkwwwwwk..."
    "....kwwwwwkgggkwwwwwk..."
    "....kwwwwwkkkkkwwwwwk..."
    "....kwwwwwk...kwwwwwk..."
    ".....kwwwk.....kwwwk...."
    "......kwk.......kwk....."
    ".......k.........k......"};

static const Frame akitaHeldFrames[] = {
    {&akitaBodyHeld0, &akitaHeadOpen, &akitaHeadOpenHat, 30, 2, true},
};

static const Color akitaColors[] = {
    {'k', 0x7A4426}, {'g', 0xF0A765}, {'w', 0xFFF8EE}, {'d', 0xD98845}, {'q', 0xF0A765},
    {'e', 0xE6D3C2}, {'b', 0x33201C}, {'i', 0x33201C}, {'u', 0x33201C}, {'h', 0xFFFFFF},
    {'p', 0xFF9AA5}, {'o', 0xE8707F}, {'m', 0xD98845}, {'c', 0x4B7BD1}, {'y', 0xFFD45A},
    {'v', 0x8DA046}, {'V', 0x687A2C}, {'r', 0xE2383F}, {'R', 0xFFE3DA},
};

static const Layer pugHeadOpen = {-12, 0, 25, 19,
    "........kkkkkkkkk........"
    "......kkgggggggggkk......"
    "...kkkgggggggggggggkkk..."
    ".kkmmkggggdddddggggkmmkk."
    "kmmmmkgggggggggggggkmmmmk"
    "kmmmmkgggdddddddgggkmmmmk"
    "kmmmkgggggggggggggggkmmmk"
    "kmmmkiigggggdgggggiikmmmk"
    ".kmmihhiggggmggggihhimmk."
    "..kkihuiggggmggggihuikk.."
    "..kgiuuigggmmmgggiuuigk.."
    "..kggiigggmmmmmgggiiggk.."
    "...kggggmmmbbbmmmggggk..."
    "...kgggmmmmbbbmmmmgggk..."
    "...kggmmmmmmbmmmmmmggk..."
    "....kgmmmbmmbmmbmmmgk...."
    "....kgmmmmbbmbbmmmmgk...."
    ".....kkmmmmmmmmmmmkk....."
    ".......kkkkkkkkkkk......."};

static const Layer pugHeadClosed = {-12, 0, 25, 19,
    "........kkkkkkkkk........"
    "......kkgggggggggkk......"
    "...kkkgggggggggggggkkk..."
    ".kkmmkggggdddddggggkmmkk."
    "kmmmmkgggggggggggggkmmmmk"
    "kmmmmkgggdddddddgggkmmmmk"
    "kmmmkgggggggggggggggkmmmk"
    "kmmmkgggggggdgggggggkmmmk"
    ".kmmkgggggggmgggggggkmmk."
    "..kkggggggggmggggggggkk.."
    "..kgiggigggmmmgggiggigk.."
    "..kggiigggmmmmmgggiiggk.."
    "...kggggmmmbbbmmmggggk..."
    "...kgggmmmmbbbmmmmgggk..."
    "...kggmmmmmmbmmmmmmggk..."
    "....kgmmmbmmbmmbmmmgk...."
    "....kgmmmmbbmbbmmmmgk...."
    ".....kkmmmmmmmmmmmkk....."
    ".......kkkkkkkkkkk......."};

static const Layer pugHeadHappy = {-12, 0, 25, 21,
    "........kkkkkkkkk........"
    "......kkgggggggggkk......"
    "...kkkgggggggggggggkkk..."
    ".kkmmkggggdddddggggkmmkk."
    "kmmmmkgggggggggggggkmmmmk"
    "kmmmmkgggdddddddgggkmmmmk"
    "kmmmkgggggggggggggggkmmmk"
    "kmmmkgggggggdgggggggkmmmk"
    ".kmmkgggggggmgggggggkmmk."
    "..kkgiigggggmgggggiigkk.."
    "..kgiggigggmmmgggiggigk.."
    "..kgggggggmmmmmgggggggk.."
    "...kggggmmmbbbmmmggggk..."
    "...kgggmmmmbbbmmmmgggk..."
    "...kggmmmmmmbmmmmmmggk..."
    "....kgmmmbmmbmmbmmmgk...."
    "....kgmmmmkpppkmmmmgk...."
    ".....kkmmmkpopkmmmkk....."
    ".......kkkkpopkkkk......."
    "..........kpppk.........."
    "...........kkk..........."};

static const Layer pugHeadPant = {-12, 0, 25, 21,
    "........kkkkkkkkk........"
    "......kkgggggggggkk......"
    "...kkkgggggggggggggkkk..."
    ".kkmmkggggdddddggggkmmkk."
    "kmmmmkgggggggggggggkmmmmk"
    "kmmmmkgggdddddddgggkmmmmk"
    "kmmmkgggggggggggggggkmmmk"
    "kmmmkiigggggdgggggiikmmmk"
    ".kmmihhiggggmggggihhimmk."
    "..kkihuiggggmggggihuikk.."
    "..kgiuuigggmmmgggiuuigk.."
    "..kggiigggmmmmmgggiiggk.."
    "...kggggmmmbbbmmmggggk..."
    "...kgggmmmmbbbmmmmgggk..."
    "...kggmmmmmmbmmmmmmggk..."
    "....kgmmmbmmbmmbmmmgk...."
    "....kgmmmmkpppkmmmmgk...."
    ".....kkmmmkpopkmmmkk....."
    ".......kkkkpopkkkk......."
    "..........kpppk.........."
    "...........kkk..........."};

static const Layer pugHeadTilt = {-12, -1, 25, 21,
    "........kk..............."
    "...kk.kkggkkkkk.........."
    ".kkmmkgggggggggkk........"
    "kmmmmkgggggggggggkk......"
    "kmmmmkggggdddddggggk....."
    "kmmmkkgggdgggggggggkkk..."
    "kmmmkgggggdddddggggkmmkk."
    ".kmmiiiggggggggdgggkmmmmk"
    "..kkihhiggggdgggggggmmmmk"
    "..kgihuiggggmgggggiikmmmk"
    "..kgguuiggggmggggihhkmmmk"
    "...kgiiggggmmmgggihuimmk."
    "...kggggmmmmmmmggiuuikk.."
    "...kgggmmmmbbbmgggiiigk.."
    "....kgmmmmmbbbmmmgggggk.."
    "....kgmmmbmmbmmmmmgggk..."
    ".....gmmmmmmbmmmmmmggk..."
    ".....kkmmmbbmbbbmmmggk..."
    ".......kkkmmmmmmmmmgk...."
    "..........kkkkkmmmkkk...."
    "...............kkk......."};

static const Layer pugCollar = {-8, 17, 17, 6,
    ".kkkkkkkkkkkkkkk."
    "kccccccccccccccck"
    "kccccccckkcccccck"
    ".kkkkkkkyykkkkkk."
    ".......kyyk......"
    "........kk......."};

static const Layer pugBandana = {-8, 17, 17, 10,
    ".kkkkkkkkkkkkkkk."
    "krrrrrrrrrrrrrrrk"
    "krrrrRrrrrRrrrrrk"
    ".krrrrrrrrrrrrrk."
    "..krrrrrRrrRrrk.."
    "...krrRrrrrrrk..."
    "....krrrrrrrk...."
    ".....krrrrrk....."
    "......krrrk......"
    ".......kkk......."};

static const Layer pugRibbon = {-4, 18, 9, 8,
    ".kkk.kkk."
    "kvvvkvvvk"
    "kvVvvvVvk"
    ".kkvvvkk."
    ".kvvkvvk."
    ".kvVkVvk."
    "kvvk.kvvk"
    ".kk...kk."};

static const Layer pugStraps = {-10, 9, 21, 9,
    "kvV...............Vvk"
    "kvV...............Vvk"
    "kvV...............Vvk"
    ".kvV.............Vvk."
    ".kvV.............Vvk."
    ".kvV.............Vvk."
    "..kvV...........Vvk.."
    "..kvV...........Vvk.."
    "...kvV.........Vvk..."};

static const Layer pugBodyWalk0 = {12, 13, 30, 23,
    "...kkk........................"
    "..kgggk......................."
    ".kgddggk......................"
    "kgdggdggk....................."
    "kgdgddggkkkkkkkkkkkkkkkk......"
    "kgggggggkgggggggggggggggkkk..."
    ".kgddggkgggggggggggggggggggk.."
    "..kgggkgggggggggggggggggggggk."
    "...kkkggggggggggggggggggggggk."
    "...kggggggggggggggggggggggggk."
    "..kggggggggggggggggggggggggggk"
    "..kggggggggggggggggggggggggggk"
    "...kggggggggggggggggggggggggk."
    "...kggggggggggggggggggggggggk."
    "...kkggggkggggggggggggkggggkkk"
    "....kggggkddddddddddddkggggkdk"
    "....kggggkddddddddddddkggggkdk"
    "....kggggkkkkkkkkkkkkkkggggkdk"
    "....kggggkdddk........kggggkdk"
    "....kggggkdddk........kggggkdk"
    "....kggggkddk.........kggggkk."
    ".....kggk.kk...........kggkk.."
    "......kk................kk...."};

static const Layer pugBodyWalk1 = {13, 12, 29, 24,
    "...kkk......................."
    "..kgggk......................"
    ".kgddggk....................."
    "kgdggdggk...................."
    "kgdgddggkkkkkkkkkkkkkkk......"
    "kgggggggkggggggggggggggkkk..."
    ".kgddggkggggggggggggggggggk.."
    "..kgggkggggggggggggggggggggk."
    "..kkkkgggggggggggggggggggggk."
    "..kggggggggggggggggggggggggk."
    ".kggggggggggggggggggggggggggk"
    ".kggggggggggggggggggggggggggk"
    "..kggggggggggggggggggggggggk."
    "..kggggggggggggggggggggggggk."
    ".kggggkggggggggggggggggkggggk"
    ".kggggkddddddddddddddddkggggk"
    ".kggggkddddddddddddddddkggggk"
    ".kggggkkkkkkkkkkkkkkkkkkggggk"
    ".kggggk..kddddk......kdkggggk"
    ".kggggk..kddddk......kdkggggk"
    ".kggggk..kddddk......kdkggggk"
    ".kggggk..kddddk......kdkggggk"
    "..kggk....kddk........kdkggk."
    "...kk......kk..........kkkk.."};

static const Layer pugBodyWalk2 = {12, 13, 30, 23,
    "...kkk........................"
    "..kgggk......................."
    ".kgddggk......................"
    "kgdggdggk....................."
    "kgdgddggkkkkkkkkkkkkkkkk......"
    "kgggggggkgggggggggggggggkkk..."
    ".kgddggkgggggggggggggggggggk.."
    "..kgggkgggggggggggggggggggggk."
    "...kkkggggggggggggggggggggggk."
    "...kggggggggggggggggggggggggk."
    "..kggggggggggggggggggggggggggk"
    "..kggggggggggggggggggggggggggk"
    "...kggggggggggggggggggggggggk."
    "...kggggggggggggggggggggggggk."
    "...kkggggkggggggggggggkggggkkk"
    "....kggggkddddddddddddkggggkdk"
    "....kggggkddddddddddddkggggkdk"
    "....kggggkkkkkkkkkkkkkkggggkdk"
    "....kggggkdddk........kggggkdk"
    "....kggggkdddk........kggggkdk"
    ".....kggkddddk.........kggkddk"
    "......kk.kddk...........kkddk."
    "..........kk..............kk.."};

static const Layer pugBodyWalk3 = {11, 12, 33, 24,
    "...kkk..........................."
    "..kgggk.........................."
    ".kgddggk........................."
    "kgdggdggk........................"
    "kgdgddggkkkkkkkkkkkkkkkkk........"
    "kgggggggkggggggggggggggggkkk....."
    ".kgddggkggggggggggggggggggggk...."
    "..kgggkggggggggggggggggggggggk..."
    "...kkkgggggggggggggggggggggggk..."
    "....kggggggggggggggggggggggggk..."
    "...kggggggggggggggggggggggggggk.."
    "...kggggggggggggggggggggggggggk.."
    "....kggggggggggggggggggggggggkk.."
    "....kggggggggggggggggggggggggkdk."
    "....kggkggggkggggggggkggggkggkddk"
    ".....kdkggggkddddddddkggggkdkdddk"
    "......kkggggkddddddddkggggkkddddk"
    ".......kggggkkkkkkkkkkggggkkddddk"
    ".......kggggk........kggggkkddddk"
    ".......kggggk........kggggkkddddk"
    ".......kggggk........kggggkkddddk"
    ".......kggggk........kggggkkddddk"
    "........kggk..........kggk..kddk."
    ".........kk............kk....kk.."};

static const Frame pugWalkFrames[] = {
    {&pugBodyWalk0, &pugHeadOpen, &pugHeadOpen, 39, 9, true},
    {&pugBodyWalk1, &pugHeadOpen, &pugHeadOpen, 39, 8, true},
    {&pugBodyWalk2, &pugHeadOpen, &pugHeadOpen, 39, 9, true},
    {&pugBodyWalk3, &pugHeadOpen, &pugHeadOpen, 39, 8, true},
};

static const Frame pugRunFrames[] = {
    {&pugBodyWalk0, &pugHeadPant, &pugHeadPant, 39, 9, true},
    {&pugBodyWalk1, &pugHeadPant, &pugHeadPant, 39, 8, true},
    {&pugBodyWalk2, &pugHeadPant, &pugHeadPant, 39, 9, true},
    {&pugBodyWalk3, &pugHeadPant, &pugHeadPant, 39, 8, true},
};

static const Layer pugBodySit0 = {9, 14, 27, 22,
    "..................kkkkk...."
    ".................kgggggk..."
    "................kgggggggk.."
    "...............kgggggggggk."
    "..............kgggggggggggk"
    ".............kggggggggggggk"
    "............kgggggggggggggk"
    "...kkk....kkggggggggggggggk"
    "..kgggk.kkggggggggggggggggk"
    ".kgddggkggggggggggggggggggk"
    "kgdggdkgggggggggggggggggggk"
    "kgdgddkgggggggggggggggggggk"
    "kggggkggggggggddkggkggkggkk"
    ".kgddkgggggggggkggggkkggggk"
    "..kggkgggggggggkggggkkggggk"
    "...kkkgggggggggkggggkkggggk"
    ".....kgggggggggkggggkkggggk"
    "......kgggggggkkggggkkggggk"
    "......kggggggkgkggggkkggggk"
    ".......kggggkggkggggkkggggk"
    "........kkgggkggkggkkgkggk."
    "..........kkkkkkkkkkkkkkk.."};

static const Layer pugBodySit1 = {10, 14, 26, 22,
    ".................kkkkk...."
    "................kgggggk..."
    "...............kgggggggk.."
    "..............kgggggggggk."
    ".............kgggggggggggk"
    "............kggggggggggggk"
    "...........kgggggggggggggk"
    "...kkk...kkggggggggggggggk"
    "..kgggkkkggggggggggggggggk"
    ".kgddgkggggggggggggggggggk"
    "kgdggkgggggggggggggggggggk"
    "kgdgdkgggggggggggggggggggk"
    "kgggkggggggggddkggkggkggkk"
    ".kgdkgggggggggkggggkkggggk"
    "..kgkgggggggggkggggkkggggk"
    "...kkgggggggggkggggkkggggk"
    "....kgggggggggkggggkkggggk"
    ".....kgggggggkkggggkkggggk"
    ".....kggggggkgkggggkkggggk"
    "......kggggkggkggggkkggggk"
    ".......kkgggkggkggkkgkggk."
    ".........kkkkkkkkkkkkkkk.."};

static const Layer pugBodySit2 = {11, 14, 25, 22,
    "................kkkkk...."
    "...............kgggggk..."
    "..............kgggggggk.."
    ".............kgggggggggk."
    "............kgggggggggggk"
    "...........kggggggggggggk"
    "..........kgggggggggggggk"
    "...kkk..kkggggggggggggggk"
    "..kgggkkggggggggggggggggk"
    ".kgddkggggggggggggggggggk"
    "kgdgkgggggggggggggggggggk"
    "kgdgkgggggggggggggggggggk"
    "kggkggggggggddkggkggkggkk"
    ".kgkgggggggggkggggkkggggk"
    "..kkgggggggggkggggkkggggk"
    "...kgggggggggkggggkkggggk"
    "...kgggggggggkggggkkggggk"
    "....kgggggggkkggggkkggggk"
    "....kggggggkgkggggkkggggk"
    ".....kggggkggkggggkkggggk"
    "......kkgggkggkggkkgkggk."
    "........kkkkkkkkkkkkkkk.."};

static const Frame pugSitFrames[] = {
    {&pugBodySit0, &pugHeadOpen, &pugHeadOpen, 30, 7, true},
    {&pugBodySit1, &pugHeadOpen, &pugHeadOpen, 30, 7, true},
    {&pugBodySit2, &pugHeadOpen, &pugHeadOpen, 30, 7, true},
    {&pugBodySit1, &pugHeadOpen, &pugHeadOpen, 30, 7, true},
};

static const Frame pugPantFrames[] = {
    {&pugBodySit0, &pugHeadTilt, &pugHeadTilt, 30, 7, true},
    {&pugBodySit1, &pugHeadTilt, &pugHeadTilt, 30, 7, true},
    {&pugBodySit2, &pugHeadTilt, &pugHeadTilt, 30, 7, true},
    {&pugBodySit1, &pugHeadTilt, &pugHeadTilt, 30, 7, true},
};

static const Frame pugBlinkFrames[] = {
    {&pugBodySit1, &pugHeadClosed, &pugHeadClosed, 30, 7, true},
};

static const Frame pugHappyFrames[] = {
    {&pugBodySit0, &pugHeadHappy, &pugHeadHappy, 30, 7, true},
    {&pugBodySit1, &pugHeadHappy, &pugHeadHappy, 30, 7, true},
    {&pugBodySit2, &pugHeadHappy, &pugHeadHappy, 30, 7, true},
    {&pugBodySit1, &pugHeadHappy, &pugHeadHappy, 30, 7, true},
};

static const Layer pugBodySleep0 = {12, 19, 40, 17,
    "...kkk.................................."
    "..kgggk................................."
    ".kgddggk................................"
    "kgdggdggk..............................."
    "kgdgddggkkkkkkkkkkkkk..................."
    "kgggggggkggggggggggggkkk................"
    ".kgddggkggggggggggggggggk..............."
    "..kgggkggggggggggggggggggk.............."
    ".kgkkkggggggggggggggggggggk............."
    ".kgggggdddddggggggggggggggk............."
    ".kgggddgggggddggggggggggggk............."
    ".kgggdgggggggdggggggggggggk............."
    ".kggdgggggggggdkkkkkkkkgggkkkkkkkkkkkk.."
    "..kgdgggggggggkggggggggkgkggggggggggggk."
    "...kdggggggggkggggggggggkggggggggggggggk"
    "....kkkdddddddkggggggggk.kggggggggggggk."
    ".......kkkkkkkkkkkkkkkk...kkkkkkkkkkkk.."};

static const Layer pugBodySleep1 = {12, 18, 40, 18,
    "...kkk.................................."
    "..kgggk................................."
    ".kgddggk................................"
    "kgdggdggk..............................."
    "kgdgddggkkkkkkkkkkkkk..................."
    "kgggggggkggggggggggggkkk................"
    ".kgddggkggggggggggggggggk..............."
    "..kgggkggggggggggggggggggk.............."
    ".kgkkkggggggggggggggggggggk............."
    ".kggggggggggggggggggggggggk............."
    ".kgggggdddddggggggggggggggk............."
    ".kgggddgggggddggggggggggggk............."
    ".kgggdgggggggdggggggggggggk............."
    ".kggdgggggggggdkkkkkkkkgggkkkkkkkkkkkk.."
    "..kgdgggggggggkggggggggkgkggggggggggggk."
    "...kdggggggggkggggggggggkggggggggggggggk"
    "....kkkdddddddkggggggggk.kggggggggggggk."
    ".......kkkkkkkkkkkkkkkk...kkkkkkkkkkkk.."};

static const Frame pugSleepFrames[] = {
    {&pugBodySleep0, &pugHeadClosed, &pugHeadClosed, 36, 16, false},
    {&pugBodySleep1, &pugHeadClosed, &pugHeadClosed, 36, 16, false},
};

static const Layer pugBodyHeld0 = {19, 15, 23, 21,
    ".........kkkkk........."
    "......kkkgggggkkk......"
    ".....kgggggggggggk....."
    "....kgggggggggggggk...."
    "...kkgggggggggggggkk..."
    "..kgkgggggggggggggkgk.."
    ".kgggkgggggggggggkgggk."
    "kgggggkgggggggggkgggggk"
    "kgggggkgggggggggkgggggk"
    "kgggggkgggggggggkgggggk"
    "kgggggkgggggggggkgggggk"
    "kgggggkkgggggggkkgggggk"
    ".kgggkggkgggggkggkgggk."
    "..kgkggggkgggkggggkgk.."
    "...kgggggkgggkgggggk..."
    "...kgggggkkkkkgggggk..."
    "...kgggggk...kgggggk..."
    "...kgggggk...kgggggk..."
    "....kgggk.....kgggk...."
    ".....kgk.......kgk....."
    "......k.........k......"};

static const Frame pugHeldFrames[] = {
    {&pugBodyHeld0, &pugHeadOpen, &pugHeadOpen, 30, 4, true},
};

static const Color pugColors[] = {
    {'k', 0x4A3A36}, {'g', 0xF0D9B5}, {'w', 0xF0D9B5}, {'d', 0xD6B78C}, {'q', 0xF0D9B5},
    {'e', 0xD6B78C}, {'b', 0x15110F}, {'i', 0x15110F}, {'u', 0x4A2C1E}, {'h', 0xFFFFFF},
    {'p', 0xFF9AA5}, {'o', 0xE8707F}, {'m', 0x4C403D}, {'c', 0x8E5BC7}, {'y', 0xFFD45A},
    {'v', 0x8DA046}, {'V', 0x687A2C}, {'r', 0xE2383F}, {'R', 0xFFE3DA},
};

static const Layer cowboyHat0 = {-13, -9, 27, 14,
    ".........kkk...kkk........."
    "........kPPPkkkPPPk........"
    ".......kPPPPPSPPPPPk......."
    ".......kLPPPSSSPPPLk......."
    ".......kLPPSSSSSPPLk......."
    "......kPPPPPSSSPPPPPk......"
    "......kPPPPPSPSPPPPPk......"
    ".kk...kPPPPPPPPPPPPPk...kk."
    "kLLk..kDDLDDDLDDDLDDk..kLLk"
    "kLLLkkkDDDDDDDDDDDDDkkkLLLk"
    ".kLLLPPPPPPPPPPPPPPPPPLLLk."
    "..kkPPPPPPPPPPPPPPPPPPPkk.."
    "....kkkkDDDDDDDDDDDkkkk...."
    "........kkkkkkkkkkk........"};

static const Color cowboyColors[] = {
    {'k', 0x5A1E3E}, {'P', 0xF274B0}, {'L', 0xFFA9D2}, {'D', 0xC2437F}, {'S', 0x5A1E3E},
};

static const Layer pirateHat0 = {-13, -8, 27, 13,
    "..........kkkkkkk.........."
    ".......kkkBBBBBBBkkk......."
    ".....kkBBBBBBBBBBBBBkk....."
    "....kBBBWWBBBBBBBWWBBBk...."
    "...kBBBBWWWBBBBBWWWBBBBk..."
    "..kBBBBBBWWWWWWWWWBBBBBBk.."
    ".kBBBBBBWWWBBBBBWWWBBBBBBk."
    "kYBBBBBBWWBBBBBBBWWBBBBBBYk"
    "kYYBBBBBBBBBBBBBBBBBBBBBYYk"
    ".kYYYBBBBBBBBBBBBBBBBBYYYk."
    "..kkYYYYBBBBBBBBBBBYYYYkk.."
    "....kkkYYYYYYYYYYYYYkkk...."
    ".......kkkkkkkkkkkkk......."};

static const Color pirateColors[] = {
    {'k', 0x15141C}, {'B', 0x35323F}, {'W', 0xFFF6E6}, {'Y', 0xF2BC45},
};

static const Layer detectiveHat0 = {-13, -8, 27, 13,
    "...........kkkkk..........."
    ".......kkkkRRRRRkkkk......."
    ".....kkTTCkRRkRRkCTTkk....."
    "....kTTTTCTkkkkkTCTTTTk...."
    "...kCCCCCCCCCCCCCCCCCCCk..."
    "...kTTCTTTCTTTTTCTTTCTTk..."
    "..kTTTCTTTCTTTTTCTTTCTTTk.."
    "..kTTTCTTTCTTTTTCTTTCTTTk.."
    "..kCCCCCCCCCCCCCCCCCCCCCk.."
    "..kkkkkkkkkkkkkkkkkkkkkkk.."
    ".kDDDDDDDDDDDDDDDDDDDDDDDk."
    "kDDkkkkkkkkkkkkkkkkkkkkkDDk"
    ".kk.....................kk."};

static const Color detectiveColors[] = {
    {'k', 0x4A3424}, {'T', 0xB98E5E}, {'C', 0x8A6038}, {'D', 0x9C7346}, {'R', 0xD8434E},
};

static const Layer vikingHat0 = {-13, -7, 27, 12,
    ".kk.....................kk."
    "kIIk...................kIIk"
    "kIIk...................kIIk"
    "kIIIk....kkkkkkkkk....kIIIk"
    ".kIIIkkkkMMMMGMMMMkkkkIIIk."
    ".kIIIIIkMMLMMGMMLMMkIIIIIk."
    "..kkIIkMMLMMMGMMMLMMkIIkk.."
    "....kkkMMMMMMGMMMMMMkkk...."
    "......kMMMMMMGMMMMMMk......"
    ".....kGGGGGGGGGGGGGGGk....."
    ".....kGNGGNGGNGGNGGNGk....."
    ".....kkkkkkkkkkkkkkkkk....."};

static const Color vikingColors[] = {
    {'k', 0x3A3540}, {'I', 0xFFF3DA}, {'M', 0xA3AEBE}, {'L', 0xDCE4EE}, {'G', 0xE0A63C},
    {'N', 0xFFE08A},
};

static const Layer propellerHat0 = {-8, -9, 17, 14,
    "..kkkkk...kkkkk.."
    ".kAAAAAkkkAAAAAk."
    "..kkkkk.k.kkkkk.."
    "........k........"
    ".....kkkkkkk....."
    "...kkRRYYGBBkk..."
    "..kRRRYYYGGBBBk.."
    ".kRRRRYYYGGBBBBk."
    ".kRRRYYYYGGGBBBk."
    "kRRRRYYYYGGGBBBBk"
    "kRRRRYYYYGGGBBBBk"
    "kkkkkkkkkkkkkkkkk"
    "kWWWWWWWWWWWWWWWk"
    ".kkkkkkkkkkkkkkk."};

static const Layer propellerHat1 = {-8, -9, 17, 14,
    "......kkkkk......"
    ".....kAAAAAk....."
    "......kkkkk......"
    "........k........"
    ".....kkkkkkk....."
    "...kkRRYYGBBkk..."
    "..kRRRYYYGGBBBk.."
    ".kRRRRYYYGGBBBBk."
    ".kRRRYYYYGGGBBBk."
    "kRRRRYYYYGGGBBBBk"
    "kRRRRYYYYGGGBBBBk"
    "kkkkkkkkkkkkkkkkk"
    "kWWWWWWWWWWWWWWWk"
    ".kkkkkkkkkkkkkkk."};

static const Color propellerColors[] = {
    {'k', 0x2E3350}, {'R', 0xEF5350}, {'Y', 0xFFCB3D}, {'B', 0x4C8DF0}, {'G', 0x55C27A},
    {'W', 0xFFFFFF}, {'A', 0xFF8A3D},
};

static const Layer hotdogHat0 = {-13, -8, 27, 11,
    "......kkkkkkkkkkkkkkk......"
    "...kkkSSSSSSSSSSSSSSSkkk..."
    "..kSSSSMMSSSSMMSSSSMMSSSk.."
    ".kSSSSMSSMSSMSSMSSMSSMSSSk."
    "kSSSMMSSSSMMSSSSMMSSSSMMSSk"
    "kTSSSSSSSSSSSSSSSSSSSSSSSTk"
    "kUkkkkkkkkkkkkkkkkkkkkkkkUk"
    ".kBBLLBBBBBBBBBBBBBBBBBBBk."
    ".kBBBBBBBBBBBBBBBBBBBBBBBk."
    "..kkDDDDDDDDDDDDDDDDDDDkk.."
    "....kkkkkkkkkkkkkkkkkkk...."};

static const Color hotdogColors[] = {
    {'k', 0x6B3420}, {'S', 0xD9563A}, {'T', 0xB8432C}, {'U', 0xB8432C}, {'M', 0xFFD23F},
    {'B', 0xF2B566}, {'L', 0xFFDFA6}, {'D', 0xD8924A},
};

static const Layer mushroomHat0 = {-12, -7, 25, 12,
    ".........kkkkkkk........."
    "......kkkRRRRRRRkkk......"
    "....kkRRRRRWWWRRRRRkk...."
    "...kRWWRRRWWWWWRRRWWRk..."
    "..kRWWWWRRWWWWWRRWWWWRk.."
    ".kRRWWWWRRRWWWRRRWWWWRRk."
    ".kRRRWWRRRRRRRRRRRWWRRRk."
    "kRRRRRRRRRRRRRRRRRRRRRRRk"
    "kWWRRRRWWRRRRRRRWWRRRRWWk"
    "kDWWRRDWWWRRDRRWWWDRRWWDk"
    ".kDDDDDDDDDDDDDDDDDDDDDk."
    "..kkkkkkkkkkkkkkkkkkkkk.."};

static const Color mushroomColors[] = {
    {'k', 0x6A1820}, {'R', 0xE5404A}, {'W', 0xFFF4EA}, {'D', 0xB92B38},
};

static const Layer duckHat0 = {-8, -11, 17, 14,
    "........kkkkk...."
    ".......kYYYYYk..."
    "......kYYYYYYYk.."
    "......kYYYYhbYkkk"
    "......kYYYYbbYOOk"
    ".k....kYYYYYYOOk."
    "kYk...kYYYYYYYk.."
    "kYYkkkkYYYYYYk..."
    "kYYYYYYYYYYYYYk.."
    "kYYYDDDDDYYYYYYk."
    ".kYYYDDDYYYYYYYk."
    ".kDYYYYYYYYYYYDk."
    "..kkDDDDDDDDDkk.."
    "....kkkkkkkkk...."};

static const Color duckColors[] = {
    {'k', 0x8A5A12}, {'Y', 0xFFD83D}, {'D', 0xF0B429}, {'O', 0xFF8A2B}, {'b', 0x2B2320},
    {'h', 0xFFFFFF},
};

static const Layer strawHat0 = {-13, -5, 27, 12,
    "......kkkkkkkkkkkkkkk......"
    ".....kSSTSSSTSTSSSTSSk....."
    ".....kTSSSTSSSSSTSSSTk....."
    ".....kSSTSSSTSTnnnnnnk....."
    ".....kvvvvvvvvnvnvnvvn....."
    ".....kvvvvvvvvnvnvnvvn....."
    "...kkkVVVVVVVVnVnVnVVnkk..."
    "..kSSSTTTTTTTTTnnnnnnSSSk.."
    ".kSTTSSSSTSSSTSSSTSSSSTTSk."
    "kSTSSkkkkkkkkkkkkkkkkkSSTSk"
    "kSSkk.................kkSSk"
    ".kk.....................kk."};

static const Color strawColors[] = {
    {'k', 0x7A5426}, {'S', 0xF2D08A}, {'T', 0xD9AC5C}, {'v', 0x8DA046}, {'V', 0x687A2C},
    {'n', 0x46541C},
};

static const Dog dogs[] = {
    {L"Dachshund", {dachshundColors, 19}, {&dachshundCollar, &dachshundBandana, &dachshundRibbon}, &dachshundStraps, -2,
     {dachshundSitFrames, 4}, {dachshundPantFrames, 4}, {dachshundBlinkFrames, 1}, {dachshundHappyFrames, 4},
     {dachshundSleepFrames, 2}, {dachshundWalkFrames, 4}, {dachshundRunFrames, 4}, {dachshundHeldFrames, 1}},
    {L"Cream Dachshund", {creamColors, 19}, {&creamCollar, &creamBandana, &creamRibbon}, &creamStraps, -2,
     {creamSitFrames, 4}, {creamPantFrames, 4}, {creamBlinkFrames, 1}, {creamHappyFrames, 4},
     {creamSleepFrames, 2}, {creamWalkFrames, 4}, {creamRunFrames, 4}, {creamHeldFrames, 1}},
    {L"Husky", {huskyColors, 19}, {&huskyCollar, &huskyBandana, &huskyRibbon}, &huskyStraps, 4,
     {huskySitFrames, 4}, {huskyPantFrames, 4}, {huskyBlinkFrames, 1}, {huskyHappyFrames, 4},
     {huskySleepFrames, 2}, {huskyWalkFrames, 4}, {huskyRunFrames, 4}, {huskyHeldFrames, 1}},
    {L"Akita", {akitaColors, 19}, {&akitaCollar, &akitaBandana, &akitaRibbon}, &akitaStraps, 2,
     {akitaSitFrames, 4}, {akitaPantFrames, 4}, {akitaBlinkFrames, 1}, {akitaHappyFrames, 4},
     {akitaSleepFrames, 2}, {akitaWalkFrames, 4}, {akitaRunFrames, 4}, {akitaHeldFrames, 1}},
    {L"Pug", {pugColors, 19}, {&pugCollar, &pugBandana, &pugRibbon}, &pugStraps, 0,
     {pugSitFrames, 4}, {pugPantFrames, 4}, {pugBlinkFrames, 1}, {pugHappyFrames, 4},
     {pugSleepFrames, 2}, {pugWalkFrames, 4}, {pugRunFrames, 4}, {pugHeldFrames, 1}},
};
constexpr int dogCount = 5;

static const Hat hats[] = {
    {L"None", {nullptr, nullptr}, 0, {nullptr, 0}, Neck::collar, false},
    {L"Cowboy", {&cowboyHat0, nullptr}, 1, {cowboyColors, 5}, Neck::bandana, true},
    {L"Pirate", {&pirateHat0, nullptr}, 1, {pirateColors, 4}, Neck::collar, true},
    {L"Detective", {&detectiveHat0, nullptr}, 1, {detectiveColors, 5}, Neck::collar, true},
    {L"Viking", {&vikingHat0, nullptr}, 1, {vikingColors, 6}, Neck::collar, true},
    {L"Propeller", {&propellerHat0, &propellerHat1}, 2, {propellerColors, 7}, Neck::collar, true},
    {L"Hot Dog", {&hotdogHat0, nullptr}, 1, {hotdogColors, 8}, Neck::collar, true},
    {L"Mushroom", {&mushroomHat0, nullptr}, 1, {mushroomColors, 4}, Neck::collar, true},
    {L"Rubber Duck", {&duckHat0, nullptr}, 1, {duckColors, 6}, Neck::collar, false},
    {L"Straw", {&strawHat0, nullptr}, 1, {strawColors, 6}, Neck::ribbon, true},
};
constexpr int hatCount = 10;

static const Layer heartLayer = {-3, -6, 7, 6,
    ".HH.HH."
    "HWHHHHH"
    "HHHHHHH"
    ".HHHHH."
    "..HHH.."
    "...H..."};
static const Layer sleepLayer = {-2, -6, 5, 5,
    "ZZZZZ"
    "...Z."
    "..Z.."
    ".Z..."
    "ZZZZZ"};
static const Color symbolColors[] = {{'H', 0xFF5C84}, {'W', 0xFFD3DE}, {'Z', 0x8FB4E8}};

enum class State { sit, happy, sleep, walk, run, held, fall };
enum class Symbol { none, heart, z };

enum Command {
    cmdReturn = 1, cmdCall, cmdSleep, cmdQuit,
    cmdSize = 100, cmdDog = 200, cmdHat = 300
};

constexpr UINT trayMessage = WM_APP + 1;
constexpr UINT_PTR timerId = 1;

static double seconds() {
    static LARGE_INTEGER frequency = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return f; }();
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return double(now.QuadPart) / double(frequency.QuadPart);
}

static double randomBetween(double low, double high) {
    return low + (high - low) * rand() / RAND_MAX;
}

static DWORD loadSetting(const wchar_t* name, DWORD fallback) {
    DWORD value = fallback, size = sizeof(value);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\DesktopDog", name, RRF_RT_REG_DWORD, nullptr, &value, &size);
    return value;
}

static void saveSetting(const wchar_t* name, DWORD value) {
    RegSetKeyValueW(HKEY_CURRENT_USER, L"Software\\DesktopDog", name, REG_DWORD, &value, sizeof(value));
}

struct Canvas {
    std::vector<uint32_t> pixels = std::vector<uint32_t>(config::canvasW * config::canvasH, 0);

    void draw(const Layer& layer, const Palette& palette, int x, int y, double alpha = 1) {
        for (int j = 0; j < layer.h; j++) {
            for (int i = 0; i < layer.w; i++) {
                int px = x + layer.x + i + config::padX;
                int py = y + layer.y + j + config::padTop;
                if (px < 0 || py < 0 || px >= config::canvasW || py >= config::canvasH) continue;
                char symbol = layer.pixels[j * layer.w + i];
                if (symbol == '.') continue;
                for (int c = 0; c < palette.count; c++) {
                    if (palette.colors[c].symbol != symbol) continue;
                    blend(pixels[py * config::canvasW + px], palette.colors[c].rgb, alpha);
                    break;
                }
            }
        }
    }

    static void blend(uint32_t& target, uint32_t rgb, double alpha) {
        uint32_t result = 0;
        uint32_t source = 0xFF000000 | rgb;
        for (int shift = 0; shift < 32; shift += 8) {
            double s = (source >> shift) & 0xFF;
            double t = (target >> shift) & 0xFF;
            result |= uint32_t(s * alpha + t * (1 - alpha) + 0.5) << shift;
        }
        target = result;
    }
};

class Pet {
public:
    void start(HWND handle) {
        window = handle;
        dog = std::min<DWORD>(loadSetting(L"Dog", 0), dogCount - 1);
        hat = std::min<DWORD>(loadSetting(L"Hat", 0), hatCount - 1);
        size = loadSetting(L"Size", 3);
        if (size != 2 && size != 3 && size != 5) size = 3;

        POINT origin = {0, 0};
        dpi = GetDpiForMonitorOrSystem(MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY));
        updateScale();
        RECT area;
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
        x = (area.left + area.right) / 2.0 - width() / 2;
        bottom = area.bottom - 250.0 * dpi / 96;
        change(State::fall);
        present();
    }

    void tick() {
        double now = seconds();
        double dt = std::min(now - lastTick, 0.2);
        lastTick = now;
        stateTime += dt;
        RECT area = currentArea();

        switch (state) {
        case State::walk:
        case State::run: {
            double speed = (state == State::run ? config::runSpeed : config::walkSpeed) * dpi / 96;
            double distance = targetX - x;
            double step = speed * dt;
            facingRight = distance >= 0;
            bottom = area.bottom;
            if (std::abs(distance) <= step) {
                x = targetX;
                change(State::sit, randomBetween(3, 8));
            } else {
                x += distance > 0 ? step : -step;
            }
            break;
        }
        case State::fall:
            fallSpeed += config::gravity * dpi / 96 * dt;
            bottom += fallSpeed * dt;
            if (bottom >= area.bottom) {
                bottom = area.bottom;
                x = clampX(x, area);
                change(State::sit, 2);
                if (runAfterLanding) {
                    runAfterLanding = false;
                    runToMouse();
                }
            }
            break;
        case State::sit:
            settle(area);
            lookAtMouse();
            break;
        case State::sleep:
            settle(area);
            symbol = Symbol::z;
            symbolProgress = std::fmod(stateTime, 2.5) / 2.5;
            break;
        case State::happy:
            settle(area);
            symbolProgress = std::min(stateTime / stateLimit, 1.0);
            break;
        case State::held:
            break;
        }

        if (stateLimit > 0 && stateTime > stateLimit) chooseNextAction(area);
        present();
    }

    void mouseDown() {
        POINT mouse;
        GetCursorPos(&mouse);
        grabStart = mouse;
        grabX = mouse.x - x;
        grabBottom = mouse.y - bottom;
        pressed = true;
        dragged = false;
        SetCapture(window);
    }

    void mouseMove() {
        if (!pressed) return;
        POINT mouse;
        GetCursorPos(&mouse);
        if (!dragged && std::hypot(mouse.x - grabStart.x, mouse.y - grabStart.y) < 4) return;
        if (!dragged) {
            dragged = true;
            runAfterLanding = false;
            change(State::held);
        }
        x = mouse.x - grabX;
        bottom = mouse.y - grabBottom;
        present();
    }

    void mouseUp() {
        if (!pressed) return;
        pressed = false;
        ReleaseCapture();
        if (dragged) drop(); else pet();
    }

    void cancelDrag() {
        if (!pressed) return;
        pressed = false;
        if (dragged) drop();
    }

    void showMenu() {
        HMENU menu = CreatePopupMenu();
        HMENU dogMenu = CreatePopupMenu();
        HMENU hatMenu = CreatePopupMenu();
        HMENU sizes = CreatePopupMenu();
        for (int i = 0; i < dogCount; i++)
            AppendMenuW(dogMenu, MF_STRING | (i == dog ? MF_CHECKED : 0), cmdDog + i, dogs[i].name);
        for (int i = 0; i < hatCount; i++)
            AppendMenuW(hatMenu, MF_STRING | (i == hat ? MF_CHECKED : 0), cmdHat + i, hats[i].name);
        AppendMenuW(sizes, MF_STRING | (size == 2 ? MF_CHECKED : 0), cmdSize + 2, L"Small");
        AppendMenuW(sizes, MF_STRING | (size == 3 ? MF_CHECKED : 0), cmdSize + 3, L"Medium");
        AppendMenuW(sizes, MF_STRING | (size == 5 ? MF_CHECKED : 0), cmdSize + 5, L"Large");

        AppendMenuW(menu, MF_STRING, cmdReturn, L"Return to taskbar");
        AppendMenuW(menu, MF_STRING, cmdCall, L"Call to cursor");
        AppendMenuW(menu, MF_STRING, cmdSleep, L"Sleep / wake up");
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_POPUP, UINT_PTR(dogMenu), L"Dog");
        AppendMenuW(menu, MF_POPUP, UINT_PTR(hatMenu), L"Hat");
        AppendMenuW(menu, MF_POPUP, UINT_PTR(sizes), L"Size");
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, cmdQuit, L"Quit");

        POINT mouse;
        GetCursorPos(&mouse);
        SetForegroundWindow(window);
        int command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON,
                                     mouse.x, mouse.y, 0, window, nullptr);
        PostMessageW(window, WM_NULL, 0, 0);
        DestroyMenu(menu);
        if (command) PostMessageW(window, WM_COMMAND, command, 0);
    }

    void handleCommand(int command) {
        if (command == cmdQuit) {
            DestroyWindow(window);
        } else if (command == cmdReturn) {
            returnToTaskbar();
        } else if (command == cmdCall) {
            runToMouse();
        } else if (command == cmdSleep) {
            if (state == State::fall) return;
            if (state == State::sleep) change(State::sit, 4); else change(State::sleep, 600);
        } else if (command >= cmdHat && command < cmdHat + hatCount) {
            hat = command - cmdHat;
            saveSetting(L"Hat", hat);
            appearanceChanged();
        } else if (command >= cmdDog && command < cmdDog + dogCount) {
            dog = command - cmdDog;
            saveSetting(L"Dog", dog);
            appearanceChanged();
        } else if (command > cmdSize && command < cmdDog) {
            size = command - cmdSize;
            saveSetting(L"Size", size);
            appearanceChanged();
        }
    }

private:
    HWND window = nullptr;
    int dog = 0, hat = 0, size = 3, dpi = 96, scale = 3;
    State state = State::sit;
    double stateTime = 0, stateLimit = 0, lastTick = seconds();
    double x = 0, bottom = 0, targetX = 0, fallSpeed = 0;
    bool facingRight = true, perched = false, runAfterLanding = false;
    bool pressed = false, dragged = false;
    POINT grabStart = {};
    double grabX = 0, grabBottom = 0;
    Symbol symbol = Symbol::none;
    double symbolProgress = 0;

    double width() const { return config::spriteW * scale; }
    double height() const { return config::spriteH * scale; }

    static int GetDpiForMonitorOrSystem(HMONITOR monitor) {
        using Function = HRESULT(WINAPI*)(HMONITOR, int, UINT*, UINT*);
        static Function function = [] {
            HMODULE library = LoadLibraryW(L"shcore.dll");
            return library ? reinterpret_cast<Function>(
                reinterpret_cast<void*>(GetProcAddress(library, "GetDpiForMonitor"))) : nullptr;
        }();
        UINT dpiX = 96, dpiY = 96;
        if (function && SUCCEEDED(function(monitor, 0, &dpiX, &dpiY)) && dpiX) return int(dpiX);
        return 96;
    }

    void updateScale() { scale = std::max(1, int(std::lround(size * dpi / 96.0))); }

    RECT currentArea() {
        POINT center = {LONG(x + width() / 2), LONG(bottom - 10)};
        HMONITOR monitor = MonitorFromPoint(center, MONITOR_DEFAULTTONEAREST);
        int newDpi = GetDpiForMonitorOrSystem(monitor);
        if (newDpi != dpi) {
            dpi = newDpi;
            updateScale();
        }
        MONITORINFO info = {};
        info.cbSize = sizeof(info);
        GetMonitorInfoW(monitor, &info);
        return info.rcWork;
    }

    const Frame& currentFrame() const {
        const Dog& current = dogs[dog];
        switch (state) {
        case State::walk: return pick(current.walk, 7);
        case State::run: return pick(current.run, 14);
        case State::sleep: return pick(current.sleep, 0.8);
        case State::happy: return pick(current.happy, 10);
        case State::held:
        case State::fall: return pick(current.held, 1);
        default: break;
        }
        if (std::fmod(stateTime, 3.5) > 3.3) return pick(current.blink, 1);
        if (std::fmod(stateTime, 7.0) > 4) return pick(current.pant, 5);
        return pick(current.sit, 2.5);
    }

    const Layer* hatLayer() const {
        const Hat& current = hats[hat];
        if (!current.layerCount) return nullptr;
        bool moving = state == State::walk || state == State::run || state == State::fall || state == State::happy;
        return current.layers[moving ? int(stateTime * 12) % current.layerCount : 0];
    }

    const Frame& pick(const Animation& animation, double fps) const {
        return animation.frames[int(stateTime * fps) % animation.count];
    }

    void change(State newState, double limit = 0) {
        state = newState;
        stateTime = 0;
        stateLimit = limit;
        if (newState == State::fall) fallSpeed = 0;
        if (newState != State::happy) symbol = Symbol::none;

        UINT interval = 100;
        if (newState == State::walk || newState == State::run || newState == State::fall) interval = 15;
        if (newState == State::happy) interval = 33;
        lastTick = seconds();
        SetTimer(window, timerId, interval, nullptr);
    }

    void settle(const RECT& area) {
        x = clampX(x, area);
        if (perched) {
            bottom = std::min(std::max(bottom, area.top + height()), double(area.bottom));
        } else {
            bottom = area.bottom;
        }
    }

    double clampX(double value, const RECT& area) const {
        double low = area.left;
        return std::min(std::max(value, low), std::max(low, area.right - width()));
    }

    void lookAtMouse() {
        POINT mouse;
        if (!GetCursorPos(&mouse)) return;
        double dx = mouse.x - (x + width() / 2);
        if (std::abs(dx) > width() / 2) facingRight = dx > 0;
    }

    void chooseNextAction(const RECT& area) {
        int roll = rand() % 100;
        if (perched) {
            if (roll < 25) change(State::sleep, randomBetween(15, 40));
            else change(State::sit, randomBetween(5, 12));
        } else if (roll < 50) {
            go(randomBetween(area.left, area.right), State::walk);
        } else if (roll < 65) {
            runToMouse();
        } else if (roll < 80) {
            change(State::sleep, randomBetween(15, 40));
        } else {
            change(State::sit, randomBetween(3, 8));
        }
    }

    void go(double target, State newState) {
        targetX = clampX(target, currentArea());
        change(newState);
    }

    void pet() {
        if (state == State::fall) return;
        celebrate();
    }

    void celebrate() {
        change(State::happy, 1.6);
        symbol = Symbol::heart;
        symbolProgress = 0;
    }

    void drop() {
        RECT area = currentArea();
        if (bottom >= area.bottom - config::taskbarSnapDistance * dpi / 96) {
            perched = false;
            change(State::fall);
        } else {
            perched = true;
            change(State::sit, 6);
        }
    }

    void returnToTaskbar() {
        if (!perched) return;
        perched = false;
        change(State::fall);
    }

    void runToMouse() {
        if (state == State::fall || perched) {
            runAfterLanding = true;
            returnToTaskbar();
            return;
        }
        POINT mouse;
        GetCursorPos(&mouse);
        go(mouse.x - width() / 2, State::run);
    }

    void appearanceChanged() {
        double center = x + width() / 2;
        updateScale();
        RECT area = currentArea();
        x = clampX(center - width() / 2, area);
        targetX = clampX(targetX, area);
        present();
    }

    void present() {
        const Frame& frame = currentFrame();
        const Dog& currentDog = dogs[dog];
        const Hat& currentHat = hats[hat];
        const Layer* hatTop = hatLayer();
        const Palette& fur = currentDog.palette;
        Canvas canvas;

        canvas.draw(*frame.body, fur, 0, 0);
        if (frame.showsNeck) canvas.draw(*currentDog.necks[int(currentHat.neck)], fur, frame.headX, frame.headY);
        canvas.draw(currentHat.hidesEars ? *frame.bareHead : *frame.head, fur, frame.headX, frame.headY);
        if (currentHat.neck == Neck::ribbon) canvas.draw(*currentDog.straps, fur, frame.headX, frame.headY);
        if (hatTop) canvas.draw(*hatTop, currentHat.palette, frame.headX, frame.headY + currentDog.hatY);

        if (!facingRight) {
            for (int row = 0; row < config::canvasH; row++) {
                auto begin = canvas.pixels.begin() + row * config::canvasW;
                std::reverse(begin, begin + config::canvasW);
            }
        }
        if (symbol != Symbol::none) {
            int top = frame.headY + (hatTop ? std::min(hatTop->y + currentDog.hatY, 0) : 0);
            int centerX = facingRight ? frame.headX : config::spriteW - 1 - frame.headX;
            Palette palette = {symbolColors, 3};
            canvas.draw(symbol == Symbol::heart ? heartLayer : sleepLayer, palette, centerX,
                        top - 1 - int(symbolProgress * 8), 1 - symbolProgress);
        }
        push(canvas);
    }

    void push(const Canvas& canvas) {
        int w = config::canvasW * scale, h = config::canvasH * scale;
        BITMAPINFO info = {};
        info.bmiHeader.biSize = sizeof(info.bmiHeader);
        info.bmiHeader.biWidth = w;
        info.bmiHeader.biHeight = -h;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;

        HDC screen = GetDC(nullptr);
        HDC memory = CreateCompatibleDC(screen);
        void* bits = nullptr;
        HBITMAP bitmap = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (bitmap) {
            auto* out = static_cast<uint32_t*>(bits);
            for (int row = 0; row < h; row++)
                for (int column = 0; column < w; column++)
                    out[row * w + column] =
                        canvas.pixels[(row / scale) * config::canvasW + column / scale];
            HGDIOBJ previous = SelectObject(memory, bitmap);
            POINT destination = {LONG(std::lround(x)) - config::padX * scale, LONG(std::lround(bottom)) - h};
            POINT source = {0, 0};
            SIZE extent = {w, h};
            BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
            UpdateLayeredWindow(window, screen, &destination, &extent, memory, &source, 0, &blend, ULW_ALPHA);
            SelectObject(memory, previous);
            DeleteObject(bitmap);
        }
        DeleteDC(memory);
        ReleaseDC(nullptr, screen);
    }
};

static Pet pet;
static UINT taskbarCreated;

static void trayIcon(HWND window, DWORD action) {
    NOTIFYICONDATAW data = {};
    data.cbSize = sizeof(data);
    data.hWnd = window;
    data.uID = 1;
    data.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    data.uCallbackMessage = trayMessage;
    data.hIcon = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1), IMAGE_ICON,
                                               GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON),
                                               LR_SHARED));
    lstrcpyW(data.szTip, L"DesktopDog");
    Shell_NotifyIconW(action, &data);
}

static LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == taskbarCreated && taskbarCreated) {
        trayIcon(window, NIM_ADD);
        return 0;
    }
    switch (message) {
    case WM_TIMER: pet.tick(); return 0;
    case WM_LBUTTONDOWN: pet.mouseDown(); return 0;
    case WM_MOUSEMOVE: pet.mouseMove(); return 0;
    case WM_LBUTTONUP: pet.mouseUp(); return 0;
    case WM_CAPTURECHANGED: pet.cancelDrag(); return 0;
    case WM_RBUTTONUP: pet.showMenu(); return 0;
    case WM_COMMAND: pet.handleCommand(LOWORD(wParam)); return 0;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case trayMessage:
        if (LOWORD(lParam) == WM_RBUTTONUP || LOWORD(lParam) == WM_LBUTTONUP) pet.showMenu();
        return 0;
    case WM_DESTROY:
        trayIcon(window, NIM_DELETE);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    CreateMutexW(nullptr, TRUE, L"DesktopDogSingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    srand(unsigned(time(nullptr)));

    WNDCLASSW windowClass = {};
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = L"DesktopDog";
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32649));
    RegisterClassW(&windowClass);
    taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");

    HWND window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                  L"DesktopDog", L"DesktopDog", WS_POPUP, 0, 0, 1, 1,
                                  nullptr, nullptr, instance, nullptr);
    if (!window) return 1;
    pet.start(window);
    ShowWindow(window, SW_SHOWNOACTIVATE);
    trayIcon(window, NIM_ADD);

    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return 0;
}
