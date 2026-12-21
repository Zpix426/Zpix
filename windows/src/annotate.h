#pragma once
#include "util.h"
#include <cstdint>
#include <unordered_set>
#include <vector>

enum class AnnType { Rect, Arrow, Text, Mosaic };

struct MosaicTile {
    int gx = 0;                 // 网格 X 坐标（屏幕 X = gx * block）
    int gy = 0;                 // 网格 Y 坐标（屏幕 Y = gy * block）
    COLORREF color = 0;         // 该马赛克块采样后的平均颜色
};

struct Ann {
    AnnType type = AnnType::Rect;
    POINT a{};                  // 起点（屏幕坐标）
    POINT b{};                  // 终点（屏幕坐标）
    std::wstring text;          // 文本工具
    COLORREF color = RGB(239, 68, 68);
    int width = 4;              // 线宽（2 / 4 / 6）
    int fontSize = 22;          // 文本字号（16 / 22 / 32）
    int block = 10;             // 马赛克像素块大小
    int brushRadius = 18;       // 马赛克涂抹画笔半径（像素）
    RECT mosaicClip{};          // 马赛克所属选区裁剪范围（屏幕坐标）
    std::vector<POINT> strokePts;       // 马赛克涂抹路径点（屏幕坐标）
    std::vector<MosaicTile> mosaicTiles; // 网格对齐的马赛克块缓存
    Bitmap32 patch;             // 兼容旧矩形马赛克缓存
    bool cached = false;
};

// 在 dc 上按屏幕坐标绘制（offset 用于导出时平移）
void DrawAnnotations(HDC dc, const std::vector<Ann>& items, POINT offset);

enum class ArrowHit { None = 0, Tail, Tip, Body };

// 检测点 pt（与 ann.a / ann.b 同坐标系）是否命中箭头区域或端点控制柄
ArrowHit HitTestArrow(const Ann& ann, POINT pt, float handleRadius = 11.0f,
                      bool checkCenterGrip = true);

// 计算箭头含控制柄在内的重绘脏矩形（目标坐标系 = ann 坐标 + offset）
RECT ArrowDirtyRect(const Ann& ann, POINT offset, int pad = 28);

// 仅在截图覆盖层预览时绘制箭头操控手柄（中部 + 十字移动柄、底部旋转柄、尖端指向柄）
// 不参与 RenderSelection / RenderSelectionFromCrop 导出，确保最终图片无手柄残留
void DrawArrowControls(HDC dc, const Ann& ann, POINT offset, ArrowHit hoverHit, ArrowHit activeHit,
                       bool selected = true);

// 把 shot 的 sel 区域 + 标注合成为一张图
Bitmap32 RenderSelection(const Bitmap32& shot, RECT sel, const std::vector<Ann>& items);

// 基于已裁剪/已替换底图的选区位图叠加标注合成（供图内原位翻译后复制/贴图/保存使用）
Bitmap32 RenderSelectionFromCrop(const Bitmap32& baseCrop, RECT sel, const std::vector<Ann>& items);

// 生成马赛克预览块（从 shot 取 a..b 区域并像素化）
Bitmap32 MakeMosaicPatch(const Bitmap32& shot, POINT a, POINT b, int block);

// 在 Bitmap32 内部对局部矩形做马赛克（坐标为图片坐标）
void ApplyMosaic(Bitmap32& bm, RECT local, int block);

// 自由涂抹马赛克：沿屏幕坐标线段 p0->p1 以 brushRadius 半径增量盖章网格对齐马赛克块
// sampler(screenX, screenY) 返回该屏幕像素的 ARGB（0xAARRGGBB）
using PixelSampler = uint32_t (*)(void* ctx, int screenX, int screenY);
RECT StampMosaicSegment(Ann& ann, POINT p0, POINT p1, std::unordered_set<uint64_t>& seenKeys,
                        PixelSampler sampler, void* samplerCtx);

// 当底层底图发生变化（如切换图内翻译原图/译文）时，按当前底图重新采样已有涂抹块颜色
void ResampleMosaicTiles(Ann& ann, PixelSampler sampler, void* samplerCtx);

// 仅在覆盖层预览时绘制马赛克圆形画笔光标（不参与导出）
void DrawMosaicBrushRing(HDC dc, POINT centerClient, int radius, bool active);

RECT NormalizePointRect(POINT a, POINT b);