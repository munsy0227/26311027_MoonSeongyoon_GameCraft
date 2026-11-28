# 26311027_MoonSeongyoon_GameCraft

문성윤 · C++ 기말고사 게임 제작 과제 · 2026.10.15 시작

RebornBoss는 숲·호수·신전의 수호자를 차례로 쓰러뜨리는 2D 탄막 슈팅 게임이다. 스테이지마다 일반 적과 보스의 탄막이 달라지며, 세 보스는 각자 두 단계의 탄막과 전용 음악을 사용한다. 세 번째 보스 처치 후 엔딩으로 이어진다.

## Windows에서 실행

1. Visual Studio 2022에서 **C++를 사용한 데스크톱 개발** 워크로드, MSVC v143, Windows SDK를 설치한다.
2. [RebornBoss.sln](src/RebornBoss/RebornBoss.sln)을 열고 솔루션 탐색기에서 솔루션을 우클릭해 **NuGet 패키지 복원**을 실행한다. `glc2d`와 `Microsoft.DXSDK.D3DX`는 프로젝트의 `packages.config`에서 지정한다.
3. `Debug x64`로 빌드하고 실행한다. 시작 콘솔에 `Gameplay checks passed.`가 출력되는지 확인한다.
4. `Release x64`로 빌드한 뒤 탐색기에서 `RebornBoss.exe`를 실행한다. 빌드 시 실행 파일 옆에 `resources/`가 복사된다. 출력물을 옮겨 실행할 때는 이 폴더도 함께 옮긴다.

## 기본 조작과 진행

| 기능 | 키 |
|---|---|
| 이동·메뉴 선택 | 방향키 / 숫자패드 |
| 사격·메뉴 결정 | Z |
| 폭탄·메뉴 취소 | X |
| 저속 이동·피격 중심점 표시 | Shift |
| 일시정지·이전 화면 | Esc |
| 대사 진행 | Enter |

타이틀에서 `게임 시작`을 Z로 선택한다. 처음에는 1스테이지만 열리며, 1·2스테이지를 클리어하면 다음 스테이지가 열린다. 진행은 실행 파일 옆 `progress.txt`에 저장된다. WASD와 추가 키는 타이틀의 `조작법`에서 조작법 2를 선택해 사용할 수 있다.

## 문서

- [기획서](docs/게임기획서.md)
- [리소스 계획서](docs/리소스계획서.md)
- [4주차 검증 기록과 Windows 확인 절차](docs/week4-validation.md)
