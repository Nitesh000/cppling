#include "spdlog_lazy.hpp"

#include <doctest/doctest.h>

#include <sstream>
#include <string>
#include <vector>

#include "row.hpp"

TEST_CASE("the logger writes level, name and text") {
    std::ostringstream out;
    auto log = make_logger("shop", out);
    log->info("sold {} cups", 3);
    log->warn("only {} left", 1);
    log->debug("nobody wants to read this");
    log->flush();
    CHECK(out.str() == "[info] shop: sold 3 cups\n[warning] shop: only 1 left\n");
}

TEST_CASE("errors are flushed at once") {
    std::ostringstream out;
    auto log = make_logger("shop", out);
    CHECK_MESSAGE(log->flush_level() == spdlog::level::err, "after a crash, the last error should be in the file");
}

TEST_CASE("the messages of an import") {
    std::ostringstream out;
    auto log = make_logger("import", out);
    log->set_level(spdlog::level::debug);
    Importer importer(log);
    CHECK(importer.import({{1, {"tea", "4"}}, {2, {}}}) == 1);
    log->flush();
    CHECK(out.str() ==
          "[debug] import: reading {id 1, 'tea', '4'}\n"
          "[debug] import: reading {id 2}\n"
          "[warning] import: row 2 has no cells: {id 2}\n"
          "[info] import: imported 1 of 2 rows\n");
}

TEST_CASE("braces in the data are only data") {
    std::ostringstream out;
    auto log = make_logger("import", out);
    log->set_level(spdlog::level::debug);
    Importer(log).import({{1, {"{} {0:x}"}}});
    log->flush();
    CHECK(out.str() == "[debug] import: reading {id 1, '{} {0:x}'}\n[info] import: imported 1 of 1 rows\n");
}

TEST_CASE("rows are only dumped for messages that somebody sees") {
    std::ostringstream out;
    auto log = make_logger("import", out);
    std::vector<Row> rows(1000, Row{1, {"x"}});
    rows.push_back({1001, {}});

    Row::dumps = 0;
    CHECK(Importer(log).import(rows) == 1000);
    CHECK_MESSAGE(Row::dumps == 1, "level info shows one warning with a dump, but dump() ran " << Row::dumps << " times");

    log->set_level(spdlog::level::err);
    Row::dumps = 0;
    Importer(log).import(rows);
    CHECK_MESSAGE(Row::dumps == 0, "level error shows no dump at all, but dump() ran " << Row::dumps << " times");
}
