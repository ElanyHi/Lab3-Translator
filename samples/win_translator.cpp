#include "translator.h"
#include <windows.h>
#include <string>
#include <sstream>
#include <iomanip>
#include <map>

#define ID_EDIT_EXPR   101
#define ID_BTN_CALC    102
#define ID_EDIT_RPN    103
#define ID_EDIT_RES    104
#define ID_EDIT_VARS   105
#define ID_BTN_CLEAR   106

std::map<std::string, double> g_variables;
HWND hEditExpr, hEditRpn, hEditRes, hEditVars;

bool isValidVarName(const std::string& name) {
    if (name.empty() || name == "exit" ||
        name == "PI" || name == "E" || name == "FI" ||
        name == "exp" || name == "log" || name == "sin") {
        return false;
    }
    for (char c : name) {
        if (!std::isalpha(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

std::string formatDouble(double v) {
    std::ostringstream oss;
    oss << std::setprecision(12) << v; // точность
    return oss.str();
}

std::string postfixToString(const MyVector<std::shared_ptr<Token>>& postfix) {
    std::string res;
    for (size_t i = 0; i < postfix.size(); ++i) {
        if (i > 0) res += " ";
        res += postfix[i]->str_val;
    }
    return res;
}

void UpdateVarsBox() {
    std::string text;
    for (const auto& [k, v] : g_variables) {
        text += k + " = " + formatDouble(v) + "\r\n";
    }
    SetWindowTextA(hEditVars, text.c_str());
}

void OnCalculate() {
    char buf[1024] = {0};
    GetWindowTextA(hEditExpr, buf, sizeof(buf));
    std::string input(buf);

    if (input.find_first_not_of(" \t\r\n") == std::string::npos) return;

    try {
        size_t eq_pos = input.find('=');
        std::string expr_to_eval = input;
        std::string assigned_var;

        if (eq_pos != std::string::npos) {
            assigned_var = input.substr(0, eq_pos);
            size_t start = assigned_var.find_first_not_of(" \t");
            size_t end = assigned_var.find_last_not_of(" \t");
            assigned_var = (start == std::string::npos) ? "" : assigned_var.substr(start, end - start + 1);

            if (!isValidVarName(assigned_var)) {
                throw std::runtime_error("Syntax error: invalid variable name '" + assigned_var + "'");
            }
            expr_to_eval = input.substr(eq_pos + 1);
        }

        auto tokens = tokenize(expr_to_eval);
        auto postfix = toPostfix(tokens);
        double val = evaluatePostfix(postfix, g_variables);

        if (!assigned_var.empty()) {
            g_variables[assigned_var] = val;
            UpdateVarsBox();
            SetWindowTextA(hEditRes, (assigned_var + " = " + formatDouble(val)).c_str());
        } else {
            SetWindowTextA(hEditRes, formatDouble(val).c_str());
        }
        SetWindowTextA(hEditRpn, postfixToString(postfix).c_str());
    } catch (const std::exception& e) {
        SetWindowTextA(hEditRes, (std::string("Error: ") + e.what()).c_str());
        SetWindowTextA(hEditRpn, "-");
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        HFONT hFont = CreateFontA(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        auto setFont = [&](HWND h) { SendMessageA(h, WM_SETFONT, (WPARAM)hFont, TRUE); };

        HWND lbl1 = CreateWindowA("STATIC", "Expression (e.g. log(2, 8) + PI or x = 5):",
            WS_VISIBLE | WS_CHILD, 15, 12, 390, 20, hwnd, nullptr, nullptr, nullptr);
        setFont(lbl1);

        hEditExpr = CreateWindowA("EDIT", "",
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 15, 36, 290, 28, hwnd, (HMENU)ID_EDIT_EXPR, nullptr, nullptr);
        setFont(hEditExpr);

        HWND btnCalc = CreateWindowA("BUTTON", "Calculate",
            WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON, 315, 35, 100, 30, hwnd, (HMENU)ID_BTN_CALC, nullptr, nullptr);
        setFont(btnCalc);

        HWND lbl2 = CreateWindowA("STATIC", "Result:",
            WS_VISIBLE | WS_CHILD, 15, 76, 100, 20, hwnd, nullptr, nullptr, nullptr);
        setFont(lbl2);

        hEditRes = CreateWindowA("EDIT", "",
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_READONLY | ES_AUTOHSCROLL, 15, 98, 400, 28, hwnd, (HMENU)ID_EDIT_RES, nullptr, nullptr);
        setFont(hEditRes);

        HWND lbl3 = CreateWindowA("STATIC", "Postfix (RPN):",
            WS_VISIBLE | WS_CHILD, 15, 136, 250, 20, hwnd, nullptr, nullptr, nullptr);
        setFont(lbl3);

        hEditRpn = CreateWindowA("EDIT", "",
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_READONLY | ES_AUTOHSCROLL, 15, 158, 400, 26, hwnd, (HMENU)ID_EDIT_RPN, nullptr, nullptr);
        setFont(hEditRpn);

        HWND lbl4 = CreateWindowA("STATIC", "Saved variables:",
            WS_VISIBLE | WS_CHILD, 15, 196, 220, 20, hwnd, nullptr, nullptr, nullptr);
        setFont(lbl4);

        HWND btnClear = CreateWindowA("BUTTON", "Clear",
            WS_VISIBLE | WS_CHILD, 325, 193, 90, 24, hwnd, (HMENU)ID_BTN_CLEAR, nullptr, nullptr);
        setFont(btnClear);

        hEditVars = CreateWindowA("EDIT", "",
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_MULTILINE | ES_READONLY | WS_VSCROLL,
            15, 220, 400, 90, hwnd, (HMENU)ID_EDIT_VARS, nullptr, nullptr);
        setFont(hEditVars);
        break;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == ID_BTN_CALC) {
            OnCalculate();
        } else if (LOWORD(wParam) == ID_BTN_CLEAR) {
            g_variables.clear();
            UpdateVarsBox();
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "TranslatorWinClass";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);

    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("TranslatorWinClass", "Arithmetic Translator",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 445, 365, nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg = {};
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN) {
            OnCalculate();
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}