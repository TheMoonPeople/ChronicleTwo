#include <SDL3/SDL.h>
#include <gtest/gtest.h>

#include <array>
#include <bit>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>

#include "event.hpp"
#include "luau_runtime.hpp"
#include "mod_host.hpp"
#include "platform/datapacks.hpp"
#include "platform/paths.hpp"
#include "platform_fixture.hpp"
#include "runscript.hpp"
#include "userdata.hpp"

namespace {

/** A game folder with one pack, whose module is fixtures/mod_fixture.cpp. */
class ModHost : public ::testing::Test {
protected:
    std::filesystem::path directory = std::filesystem::temp_directory_path() /
                                      ("ct_mods_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::path module = directory / "datapacks/mod/fixture.dll";
    SDL_SharedObject     *library = nullptr;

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
        mod_host::Stop();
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
        mod_host::Start();
        // The game's own copy of the library, when it has one.
        library = SDL_LoadObject(PathsDisplay(module).c_str());
        ASSERT_NE(library, nullptr) << SDL_GetError();
    }

    int Frames() const {
        return std::bit_cast<int (*)()>(SDL_LoadFunction(library, "fixture_frames"))();
    }

    int Ready() const {
        return std::bit_cast<int (*)()>(SDL_LoadFunction(library, "fixture_ready"))();
    }

    double Told() const {
        return std::bit_cast<double (*)()>(SDL_LoadFunction(library, "fixture_told"))();
    }
};

TEST_F(ModHost, AnAllowedModuleRunsAndItsScriptIsCalledEachFrame) {
    Start(R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    EXPECT_EQ(mod_host::Functions("Mod").size(), 3u);
    mod_host::Fire(mod_host::Hook::Frame);
    mod_host::Fire(mod_host::Hook::Frame);
    EXPECT_EQ(Frames(), 2);
    EXPECT_EQ(Told(), 20);
}

TEST_F(ModHost, AHandlerChangesAnswersAndTakesOver) {
    std::array answers = {40.0f, -1.0f};
    EXPECT_FALSE(mod_host::Fire(mod_host::Hook::HeroHit, std::array{7.0f, 40.0f, 0.0f}, answers));
    EXPECT_EQ(answers, (std::array{40.0f, -1.0f}));
    Start(R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    EXPECT_FALSE(mod_host::Fire(mod_host::Hook::HeroHit, std::array{7.0f, 40.0f, 0.0f}, answers));
    EXPECT_EQ(answers, (std::array{20.0f, 1.0f}));
    EXPECT_TRUE(mod_host::Fire(mod_host::Hook::HeroHit, std::array{7.0f, 0.0f, 0.0f}, answers));
    EXPECT_FALSE(mod_host::Fire(mod_host::Hook::HeroHurt));
}

TEST_F(ModHost, AHandlerCanChangeAllFiveNumbers) {
    Start(R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    std::array input = {16.0f, 128.0f, 127.0f, 0.0f, 255.0f};
    EXPECT_FALSE(mod_host::Fire(mod_host::Hook::Input, input, input));
    EXPECT_EQ(input, (std::array{17.0f, 129.0f, 128.0f, 1.0f, 256.0f}));
    EXPECT_EQ(Ready(), 1);
}

TEST_F(ModHost, AnEventCanBeSwappedOrLeftOut) {
    Start(R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    EXPECT_EQ(RunEvent(13, nullptr), 0);
}

TEST_F(ModHost, AnItemCanBeKeptFromTheBag) {
    Start(R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    CUserDataManager bag;
    EXPECT_EQ(bag.GetItem(13, 7), 7);
}

TEST_F(ModHost, NotesAreKeptUnlessNoSaveCouldHoldThem) {
    Start(R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    const auto keep = std::bit_cast<int (*)(const char *, const char *)>(SDL_LoadFunction(library, "fixture_keep"));
    const auto note = std::bit_cast<const char *(*)(const char *)>(SDL_LoadFunction(library, "fixture_note"));
    EXPECT_EQ(note("mod/step"), nullptr);
    EXPECT_EQ(keep("mod/step", "3"), 1);
    EXPECT_STREQ(note("mod/step"), "3");
    EXPECT_EQ(keep("mod/step", "\xff"), 0);
    EXPECT_EQ(keep("mod/mark", "\xEF\xBF\xBD"), 1);
    EXPECT_EQ(keep("mod/mark", nullptr), 1);
    EXPECT_EQ(keep("mod/step", std::string(1024 * 1024 + 1, 'a').c_str()), 0);
    EXPECT_EQ(keep("", "3"), 0);
    EXPECT_EQ(mod_host::notes, (mod_host::Notes{
                                   {"mod/step", "3"}
    }));
    const std::string long_text(1024 * 1024, 'a');
    for (int index = 0; index < 7; ++index) {
        EXPECT_EQ(keep(("mod/" + std::to_string(index)).c_str(), long_text.c_str()), 1) << index;
    }
    EXPECT_EQ(keep("mod/7", long_text.c_str()), 0);
    EXPECT_EQ(keep("mod/step", nullptr), 1);
    EXPECT_EQ(note("mod/step"), nullptr);
}

TEST_F(ModHost, AModuleThePlayerDidNotAllowStaysOut) {
    Start(R"({"schema_version":1,"load_order":["mod"]})");
    EXPECT_TRUE(mod_host::Functions("mod").empty());
    mod_host::Fire(mod_host::Hook::Frame);
    EXPECT_EQ(Frames(), 0);
}

TEST_F(ModHost, AModuleThatDoesNotStartIsNeverCalled) {
    dc::test::SetEnv("CT_MOD_FIXTURE_FAIL", "1", 1);
    Start(R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    EXPECT_TRUE(mod_host::Functions("mod").empty());
    mod_host::Fire(mod_host::Hook::Frame);
    EXPECT_EQ(Frames(), 0);
}

TEST_F(ModHost, EachPackRunsItsOwnStartScriptAndStartsOnce) {
#if defined(_WIN32)
    const std::filesystem::path file = directory / "datapacks/other/code.dll";
#elif defined(__APPLE__)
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
    mod_host::Fire(mod_host::Hook::Frame);
    EXPECT_EQ(Frames(), 1);
    EXPECT_EQ(Told(), 10);
    SDL_UnloadObject(library);
    library = SDL_LoadObject(PathsDisplay(file).c_str());
    ASSERT_NE(library, nullptr) << SDL_GetError();
    EXPECT_EQ(Frames(), 1);
    EXPECT_EQ(Told(), 100);
}

TEST_F(ModHost, TheLastPackIsAskedFirst) {
    const std::filesystem::path file = directory / "datapacks/other/fixture.dll";
    Write("datapacks/other/datapack.json", R"({"schema_version":1,"module":"fixture.dll"})");
    std::filesystem::copy_file(CT_MOD_FIXTURE, file);
    Start(R"({"schema_version":1,"load_order":["mod","other"],"native":["mod","other"]})");
    SDL_SharedObject *second = SDL_LoadObject(PathsDisplay(file).c_str());
    ASSERT_NE(second, nullptr) << SDL_GetError();
    const auto hits = [](SDL_SharedObject *of) { return std::bit_cast<int (*)()>(SDL_LoadFunction(of, "fixture_hits"))(); };
    std::array answers = {40.0f, -1.0f};
    EXPECT_FALSE(mod_host::Fire(mod_host::Hook::HeroHit, std::array{7.0f, 40.0f, 0.0f}, answers));
    EXPECT_EQ(hits(library), 1);
    EXPECT_EQ(hits(second), 1);
    // The second one to be asked heard of the change.
    EXPECT_EQ(answers, (std::array{10.0f, 1.0f}));
    EXPECT_TRUE(mod_host::Fire(mod_host::Hook::HeroHit, std::array{7.0f, 0.0f, 0.0f}, answers));
    EXPECT_EQ(hits(library), 1);
    EXPECT_EQ(hits(second), 2);
    SDL_UnloadObject(second);
}

TEST_F(ModHost, AModuleCanBeAskedBeforeAllPacks) {
    Start(R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    mod_host::Fire(mod_host::Hook::HeroTouch);
    EXPECT_STREQ(std::bit_cast<const char *(*)()>(SDL_LoadFunction(library, "fixture_asked"))(), "ab");
}

TEST_F(ModHost, WhoseCodeRunsIsKnown) {
    // The module belongs to one pack, the script function it calls to another.
    Write("datapacks/other/datapack.json", R"({"schema_version":1,"start":"mods/other","requires":["mod"]})");
    Write("datapacks/other/scripts/mods/other.luau", R"(
        local mod = require("@native/mod")
        assert(mod.who() == "other")
        mod.each_frame(function() return if mod.who() == "other" then 7 else 0 end)
    )");
    Start(R"({"schema_version":1,"load_order":["mod","other"],"native":["mod"]})");
    mod_host::Fire(mod_host::Hook::Frame);
    EXPECT_STREQ(std::bit_cast<const char *(*)()>(SDL_LoadFunction(library, "fixture_running"))(), "mod 0");
    EXPECT_EQ(Told(), 7);
}

TEST_F(ModHost, AScriptOfTheGameThatAPackReplacesBelongsToThatPack) {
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

TEST_F(ModHost, AFileThatIsNoModuleLeavesTheGameRunning) {
    std::filesystem::remove(module);
    Write("datapacks/mod/fixture.dll", "not a library");
    Write("datapacks/datapacks.json", R"({"schema_version":1,"load_order":["mod"],"native":["mod"]})");
    datapacks::Load(directory / "data");
    mod_host::Start();
    EXPECT_TRUE(mod_host::Functions("mod").empty());
    mod_host::Fire(mod_host::Hook::Frame);
}

} // namespace
