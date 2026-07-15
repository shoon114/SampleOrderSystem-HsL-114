// Phase 0 스켈레톤 진입점.
// 실제 Composition Root(app::Application)는 Phase 4에서 구현 예정.
// 현재는 빌드 환경(vcpkg/nlohmann-json 연동, 소스 디렉터리 구조) 확인을 위한
// 최소한의 콘솔 출력만 수행한다.

#include <iostream>

#ifdef _DEBUG
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#endif

int main(int argc, char** argv) {
#ifdef _DEBUG
    // DEBUG build: GTest/GMock Unit Test 실행 (docs/rule/test.md).
    ::testing::InitGoogleMock(&argc, argv);
    return RUN_ALL_TESTS();
#else
    std::cout << "Hello, SampleOrderSystem" << std::endl;
    return 0;
#endif
}
