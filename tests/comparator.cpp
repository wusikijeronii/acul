#include <acul/assert.hpp>
#include <acul/comparator.hpp>

void test_comparator()
{
    using namespace acul;

    case_insensitive_map<string, int> font_map;

    font_map.insert("Arial", {1, 2});
    ACUL_ASSERT(font_map.size() == 1);

    auto it = font_map["arial"];
    ACUL_ASSERT(it != font_map.end());
    ACUL_ASSERT(it->second.size() == 2);
    ACUL_ASSERT(it->second[0] == 1);
    ACUL_ASSERT(it->second[1] == 2);

    font_map.emplace("arial", 3);
    const auto &fonts = font_map;
    const auto mixed = fonts["ArIaL"];
    ACUL_ASSERT(mixed != fonts.cend());
    ACUL_ASSERT(mixed->second.size() == 3 && mixed->second[2] == 3);
    ACUL_ASSERT(fonts["Arial Bold"] == fonts.cend());
    ACUL_ASSERT(font_map.size() == 1);

    font_map.erase("ARIAL");
    ACUL_ASSERT(font_map.empty());

    font_map.insert("Roboto", {5});
    font_map.insert("Helvetica", {6});
    size_t count = 0;
    for (auto it = font_map.cbegin(); it != font_map.cend(); ++it) ++count;
    ACUL_ASSERT(count == font_map.size());
    font_map.clear();
    ACUL_ASSERT(font_map.empty());
    printf("test_case_insensitive_map passed.\n");
}
