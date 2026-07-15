// Phase 0 스켈레톤 진입점.
// 실제 Composition Root(app::Application)는 Phase 4에서 구현 예정.
// 현재는 빌드 환경(vcpkg/nlohmann-json 연동, 소스 디렉터리 구조) 확인을 위한
// 최소한의 콘솔 출력만 수행한다.

#include <iostream>

int main() {
    std::cout << "Hello, SampleOrderSystem" << std::endl;
    return 0;
}
