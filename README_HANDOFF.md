# reVC 작업 인수인계

기준: 2026-11-28, Windows. 이 문서는 대화에서 진행한 작업과 확인 범위를 다음 AI에게 전달한다. 원본 프로젝트 안내는 [README.md](README.md)를 참고한다.

## 사용자 선호와 현재 범위

- 사용자는 질문을 반복하기보다 기존 맥락을 바탕으로 직접 구현하기를 원한다. 허락이 이미 주어진 작업은 계속 진행한다.
- 사용자는 컴퓨터 유즈로 게임을 조작하는 것을 원하지 않았다. 실행이 필요할 때는 게임을 직접 실행하고 사용자가 화면을 볼 수 있게 한다. 실행 중인 게임을 임의로 종료하거나 저장 내용을 건드리지 않는다.
- 마지막 HUD 작업에서는 **테스트하지 말고 구현하라**고 명시했다. 당시 컴파일과 설치는 했지만 게임 실행이나 HUD 동작 테스트는 하지 않았다. 이후 사용자의 새 지시에 따라 판단한다.
- 래그돌은 시험판이 몸을 구기거나 발작하는 문제가 있어 사용자가 **빼고 진행하자**고 했다. 관련 실험 코드와 연결은 제거됐다. 다시 추가하라는 새 요청 없이 되살리지 않는다.
- 사용자는 실제 게임 코드를 활용한 개선을 선호하며, 설정만 바꾸는 식의 그래픽 개선에 불만을 표시했다.
- 원래 요청에는 NPC 생활 루틴·경찰·교통 AI, 조명과 환경 개선, 실내 운전 시점 등이 있었다. 이후 사용자가 일단 HUD만 완성하도록 범위를 좁혔다. 이후 작업 시 이를 완료된 것처럼 가정하지 않는다.

## 경로와 현재 실행 상태

- 작업 폴더: `C:\Users\tmtms\Desktop\reVC-miami-plus`
- 실제 게임 폴더: `C:\Program Files\Rockstar Games\Grand Theft Auto Vice City`
- 실제 실행 파일: 게임 폴더의 `reVC.exe`
- 빌드 결과: `bin\win-x86-librw_d3d9-mss\Release\reVC.exe`
- 확인 시점에 `reVC` 프로세스는 없었다. 실제 게임 exe와 빌드 exe의 SHA-256은 둘 다 `67D6FE9E46A9B4F44DD52B403BDEB5C45847F73E4A5FD5E956A3D0B7415F7863`였다. 이후 변경될 수 있으니 다시 확인할 것.
- 이 폴더에는 `.git`이 없어 `git status`를 사용할 수 없다. 빌드 중 나오는 `fatal: not a git repository`는 버전 문자열 생성 과정의 메시지이며, 최근 빌드는 종료 코드 0으로 완료됐다.
- 예전 실행 파일 백업은 작업 폴더의 `reVC-before-*.exe`에 있고, 그래픽 설정 백업은 `reVC-before-graphics.ini`다. 사용자의 실제 저장 파일과 번역 파일은 변경 전에 별도 보존한다.

### 빌드

PowerShell에서 작업 폴더 기준:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe' build\reVC.sln /m /p:Configuration=Release /p:Platform=win-x86-librw_d3d9-mss /p:PostBuildEventUseInBuild=false /v:minimal
```

`PostBuildEventUseInBuild=false`는 빌드가 실행 중인 게임 폴더의 exe를 자동 교체하지 않도록 한다. 설치 전 `Get-Process -Name reVC -ErrorAction SilentlyContinue`로 확인하고, 게임이 종료된 상태에서 빌드 결과를 게임 폴더에 복사한다. 사용자가 실행을 원한다면 PowerShell `Start-Process`에서 게임 폴더를 작업 디렉터리로 지정해 직접 실행한다.

## 한국어와 글꼴

- 게임에서 실제 편집·사용하는 파일은 **게임 폴더의 `TEXT\korean.txt`**다. UTF-8 텍스트이며 각 줄은 `[키] 번역문` 형식이다. 원문과 번역을 나란히 배치하지 않는다. 사용자가 직접 수정한 내용이 있으므로 덮어쓰거나 자동 생성본으로 바꾸지 않는다.
- `gamefiles\TEXT\korean-key-text.txt` 등 작업 폴더의 편집 보조 파일은 실제 게임 파일과 다를 수 있다. 참조 원문과 정확히 같은 줄이 남아 있어도 크레딧·키 이름 등 의도적으로 동일한 문자열일 수 있다. 한국어 대사 전체의 번역 품질이나 완성도를 확인한 것은 아니다.
- 요청에 따라 `[INT4_K:INTRO]`, `[INTRO3:INTRO]`는 `너는 어쩔 꺼야?`로 수정돼 있다.
- 한국어는 영어를 덮는 방식이 아닌 별도 한국어 선택 언어로 추가됐다. 로더는 `src\text\Text.cpp`, 글리프 렌더링은 `src\renderer\Font.cpp`다. 텍스트 로더는 한 번 읽은 내용을 캐시하므로 파일 수정 후 게임을 재실행해야 한다.
- 글꼴은 **NanumSquare Neo ExtraBold**. 설치 파일은 `%LOCALAPPDATA%\Microsoft\Windows\Fonts\NanumSquareNeo-dEb.ttf`. 사용자가 현재 서체를 마음에 들어 했으므로 별도 요청 없이 다른 글꼴로 바꾸지 않는다. 한글은 보이지만 일부 일반 텍스트가 세로로 늘어난다는 피드백에 따라 글리프 높이를 제한했다. 지역명·미션명은 기존 비율을 유지하려는 코드다. 실제 모든 화면의 결과는 검증되지 않았다.
- 디버그 메뉴는 게임 중 `Ctrl+M`으로 토글한다. `NoMovies=0`이 현재 설정이며 `NoMovies=1`은 시작 로고와 인트로 영상을 건너뛴다.

## 최근 설치한 HUD

구현 위치: `src\renderer\Hud.cpp`, `Hud.h`, `src\core\Radar.cpp`, `src\core\MenuScreensCustom.cpp`, `src\text\Text.cpp`.

- 무기 전환 시 소유 슬롯을 잠시 가로로 표시한다. 텍스처가 로드되지 않은 무기는 슬롯 번호를 표시한다. 완전한 휠 방식이 아니라 **가로 슬롯 표시**다.
- 체력·방어구 막대와 차량 속도계(km/h)를 추가했다. 속도 표시값만 시간 기반으로 부드럽게 보간한다.
- 미니맵 테두리 색을 변경하고 차량 속도에 따른 줌 변화를 부드럽게 보간한다. 지형 데이터나 지도 텍스처를 새로 만든 것은 아니다.
- `설정 → HUD 설정`에 속도계, 상태 막대, 무기 선택 표시, 부드러운 미니맵 줌 토글을 넣었다. 값은 `reVC.ini`의 `[Display]`에 저장된다.
- **중요:** 사용자 지시에 따라 마지막 HUD 빌드의 게임 실행·시각적 배치·조작 테스트는 하지 않았다. 겹침, 아이콘 누락, 속도 단위와 저장된 설정 동작을 실제 플레이에서 확인하지 못했다.

## 저장·1인칭·사격

- ESC → 저장 메뉴 → 저장하기/불러오기. 수동 저장은 기존 8개 슬롯을 이용하고 미션 중에는 막는다. `src\core\Frontend.cpp`, `MenuScreens*.cpp`, `src\save\PCSave.cpp`를 확인할 것. 수동 저장은 임시 파일을 쓴 뒤 교체하며, ESC 저장에는 기존 저장 지점의 6시간 경과를 적용하지 않도록 했다.
- `COMMAND_REGISTER_MISSION_PASSED`에서 자동 저장을 예약하고, 미션 종료와 컷신이 끝난 후 안전 조건이 유지되면 별도 `GTAVCsf10.b`에 저장한다. 기존 수동 1~8번과 미션 재시도 9번을 분리한다. 구현은 `src\control\Script3.cpp`, `src\save\GenericGameStorage.cpp`, `src\core\Game.cpp`. 불러오기 화면에서 자동 저장을 선택할 수 있다.
- 수동 저장·덮어쓰기 실패·미션 완료 자동 저장·재실행 후 불러오기는 **실제 엔드투엔드로 확인되지 않았다**. 실험 시 사용자의 저장 파일을 먼저 백업하고, 가능하면 격리된 저장 경로를 사용한다.
- 도보 카메라 전환에 1인칭을 추가했다. 관련 코드는 `src\core\Camera.cpp`, `Cam.cpp`, `src\peds\Ped.cpp`, `PlayerPed.cpp`, `src\weapons\Weapon.cpp`. 플레이어의 몸과 무기를 표시하고 카메라 내부의 머리만 숨기는 방식이다. 사용자는 기존 버전에서 몸이 안 보이고 달리기가 잘 안 된다고 했고 이후 수정했지만, 수정 후 실제 동작은 확인되지 않았다.
- M4를 조준할 때 강제 고정 1인칭으로 전환되지 않도록 수정해 현재 빌드에 포함했다. 사용자가 직접 선택한 도보 1인칭은 별도다. 명중 방향, 이동·사격, 카메라 전환과 다른 무기는 실제 플레이 검증이 필요하다.
- 차량 1인칭의 운전석 위치와 마우스 시점 회전도 코드에 추가돼 있지만, 다양한 차종의 내부 모델이나 시점 가림은 검증되지 않았다.

## 렌더링과 남은 문제

- 현재 렌더러는 **librw Direct3D 9**, 32비트다. 예전 요청에 있던 Vulkan 직접 구현은 **완료되지 않았다**. 게임 폴더에 DXVK `d3d9.dll`은 없으며, Vulkan으로 동작한다고 말하면 안 된다. 당시 사용자는 Vulkan 관련 외부 파일 추가를 원치 않았다.
- 현재 설정은 1920×1080, `MultiSampling=2`(4× MSAA), `DrawDistance=1.5`, `MotionBlur=0`, `VehiclePipeline=1`, `NeoRimLight=1`, `NeoLightMaps=1`, `VSync=0`, `FrameLimiter=0`. FPS 제한과 수직동기화는 사용자가 꺼 둔 상태다. 임의로 변경하기 전에 맥락을 살핀다.
- 직접 수정한 그래픽 코드: `src\rw\TexRead.cpp`의 기존 밉맵 텍스처 전환 개선, `src\extras\custompipes.cpp`의 256 반사 맵, 차량 반사 셰이더 법선 정규화, `src\extras\postfx.cpp`와 `shaders\colourfilterVC_PS.hlsl`의 약한 밝은 부분 번짐, 플레이어 실루엣 그림자(`src\renderer\Shadows.cpp`). D3D9에서 멀티샘플 메인 화면과 단일 샘플 오프스크린 깊이 버퍼의 호환도 수정했다.
- D3D9 셰이더 원본을 바꾸면 `fxc.exe`로 `.cso`를 재생성하고 `src\extras\shaders\obj\*.inc`의 내장 바이트도 갱신해야 한다. `tests\graphics_postfx_test.cpp`, `tests\graphics_depth_test.cpp`는 당시 별도 장치 검사에 사용됐다. 일부 장치 검사는 통과했지만 게임 내 주행·야간·비·해상도 변경·장치 리셋의 전체 시각적 검증은 아니다. 마지막 플레이어 그림자 코드는 빌드됐으나 게임 내 동작을 확인하지 않았다.
- 사용자는 이전에 60 FPS에서 달리기가 지나치게 빠르는 등 여러 FPS 버그를 보고했다. `PlayerPed.cpp`, `Ped.cpp`, `Physical.cpp`, `Cam.cpp` 등에 일부 시간 단계 보정이 있지만 **전부 해결됐다고 검증되지 않았다**. 원인을 재현하고 30/60 FPS의 이동·물리·차량 동작을 비교해야 한다.
- `src\peds\CivilianPed.cpp`에 무작위 시민의 짧은 주변 살피기, `CopPed.cpp`의 접근 방향 판정, `CarCtrl.cpp`의 보행자 시야·차량 회피 좌표, `Weather.cpp`의 비·구름 전환 수정이 있다. 전체 NPC 생활 루틴, 고도화된 경찰·교통 AI가 완성됐다는 뜻은 아니다.

## 안전한 다음 단계

1. 최신 사용자 지시를 확인하고, 현재 프로세스와 실제 exe/설정 상태를 다시 읽는다. 실행 중인 게임과 사용자의 저장·번역은 보호한다.
2. 사용자가 테스트를 허용하면 HUD 항목부터 실제 화면의 위치, 표시, 끄기/켜기와 설정 재시작 지속 여부를 확인한다. 허용하지 않았다면 실행하거나 조작하지 않는다.
3. 저장과 1인칭·사격, FPS, 플레이어 그림자는 각각 실제 조건에서 별도로 확인한다. 컴파일 성공이나 창이 뜬 사실을 기능 전체가 검증된 것으로 표현하지 않는다.
