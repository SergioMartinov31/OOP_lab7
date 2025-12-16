#include <gtest/gtest.h>
#include <sstream>
#include <fstream>
#include <memory>
#include <vector>
#include <cstdlib>

#include "dragon.h"
#include "frog.h"
#include "knight.h"

// --------------------
// Creation
// --------------------

TEST(NPCCreation, CreateDragon) {
    Dragon dragon("Smaug", 100, 200);
    EXPECT_EQ(dragon.type, DragonType);
    EXPECT_EQ(dragon.name, "Smaug");
    EXPECT_EQ(dragon.x, 100);
    EXPECT_EQ(dragon.y, 200);
}

TEST(NPCCreation, CreateFrog) {
    Frog frog("Pepe", 10, 20);
    EXPECT_EQ(frog.type, FrogType);
    EXPECT_EQ(frog.name, "Pepe");
    EXPECT_EQ(frog.x, 10);
    EXPECT_EQ(frog.y, 20);
}

TEST(NPCCreation, CreateKnight) {
    Knight knight("Arthur", 30, 40);
    EXPECT_EQ(knight.type, KnightType);
    EXPECT_EQ(knight.name, "Arthur");
    EXPECT_EQ(knight.x, 30);
    EXPECT_EQ(knight.y, 40);
}

// --------------------
// Serialization
// --------------------

TEST(Serialization, SaveLoadDragon) {
    auto dragon = std::make_shared<Dragon>("Draco", 111, 222);
    std::stringstream ss;

    dragon->save(ss);

    int type;
    ss >> type;
    EXPECT_EQ(type, DragonType);

    Dragon loaded(ss);
    EXPECT_EQ(loaded.name, "Draco");
    EXPECT_EQ(loaded.x, 111);
    EXPECT_EQ(loaded.y, 222);
}

TEST(Serialization, SaveLoadFrog) {
    auto frog = std::make_shared<Frog>("Froggy", 5, 6);
    std::stringstream ss;

    frog->save(ss);

    int type;
    ss >> type;
    EXPECT_EQ(type, FrogType);

    Frog loaded(ss);
    EXPECT_EQ(loaded.name, "Froggy");
    EXPECT_EQ(loaded.x, 5);
    EXPECT_EQ(loaded.y, 6);
}

TEST(Serialization, SaveLoadKnight) {
    auto knight = std::make_shared<Knight>("Lancelot", 7, 8);
    std::stringstream ss;

    knight->save(ss);

    int type;
    ss >> type;
    EXPECT_EQ(type, KnightType);

    Knight loaded(ss);
    EXPECT_EQ(loaded.name, "Lancelot");
    EXPECT_EQ(loaded.x, 7);
    EXPECT_EQ(loaded.y, 8);
}

// --------------------
// Print
// --------------------

TEST(Print, DragonPrint) {
    Dragon dragon("Drake", 1, 2);
    std::stringstream ss;
    dragon.print(ss);
    EXPECT_EQ(ss.str(), "Dragon: Drake { x:1, y:2} \n");
}

TEST(Print, FrogPrint) {
    Frog frog("Froggo", 3, 4);
    std::stringstream ss;
    frog.print(ss);
    EXPECT_EQ(ss.str(), "Frog: Froggo { x:3, y:4} \n");
}

TEST(Print, KnightPrint) {
    Knight knight("Sir", 5, 6);
    std::stringstream ss;
    knight.print(ss);
    EXPECT_EQ(ss.str(), "Knight: Sir { x:5, y:6} \n");
}

// --------------------
// Fight logic (Visitor) — deterministic via srand
// --------------------

TEST(Fight, FrogVsDragon_DeterministicLose) {
    srand(0);

    auto frog   = std::make_shared<Frog>("Frog", 0, 0);
    auto dragon = std::make_shared<Dragon>("Dragon", 0, 0);

    EXPECT_FALSE(dragon->accept(frog));
}

TEST(Fight, FrogVsKnight_DeterministicLose) {
    srand(0);

    auto frog   = std::make_shared<Frog>("Frog", 0, 0);
    auto knight = std::make_shared<Knight>("Knight", 0, 0);

    EXPECT_FALSE(knight->accept(frog));
}


TEST(Fight, KnightDoesNotKillFrog) {
    srand(0);

    auto knight = std::make_shared<Knight>("Knight", 0, 0);
    auto frog   = std::make_shared<Frog>("Frog", 0, 0);

    EXPECT_FALSE(frog->accept(knight));
}

TEST(Fight, DragonVsKnight_DeterministicLose) {
    srand(0);

    auto dragon = std::make_shared<Dragon>("Dragon", 0, 0);
    auto knight = std::make_shared<Knight>("Knight", 0, 0);

    EXPECT_FALSE(knight->accept(dragon));
}

// --------------------
// Observer
// --------------------

class MockObserver : public IFightObserver {
public:
    bool called = false;

    void on_fight(const std::shared_ptr<NPC>,
                  const std::shared_ptr<NPC>,
                  bool win) override {
        if (win) called = true;
    }
};


TEST(Observer, NoNotifyOnLose) {
    srand(0);

    auto observer = std::make_shared<MockObserver>();
    auto knight   = std::make_shared<Knight>("Knight", 0, 0);
    auto frog     = std::make_shared<Frog>("Frog", 0, 0);

    knight->subscribe(observer);
    knight->visit(frog);

    EXPECT_FALSE(observer->called);
}

// --------------------
// Edge cases
// --------------------

TEST(EdgeCases, EmptyName) {
    Dragon dragon("", 0, 0);
    EXPECT_EQ(dragon.name, "");
}

TEST(EdgeCases, NegativeCoordinates) {
    Frog frog("Frog", -10, -20);
    EXPECT_EQ(frog.x, -10);
    EXPECT_EQ(frog.y, -20);
}

// --------------------
// File integration
// --------------------

TEST(Integration, SaveLoadFile) {
    std::vector<std::shared_ptr<NPC>> original;

    original.push_back(std::make_shared<Dragon>("Dragon1", 10, 20));
    original.push_back(std::make_shared<Frog>("Frog1", 30, 40));
    original.push_back(std::make_shared<Knight>("Knight1", 50, 60));

    std::string filename = "test_npc.txt";

    {
        std::ofstream ofs(filename);
        ofs << original.size() << std::endl;
        for (auto& npc : original)
            npc->save(ofs);
    }

    std::ifstream ifs(filename);
    ASSERT_TRUE(ifs.is_open());

    int count;
    ifs >> count;
    EXPECT_EQ(count, 3);

    ifs.close();
    std::remove(filename.c_str());
}

// --------------------
// main
// --------------------

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
