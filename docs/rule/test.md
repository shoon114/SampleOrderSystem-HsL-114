# Test Rule

## 기본 원칙

1. 각 module API는 GTest/GMock 기반 Test Case(TC)를 작성하고 검증한다.
2. GMock TC를 위해 작성된 코드는 Visual Studio **DEBUG** build mode에서만 빌드되도록 `_DEBUG` 매크로로 조건 처리한다.
3. System Test는 Visual Studio **RELEASE** build mode에서 실제 사용자 콘솔 입력/출력을 기준으로 검증한다.
