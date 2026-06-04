#include <windows.h>
#include <string>
#include <cmath>

// Forward declaration
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

const int BTN_COUNT = 19;
HWND hDisplay;
HWND hButtons[BTN_COUNT];
bool isDarkTheme = true;

std::string currentInput = "0";
std::string previousInput = "";
std::string operation = "";
bool newNumber = true;

const wchar_t* buttonTexts[BTN_COUNT] = {
    L"AC", L"+/-", L"%", L"÷",
    L"7",  L"8",   L"9", L"×",
    L"4",  L"5",   L"6", L"−",
    L"1",  L"2",   L"3", L"+",
    L"0",  L".",   L"="
};

struct Theme {
    COLORREF bg, displayBg, displayText, btnGray, btnOrange, btnNumber, textColor;
};

Theme dark  = { RGB(20,20,20), RGB(0,0,0),   RGB(255,255,255), RGB(165,165,165), RGB(255,159,0), RGB(80,80,80), RGB(255,255,255) };
Theme light = { RGB(240,240,240), RGB(255,255,255), RGB(0,0,0), RGB(180,180,180), RGB(255,149,0), RGB(230,230,230), RGB(0,0,0) };
Theme currentTheme = dark;

void ApplyTheme(HWND hwnd) {
    currentTheme = isDarkTheme ? dark : light;
    SetClassLongPtr(hwnd, GCLP_HBRBACKGROUND, (LONG_PTR)CreateSolidBrush(currentTheme.bg));
    InvalidateRect(hwnd, NULL, TRUE);
}

void UpdateDisplay() {
    SetWindowTextA(hDisplay, currentInput.c_str());
}

void Calculate() {
    if (previousInput.empty() || operation.empty()) return;
    double num1 = std::stod(previousInput);
    double num2 = std::stod(currentInput);
    double result = 0.0;

    if (operation == "+")      result = num1 + num2;
    else if (operation == "−") result = num1 - num2;
    else if (operation == "×") result = num1 * num2;
    else if (operation == "÷") {
        if (num2 == 0) { currentInput = "Error"; UpdateDisplay(); return; }
        result = num1 / num2;
    }

    currentInput = std::to_string(result);
    while (!currentInput.empty() && currentInput.back() == '0') currentInput.pop_back();
    if (!currentInput.empty() && currentInput.back() == '.') currentInput.pop_back();

    operation.clear();
    previousInput.clear();
    newNumber = true;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = L"iPhoneCalc";
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(currentTheme.bg);

    RegisterClassExW(&wc);

    // ==================== THIS IS THE IMPORTANT LINE ====================
    HWND hwnd = CreateWindowW(L"iPhoneCalc", 
                              L"Calculator V1",        // ← Full title here
                              WS_OVERLAPPEDWINDOW, 
                              CW_USEDEFAULT, CW_USEDEFAULT, 
                              400, 650,
                              NULL, NULL, hInstance, NULL);
    // ====================================================================

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);
    ApplyTheme(hwnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HFONT hDisplayFont = NULL;
    static HFONT hButtonFont = NULL;

    switch (msg) {
        case WM_CREATE: {
            hDisplayFont = CreateFontW(88, 0, 0, 0, FW_BOLD, 0, 0, 0,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                DEFAULT_QUALITY, DEFAULT_PITCH, L"Segoe UI");

            hButtonFont = CreateFontW(34, 0, 0, 0, FW_MEDIUM, 0, 0, 0,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                DEFAULT_QUALITY, DEFAULT_PITCH, L"Segoe UI");

            hDisplay = CreateWindowW(L"STATIC", L"0",
                WS_CHILD | WS_VISIBLE | SS_RIGHT | SS_CENTERIMAGE,
                20, 40, 360, 130, hwnd, NULL, NULL, NULL);
            SendMessage(hDisplay, WM_SETFONT, (WPARAM)hDisplayFont, TRUE);

            // === Fixed button creation ===
            int idx = 0;
            for (int row = 0; row < 5; ++row) {
                for (int col = 0; col < 4; ++col) {
                    if (idx >= BTN_COUNT) break;

                    int x = 20 + col * 85;
                    int y = 190 + row * 78;
                    int w = 70;
                    int h = 65;

                    if (row == 4 && col == 0) {        // Wide 0 button
                        w = 155;
                    }

                    hButtons[idx] = CreateWindowW(L"BUTTON", buttonTexts[idx],
                        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                        x, y, w, h, hwnd, (HMENU)(100 + idx), NULL, NULL);

                    SendMessage(hButtons[idx], WM_SETFONT, (WPARAM)hButtonFont, TRUE);
                    idx++;
                }
            }
            break;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam) - 100;
            if (id < 0 || id >= BTN_COUNT) break;

            std::wstring ws(buttonTexts[id]);
            std::string btn(ws.begin(), ws.end());

            if (isdigit(btn[0]) || btn == ".") {
                if (newNumber) {
                    currentInput = (btn == ".") ? "0." : btn;
                    newNumber = false;
                } else {
                    if (btn == "." && currentInput.find('.') != std::string::npos) break;
                    if (currentInput == "0" && btn != ".") currentInput = btn;
                    else currentInput += btn;
                }
            } else if (btn == "AC") {
                currentInput = "0"; previousInput.clear(); operation.clear(); newNumber = true;
            } else if (btn == "+/-") {
                if (currentInput != "0" && currentInput != "Error")
                    currentInput = (currentInput[0] == '-') ? currentInput.substr(1) : "-" + currentInput;
            } else if (btn == "%") {
                double v = std::stod(currentInput) / 100.0;
                currentInput = std::to_string(v);
                while (!currentInput.empty() && currentInput.back() == '0') currentInput.pop_back();
            } else if (btn == "=") {
                Calculate();
            } else {
                if (!operation.empty()) Calculate();
                previousInput = currentInput;
                operation = btn;
                newNumber = true;
            }
            UpdateDisplay();
            break;
        }

        case WM_KEYDOWN:
        case WM_CHAR:
            if (wParam == 'T' || wParam == 't') {
                isDarkTheme = !isDarkTheme;
                ApplyTheme(hwnd);
                return 0;
            }
            if (wParam >= '0' && wParam <= '9') { currentInput += (char)wParam; newNumber = false; }
            else if (wParam == '.') {
                if (currentInput.find('.') == std::string::npos) currentInput += '.';
                newNumber = false;
            }
            else if (wParam == VK_RETURN) Calculate();
            else if (wParam == VK_BACK) {
                if (currentInput.length() > 1) currentInput.pop_back();
                else currentInput = "0";
            }
            else if (wParam == VK_ESCAPE) {
                currentInput = "0"; previousInput.clear(); operation.clear(); newNumber = true;
            }
            else if (wParam == '+') { operation = "+"; previousInput = currentInput; newNumber = true; }
            else if (wParam == '-') { operation = "−"; previousInput = currentInput; newNumber = true; }
            else if (wParam == '*') { operation = "×"; previousInput = currentInput; newNumber = true; }
            else if (wParam == '/') { operation = "÷"; previousInput = currentInput; newNumber = true; }

            UpdateDisplay();
            break;

        case WM_CTLCOLORBTN: {
            HDC hdc = (HDC)wParam;
            int id = GetDlgCtrlID((HWND)lParam) - 100;
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, currentTheme.textColor);

            COLORREF col = (id % 4 == 3) ? currentTheme.btnOrange :
                           (id < 3) ? currentTheme.btnGray : currentTheme.btnNumber;
            return (LRESULT)CreateSolidBrush(col);
        }

        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, currentTheme.displayText);
            SetBkColor(hdc, currentTheme.displayBg);
            return (LRESULT)CreateSolidBrush(currentTheme.displayBg);
        }

        case WM_SIZE: {
            RECT rc;
            GetClientRect(hwnd, &rc);
            int width = rc.right - rc.left;
            int height = rc.bottom - rc.top;

            MoveWindow(hDisplay, 20, 40, width - 40, 130, TRUE);

            int btnWidth = (width - 80) / 4;
            int btnHeight = (height - 280) / 5;
            if (btnHeight < 60) btnHeight = 60;
            if (btnWidth < 60) btnWidth = 60;

            int idx = 0;
            for (int row = 0; row < 5; ++row) {
                for (int col = 0; col < 4; ++col) {
                    if (idx >= BTN_COUNT) break;

                    int x = 25 + col * (btnWidth + 12);
                    int y = 190 + row * (btnHeight + 12);
                    int w = btnWidth;

                    if (row == 4 && col == 0) {
                        w = btnWidth * 2 + 10;
                        MoveWindow(hButtons[idx], x, y, w, btnHeight, TRUE);
                        col++;
                    } else if (row == 4 && col == 1) {
                        idx++;
                        continue;
                    } else {
                        MoveWindow(hButtons[idx], x, y, w, btnHeight, TRUE);
                    }
                    idx++;
                }
            }
            break;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}