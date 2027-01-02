#include "common.h"

#include <gtest/gtest.h>

#include <vector>

#include "mg_memory.hpp"
#include "title.hpp"
#include "userdata.hpp"

TEST(TitleLanguage, ADiscWithoutTheLanguagePictureStartsInEnglish) {
    std::vector<u_long128> storage(16);
    mgCMemory              memory;
    memory.stSetBuffer(storage.data(), static_cast<int>(storage.size()));
    TitleLangSelInit(&memory);
    EXPECT_EQ(TitleLangSelKey(), LANG_ENGLISH);
}
