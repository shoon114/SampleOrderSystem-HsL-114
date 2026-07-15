// ConsoleView module에 대한 GTest 기반 Unit Test.
// docs/rule/test.md 규칙에 따라 DEBUG build에서만 컴파일된다.
#ifdef _DEBUG

#include "View/ConsoleView.h"

#include <gtest/gtest.h>

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace view {
namespace {

// std::cin / std::cout 를 테스트용 문자열 스트림으로 임시 교체(redirect)하고
// 테스트 종료 시 원래 버퍼로 복원하는 fixture.
class ConsoleViewTest : public ::testing::Test {
protected:
    void SetUp() override {
        originalCinBuf_ = std::cin.rdbuf();
        originalCoutBuf_ = std::cout.rdbuf();
        std::cout.rdbuf(output_.rdbuf());
    }

    void TearDown() override {
        std::cin.rdbuf(originalCinBuf_);
        std::cout.rdbuf(originalCoutBuf_);
    }

    // std::cin 이 지정한 데이터(라인들)를 순서대로 읽도록 설정한다.
    void redirectInput(const std::string& data) {
        input_.str(data);
        input_.clear();
        std::cin.rdbuf(input_.rdbuf());
    }

    std::string capturedOutput() const {
        return output_.str();
    }

    ConsoleView view_;
    std::istringstream input_;
    std::ostringstream output_;
    std::streambuf* originalCinBuf_ = nullptr;
    std::streambuf* originalCoutBuf_ = nullptr;
};

// haystack 안에 needle이 등장하는 횟수(겹치지 않게)를 센다.
int countOccurrences(const std::string& haystack, const std::string& needle) {
    int count = 0;
    std::size_t pos = 0;
    while ((pos = haystack.find(needle, pos)) != std::string::npos) {
        ++count;
        pos += needle.size();
    }
    return count;
}

// 생성자는 콘솔 코드페이지 설정(Win32 API 호출)만 수행하며 예외 없이 완료되어야 한다.
TEST_F(ConsoleViewTest, ConstructorDoesNotThrow) {
    EXPECT_NO_THROW(ConsoleView anotherView);
}

// showMessage: 메시지를 그대로 출력하고 줄바꿈을 추가한다.
TEST_F(ConsoleViewTest, ShowMessage_PrintsMessageWithNewline) {
    view_.showMessage("등록되었습니다.");

    EXPECT_EQ(capturedOutput(), "등록되었습니다.\n");
}

// showTable: 헤더와 각 컬럼의 최대 폭에 맞춰 정렬되고, 헤더 아래 구분선이 출력된다.
TEST_F(ConsoleViewTest, ShowTable_AlignsAsciiColumnsAndPrintsSeparator) {
    std::vector<std::string> headers = {"ID", "Name"};
    std::vector<std::vector<std::string>> rows = {
        {"1", "Alpha"},
        {"22", "B"},
    };

    view_.showTable(headers, rows);

    // 컬럼 폭: "ID"(2) vs "1"(1),"22"(2) -> 2 / "Name"(4) vs "Alpha"(5),"B"(1) -> 5
    std::string expected =
        "ID Name  \n"
        "---------\n"
        "1  Alpha \n"
        "22 B     \n";
    EXPECT_EQ(capturedOutput(), expected);
}

// showTable: 한글(3byte, 2칸 표시폭)이 섞인 데이터도 표시폭 기준으로 정렬된다.
TEST_F(ConsoleViewTest, ShowTable_AlignsKoreanColumnsByDisplayWidth) {
    std::vector<std::string> headers = {"시료명"};  // 표시폭 6
    std::vector<std::vector<std::string>> rows = {
        {"실리콘웨이퍼"},  // 표시폭 12
        {"AB"},            // 표시폭 2
    };

    view_.showTable(headers, rows);

    std::string expected =
        "시료명       \n"           // 표시폭 6 + padding 6 + space
        "-------------\n"           // totalWidth = 12 + 1 = 13
        "실리콘웨이퍼 \n"           // 표시폭 12, padding 0 + space
        "AB           \n";          // 표시폭 2, padding 10 + space
    EXPECT_EQ(capturedOutput(), expected);
}

// showTable: 행이 없을 때는 헤더와 구분선만 출력된다.
TEST_F(ConsoleViewTest, ShowTable_EmptyRows_PrintsHeaderAndSeparatorOnly) {
    std::vector<std::string> headers = {"A", "B"};
    std::vector<std::vector<std::string>> rows;

    view_.showTable(headers, rows);

    std::string expected =
        "A B \n"
        "----\n";
    EXPECT_EQ(capturedOutput(), expected);
}

// showTable: 행의 컬럼 수가 헤더보다 적어도 예외 없이 처리된다.
TEST_F(ConsoleViewTest, ShowTable_RowWithFewerColumnsThanHeaders_DoesNotThrow) {
    std::vector<std::string> headers = {"A", "B", "C"};
    std::vector<std::vector<std::string>> rows = {
        {"1"},
    };

    EXPECT_NO_THROW(view_.showTable(headers, rows));
}

// promptMenuSelection: 정상 범위의 번호를 입력하면 즉시 해당 값을 반환한다.
TEST_F(ConsoleViewTest, PromptMenuSelection_ValidSelection_ReturnsImmediately) {
    redirectInput("2\n");
    std::vector<std::string> items = {"시료 관리", "주문 접수", "모니터링"};

    int selection = view_.promptMenuSelection("메인 메뉴", items);

    EXPECT_EQ(selection, 2);
}

// promptMenuSelection: 숫자가 아닌 입력은 재입력을 요구하고, 이후 정상 입력 시 반환한다.
// 재입력 시 메뉴(title/항목)를 다시 출력하므로, title이 두 번 출력되었는지로 재시도 여부를 검증한다.
// (참고: ConsoleView.cpp가 UTF-8 BOM 없이 저장되어 있어, 재입력 안내 문구 자체의 정확한 바이트를
//  비교하는 것은 MSVC의 소스 인코딩 휴리스틱에 따라 불안정할 수 있어 title 반복 횟수로 검증한다.)
TEST_F(ConsoleViewTest, PromptMenuSelection_NonNumericInput_RetriesThenReturnsValid) {
    redirectInput("abc\n1\n");
    std::vector<std::string> items = {"등록", "조회"};

    int selection = view_.promptMenuSelection("하위 메뉴", items);

    EXPECT_EQ(selection, 1);
    EXPECT_EQ(countOccurrences(capturedOutput(), "하위 메뉴"), 2);
}

// promptMenuSelection: 목록 범위를 벗어난 번호는 재입력을 요구한다.
TEST_F(ConsoleViewTest, PromptMenuSelection_OutOfRangeInput_RetriesThenReturnsValid) {
    redirectInput("0\n5\n3\n");
    std::vector<std::string> items = {"A", "B", "C"};

    int selection = view_.promptMenuSelection("메뉴", items);

    EXPECT_EQ(selection, 3);
}

// promptMenuSelection: 숫자 뒤에 불필요한 문자가 붙은 입력(예: "1a")은 거부된다.
TEST_F(ConsoleViewTest, PromptMenuSelection_TrailingGarbage_RetriesThenReturnsValid) {
    redirectInput("1a\n2\n");
    std::vector<std::string> items = {"A", "B"};

    int selection = view_.promptMenuSelection("메뉴", items);

    EXPECT_EQ(selection, 2);
}

// promptText: 사용자가 입력한 원시 문자열을 그대로 반환한다(공백 포함).
TEST_F(ConsoleViewTest, PromptText_ReturnsRawInputLine) {
    redirectInput("Sample Wafer A\n");

    std::string text = view_.promptText("시료명");

    EXPECT_EQ(text, "Sample Wafer A");
}

// promptText: 빈 줄 입력 시 빈 문자열을 반환한다.
TEST_F(ConsoleViewTest, PromptText_EmptyLine_ReturnsEmptyString) {
    redirectInput("\n");

    std::string text = view_.promptText("비고");

    EXPECT_EQ(text, "");
}

// promptInt: 정상 정수 입력 시 해당 값을 반환한다.
TEST_F(ConsoleViewTest, PromptInt_ValidNumber_ReturnsInt) {
    redirectInput("42\n");

    int value = view_.promptInt("수량");

    EXPECT_EQ(value, 42);
}

// promptInt: 숫자가 아닌 입력은 재입력을 요구하고, 이후 정상 입력 시 반환한다.
// (label이 두 번 출력되었는지로 재시도 여부를 검증. 인코딩 관련 주의사항은 위 promptMenuSelection TC 참고.)
TEST_F(ConsoleViewTest, PromptInt_NonNumericInput_RetriesThenReturnsValid) {
    redirectInput("abc\n7\n");

    int value = view_.promptInt("수량");

    EXPECT_EQ(value, 7);
    EXPECT_EQ(countOccurrences(capturedOutput(), "수량"), 2);
}

// promptInt: 숫자 뒤에 불필요한 문자가 붙은 입력(예: "12abc")은 거부된다.
TEST_F(ConsoleViewTest, PromptInt_TrailingGarbage_RetriesThenReturnsValid) {
    redirectInput("12abc\n9\n");

    int value = view_.promptInt("수량");

    EXPECT_EQ(value, 9);
}

// promptInt: 음수도 정상적인 정수로 처리된다.
TEST_F(ConsoleViewTest, PromptInt_NegativeNumber_ReturnsInt) {
    redirectInput("-5\n");

    int value = view_.promptInt("보정값");

    EXPECT_EQ(value, -5);
}

// promptConfirm: 'Y' 또는 'y' 입력 시 true를 반환한다.
TEST_F(ConsoleViewTest, PromptConfirm_LowercaseY_ReturnsTrue) {
    redirectInput("y\n");

    EXPECT_TRUE(view_.promptConfirm("진행하시겠습니까?"));
}

TEST_F(ConsoleViewTest, PromptConfirm_UppercaseY_ReturnsTrue) {
    redirectInput("Y\n");

    EXPECT_TRUE(view_.promptConfirm("진행하시겠습니까?"));
}

// promptConfirm: 'N' 또는 'n' 입력 시 false를 반환한다.
TEST_F(ConsoleViewTest, PromptConfirm_UppercaseN_ReturnsFalse) {
    redirectInput("N\n");

    EXPECT_FALSE(view_.promptConfirm("삭제하시겠습니까?"));
}

TEST_F(ConsoleViewTest, PromptConfirm_LowercaseN_ReturnsFalse) {
    redirectInput("n\n");

    EXPECT_FALSE(view_.promptConfirm("삭제하시겠습니까?"));
}

// promptConfirm: Y/N 이외의 입력은 재입력을 요구하고, 이후 정상 입력 시 반환한다.
// (message가 세 번(잘못된 입력 2회 + 최초 1회) 출력되었는지로 재시도 여부를 검증.
//  인코딩 관련 주의사항은 위 promptMenuSelection TC 참고.)
TEST_F(ConsoleViewTest, PromptConfirm_InvalidInput_RetriesThenReturnsValid) {
    redirectInput("maybe\n\nY\n");

    bool result = view_.promptConfirm("계속하시겠습니까?");

    EXPECT_TRUE(result);
    EXPECT_EQ(countOccurrences(capturedOutput(), "계속하시겠습니까?"), 3);
}

}  // namespace
}  // namespace view

#endif  // _DEBUG
