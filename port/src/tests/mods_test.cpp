#include <SDL3/SDL.h>
#include <gtest/gtest.h>

#include <array>
#include <bit>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

#include "assets/data_registry.hpp"
#include "event.hpp"
#include "luau_runtime.hpp"
#include "map.hpp"
#include "mods/host.hpp"
#include "platform/datapacks.hpp"
#include "platform/paths.hpp"
#include "platform_fixture.hpp"
#include "runscript.hpp"
#include "scenesnd.hpp"
#include "userdata.hpp"

namespace {

/**
 * Resolves an exported C function with the signature declared by the fixture.
 */
template <typename Function>
Function FixtureFunction(SDL_SharedObject *library, const char *name) {
    const auto symbol = SDL_LoadFunction(library, name);
    if (symbol == nullptr) {
        throw std::runtime_error(SDL_GetError());
    }
    // SDL erases the signature of each exported function.
    return std::bit_cast<Function>(symbol); // NOLINT(bugprone-bitwise-pointer-cast)
}

/**
 * A game folder with one pack, whose module is fixtures/mod_fixture.cpp.
 */
class Mods : public ::testing::Test {
protected:
    std::filesystem::path directory = std::filesystem::temp_directory_path() /
                                      ("ct_mods_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())); /**< Temporary game root. */
    std::filesystem::path module = directory / "datapacks/mod/fixture.dll";                                                       /**< Native module path. */
    SDL_SharedObject     *library = nullptr;                                                                                      /**< Handle used to inspect fixture state. */

    void SetUp() override {
        std::filesystem::create_directories(directory / "data");
        std::filesystem::create_directories(directory / "scripts");
        Write("datapacks/mod/datapack.json", R"({"schema_version":1,"start":"mods/mod","module":"fixture.dll"})");
        Write("datapacks/mod/scripts/mods/mod.luau", R"(
            local mod = require("@native/MOD")
            assert(select("#", mod.many(40)) == 40)
            assert(select(40, mod.many(40)) == 40)
            local fine, reason = pcall(mod.many, 1000)
            assert(not fine and string.find(reason, "room"))
            assert(not pcall(function() mod.many = nil end))
            mod.each_frame(function(count: number) return count * 10 end)
        )");
        std::filesystem::copy_file(CT_MOD_FIXTURE, module);
        luau_runtime::Shutdown();
        luau_runtime::SetScriptsRoot(directory / "scripts");
    }

    void TearDown() override {
        dc::test::SetEnv("CT_MOD_FIXTURE_FAIL", "", 1);
        SDL_UnloadObject(library);
        dc2::mods::Stop();
        datapacks::Clear();
        luau_runtime::Shutdown();
        luau_runtime::SetScriptsRoot({});
        std::error_code ignored;
        std::filesystem::remove_all(directory, ignored);
    }

    void Write(const char *file, std::string_view text) const {
        std::filesystem::create_directories((directory / file).parent_path());
        std::ofstream(directory / file, std::ios::binary) << text;
    }

    void Start(std::string_view config) {
        Write("datapacks/datapacks.json", config);
        datapacks::Load(directory / "data");
        dc2::mods::Start();
        // The game's own copy of the library, when it has one.
        library = SDL_LoadObject(PathsDisplay(module).c_str());
        ASSERT_NE(library, nullptr) << SDL_GetError();
    }

    [[nodiscard]] int Frames() const {
        return FixtureFunction<int (*)()>(library, "fixture_frames")();
    }

    [[nodiscard]] int Ready() const {
        return FixtureFunction<int (*)()>(library, "fixture_ready")();
    }

    [[nodiscard]] double Told() const {
        return FixtureFunction<double (*)()>(library, "fixture_told")();
    }
};

TEST(ModsScene, ExtraMapSlotsBelongToEachScene) {
    CScene first;
    CScene second;
    first.map_num = second.map_num = kSceneMapMax;
    const int last = kSceneMapMax - 1;
    ASSERT_NE(first.GetSceneMap(last), nullptr);
    EXPECT_NE(first.GetSceneMap(last), second.GetSceneMap(last));
    EXPECT_EQ(first.GetSceneMap(kSceneMapMax), nullptr);
}

TEST_F(Mods, NativeFiltersCannotReturnMorePolygonsThanFit) {
    CMap      map;
    mgVu0FBOX box{};
    dc2::mods::collision_filter = [](CMap &, int kind, CCPoly *, int, const mgVu0FBOX &, int max) {
        return kind == 1 ? max + 1 : -1;
    };
    EXPECT_EQ(map.GetColPoly(nullptr, box, 0), 0);
    EXPECT_EQ(map.GetColPoly(nullptr, box, 3), 3);
    EXPECT_EQ(map.GetCameraPoly(nullptr, box, 3), 0);
}

TEST_F(Mods, AnAllowedModuleRunsAndItsScriptIsCalledEachFrame) {
    Start(R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    EXPECT_EQ(dc2::mods::Functions("Mod").size(), 3u);
    dc2::mods::Fire(dc2::mods::Hook::Frame);
    dc2::mods::Fire(dc2::mods::Hook::Frame);
    EXPECT_EQ(Frames(), 2);
    EXPECT_EQ(Told(), 20);
}

TEST_F(Mods, AHandlerChangesAnswersAndTakesOver) {
    std::array answers = {40.0f, -1.0f};
    EXPECT_FALSE(dc2::mods::Fire(dc2::mods::Hook::HeroHit, std::array{7.0f, 40.0f, 0.0f}, answers));
    EXPECT_EQ(answers, (std::array{40.0f, -1.0f}));
    Start(R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    EXPECT_FALSE(dc2::mods::Fire(dc2::mods::Hook::HeroHit, std::array{7.0f, 40.0f, 0.0f}, answers));
    EXPECT_EQ(answers, (std::array{20.0f, 1.0f}));
    EXPECT_TRUE(dc2::mods::Fire(dc2::mods::Hook::HeroHit, std::array{7.0f, 0.0f, 0.0f}, answers));
    EXPECT_FALSE(dc2::mods::Fire(dc2::mods::Hook::HeroHurt));
}

TEST_F(Mods, AHandlerCanChangeAllFiveNumbers) {
    Start(R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    std::array input = {16.0f, 128.0f, 127.0f, 0.0f, 255.0f};
    EXPECT_FALSE(dc2::mods::Fire(dc2::mods::Hook::Input, input, input));
    EXPECT_EQ(input, (std::array{17.0f, 129.0f, 128.0f, 1.0f, 256.0f}));
    EXPECT_EQ(Ready(), 1);
}

TEST_F(Mods, AnEventCanBeSwappedOrLeftOut) {
    Start(R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    EXPECT_EQ(RunEvent(13, nullptr), 0);
}

TEST_F(Mods, AnItemCanBeKeptFromTheBag) {
    Start(R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    CUserDataManager bag;
    EXPECT_EQ(bag.GetItem(13, 7), 7);
}

TEST_F(Mods, NotesAreKeptUnlessNoSaveCouldHoldThem) {
    Start(R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    const auto keep = FixtureFunction<int (*)(const char *, const char *)>(library, "fixture_keep");
    const auto note = FixtureFunction<const char *(*)(const char *)>(library, "fixture_note");
    EXPECT_EQ(note("mod/step"), nullptr);
    EXPECT_EQ(keep("mod/step", "3"), 1);
    EXPECT_STREQ(note("mod/step"), "3");
    EXPECT_EQ(keep("mod/step", "\xff"), 0);
    EXPECT_EQ(keep("mod/mark", "\xEF\xBF\xBD"), 1);
    EXPECT_EQ(keep("mod/mark", nullptr), 1);
    EXPECT_EQ(keep("mod/step", std::string(1024 * 1024 + 1, 'a').c_str()), 0);
    EXPECT_EQ(keep("", "3"), 0);
    EXPECT_EQ(dc2::mods::WriteSave().notes, (dc2::mods::Texts{
                                                {"mod/step", "3"}
    }));
    const std::string long_text(std::size_t{1024} * 1024, 'a');
    for (int index = 0; index < 7; ++index) {
        EXPECT_EQ(keep(("mod/" + std::to_string(index)).c_str(), long_text.c_str()), 1) << index;
    }
    EXPECT_EQ(keep("mod/7", long_text.c_str()), 0);
    EXPECT_EQ(keep("mod/step", nullptr), 1);
    EXPECT_EQ(note("mod/step"), nullptr);
}

TEST_F(Mods, AModuleThePlayerDidNotAllowKeepsThePackOut) {
    Start(R"({"schema_version":1,"load_order":["mod"]})");
    EXPECT_TRUE(datapacks::Enabled().empty());
    EXPECT_TRUE(dc2::mods::Functions("mod").empty());
    dc2::mods::Fire(dc2::mods::Hook::Frame);
    EXPECT_EQ(Frames(), 0);
}

TEST_F(Mods, AModuleThatDoesNotStartIsNeverCalled) {
    dc::test::SetEnv("CT_MOD_FIXTURE_FAIL", "1", 1);
    Start(R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    EXPECT_TRUE(dc2::mods::Functions("mod").empty());
    dc2::mods::Fire(dc2::mods::Hook::Frame);
    EXPECT_EQ(Frames(), 0);
}

TEST_F(Mods, EachPackRunsItsOwnStartScriptAndStartsOnce) {
#ifdef _WIN32
    const std::filesystem::path file = directory / "datapacks/other/code.dll";
#elifdef __APPLE__
    const std::filesystem::path file = directory / "datapacks/other/code.dylib";
#else
    const std::filesystem::path file = directory / "datapacks/other/code.so";
#endif
    // The same script name as in the first pack, and a module without an extension.
    Write("datapacks/other/datapack.json", R"({"schema_version":1,"start":"mods/mod","module":"code"})");
    Write("datapacks/other/scripts/mods/mod.luau", R"(
        require("@native/other").each_frame(function(count: number) return count * 100 end)
    )");
    std::filesystem::copy_file(CT_MOD_FIXTURE, file);
    Start(R"({"schema_version":1,"load_order":["mod","other","mod"],"native":["mod","other"]})");
    dc2::mods::Fire(dc2::mods::Hook::Frame);
    EXPECT_EQ(Frames(), 1);
    EXPECT_EQ(Told(), 10);
    SDL_UnloadObject(library);
    library = SDL_LoadObject(PathsDisplay(file).c_str());
    ASSERT_NE(library, nullptr) << SDL_GetError();
    EXPECT_EQ(Frames(), 1);
    EXPECT_EQ(Told(), 100);
}

TEST_F(Mods, TheLastPackIsAskedFirst) {
    const std::filesystem::path file = directory / "datapacks/other/fixture.dll";
    Write("datapacks/other/datapack.json", R"({"schema_version":1,"module":"fixture.dll"})");
    std::filesystem::copy_file(CT_MOD_FIXTURE, file);
    Start(R"({"schema_version":1,"load_order":["mod","other"],"native":["mod","other"]})");
    SDL_SharedObject *second = SDL_LoadObject(PathsDisplay(file).c_str());
    ASSERT_NE(second, nullptr) << SDL_GetError();
    const auto hits = [](SDL_SharedObject *of) { return FixtureFunction<int (*)()>(of, "fixture_hits")(); };
    std::array answers = {40.0f, -1.0f};
    EXPECT_FALSE(dc2::mods::Fire(dc2::mods::Hook::HeroHit, std::array{7.0f, 40.0f, 0.0f}, answers));
    EXPECT_EQ(hits(library), 1);
    EXPECT_EQ(hits(second), 1);
    // The second one to be asked heard of the change.
    EXPECT_EQ(answers, (std::array{10.0f, 1.0f}));
    EXPECT_TRUE(dc2::mods::Fire(dc2::mods::Hook::HeroHit, std::array{7.0f, 0.0f, 0.0f}, answers));
    EXPECT_EQ(hits(library), 1);
    EXPECT_EQ(hits(second), 2);
    SDL_UnloadObject(second);
}

TEST_F(Mods, AModuleCanBeAskedBeforeAllPacks) {
    Start(R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    dc2::mods::Fire(dc2::mods::Hook::HeroTouch);
    EXPECT_STREQ(FixtureFunction<const char *(*)()>(library, "fixture_asked")(), "ab");
}

TEST_F(Mods, WhoseCodeRunsIsKnown) {
    // The module belongs to one pack, the script function it calls to another.
    Write("datapacks/other/datapack.json", R"({"schema_version":1,"start":"mods/other","requires":["mod"]})");
    Write("datapacks/other/scripts/mods/other.luau", R"(
        local mod = require("@native/mod")
        assert(mod.who() == "other")
        mod.each_frame(function() return if mod.who() == "other" then 7 else 0 end)
    )");
    Start(R"({"schema_version":1,"load_order":["mod","other"],"native":["mod"]})");
    dc2::mods::Fire(dc2::mods::Hook::Frame);
    EXPECT_STREQ(FixtureFunction<const char *(*)()>(library, "fixture_running")(), "mod 0");
    EXPECT_EQ(Told(), 7);
}

TEST_F(Mods, AScriptOfTheGameThatAPackReplacesBelongsToThatPack) {
    Write("datapacks/other/scripts/map/scene.luau", R"(
        local mod = require("@native/mod")
        local loaded = mod.who()
        return { [1] = function() return if loaded == "other" and mod.who() == "other" then 5 else 6 end }
    )");
    Write("scripts/map/plain.luau", R"(return { [1] = function() return if require("@native/mod").who() == "" then 5 else 6 end })");
    Start(R"({"schema_version":1,"load_order":["mod","other"],"native":["mod"]})");
    for (const auto *name : {"map/scene", "map/plain"}) {
        std::string                  handle = luau_runtime::MakeHandle(name);
        std::array<RS_STACKDATA, 64> slots{};
        std::array<RS_CALLDATA, 16>  calls{};
        CRunScript                   script;
        ASSERT_TRUE(script.load({reinterpret_cast<u8 *>(handle.data()), handle.size()}, slots, calls));
        script.run(1);
        EXPECT_EQ(script.result, 5) << name;
        script.DeleteProgram();
    }
}

TEST_F(Mods, AFileThatIsNoModuleLeavesTheGameRunning) {
    std::filesystem::remove(module);
    Write("datapacks/mod/fixture.dll", "not a library");
    Write("datapacks/datapacks.json", R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    datapacks::Load(directory / "data");
    dc2::mods::Start();
    EXPECT_TRUE(dc2::mods::Functions("mod").empty());
    dc2::mods::Fire(dc2::mods::Hook::Frame);
}

TEST_F(Mods, AFailedModuleTakesItsPackAndThoseThatNeedItOut) {
    dc::test::SetEnv("CT_MOD_FIXTURE_FAIL", "1", 1);
    Write("data/shared.bin", "game");
    Write("datapacks/mod/shared.bin", "mod");
    Write("datapacks/child/datapack.json", R"({"schema_version":1,"start":"mods/child","requires":["mod"]})");
    Write("datapacks/child/scripts/mods/child.luau", R"(require("@mod").keep("ran", "yes"))");
    Write("datapacks/other/datapack.json", R"({"schema_version":1,"start":"mods/other"})");
    Write("datapacks/other/scripts/mods/other.luau", R"(require("@mod").keep("ran", "yes"))");
    Write("datapacks/datapacks.json", R"({"schema_version":1,"load_order":["mod","child","other"],"native":["mod"]})");
    DataReadIndex(directory / "data");
    const auto replacement = DataReadFind("shared.bin");
    ASSERT_TRUE(replacement && datapacks::IsReplacement(*replacement));
    dc2::mods::Start();
    const auto enabled = datapacks::Enabled();
    ASSERT_EQ(enabled.size(), 1u);
    EXPECT_EQ(enabled[0].id, "other");
    const auto original = DataReadFind("shared.bin");
    EXPECT_TRUE(original && !datapacks::IsReplacement(*original));
    EXPECT_EQ(dc2::mods::WriteSave().notes, (dc2::mods::Texts{
                                                {"other/ran", "yes"}
    }));
}

TEST_F(Mods, AFailedStartScriptTakesBackItsHooks) {
    Write("datapacks/bad/datapack.json", R"({"schema_version":1,"start":"mods/bad"})");
    Write("datapacks/bad/scripts/mods/bad.luau", R"(
        require("@mod").on("hero.touch", function() return true end)
        require("@mod").keep("partial", "discard")
        error("no")
    )");
    Write("datapacks/datapacks.json", R"({"schema_version":1,"load_order":["bad"]})");
    datapacks::Load(directory / "data");
    dc2::mods::Start();
    EXPECT_TRUE(datapacks::Enabled().empty());
    EXPECT_FALSE(dc2::mods::Fire(dc2::mods::Hook::HeroTouch));
    EXPECT_TRUE(dc2::mods::WriteSave().notes.empty());
}

TEST_F(Mods, UnsafeImportsAndOutOfRangeAnswersAreRejected) {
    Write("scripts/lib/valid.luau", "return 1");
    Write("scripts/outside.luau", "return 2");
    Write("datapacks/mod/datapack.json", R"({"schema_version":1,"start":"mods/mod"})");
    Write("datapacks/mod/scripts/mods/mod.luau", R"(
        assert(require("@lib/valid") == 1)
        assert(not pcall(require, "@lib/../outside"))
        assert(not pcall(require, "@lib/valid\000suffix"))
        require("@mod").on("input", function() return false, 1e100, 2147483647, -1e100, 0/0, 17 end)
    )");
    Start(R"({"schema_version":1,"load_order":["mod"]})");
    std::array input = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f};
    dc2::mods::Fire(dc2::mods::Hook::Input, input, input);
    EXPECT_EQ(input, (std::array{1.0f, 2.0f, 3.0f, 4.0f, 17.0f}));
}

TEST_F(Mods, ScriptsHandleHooksAndKeepNotes) {
    Write("datapacks/script/datapack.json", R"({"schema_version":1,"version":"2.0","start":"mods/script"})");
    Write("datapacks/script/scripts/mods/script.luau", R"(
        local mod = require("@mod")
        assert(mod.on("no such place", function() end) == false)
        assert(not pcall(mod.on, "frame"))
        assert(not pcall(mod.keep, "quest", "one\000two"))
        assert(mod.note("quest") == nil)
        assert(mod.on("hero.hit", function(place, damage, guarded)
            assert(place == 7 and guarded == 0)
            return damage <= 0, damage / 4
        end))
        assert(mod.on("save.read", function()
            mod.keep("from", mod.saved_version() or "nothing")
            mod.keep("gone", nil)
        end))
        assert(mod.on("frame", function()
            local fine, reason = pcall(mod.on, "frame", function() end)
            mod.keep("late", if fine then "added" else reason)
        end))
        assert(mod.note("from") == nil)
    )");
    Write("datapacks/datapacks.json", R"({"schema_version":1,"load_order":["script"]})");
    datapacks::Load(directory / "data");
    dc2::mods::Start();
    std::array answers = {40.0f, -1.0f};
    EXPECT_FALSE(dc2::mods::Fire(dc2::mods::Hook::HeroHit, std::array{7.0f, 40.0f, 0.0f}, answers));
    EXPECT_EQ(answers, (std::array{10.0f, -1.0f}));
    EXPECT_TRUE(dc2::mods::Fire(dc2::mods::Hook::HeroHit, std::array{7.0f, 0.0f, 0.0f}, answers));

    dc2::mods::ReadSave({
        .notes = {{"script/gone", "1"}, {"absent/quest", "3"}},
        .packs = {{"script", "1.0"},    {"absent", ""}       }
    });
    EXPECT_EQ(dc2::mods::WriteSave(), (dc2::mods::SaveRecord{
                                          .notes = {{"script/from", "1.0"}, {"absent/quest", "3"}},
                                          .packs = {{"script", "2.0"},      {"absent", ""}       }
    }));
    dc2::mods::Fire(dc2::mods::Hook::Frame);
    EXPECT_TRUE(dc2::mods::WriteSave().notes.at("script/late").contains("start script"));
    dc2::mods::NewSave();
    EXPECT_TRUE(dc2::mods::WriteSave().notes.empty());
}

TEST_F(Mods, AScriptFunctionThatKeepsFailingRests) {
    Write("datapacks/bad/datapack.json", R"({"schema_version":1,"start":"mods/bad"})");
    Write("datapacks/bad/scripts/mods/bad.luau", R"(
        local mod = require("@mod")
        local calls = 0
        mod.on("frame", function()
            calls += 1
            mod.keep("calls", tostring(calls))
            -- The third call is fine, so the errors before it do not count.
            if calls ~= 3 then error("no") end
        end)
    )");
    Write("datapacks/datapacks.json", R"({"schema_version":1,"load_order":["bad"]})");
    datapacks::Load(directory / "data");
    dc2::mods::Start();
    for (int frame = 0; frame < 20; ++frame) {
        dc2::mods::Fire(dc2::mods::Hook::Frame);
    }
    EXPECT_EQ(dc2::mods::WriteSave().notes.at("bad/calls"), "8");
}

TEST_F(Mods, SavesNameOnlyPacksThatChangeTheGame) {
    Write("datapacks/paint/textures/a.png", "x");
    Write("datapacks/items/gameplay/menu/cfg7/comdat.cfg.json", "{}");
    Write("datapacks/datapacks.json", R"({"schema_version":1,"load_order":["paint","Items"]})");
    datapacks::Load(directory / "data");
    dc2::mods::Start();
    EXPECT_EQ(dc2::mods::WriteSave().packs, (dc2::mods::Texts{
                                                {"items", ""}
    }));
}

} // namespace
