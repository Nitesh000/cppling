#include "raii_checkpoint.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>

TEST_CASE("part 1: a texture is loaded and freed") {
    REQUIRE(gfx_live() == 0);
    {
        Texture t("cat.png");
        CHECK(gfx_live() == 1);
        CHECK(t.width() == 7);
    }
    CHECK(gfx_live() == 0);
    CHECK(gfx_wrong_frees() == 0);
}

TEST_CASE("part 1: a missing picture throws and names the path") {
    std::string message = "(nothing was thrown)";
    try {
        Texture t("cat.gif");
    } catch (const std::runtime_error& e) {
        message = e.what();
    }
    CAPTURE(message);
    CHECK(message.find("cat.gif") != std::string::npos);
    CHECK_MESSAGE(gfx_wrong_frees() == 0, "nothing was loaded, so nothing may be freed");
}

TEST_CASE("part 1: a texture can't be copied") {
    CHECK_FALSE(std::is_copy_constructible_v<Texture>);
    CHECK_FALSE(std::is_copy_assignable_v<Texture>);
}

TEST_CASE("part 2: the cache loads a picture once while it is in use") {
    TextureCache cache;
    const int before = gfx_loads();
    auto a = cache.get("dog.png");
    auto b = cache.get("dog.png");
    auto c = cache.get("bird.png");
    REQUIRE(a != nullptr);
    CHECK(a == b);
    CHECK(a != c);
    CHECK_MESSAGE(gfx_loads() - before == 2, "two different pictures should need exactly two loads");
}

TEST_CASE("part 2: the cache doesn't keep pictures alive") {
    TextureCache cache;
    const int before = gfx_loads();
    auto a = cache.get("dog.png");
    auto b = a;
    a.reset();
    CHECK_MESSAGE(gfx_live() == 1, "b still uses it");
    b.reset();
    CHECK_MESSAGE(gfx_live() == 0, "nobody uses the picture, but it is still in video memory");
    auto again = cache.get("dog.png");
    REQUIRE(again != nullptr);
    CHECK(again->width() == 7);
    CHECK(gfx_loads() - before == 2);
}

TEST_CASE("part 2: a missing picture leaves the cache usable") {
    TextureCache cache;
    CHECK_THROWS_AS(cache.get("nope"), std::runtime_error);
    CHECK_THROWS_AS(cache.get("nope"), std::runtime_error);
    CHECK(cache.get("dog.png") != nullptr);
}

TEST_CASE("part 2: a picture outlives the cache") {
    std::shared_ptr<const Texture> t;
    {
        TextureCache cache;
        t = cache.get("dog.png");
    }
    REQUIRE(t != nullptr);
    CHECK(t->width() == 7);
}

TEST_CASE("part 3: children know their parents") {
    Node world("world");
    Node& hero = world.add_child("hero");
    Node& sword = hero.add_child("sword");
    CHECK(world.parent() == nullptr);
    CHECK(hero.parent() == &world);
    CHECK(sword.parent() == &hero);
    CHECK(world.child_count() == 1);
    CHECK(sword.path() == "world/hero/sword");
    CHECK(world.path() == "world");
}

TEST_CASE("part 3: references to children stay valid") {
    Node world("world");
    Node& first = world.add_child("first");
    for (int i = 0; i < 100; ++i) world.add_child("n" + std::to_string(i));
    CHECK(world.child_count() == 101);
    CHECK_MESSAGE(first.path() == "world/first", "adding more children must not move the first one");
}

TEST_CASE("part 3: a removed child belongs to the caller") {
    TextureCache cache;
    std::unique_ptr<Node> hero;
    {
        Node world("world");
        world.add_child("tree");
        world.add_child("hero", cache.get("hero.png")).add_child("sword", cache.get("sword.png"));
        world.add_child("rock");
        CHECK(world.remove_child("dragon") == nullptr);
        hero = world.remove_child("hero");
        CHECK(world.child_count() == 2);
        CHECK(world.remove_child("hero") == nullptr);
    }
    REQUIRE(hero != nullptr);
    CHECK_MESSAGE(hero->parent() == nullptr, "the old parent is gone, so nobody may point to it");
    CHECK(hero->path() == "hero");
    CHECK(hero->child_count() == 1);
    CHECK(gfx_live() == 2);
    hero.reset();
    CHECK_MESSAGE(gfx_live() == 0, "deleting a node frees its whole subtree");
}

TEST_CASE("part 4: spawn_all adds everything") {
    TextureCache cache;
    Node world("world");
    const int before = gfx_loads();
    spawn_all(world, cache, {{"a", "orc.png"}, {"b", "orc.png"}, {"c", "elf.png"}});
    CHECK(world.child_count() == 3);
    CHECK(gfx_loads() - before == 2);
    auto b = world.remove_child("b");
    REQUIRE(b != nullptr);
    REQUIRE(b->texture() != nullptr);
    CHECK(b->texture()->width() == 7);
}

TEST_CASE("part 4: spawn_all is all or nothing") {
    TextureCache cache;
    Node world("world");
    world.add_child("a", cache.get("tree.png"));
    CHECK_THROWS_AS(spawn_all(world, cache, {{"a", "orc.png"}, {"b", "elf.png"}, {"c", "missing"}}), std::runtime_error);
    CHECK_MESSAGE(world.child_count() == 1, "the children before the missing picture must not stay behind");
    CHECK_MESSAGE(gfx_live() == 1, "pictures of the failed attempt are still loaded");
    auto a = world.remove_child("a");
    REQUIRE(a != nullptr);
    REQUIRE(a->texture() != nullptr);
    CHECK_MESSAGE(a->texture()->width() == 8, "the child that was there before must survive, not a new one of the same name");
}

TEST_CASE("nothing is left at the end") {
    CHECK(gfx_live() == 0);
    CHECK(gfx_wrong_frees() == 0);
}
