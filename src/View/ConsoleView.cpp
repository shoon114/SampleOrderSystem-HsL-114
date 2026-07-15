#include "View/ConsoleView.h"

#include <Windows.h>

#include <iostream>
#include <limits>
#include <sstream>

namespace view {

namespace {

// 문자열의 화면 표시 폭(대략적인 byte 길이 기준)을 계산한다.
// UTF-8 한글은 3byte이지만 콘솔에서는 2칸을 차지하므로 이를 근사 처리한다.
std::size_t displayWidth(const std::string& text) {
    std::size_t width = 0;
    std::size_t i = 0;
    while (i < text.size()) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c < 0x80) {
            width += 1;
            i += 1;
        } else if ((c & 0xE0) == 0xC0) {
            width += 2;
            i += 2;
        } else if ((c & 0xF0) == 0xE0) {
            width += 2;
            i += 3;
        } else if ((c & 0xF8) == 0xF0) {
            width += 2;
            i += 4;
        } else {
            width += 1;
            i += 1;
        }
    }
    return width;
}

void printPadded(const std::string& text, std::size_t columnWidth) {
    std::cout << text;
    std::size_t used = displayWidth(text);
    if (used < columnWidth) {
        std::cout << std::string(columnWidth - used, ' ');
    }
    std::cout << ' ';
}

} // namespace

ConsoleView::ConsoleView() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
}

void ConsoleView::showMessage(const std::string& message) {
    std::cout << message << std::endl;
}

void ConsoleView::showTable(const std::vector<std::string>& headers,
                             const std::vector<std::vector<std::string>>& rows) {
    std::vector<std::size_t> columnWidths(headers.size(), 0);
    for (std::size_t col = 0; col < headers.size(); ++col) {
        columnWidths[col] = displayWidth(headers[col]);
    }
    for (const auto& row : rows) {
        for (std::size_t col = 0; col < row.size() && col < columnWidths.size(); ++col) {
            std::size_t width = displayWidth(row[col]);
            if (width > columnWidths[col]) {
                columnWidths[col] = width;
            }
        }
    }

    for (std::size_t col = 0; col < headers.size(); ++col) {
        printPadded(headers[col], columnWidths[col]);
    }
    std::cout << std::endl;

    std::size_t totalWidth = 0;
    for (std::size_t col = 0; col < columnWidths.size(); ++col) {
        totalWidth += columnWidths[col] + 1;
    }
    std::cout << std::string(totalWidth, '-') << std::endl;

    for (const auto& row : rows) {
        for (std::size_t col = 0; col < row.size(); ++col) {
            std::size_t width = (col < columnWidths.size()) ? columnWidths[col] : 0;
            printPadded(row[col], width);
        }
        std::cout << std::endl;
    }
}

int ConsoleView::promptMenuSelection(const std::string& title, const std::vector<std::string>& menuItems) {
    while (true) {
        std::cout << title << std::endl;
        for (std::size_t i = 0; i < menuItems.size(); ++i) {
            std::cout << "  " << (i + 1) << ". " << menuItems[i] << std::endl;
        }
        std::cout << "선택> ";

        int selection = 0;
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            continue;
        }

        std::istringstream iss(line);
        if ((iss >> selection) && iss.eof() &&
            selection >= 1 && static_cast<std::size_t>(selection) <= menuItems.size()) {
            return selection;
        }

        std::cout << "잘못된 입력입니다. 다시 선택해주세요." << std::endl;
    }
}

std::string ConsoleView::promptText(const std::string& label) {
    std::cout << label << "> ";
    std::string line;
    std::getline(std::cin, line);
    return line;
}

int ConsoleView::promptInt(const std::string& label) {
    while (true) {
        std::cout << label << "> ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            continue;
        }

        std::istringstream iss(line);
        int value = 0;
        if ((iss >> value) && iss.eof()) {
            return value;
        }

        std::cout << "숫자를 입력해주세요." << std::endl;
    }
}

bool ConsoleView::promptConfirm(const std::string& message) {
    while (true) {
        std::cout << message << " [Y]/[N]> ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cin.clear();
            continue;
        }

        if (line == "Y" || line == "y") {
            return true;
        }
        if (line == "N" || line == "n") {
            return false;
        }

        std::cout << "Y 또는 N을 입력해주세요." << std::endl;
    }
}

} // namespace view
