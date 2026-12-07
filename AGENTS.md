# Repository Guidelines (저장소 기여 가이드)

## 프로젝트 구조와 모듈 구성

Win32/GDI와 FMOD를 사용하는 Windows용 C++20 게임입니다. 아래 경로는 작업 공간 루트를 기준으로 합니다.

- `PackAndJack/PackAndJack.sln`: 개발과 빌드에 사용할 Visual Studio 솔루션입니다.
- `PackAndJack/PackAndJack/`: 응용 프로그램, 장면, 객체, 컴포넌트, 충돌, 렌더링 및 매니저의 `.h`/`.cpp` 파일이 있습니다. 진입점은 `main.cpp`이며, `Core.cpp`가 업데이트와 렌더링을 조율합니다.
- `PackAndJack/Library/Fmod/`: 외부 라이브러리의 헤더와 라이브러리 파일이 있습니다.
- `PackAndJack/Output/build/Resource/`: 실행 중 사용하는 텍스처와 사운드 리소스입니다. x64 Debug와 Release 모두 이 경로를 사용합니다.
- `PackAndJack/Output/`, `x64/`, `.vs/`: 빌드 결과물이나 로컬 IDE 상태를 저장합니다. 변경 사항에 생성 파일을 포함하지 마세요.

## 빌드와 개발 명령어

v143 C++ 도구 집합과 Windows 10 SDK를 설치하고 Visual Studio 2022 Developer PowerShell을 사용하세요. 작업 공간 루트에서 실행합니다.

```powershell
msbuild .\PackAndJack\PackAndJack.sln /m /p:Configuration=Debug /p:Platform=x64
msbuild .\PackAndJack\PackAndJack.sln /m /p:Configuration=Release /p:Platform=x64
& .\PackAndJack\Output\build_debug\PackAndJack.exe
```

위 명령은 순서대로 x64 Debug 빌드, x64 Release 빌드, Debug 실행을 수행합니다. FMOD 런타임 DLL을 실행 파일과 같은 폴더 또는 `PATH`에 지정된 경로에 배치하세요. Visual Studio에서는 F5로 디버깅할 수 있습니다.

# 개발 규칙
- 사용자의 요청에 조금이라도 애매한 부분이 있다면 꼭 3가지의 제안을 기본으로 사용자에게 질문 후 사용자의 결정이 내려지기까지 작업을 대기 후 작업한다. (질문 패널을 답변 전에 닫지않게 하기 위함)
- 사용자가 요청하지않는 한 마음대로 파일이나 코드를 수정하지않는다.
- GDI객체를 만들 때는 변수 자료형을 그 GDI객체의 자료형 그대로 쓰고 SelectObject의 반환값을 그 자료형으로 캐스팅 시키는 식으로 작성한다.
또한 펜, 브러쉬 등등을 만들 때는 함수가 있다면 CreatePen,CreateBrush 함수를 사용한다.

## 코드 스타일과 이름 규칙

수정하는 파일의 기존 스타일을 따르세요. 대부분 탭으로 들여쓰고 중괄호를 별도 줄에 배치하지만, 일부 파일은 공백 네 칸을 사용합니다. 클래스·메서드·파일명은 PascalCase(`SceneManager.h`/`.cpp`), 지역 변수는 camelCase, 멤버 변수는 `m_` 접두사를 사용하세요. 구현 파일에서는 `pch.h`를 먼저 포함하세요. 기존 인코딩과 한국어 주석을 보존하세요. 저장소에 포매터나 린터 설정은 없습니다. 새 파일은 `.vcxproj`와 해당 `.filters` 파일에 등록하세요.

## 테스트 지침

자동화된 테스트 프레임워크나 커버리지 목표는 설정되어 있지 않습니다. x64 Debug와 Release를 모두 빌드하고, 변경 범위에 따라 시작 화면, 장면 전환, 입력, 렌더링, 충돌 및 오디오를 직접 확인하세요. 버그 수정 시에는 재현 절차와 확인 결과를 기록하세요.
도 명시하세요.

# 아트 규칙
bmp파일을 만들 때 배경색(투명 배경 부분)은 무조건 마젠타색(RGB(255,0,255)으로 통일한다.)
