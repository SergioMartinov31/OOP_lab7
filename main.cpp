/*
    Вариант 13:
    Dragon, Frog, Knight

    Правила:
    - Frog убивает всех
    - Knight убивает Dragon
    - Dragon убивает Knight
*/

#include <iostream>
#include <thread>
#include <mutex>
#include <queue>
#include <vector>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <array>
#include <fstream>
#include <optional>

#include "objects/npc/npc.h"
#include "objects/dragon/dragon.h"
#include "objects/frog/frog.h"
#include "objects/knight/knight.h"

using namespace std::chrono_literals;

/* ================== CONFIG ================== */

constexpr int MAP_X = 100;
constexpr int MAP_Y = 100;
constexpr int GRID  = 25;

/* ================== OBSERVER FLAGS ================== */

const bool USE_TEXT_OBSERVER = true;
const bool USE_FILE_OBSERVER = true;

/* ================== MUTEX ================== */

std::mutex print_mutex;

/* ================== OBSERVERS ================== */

class TextObserver : public IFightObserver {
private:
    TextObserver() {}

public:
    static std::shared_ptr<IFightObserver> get() {
        static TextObserver instance;
        return std::shared_ptr<IFightObserver>(&instance, [](IFightObserver*) {});
    }

    void on_fight(
        const std::shared_ptr<NPC> attacker,
        const std::shared_ptr<NPC> defender,
        bool win
    ) override {
        if (!win) return;

        std::lock_guard<std::mutex> lock(print_mutex);
        std::cout << "\nАтакер; Жертва ----------\n";
        attacker->print(std::cout);
        defender->print(std::cout);
    }
};

class FileObserver : public IFightObserver {
private:
    std::ofstream fs;

    FileObserver() {
        fs.open("log.txt");
    }

public:
    ~FileObserver() {
        fs.close();
    }

    static std::shared_ptr<IFightObserver> get() {
        static FileObserver instance;
        return std::shared_ptr<IFightObserver>(&instance, [](IFightObserver*) {});
    }

    void on_fight(
        const std::shared_ptr<NPC> attacker,
        const std::shared_ptr<NPC> defender,
        bool win
    ) override {
        if (!win) return;

        fs << "\nАтакер; Жертва ----------\n";
        attacker->print(fs);
        defender->print(fs);
    }
};

/* ================== FACTORY ================== */

std::shared_ptr<NPC> factory(NpcType type, const std::string& name, int x, int y) {
    std::shared_ptr<NPC> npc;

    switch (type) {
        case DragonType:
            npc = std::make_shared<Dragon>(name, x, y);
            break;
        case FrogType:
            npc = std::make_shared<Frog>(name, x, y);
            break;
        case KnightType:
            npc = std::make_shared<Knight>(name, x, y);
            break;
        default:
            return nullptr;
    }

    if constexpr (USE_TEXT_OBSERVER)
        npc->subscribe(TextObserver::get());

    if constexpr (USE_FILE_OBSERVER)
        npc->subscribe(FileObserver::get());

    return npc;
}

/* ================== FIGHT EVENT ================== */

struct FightEvent {
    std::shared_ptr<NPC> attacker;
    std::shared_ptr<NPC> defender;
};

/* ================== FIGHT MANAGER ================== */

class FightManager {
private:
    std::queue<FightEvent> events;
    std::mutex mtx;

    FightManager() {}

public:
    static FightManager& get() {
        static FightManager instance;
        return instance;
    }

    void add_event(FightEvent&& event) {
        std::lock_guard<std::mutex> lock(mtx);
        events.push(event);
    }

    void operator()() {
        while (true) {
            std::optional<FightEvent> event;

            {
                std::lock_guard<std::mutex> lock(mtx);
                if (!events.empty()) {
                    event = events.front();
                    events.pop();
                }
            }

            if (event) {
                if (event->attacker->is_alive() && event->defender->is_alive()) {
                    if (event->defender->accept(event->attacker)) {
                        event->defender->must_die();
                    }
                }
            }

            std::this_thread::sleep_for(100ms);
        }
    }
};

/* ================== MAP DRAW ================== */

void draw_map(const std::vector<std::shared_ptr<NPC>>& npcs) {
    std::array<char, GRID * GRID> field{};
    field.fill(' ');

    for (const auto& npc : npcs) {
        if (!npc->is_alive())
            continue;

        auto [x, y] = npc->position();
        int gx = std::min(x * GRID / MAP_X, GRID - 1);
        int gy = std::min(y * GRID / MAP_Y, GRID - 1);

        char c = '?';
        switch (npc->type) {
            case DragonType: c = 'D'; break;
            case FrogType:   c = 'F'; break;
            case KnightType: c = 'K'; break;
            default: break;
        }

        field[gx + gy * GRID] = c;
    }

    std::lock_guard<std::mutex> lock(print_mutex);
    std::cout << "\n";

    for (int y = 0; y < GRID; ++y) {
        for (int x = 0; x < GRID; ++x) {
            std::cout << "|" << field[x + y * GRID];
        }
        std::cout << "|\n";
    }
    std::cout << std::string(GRID * 2, '=') << "\n";
}

/* ================== MAIN ================== */

int main() {
    std::srand(static_cast<unsigned>(time(nullptr)));

    std::vector<std::shared_ptr<NPC>> npcs;

    std::cout << "Creating 50 NPC...\n";

    for (int i = 0; i < 50; ++i) {
        NpcType type = static_cast<NpcType>(std::rand() % 3 + 1);
        std::string name;

        switch (type) {
            case DragonType: name = "Dragon_"; break;
            case FrogType:   name = "Frog_"; break;
            case KnightType: name = "Knight_"; break;
            default: break;
        }

        name += std::to_string(i);
        npcs.push_back(factory(
            type,
            name,
            std::rand() % MAP_X,
            std::rand() % MAP_Y
        ));
    }

    std::atomic<bool> running{true};

    std::thread fight_thread(std::ref(FightManager::get()));

    std::thread move_thread([&]() {
        while (running) {
            for (auto& npc : npcs) {
                if (!npc->is_alive())
                    continue;

                int dist = npc->get_move_distance();
                int dx = std::rand() % (2 * dist + 1) - dist;
                int dy = std::rand() % (2 * dist + 1) - dist;

                npc->move(dx, dy, MAP_X, MAP_Y);
            }

            for (auto& attacker : npcs) {
                if (!attacker->is_alive())
                    continue;

                int kill_dist = attacker->get_kill_distance();
                for (auto& defender : npcs) {
                    if (attacker == defender || !defender->is_alive())
                        continue;

                    if (attacker->is_close(defender, kill_dist)) {
                        FightManager::get().add_event({attacker, defender});
                    }
                }
            }

            std::this_thread::sleep_for(100ms);
        }
    });

    std::thread print_thread([&]() {
        while (running) {
            draw_map(npcs);
            std::this_thread::sleep_for(1s);
        }
    });

    std::this_thread::sleep_for(30s);
    running = false;

    move_thread.join();
    print_thread.join();
    fight_thread.detach(); // чтобы программа не зависла на всегда так как у неё нет условия выхода

    std::cout << "\n=== SURVIVORS ===\n";
    int alive = 0;
    for (auto& npc : npcs) {
        if (npc->is_alive()) {
            npc->print(std::cout);
            alive++;
        }
    }

    std::cout << "Alive: " << alive << "/50\n";
    std::cout << "Fight log saved to log.txt\n";

    return 0;
}
