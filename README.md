# Mini ECS Framework (C++17)

C++17로 직접 구현한 미니 ECS(Entity Component System) 프레임워크입니다.

Unity DOTS의 내부 동작 원리를 이해하고, C++ 핵심 개념을 학습하기 위해 제작했습니다.

---

## ECS란?

기존 OOP 방식은 객체가 데이터와 로직을 함께 가집니다.

```cpp
// OOP — 객체가 메모리에 흩어져 있어 캐시 미스 발생
class Enemy {
    Transform transform;
    Health health;
    AI ai;
};
```

ECS는 데이터를 종류별로 연속 배열에 모아 캐시 효율을 극대화합니다.

```
Entity  — 그냥 숫자(ID). 데이터를 직접 갖지 않음
Component — 순수 데이터만. 로직 없음
System  — 특정 컴포넌트를 가진 Entity만 처리하는 로직
```

---

## 아키텍처

```
include/ecs/
├── Entity.hpp          — Entity 타입 + ID 발급/재사용
├── ComponentPool.hpp   — Sparse Set 기반 컴포넌트 저장소
├── Registry.hpp        — 중앙 관리자 (타입 소거 패턴)
├── View.hpp            — 다중 컴포넌트 쿼리 이터레이터
├── System.hpp          — ISystem 인터페이스
├── World.hpp           — 시스템 등록 및 게임 루프 관리
├── JobSystem.hpp       — 스레드 풀 기반 병렬 처리
└── SequentialFor.hpp   — JobSystem과 동일한 API의 싱글스레드 버전
```

---

## 빌드 방법

**요구사항:** CMake 3.16 이상, C++17 지원 컴파일러

```bash
cmake -S . -B build
cmake --build build
./build/ecs_demo
```

---

## 사용법

### 컴포넌트 정의
```cpp
// 순수 데이터만, 함수 없음
struct Position { float x, y; };
struct Velocity  { float dx, dy; };
struct Health    { int hp; };
```

### Entity 생성 및 컴포넌트 추가
```cpp
Registry reg;

Entity player = reg.create();
reg.add<Position>(player, {0.f, 0.f});
reg.add<Velocity>(player, {1.f, 0.5f});
reg.add<Health>  (player, {100});

// rock — Position만 (움직이지 않음)
Entity rock = reg.create();
reg.add<Position>(rock, {5.f, 2.f});
```

### 시스템 작성
```cpp
class MovementSystem : public ISystem {
public:
    void update(Registry& reg) override {
        // Position + Velocity 둘 다 있는 Entity만 처리
        // rock은 Velocity 없으니 자동으로 제외됨
        for (auto [pos, vel] : reg.view<Position, Velocity>()) {
            pos.x += vel.dx;
            pos.y += vel.dy;
        }
    }
};
```

### 게임 루프
```cpp
World world(reg);
world.add_system<MovementSystem>();
world.add_system<HealthSystem>();

while (running) {
    world.update();  // 등록된 시스템 순서대로 실행
}
```

### 병렬 처리 (JobSystem)
```cpp
JobSystem js;

// Position + Velocity를 둘 다 가진 Entity를 코어 수만큼 나눠서 동시에 처리
js.parallel_for<Position, Velocity>(reg, [](Entity e, Position& pos, Velocity& vel) {
    pos.x += vel.dx;
    pos.y += vel.dy;
});

// 동일한 API — 내부는 순차 루프 (성능 비교용)
sequential_for<Position, Velocity>(reg, [](Entity e, Position& pos, Velocity& vel) {
    pos.x += vel.dx;
    pos.y += vel.dy;
});
```

---

## 핵심 구현 개념

### Sparse Set (ComponentPool)
O(1) 추가/삭제/조회, 캐시 친화적 순회를 동시에 만족하는 자료구조입니다.

```
sparse[entity_id] → dense 배열의 인덱스
dense[i]          → entity_id
components[i]     → 실제 컴포넌트 데이터 (연속 배열)
```

삭제 시 마지막 요소를 빈 자리로 이동(swap-remove)해서 배열의 연속성을 유지합니다.

### 타입 소거 (Registry)
`ComponentPool<Position>`, `ComponentPool<Health>` 등 서로 다른 타입을 하나의 `unordered_map`에 저장하기 위해 공통 부모 `IComponentPool`을 사용합니다.

```cpp
unordered_map<type_index, unique_ptr<IComponentPool>> pools;
```

### 가변 템플릿 + Fold Expression (View, JobSystem)
```cpp
template<typename... Ts>
bool qualifies(Entity e) const {
    return (pool<Ts>->has(e) && ...);  // Ts 개수만큼 자동으로 &&로 연결
}
```

### 스레드 풀 (JobSystem)
워커 스레드를 미리 생성해두고 작업 큐에서 태스크를 꺼내 실행합니다.

```
메인 스레드: 청크로 나눠서 tasks 큐에 push → done_cv 대기
워커 스레드: cv 대기 → 태스크 pop → 실행 → active_tasks 감소
            active_tasks == 0 이 되면 done_cv로 메인 스레드를 깨움
```

`std::mutex`로 큐에 대한 동시 접근을 막고, `std::atomic<int>`로 완료 카운터를 안전하게 관리합니다.

---

## 학습한 C++ 개념

| 개념 | 사용된 곳 |
|------|-----------|
| 템플릿 | ComponentPool, Registry, View, World |
| 가변 템플릿 | View, JobSystem, SequentialFor |
| Fold Expression | View, JobSystem, SequentialFor |
| 타입 소거 | Registry (IComponentPool) |
| unique_ptr | Registry, World |
| std::type_index | Registry의 풀 타입 키 |
| 구조분해 (auto [a,b]) | View 순회 |
| 이터레이터 패턴 | View::Iterator |
| std::thread | JobSystem 워커 스레드 |
| std::mutex / std::unique_lock | JobSystem 큐 동기화 |
| std::condition_variable | JobSystem 태스크 대기/완료 신호 |
| std::atomic | JobSystem 완료 카운터 |
| std::tuple / std::get | JobSystem·SequentialFor 풀 포인터 묶음 |
