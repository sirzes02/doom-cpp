#include "play/Thinker.h"

#include <memory>
#include <string>
#include <utility>

#include <catch2/catch_test_macros.hpp>

#include "play/Level.h"
#include "play/Map.h"

using doom::play::Level;
using doom::play::Map;
using doom::play::Thinker;

namespace {

// Writes its letter each time it thinks. In its first tic, it can add another one or remove itself
class Writer : public Thinker {
public:
    Writer(std::string& text, char letter) : text_(&text), letter_(letter) {}

    void addLater(std::unique_ptr<Thinker> other) { other_ = std::move(other); }
    void removeLater() { removes_ = true; }

    void think(Level& level) override {
        text_->push_back(letter_);
        if (other_) {
            level.thinkers.add(std::move(other_));
        }
        if (removes_) {
            remove();
        }
    }

private:
    std::string* text_;
    char letter_;
    std::unique_ptr<Thinker> other_;
    bool removes_ = false;
};

} // namespace

TEST_CASE("Thinkers run in order, with the new ones at the end", "[play]") {
    Level level{Map{}};
    std::string text;
    auto first = std::make_unique<Writer>(text, 'a');
    first->addLater(std::make_unique<Writer>(text, 'c'));
    level.thinkers.add(std::move(first));
    level.thinkers.add(std::make_unique<Writer>(text, 'b'));

    level.update();
    CHECK(text == "abc"); // the new one, in the same tic
    level.update();
    CHECK(text == "abcabc");
}

TEST_CASE("Thinkers forget the ones that are removed", "[play]") {
    Level level{Map{}};
    std::string text;
    auto first = std::make_unique<Writer>(text, 'a');
    first->removeLater();
    auto last = std::make_unique<Writer>(text, 'c');
    const Writer& removed = *first;
    level.thinkers.add(std::move(first));
    level.thinkers.add(std::make_unique<Writer>(text, 'b'));
    level.thinkers.add(std::move(last));

    level.update();
    CHECK(text == "abc");
    CHECK(removed.isRemoved()); // it is still there, until its next turn
    level.update();
    level.update();
    CHECK(text == "abcbcbc");
}
