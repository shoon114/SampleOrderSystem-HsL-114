# Commit Message Rule

## 기본 원칙

커밋의 성격에 따라 prefix를 붙이고, 서로 다른 성격의 변경은 하나의 커밋에 섞지 않고 독립된 커밋으로 분리한다.

## Prefix 규칙

| Prefix | 대상 |
| --- | --- |
| `[DOC]` | `docs` 디렉토리 내 수정 또는 markdown 파일 수정 |
| `[FEATURE]` | 기능 구현 사항 |
| `[REFACTORING]` | 리팩토링 수정사항 (기능 구현과 구분된 커밋으로 작성) |
| `[FIX]` | 버그 수정 (독립된 커밋으로 작성) |

## 형식

```
[PREFIX] 요약: 상세 설명
```

## 예시

```
[DOC] requirement: top requirement 추가.
```
