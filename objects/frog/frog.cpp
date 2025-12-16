#include "frog.h"
#include "../dragon/dragon.h"
#include "../knight/knight.h"

#include <cstdlib>

Frog::Frog(const std::string& name, int x, int y)
    : NPC(FrogType, name, x, y) {}

Frog::Frog(std::istream& is)
    : NPC(FrogType, is) {}

void Frog::print(std::ostream& os) {
    os << *this;
}

void Frog::save(std::ostream& os) {
    os << FrogType << std::endl;
    NPC::save(os);
}

bool Frog::visit(std::shared_ptr<Dragon> other) {
    int attack  = std::rand() % 6 + 1;
    int defense = std::rand() % 6 + 1;

    if (attack > defense) {
        fight_notify(std::static_pointer_cast<NPC>(other), true);
        return true;
    }
    return false;
}

bool Frog::visit(std::shared_ptr<Frog> other) {
    int attack  = std::rand() % 6 + 1;
    int defense = std::rand() % 6 + 1;

    if (attack > defense) {
        fight_notify(std::static_pointer_cast<NPC>(other), true);
        return true;
    }
    return false;
}

bool Frog::visit(std::shared_ptr<Knight> other) {
    int attack  = std::rand() % 6 + 1;
    int defense = std::rand() % 6 + 1;

    if (attack > defense) {
        fight_notify(std::static_pointer_cast<NPC>(other), true);
        return true;
    }
    return false;
}

bool Frog::accept(std::shared_ptr<NPC> attacker) {
    return attacker->visit(
        std::dynamic_pointer_cast<Frog>(shared_from_this())
    );
}

std::ostream& operator<<(std::ostream& os, Frog& frog) {
    os << "Frog: " << frog.name << " "
       << *static_cast<NPC*>(&frog) << std::endl;
    return os;
}
