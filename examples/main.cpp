// =====================================================================
// main.cpp — ECS 프레임워크 사용 예시
//
// [이 파일의 역할]
// Entity, ComponentPool, Registry, View, System, World를
// 실제로 어떻게 쓰는지 보여주는 진입점
// 게임으로 치면 "게임 시작 시 초기화 + 메인 루프"에 해당
// =====================================================================

#include <iostream>      // std::cout — C#의 Console.WriteLine과 동일
#include "ecs/World.hpp" // World를 include하면 System → Registry → View → ComponentPool → Entity
                         // 순서로 연쇄 include되어 모든 ECS 파일이 한 번에 불러와짐

// =====================================================================
// 컴포넌트 정의 — 순수 데이터만, 함수 없음
// C#의 struct와 동일
// ECS에서 컴포넌트는 로직 없이 데이터만 갖는 것이 원칙
// =====================================================================

struct Position { float x, y; };   // 위치 — Unity의 Transform.position과 동일
struct Velocity  { float dx, dy; }; // 속도 — 매 프레임 Position에 더해질 이동량
struct Health    { int hp; };       // 체력 — 매 프레임 HealthSystem이 1씩 감소시킴

// =====================================================================
// 시스템 정의 — ISystem을 상속해서 update()를 구현
// C#의 interface 구현과 동일: class MovementSystem : ISystem
// 시스템은 데이터(컴포넌트)를 직접 갖지 않고 Registry에서 꺼내서 처리
// =====================================================================

// Position과 Velocity를 둘 다 가진 Entity를 이동시키는 시스템
class MovementSystem : public ISystem {
public:
    // override — 부모(ISystem)의 update()를 이 함수로 교체
    // C#의 override 키워드와 동일
    void update(Registry& reg) override {
        // Position과 Velocity 둘 다 있는 Entity만 순회
        // rock은 Velocity가 없으므로 이 루프에 포함되지 않음
        for (auto [pos, vel] : reg.view<Position, Velocity>()) {
            pos.x += vel.dx; // 현재 위치에 속도를 더해서 이동
            pos.y += vel.dy;
        }
    }
};

// Health를 가진 모든 Entity의 HP를 매 프레임 1씩 감소시키는 시스템
class HealthSystem : public ISystem {
public:
    void update(Registry& reg) override {
        // Health가 있는 Entity만 순회
        // rock은 Health가 없으므로 이 루프에 포함되지 않음
        for (auto [hp] : reg.view<Health>()) {
            hp.hp -= 1; // 매 프레임 HP 1 감소
        }
    }
};

// 모든 Entity의 현재 상태를 출력하는 디버그용 시스템
class PrintSystem : public ISystem {
public:
    void update(Registry& reg) override {
        std::cout << "--- 상태 ---\n";

        // Position 풀을 기준으로 모든 Entity 순회
        auto& pos_pool = reg.pool<Position>(); // Position 풀 직접 접근
        for (size_t i = 0; i < pos_pool.size(); ++i) {
            Entity e  = pos_pool.entity_at(i); // i번째 슬롯의 Entity ID
            auto& pos = reg.get<Position>(e);   // 해당 Entity의 Position 가져옴

            std::cout << "Entity " << e
                      << " pos(" << pos.x << ", " << pos.y << ")";

            // Health가 있는 Entity만 HP 출력 (rock은 Health 없으니 출력 안 됨)
            if (reg.has<Health>(e))
                std::cout << " hp:" << reg.get<Health>(e).hp;

            std::cout << "\n";
        }
    }
};

// =====================================================================
// main — 프로그램 진입점
// C#의 static void Main()과 동일
// =====================================================================
int main() {
    Registry reg; // 모든 Entity와 컴포넌트를 관리하는 중앙 관리자 생성

    // Entity 생성 — 그냥 숫자(ID)를 발급받는 것
    Entity player = reg.create(); // ID: 0
    Entity enemy  = reg.create(); // ID: 1
    Entity rock   = reg.create(); // ID: 2

    // player — Position, Velocity, Health 전부 보유
    reg.add<Position>(player, {0.f, 0.f});   // 시작 위치 (0, 0)
    reg.add<Velocity>(player, {1.f, 0.5f});  // 매 프레임 오른쪽 + 위로 이동
    reg.add<Health>  (player, {10});          // 초기 HP 10

    // enemy — Position, Velocity, Health 전부 보유
    reg.add<Position>(enemy, {10.f, 5.f});   // 시작 위치 (10, 5)
    reg.add<Velocity>(enemy, {-1.f, 0.f});   // 매 프레임 왼쪽으로 이동
    reg.add<Health>  (enemy, {5});            // 초기 HP 5

    // rock — Position만 보유 (움직이지 않음, 체력 없음)
    // 상속 없이 컴포넌트 조합만으로 rock의 성격을 정의
    reg.add<Position>(rock, {5.f, 2.f});

    // 시스템 등록 — 추가한 순서대로 매 프레임 실행됨
    World world(reg);
    world.add_system<MovementSystem>(); // 1순위: 이동
    world.add_system<HealthSystem>();   // 2순위: HP 감소
    world.add_system<PrintSystem>();    // 3순위: 상태 출력

    // 게임 루프 — 실제 게임이라면 while(true)로 무한 반복
    // 여기서는 3프레임만 실행
    for (int frame = 1; frame <= 3; ++frame) {
        std::cout << "\n=== Frame " << frame << " ===\n";
        world.update(); // 등록된 시스템을 순서대로 전부 실행
    }

    return 0; // 프로그램 정상 종료 — C#의 Environment.Exit(0)과 동일
}
