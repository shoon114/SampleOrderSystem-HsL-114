# CLAUDE.md

## 프로젝트 개요

**반도체 시료 생산/주문 관리 시스템 (Semiconductor Sample Production/Order Management System)**

반도체 시료(샘플)의 주문 접수부터 생산, 출고에 이르는 전체 과정을 관리하는 시스템이다.

## 기술 스택

- 언어: C++20
- 빌드/개발 환경: Visual Studio (vcxproj 기반), Windows
- 프로젝트 형태: Console Application (Win32 / x64, Debug / Release 구성)

## 핵심 아키텍처

MVC (Model-View-Controller) 패턴을 따른다. Model/View/Controller 각각에 대한 상세 명세는 요구 공학 단계(module level)에서 구체적으로 정의한다.

## 프로젝트 구조

- `SampleOrderSystem.slnx` : Visual Studio 솔루션 파일
- `SampleOrderSystem.vcxproj` : 프로젝트 빌드 설정
- 아직 소스 코드는 작성되지 않은 초기(스켈레톤) 상태

## 커밋 메시지 규칙

커밋 메시지 규칙은 [docs/rule/commit-msg.md](docs/rule/commit-msg.md) 참고.

## 개발 프로세스

개발 프로세스는 [docs/rule/development.md](docs/rule/development.md) 참고.

## 요구사항 문서

- Top Level: [docs/requirement/top_requirement.md](docs/requirement/top_requirement.md)
- Constraint: [docs/requirement/constraints.md](docs/requirement/constraints.md)
- Module List: [docs/requirement/module_list.md](docs/requirement/module_list.md)
