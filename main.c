// main.c
#include "screenshot_tool.h"
#include <commctrl.h>

SCREENSHOT_TOOL g_ScreenshotTool = { 0 };

// 初始化GDI+
BOOL InitGdiplus() {
    g_ScreenshotTool.hGdiplus = LoadLibrary(L"gdiplus.dll");
    if (!g_ScreenshotTool.hGdiplus) {
        return FALSE;
    }

    // 获取函数指针
    g_ScreenshotTool.pGdiplusStartup = (GdiplusStartup_t)GetProcAddress(g_ScreenshotTool.hGdiplus, "GdiplusStartup");
    g_ScreenshotTool.pGdipCreateBitmapFromHBITMAP = (GdipCreateBitmapFromHBITMAP_t)GetProcAddress(g_ScreenshotTool.hGdiplus, "GdipCreateBitmapFromHBITMAP");
    g_ScreenshotTool.pGdipSaveImageToFile = (GdipSaveImageToFile_t)GetProcAddress(g_ScreenshotTool.hGdiplus, "GdipSaveImageToFile");
    g_ScreenshotTool.pGdipDisposeImage = (GdipDisposeImage_t)GetProcAddress(g_ScreenshotTool.hGdiplus, "GdipDisposeImage");
    g_ScreenshotTool.pGdipGetImageEncodersSize = (GdipGetImageEncodersSize_t)GetProcAddress(g_ScreenshotTool.hGdiplus, "GdipGetImageEncodersSize");
    g_ScreenshotTool.pGdipGetImageEncoders = (GdipGetImageEncoders_t)GetProcAddress(g_ScreenshotTool.hGdiplus, "GdipGetImageEncoders");
    g_ScreenshotTool.pGdiplusShutdown = (GdiplusShutdown_t)GetProcAddress(g_ScreenshotTool.hGdiplus, "GdiplusShutdown");

    if (!g_ScreenshotTool.pGdiplusStartup || !g_ScreenshotTool.pGdipCreateBitmapFromHBITMAP ||
        !g_ScreenshotTool.pGdipSaveImageToFile) {
        FreeLibrary(g_ScreenshotTool.hGdiplus);
        return FALSE;
    }

    // 启动GDI+
    GdiplusStartupInput startupInput = { 1, NULL, FALSE, FALSE };
    if (g_ScreenshotTool.pGdiplusStartup(&g_ScreenshotTool.gdiplusToken, &startupInput, NULL) != 0) {
        FreeLibrary(g_ScreenshotTool.hGdiplus);
        return FALSE;
    }

    return TRUE;
}

// 关闭GDI+
void ShutdownGdiplus() {
    if (g_ScreenshotTool.pGdiplusShutdown) {
        g_ScreenshotTool.pGdiplusShutdown(g_ScreenshotTool.gdiplusToken);
    }
    if (g_ScreenshotTool.hGdiplus) {
        FreeLibrary(g_ScreenshotTool.hGdiplus);
    }
}

// 创建控件
void CreateControls(HWND hWnd) {
    // 创建按钮
    g_ScreenshotTool.hBtnFullscreen = CreateWindow(
        L"BUTTON", L"全屏截图 (Ctrl+Alt+A)",
        WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        20, 20, 150, 35, hWnd, (HMENU)ID_BUTTON_FULLSCREEN,
        g_ScreenshotTool.hInstance, NULL);

    g_ScreenshotTool.hBtnRegion = CreateWindow(
        L"BUTTON", L"区域截图 (Ctrl+Alt+S)",
        WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        180, 20, 150, 35, hWnd, (HMENU)ID_BUTTON_REGION,
        g_ScreenshotTool.hInstance, NULL);

    g_ScreenshotTool.hBtnSave = CreateWindow(
        L"BUTTON", L"保存截图",
        WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        340, 20, 100, 35, hWnd, (HMENU)ID_BUTTON_SAVE,
        g_ScreenshotTool.hInstance, NULL);

    g_ScreenshotTool.hBtnCopy = CreateWindow(
        L"BUTTON", L"复制到剪贴板",
        WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        450, 20, 120, 35, hWnd, (HMENU)ID_BUTTON_COPY,
        g_ScreenshotTool.hInstance, NULL);

    g_ScreenshotTool.hBtnClear = CreateWindow(
        L"BUTTON", L"清除预览",
        WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        580, 20, 100, 35, hWnd, (HMENU)ID_BUTTON_CLEAR,
        g_ScreenshotTool.hInstance, NULL);

    g_ScreenshotTool.hBtnAbout = CreateWindow(
        L"BUTTON", L"关于",
        WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        690, 20, 80, 35, hWnd, (HMENU)ID_BUTTON_ABOUT,
        g_ScreenshotTool.hInstance, NULL);

    // 设置字体
    HFONT hFont = CreateFont(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH, L"微软雅黑");

    SendMessage(g_ScreenshotTool.hBtnFullscreen, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(g_ScreenshotTool.hBtnRegion, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(g_ScreenshotTool.hBtnSave, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(g_ScreenshotTool.hBtnCopy, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(g_ScreenshotTool.hBtnClear, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(g_ScreenshotTool.hBtnAbout, WM_SETFONT, (WPARAM)hFont, TRUE);
}

// 更新按钮状态
void UpdateButtonStates() {
    BOOL hasScreenshot = (g_ScreenshotTool.hCapturedBitmap != NULL);

    EnableWindow(g_ScreenshotTool.hBtnSave, hasScreenshot);
    EnableWindow(g_ScreenshotTool.hBtnCopy, hasScreenshot);
    EnableWindow(g_ScreenshotTool.hBtnClear, hasScreenshot);
}

// 显示截图信息
void ShowScreenshotInfo() {
    if (g_ScreenshotTool.hCapturedBitmap) {
        BITMAP bm;
        GetObject(g_ScreenshotTool.hCapturedBitmap, sizeof(BITMAP), &bm);

        wchar_t info[256];
        swprintf_s(info, 256, L"截图尺寸: %d x %d 像素", bm.bmWidth, bm.bmHeight);
        UpdateStatusBar(info);
    }
}

// 保存当前截图
void SaveCurrentScreenshot() {
    if (!g_ScreenshotTool.hCapturedBitmap) {
        MessageBox(g_ScreenshotTool.hMainWnd, L"没有可保存的截图", L"提示", MB_ICONINFORMATION);
        return;
    }

    WCHAR filename[MAX_PATH];
    SYSTEMTIME st;
    GetLocalTime(&st);
    swprintf_s(filename, MAX_PATH, L"%sScreenshot_%04d%02d%02d_%02d%02d%02d.png",
        g_ScreenshotTool.savePath,
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

    CreateDirectory(g_ScreenshotTool.savePath, NULL);

    if (SaveBitmapToFile(g_ScreenshotTool.hCapturedBitmap, filename)) {
        wchar_t msg[512];
        swprintf_s(msg, 512, L"截图已保存到: %s", filename);
        MessageBox(g_ScreenshotTool.hMainWnd, msg, L"保存成功", MB_ICONINFORMATION);
    }
    else {
        MessageBox(g_ScreenshotTool.hMainWnd, L"保存失败", L"错误", MB_ICONERROR);
    }
}

// 复制当前截图到剪贴板
void CopyCurrentScreenshot() {
    if (!g_ScreenshotTool.hCapturedBitmap) {
        MessageBox(g_ScreenshotTool.hMainWnd, L"没有可复制的截图", L"提示", MB_ICONINFORMATION);
        return;
    }

    if (CopyBitmapToClipboard(g_ScreenshotTool.hCapturedBitmap)) {
        MessageBox(g_ScreenshotTool.hMainWnd, L"截图已复制到剪贴板", L"成功", MB_ICONINFORMATION);
    }
    else {
        MessageBox(g_ScreenshotTool.hMainWnd, L"复制失败", L"错误", MB_ICONERROR);
    }
}

// 初始化应用程序
BOOL InitApplication(HINSTANCE hInstance) {
    WNDCLASSEX wcex = { 0 };

    // 注册主窗口类
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = MainWndProc;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszClassName = L"ScreenshotToolClass";
    wcex.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

    if (!RegisterClassEx(&wcex)) {
        return FALSE;
    }

    // 注册区域选择窗口类
    WNDCLASSEX wcexRegion = { 0 };
    wcexRegion.cbSize = sizeof(WNDCLASSEX);
    wcexRegion.style = CS_HREDRAW | CS_VREDRAW;
    wcexRegion.lpfnWndProc = RegionSelectWndProc;
    wcexRegion.hInstance = hInstance;
    wcexRegion.hCursor = LoadCursor(NULL, IDC_CROSS);
    wcexRegion.lpszClassName = L"RegionSelectClass";

    RegisterClassEx(&wcexRegion);

    return TRUE;
}

// 创建主窗口
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow) {
    g_ScreenshotTool.hInstance = hInstance;

    // 创建主窗口
    g_ScreenshotTool.hMainWnd = CreateWindowEx(
        0,
        L"ScreenshotToolClass",
        L"Windows API 截图工具 - 专业版",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        800, 600,
        NULL, NULL, hInstance, NULL);

    if (!g_ScreenshotTool.hMainWnd) {
        return FALSE;
    }

    // 创建状态栏
    g_ScreenshotTool.hStatusBar = CreateStatusWindow(
        WS_CHILD | WS_VISIBLE,
        L"就绪 - 点击按钮或使用快捷键进行截图",
        g_ScreenshotTool.hMainWnd,
        1000);

    // 创建控件
    CreateControls(g_ScreenshotTool.hMainWnd);

    // 初始化配置
    wcscpy_s(g_ScreenshotTool.savePath, MAX_PATH, L"C:\\Screenshots\\");
    g_ScreenshotTool.copyToClipboard = TRUE;

    // 创建选择画笔
    g_ScreenshotTool.hSelectionPen = CreatePen(PS_SOLID, 2, RGB(255, 0, 0));

    ShowWindow(g_ScreenshotTool.hMainWnd, nCmdShow);
    UpdateWindow(g_ScreenshotTool.hMainWnd);

    // 更新按钮状态
    UpdateButtonStates();

    return TRUE;
}

// 主窗口过程
LRESULT CALLBACK MainWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        // 注册全局快捷键
        RegisterHotKey(hWnd, HOTKEY_FULLSCREEN, MOD_CONTROL | MOD_ALT, 'A');
        RegisterHotKey(hWnd, HOTKEY_REGION, MOD_CONTROL | MOD_ALT, 'S');
        break;

    case WM_COMMAND:
    {
        int wmId = LOWORD(wParam);
        switch (wmId) {
        case ID_BUTTON_FULLSCREEN:
            CaptureFullScreen();
            break;
        case ID_BUTTON_REGION:
            ShowRegionSelection();
            break;
        case ID_BUTTON_SAVE:
            SaveCurrentScreenshot();
            break;
        case ID_BUTTON_COPY:
            CopyCurrentScreenshot();
            break;
        case ID_BUTTON_CLEAR:
            if (g_ScreenshotTool.hCapturedBitmap) {
                DeleteObject(g_ScreenshotTool.hCapturedBitmap);
                g_ScreenshotTool.hCapturedBitmap = NULL;
                InvalidateRect(hWnd, NULL, TRUE);
                UpdateButtonStates();
                UpdateStatusBar(L"已清除截图预览");
            }
            break;
        case ID_BUTTON_ABOUT:
            MessageBox(hWnd,
                L"Windows API 截图工具 - 专业版\n\n"
                L"功能特点:\n"
                L"- 全屏截图 (Ctrl+Alt+A)\n"
                L"- 区域截图 (Ctrl+Alt+S)\n"
                L"- 自动保存为PNG格式\n"
                L"- 复制到剪贴板\n"
                L"- 实时预览\n\n"
                L"使用说明:\n"
                L"1. 点击按钮或使用快捷键截图\n"
                L"2. 区域截图时拖动鼠标选择区域\n"
                L"3. 截图后可以保存或复制到剪贴板",
                L"关于", MB_OK | MB_ICONINFORMATION);
            break;
        }
    }
    break;

    case WM_HOTKEY:
        switch (wParam) {
        case HOTKEY_FULLSCREEN:
            CaptureFullScreen();
            break;
        case HOTKEY_REGION:
            ShowRegionSelection();
            break;
        }
        break;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        RECT rcClient;
        GetClientRect(hWnd, &rcClient);

        // 绘制标题
        RECT rcTitle = { 20, 70, rcClient.right - 20, 100 };
        HFONT hTitleFont = CreateFont(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
            DEFAULT_PITCH, L"微软雅黑");
        HFONT hOldFont = SelectObject(hdc, hTitleFont);

        SetTextColor(hdc, RGB(0, 0, 128));
        DrawText(hdc, L"截图预览区域", -1, &rcTitle, DT_LEFT | DT_SINGLELINE);

        SelectObject(hdc, hOldFont);
        DeleteObject(hTitleFont);

        // 绘制预览区域边框
        RECT rcPreview = { 20, 110, rcClient.right - 20, rcClient.bottom - 40 };
        HPEN hBorderPen = CreatePen(PS_SOLID, 2, RGB(200, 200, 200));
        HPEN hOldPen = SelectObject(hdc, hBorderPen);
        HBRUSH hOldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));

        Rectangle(hdc, rcPreview.left, rcPreview.top, rcPreview.right, rcPreview.bottom);

        SelectObject(hdc, hOldPen);
        SelectObject(hdc, hOldBrush);
        DeleteObject(hBorderPen);

        // 如果有截图，显示预览
        if (g_ScreenshotTool.hCapturedBitmap) {
            HDC hdcMem = CreateCompatibleDC(hdc);
            SelectObject(hdcMem, g_ScreenshotTool.hCapturedBitmap);

            BITMAP bm;
            GetObject(g_ScreenshotTool.hCapturedBitmap, sizeof(BITMAP), &bm);

            // 计算适合预览区域的显示尺寸
            int previewWidth = rcPreview.right - rcPreview.left - 20;
            int previewHeight = rcPreview.bottom - rcPreview.top - 20;

            double ratio = min((double)previewWidth / bm.bmWidth,
                (double)previewHeight / bm.bmHeight);

            int width = (int)(bm.bmWidth * ratio);
            int height = (int)(bm.bmHeight * ratio);

            int x = rcPreview.left + (previewWidth - width) / 2 + 10;
            int y = rcPreview.top + (previewHeight - height) / 2 + 10;

            StretchBlt(hdc, x, y, width, height,
                hdcMem, 0, 0, bm.bmWidth, bm.bmHeight, SRCCOPY);

            // 显示尺寸信息
            HFONT hInfoFont = CreateFont(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                DEFAULT_PITCH, L"微软雅黑");
            hOldFont = SelectObject(hdc, hInfoFont);

            wchar_t info[100];
            swprintf_s(info, 100, L"尺寸: %d x %d 像素", bm.bmWidth, bm.bmHeight);

            RECT rcInfo = { x, y + height + 5, x + 200, y + height + 25 };
            SetTextColor(hdc, RGB(0, 0, 0));
            DrawText(hdc, info, -1, &rcInfo, DT_LEFT | DT_SINGLELINE);

            SelectObject(hdc, hOldFont);
            DeleteObject(hInfoFont);
            DeleteDC(hdcMem);
        }
        else {
            // 显示提示文本
            HFONT hHintFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                DEFAULT_PITCH, L"微软雅黑");
            hOldFont = SelectObject(hdc, hHintFont);

            SetTextColor(hdc, RGB(128, 128, 128));
            RECT rcHint = rcPreview;
            rcHint.top += 50;
            DrawText(hdc, L"暂无截图预览\n\n请点击上方按钮或使用快捷键进行截图",
                -1, &rcHint, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            SelectObject(hdc, hOldFont);
            DeleteObject(hHintFont);
        }

        EndPaint(hWnd, &ps);
    }
    break;

    case WM_SIZE:
        if (g_ScreenshotTool.hStatusBar) {
            SendMessage(g_ScreenshotTool.hStatusBar, WM_SIZE, 0, 0);
        }
        break;

    case WM_DESTROY:
        // 清理资源
        if (g_ScreenshotTool.hCapturedBitmap) {
            DeleteObject(g_ScreenshotTool.hCapturedBitmap);
        }
        if (g_ScreenshotTool.hSelectionPen) {
            DeleteObject(g_ScreenshotTool.hSelectionPen);
        }

        // 注销快捷键
        UnregisterHotKey(hWnd, HOTKEY_FULLSCREEN);
        UnregisterHotKey(hWnd, HOTKEY_REGION);

        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// 区域选择窗口过程
LRESULT CALLBACK RegionSelectWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    static POINT ptStart, ptEnd;
    static BOOL bDrawing = FALSE;

    switch (message) {
    case WM_LBUTTONDOWN:
        ptStart.x = LOWORD(lParam);
        ptStart.y = HIWORD(lParam);
        ptEnd = ptStart;
        bDrawing = TRUE;
        SetCapture(hWnd);
        break;

    case WM_MOUSEMOVE:
        if (bDrawing) {
            HDC hdc = GetDC(hWnd);

            // 使用 XOR 模式绘制橡皮筋效果
            SetROP2(hdc, R2_XORPEN);
            HPEN hPen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
            HPEN hOldPen = SelectObject(hdc, hPen);
            HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));

            // 擦除旧选区
            Rectangle(hdc, ptStart.x, ptStart.y, ptEnd.x, ptEnd.y);

            // 更新终点并绘制新选区
            ptEnd.x = LOWORD(lParam);
            ptEnd.y = HIWORD(lParam);
            Rectangle(hdc, ptStart.x, ptStart.y, ptEnd.x, ptEnd.y);

            SelectObject(hdc, hOldPen);
            SelectObject(hdc, hOldBrush);
            DeleteObject(hPen);
            ReleaseDC(hWnd, hdc);
        }
        break;

    case WM_LBUTTONUP:
        if (bDrawing) {
            bDrawing = FALSE;
            ReleaseCapture();

            // 确保起点在左上角，终点在右下角
            POINT pt1 = { min(ptStart.x, ptEnd.x), min(ptStart.y, ptEnd.y) };
            POINT pt2 = { max(ptStart.x, ptEnd.x), max(ptStart.y, ptEnd.y) };

            // 捕获选定区域
            HBITMAP hBitmap = CaptureSelectedRegion(pt1, pt2);
            if (hBitmap) {
                if (g_ScreenshotTool.hCapturedBitmap) {
                    DeleteObject(g_ScreenshotTool.hCapturedBitmap);
                }
                g_ScreenshotTool.hCapturedBitmap = hBitmap;

                // 更新界面
                InvalidateRect(g_ScreenshotTool.hMainWnd, NULL, TRUE);
                UpdateButtonStates();
                ShowScreenshotInfo();
            }

            DestroyWindow(hWnd);
        }
        break;

    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            DestroyWindow(hWnd);
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// 全屏截图
HBITMAP CaptureFullScreen() {
    UpdateStatusBar(L"正在捕获全屏...");

    HDC hdcScreen = GetDC(NULL);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);

    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    HBITMAP hBitmap = CreateCompatibleBitmap(hdcScreen, screenWidth, screenHeight);
    SelectObject(hdcMem, hBitmap);

    BitBlt(hdcMem, 0, 0, screenWidth, screenHeight, hdcScreen, 0, 0, SRCCOPY);

    // 保存到文件
    WCHAR filename[MAX_PATH];
    SYSTEMTIME st;
    GetLocalTime(&st);
    swprintf_s(filename, MAX_PATH, L"%sScreenshot_%04d%02d%02d_%02d%02d%02d.png",
        g_ScreenshotTool.savePath,
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

    // 确保目录存在
    CreateDirectory(g_ScreenshotTool.savePath, NULL);

    SaveBitmapToFile(hBitmap, filename);

    // 复制到剪贴板
    if (g_ScreenshotTool.copyToClipboard) {
        CopyBitmapToClipboard(hBitmap);
    }

    // 更新显示
    if (g_ScreenshotTool.hCapturedBitmap) {
        DeleteObject(g_ScreenshotTool.hCapturedBitmap);
    }
    g_ScreenshotTool.hCapturedBitmap = hBitmap;

    InvalidateRect(g_ScreenshotTool.hMainWnd, NULL, TRUE);
    UpdateButtonStates();
    ShowScreenshotInfo();

    DeleteDC(hdcMem);
    ReleaseDC(NULL, hdcScreen);

    return hBitmap;
}

// 捕获选定区域
HBITMAP CaptureSelectedRegion(POINT ptStart, POINT ptEnd) {
    int width = ptEnd.x - ptStart.x;
    int height = ptEnd.y - ptStart.y;

    if (width <= 0 || height <= 0) {
        return NULL;
    }

    HDC hdcScreen = GetDC(NULL);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    HBITMAP hBitmap = CreateCompatibleBitmap(hdcScreen, width, height);

    SelectObject(hdcMem, hBitmap);
    BitBlt(hdcMem, 0, 0, width, height, hdcScreen, ptStart.x, ptStart.y, SRCCOPY);

    // 保存到文件
    WCHAR filename[MAX_PATH];
    SYSTEMTIME st;
    GetLocalTime(&st);
    swprintf_s(filename, MAX_PATH, L"%sRegion_%04d%02d%02d_%02d%02d%02d.png",
        g_ScreenshotTool.savePath,
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

    CreateDirectory(g_ScreenshotTool.savePath, NULL);
    SaveBitmapToFile(hBitmap, filename);

    // 复制到剪贴板
    if (g_ScreenshotTool.copyToClipboard) {
        CopyBitmapToClipboard(hBitmap);
    }

    DeleteDC(hdcMem);
    ReleaseDC(NULL, hdcScreen);

    return hBitmap;
}

// 显示区域选择窗口
void ShowRegionSelection() {
    UpdateStatusBar(L"请拖动鼠标选择截图区域 (按ESC取消)");

    // 创建全屏透明窗口
    HWND hWnd = CreateWindowEx(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST,
        L"RegionSelectClass",
        L"区域选择",
        WS_POPUP,
        0, 0,
        GetSystemMetrics(SM_CXSCREEN),
        GetSystemMetrics(SM_CYSCREEN),
        NULL, NULL, g_ScreenshotTool.hInstance, NULL);

    // 设置窗口半透明
    SetLayeredWindowAttributes(hWnd, 0, 128, LWA_ALPHA);

    ShowWindow(hWnd, SW_SHOW);
    UpdateWindow(hWnd);

    // 消息循环
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) && IsWindow(hWnd)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}

// 保存位图为PNG文件
BOOL SaveBitmapToFile(HBITMAP hBitmap, LPCWSTR filename) {
    if (!g_ScreenshotTool.pGdipCreateBitmapFromHBITMAP ||
        !g_ScreenshotTool.pGdipSaveImageToFile) {
        return FALSE;
    }

    void* pBitmap = NULL;
    CLSID clsidPng;

    // 从HBITMAP创建GDI+位图
    if (g_ScreenshotTool.pGdipCreateBitmapFromHBITMAP(hBitmap, NULL, &pBitmap) != 0) {
        return FALSE;
    }

    // 获取PNG编码器CLSID
    if (GetEncoderClsid(L"image/png", &clsidPng) == -1) {
        if (g_ScreenshotTool.pGdipDisposeImage) {
            g_ScreenshotTool.pGdipDisposeImage(pBitmap);
        }
        return FALSE;
    }

    // 保存文件
    int result = g_ScreenshotTool.pGdipSaveImageToFile(pBitmap, filename, &clsidPng, NULL);

    // 清理资源
    if (g_ScreenshotTool.pGdipDisposeImage) {
        g_ScreenshotTool.pGdipDisposeImage(pBitmap);
    }

    return result == 0;
}

// 复制位图到剪贴板
BOOL CopyBitmapToClipboard(HBITMAP hBitmap) {
    if (!OpenClipboard(NULL)) {
        return FALSE;
    }

    EmptyClipboard();
    SetClipboardData(CF_BITMAP, hBitmap);
    CloseClipboard();

    return TRUE;
}

// 获取图像编码器CLSID
int GetEncoderClsid(const WCHAR* format, CLSID* pClsid) {
    if (!g_ScreenshotTool.pGdipGetImageEncodersSize ||
        !g_ScreenshotTool.pGdipGetImageEncoders) {
        return -1;
    }

    UINT num = 0;
    UINT size = 0;

    g_ScreenshotTool.pGdipGetImageEncodersSize(&num, &size);
    if (size == 0) return -1;

    ImageCodecInfo* pImageCodecInfo = (ImageCodecInfo*)malloc(size);
    if (pImageCodecInfo == NULL) return -1;

    g_ScreenshotTool.pGdipGetImageEncoders(num, size, pImageCodecInfo);

    for (UINT i = 0; i < num; ++i) {
        if (wcscmp(pImageCodecInfo[i].MimeType, format) == 0) {
            *pClsid = pImageCodecInfo[i].Clsid;
            free(pImageCodecInfo);
            return i;
        }
    }

    free(pImageCodecInfo);
    return -1;
}

// 更新状态栏文本
void UpdateStatusBar(LPCWSTR text) {
    if (g_ScreenshotTool.hStatusBar) {
        SendMessage(g_ScreenshotTool.hStatusBar, SB_SETTEXT, 0, (LPARAM)text);
    }
}

// 程序入口点
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // 初始化通用控件
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_BAR_CLASSES;
    InitCommonControlsEx(&icex);

    // 初始化GDI+
    if (!InitGdiplus()) {
        MessageBox(NULL, L"无法初始化GDI+", L"错误", MB_ICONERROR);
        return 1;
    }

    // 初始化应用程序
    if (!InitApplication(hInstance)) {
        ShutdownGdiplus();
        return 1;
    }

    // 创建主窗口
    if (!InitInstance(hInstance, nCmdShow)) {
        ShutdownGdiplus();
        return 1;
    }

    // 主消息循环
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    // 清理GDI+
    ShutdownGdiplus();

    return (int)msg.wParam;
}