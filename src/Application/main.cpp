// 프로그램 진입점.
// DEBUG 빌드에서는 GTest/GMock 기반 단위 테스트를 실행하고,
// RELEASE 빌드에서는 Composition Root(app::Application)를 생성해 실제 콘솔
// 애플리케이션을 실행한다. (docs/design/modules/application.md)

#ifdef _DEBUG
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#else
#include "Application/Application.h"
#endif

int main(int argc, char** argv) {
#ifdef _DEBUG
    // DEBUG build: GTest/GMock Unit Test 실행 (docs/rule/test.md).
    ::testing::InitGoogleMock(&argc, argv);
    return RUN_ALL_TESTS();
#else
    return app::Application().run();
#endif
}
