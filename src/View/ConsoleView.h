#pragma once

#include <string>
#include <vector>

namespace view {

// 콘솔 화면 출력과 사용자 입력 수집만 담당하는 범용 I/O 컴포넌트.
// 비즈니스 로직을 포함하지 않으며, 특정 Controller/Model의 데이터 구조에
// 직접 의존하지 않는다.
class ConsoleView {
public:
    // 생성 시 콘솔 입출력 코드페이지를 UTF-8(65001)로 설정한다.
    ConsoleView();

    // 일반 메시지 출력.
    void showMessage(const std::string& message);

    // 표 형태 출력 (헤더 + 행 목록).
    void showTable(const std::vector<std::string>& headers,
                   const std::vector<std::vector<std::string>>& rows);

    // 메뉴 목록을 보여주고 번호 선택을 입력받는다. 실패 시 재입력을 반복한다.
    int promptMenuSelection(const std::string& title, const std::vector<std::string>& menuItems);

    // 레이블을 보여주고 사용자로부터 원시 문자열 입력을 받는다.
    std::string promptText(const std::string& label);

    // 레이블을 보여주고 정수 입력을 받는다. 숫자가 아닌 입력은 재입력을 요구한다.
    int promptInt(const std::string& label);

    // [Y]/[N] 확인 프롬프트.
    bool promptConfirm(const std::string& message);
};

} // namespace view
