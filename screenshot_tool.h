// screenshot_tool.h
#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>

// 按钮ID定义
#define ID_BUTTON_FULLSCREEN    1001
#define ID_BUTTON_REGION        1002
#define ID_BUTTON_SAVE          1003
#define ID_BUTTON_COPY          1004
#define ID_BUTTON_CLEAR         1005
#define ID_BUTTON_ABOUT         1006

// 手动定义GDI+需要的结构
typedef struct GdiplusStartupInput {
    UINT32 GdiplusVersion;
    void* DebugEventCallback;
    BOOL SuppressBackgroundThread;
    BOOL SuppressExternalCodecs;
} GdiplusStartupInput;

typedef ULONG_PTR GdiplusToken;

// GDI+函数指针类型定义
typedef int (WINAPI* GdiplusStartup_t)(GdiplusToken*, GdiplusStartupInput*, void**);
typedef void (WINAPI* GdiplusShutdown_t)(GdiplusToken);
typedef int (WINAPI* GdipCreateBitmapFromHBITMAP_t)(HBITMAP, HPALETTE, void**);
typedef int (WINAPI* GdipSaveImageToFile_t)(void*, const WCHAR*, const void*, void*);
typedef int (WINAPI* GdipDisposeImage_t)(void*);
typedef int (WINAPI* GdipGetImageEncodersSize_t)(UINT*, UINT*);
typedef int (WINAPI* GdipGetImageEncoders_t)(UINT, UINT, void*);

// 图像编码器信息结构
typedef struct {
    CLSID Clsid;
    GUID FormatID;
    const WCHAR* CodecName;
    const WCHAR* DllName;
    const WCHAR* FormatDescription;
    const WCHAR* FilenameExtension;
    const WCHAR* MimeType;
    DWORD Flags;
    DWORD Version;
    DWORD SigCount;
    DWORD SigSize;
    const void* SigPattern;
    const void* SigMask;
} ImageCodecInfo;

#pragma comment(lib, "comctl32.lib")

// 常量定义
#define HOTKEY_FULLSCREEN 1
#define HOTKEY_REGION 2

// 工具状态
typedef enum {
    STATE_IDLE,
    STATE_SELECTING_REGION,
    STATE_EDITING
} TOOL_STATE;

// 主应用程序结构
typedef struct {
    HINSTANCE hInstance;
    HWND hMainWnd;
    HWND hStatusBar;

    // 按钮控件
    HWND hBtnFullscreen;
    HWND hBtnRegion;
    HWND hBtnSave;
    HWND hBtnCopy;
    HWND hBtnClear;
    HWND hBtnAbout;

    // 配置
    BOOL copyToClipboard;
    wchar_t savePath[MAX_PATH];

    // 截图相关
    TOOL_STATE currentState;
    HBITMAP hCapturedBitmap;
    HPEN hSelectionPen;

    // GDI+
    HMODULE hGdiplus;
    GdiplusToken gdiplusToken;
    GdiplusStartup_t pGdiplusStartup;
    GdiplusShutdown_t pGdiplusShutdown;
    GdipCreateBitmapFromHBITMAP_t pGdipCreateBitmapFromHBITMAP;
    GdipSaveImageToFile_t pGdipSaveImageToFile;
    GdipDisposeImage_t pGdipDisposeImage;
    GdipGetImageEncodersSize_t pGdipGetImageEncodersSize;
    GdipGetImageEncoders_t pGdipGetImageEncoders;
} SCREENSHOT_TOOL;

// 全局实例
extern SCREENSHOT_TOOL g_ScreenshotTool;

// 函数声明
BOOL InitApplication(HINSTANCE hInstance);
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow);
LRESULT CALLBACK MainWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK RegionSelectWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

// 截图功能
HBITMAP CaptureFullScreen();
HBITMAP CaptureSelectedRegion(POINT ptStart, POINT ptEnd);
BOOL SaveBitmapToFile(HBITMAP hBitmap, LPCWSTR filename);
BOOL CopyBitmapToClipboard(HBITMAP hBitmap);
void SaveCurrentScreenshot();
void CopyCurrentScreenshot();

// 界面功能
void CreateControls(HWND hWnd);
void UpdateButtonStates();
void ShowScreenshotInfo();

// 工具函数
void UpdateStatusBar(LPCWSTR text);
int GetEncoderClsid(const WCHAR* format, CLSID* pClsid);
void ShowRegionSelection();
BOOL InitGdiplus();
void ShutdownGdiplus();