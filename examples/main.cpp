// =====================================================================
// main.cpp — 순차 실행 vs 병렬 실행 성능 비교 데모
//
// Entity 100만 개를 생성해서
// 싱글스레드와 멀티스레드의 처리 시간을 비교함
// =====================================================================

#include <iostream>
#include <chrono>
#include "ecs/World.hpp"
#include "ecs/SequentialFor.hpp"
#include "ecs/JobSystem.hpp"

struct Position { float x, y; };
struct Velocity  { float dx, dy; };

template<typename Func>
double measure_ms(Func func) {
    auto start = std::chrono::high_resolution_clock::now();
    func();
    auto end = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double, std::milli>(end - start).count();
}

int main() {
    std::cout << "CPU 코어 수: " << std::thread::hardware_concurrency() << "\n\n";

    constexpr int ENTITY_COUNT = 1'000'000;

    // =====================================================================
    // 1. 싱글스레드
    // =====================================================================
    {
        Registry reg;
        for (int i = 0; i < ENTITY_COUNT; ++i) {
            Entity e = reg.create();
            reg.add<Position>(e, {(float)i, 0.f});
            reg.add<Velocity>(e, {1.f, 0.5f});
        }

        double ms = measure_ms([&] {
            sequential_for<Position, Velocity>(reg, [](Entity e, Position& pos, Velocity& vel) {
                pos.x += vel.dx;
                pos.y += vel.dy;
            });
        });

        std::cout << "[싱글스레드]\n";
        std::cout << "Entity " << ENTITY_COUNT << "개 처리: " << ms << " ms\n\n";
    }

    // =====================================================================
    // 2. 멀티스레드
    // =====================================================================
    {
        Registry reg;
        for (int i = 0; i < ENTITY_COUNT; ++i) {
            Entity e = reg.create();
            reg.add<Position>(e, {(float)i, 0.f});
            reg.add<Velocity>(e, {1.f, 0.5f});
        }

        JobSystem js;

        double ms = measure_ms([&] {
            js.parallel_for<Position, Velocity>(reg, [](Entity e, Position& pos, Velocity& vel) {
                pos.x += vel.dx;
                pos.y += vel.dy;
            });
        });

        std::cout << "[멀티스레드] (" << js.thread_count() << "개 코어)\n";
        std::cout << "Entity " << ENTITY_COUNT << "개 처리: " << ms << " ms\n\n";
    }

    // =====================================================================
    // 3. 정확성 검증
    // =====================================================================
    {
        Registry reg_single, reg_multi;
        JobSystem js;

        for (int i = 0; i < 10; ++i) {
            Entity e1 = reg_single.create();
            Entity e2 = reg_multi.create();
            reg_single.add<Position>(e1, {(float)i, 0.f});
            reg_single.add<Velocity>(e1, {1.f, 0.5f});
            reg_multi.add<Position> (e2, {(float)i, 0.f});
            reg_multi.add<Velocity> (e2, {1.f, 0.5f});
        }

        sequential_for<Position, Velocity>(reg_single, [](Entity e, Position& pos, Velocity& vel) {
            pos.x += vel.dx;
            pos.y += vel.dy;
        });

        js.parallel_for<Position, Velocity>(reg_multi, [](Entity e, Position& pos, Velocity& vel) {
            pos.x += vel.dx;
            pos.y += vel.dy;
        });

        std::cout << "=== 정확성 검증 ===\n";
        bool ok = true;
        for (int i = 0; i < 10; ++i) {
            if (reg_single.get<Position>(i).x != reg_multi.get<Position>(i).x ||
                reg_single.get<Position>(i).y != reg_multi.get<Position>(i).y) {
                ok = false;
                break;
            }
        }
        std::cout << (ok ? "결과 일치 — 병렬 처리 정상" : "결과 불일치 — 버그!") << "\n";
    }

    return 0;
}
