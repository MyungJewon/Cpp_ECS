# =====================================================================
# CMakeLists.txt — 빌드 설정 파일
#
# [이 파일이 필요한 이유]
# C++는 컴파일 언어라 소스코드를 직접 실행할 수 없고
# 컴파일러(g++, clang++)가 .cpp 파일을 실행 파일로 변환해야 함
# CMake는 "어떤 파일을 어떻게 컴파일할지"를 정의하는 빌드 시스템
# C#의 .csproj 파일과 동일한 역할
# =====================================================================

# cmake_minimum_required — 이 프로젝트가 요구하는 CMake 최소 버전
# 3.16을 쓴 이유: target_include_directories 같은 현대적인 기능이
# 3.16부터 안정적으로 동작하고, 2019년 이후 대부분의 환경에 설치되어 있어서
# 너무 낮으면 기능이 없고, 너무 높으면 구버전 환경에서 빌드 불가
cmake_minimum_required(VERSION 3.16)

# project — 프로젝트 이름 설정
# C#의 솔루션 이름과 동일한 역할
project(Cpp_ECS)

# set — 변수 설정
# CMAKE_CXX_STANDARD 17 — C++17 문법을 사용하겠다는 선언
# 17을 쓴 이유: if constexpr, structured bindings (auto [pos, vel]),
# std::optional 등 이 프로젝트에서 쓰는 문법들이 C++17부터 지원됨
set(CMAKE_CXX_STANDARD 17)

# CMAKE_CXX_STANDARD_REQUIRED ON — C++17이 없으면 빌드를 아예 중단
# OFF면 컴파일러가 조용히 구버전으로 빌드해서 이상한 에러가 날 수 있음
# ON으로 해두면 "C++17 없음" 에러가 명확하게 나와서 원인 파악이 쉬움
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# add_executable — 실행 파일을 만드는 명령
# ecs_demo     — 만들어질 실행 파일 이름 (./build/ecs_demo)
# examples/main.cpp — 컴파일할 소스 파일
# C#의 "빌드하면 ECS_demo.exe가 나온다" 와 동일
add_executable(ecs_demo examples/main.cpp)

# target_include_directories — 헤더 파일을 어디서 찾을지 알려줌
# ecs_demo     — 어떤 타겟에 적용할지
# PRIVATE      — ecs_demo 내부에서만 이 경로를 사용 (외부 프로젝트에는 노출 안 함)
# include      — include/ 폴더에서 헤더를 찾겠다는 뜻
# 이게 없으면 #include "ecs/Entity.hpp" 를 찾지 못해서 컴파일 에러
target_include_directories(ecs_demo PRIVATE include)
