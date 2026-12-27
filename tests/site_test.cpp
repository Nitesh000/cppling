// The website, built from a small course in a temporary folder.
#include <doctest/doctest.h>

#include <cstdlib>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>

#include <unistd.h>

#include "site/site.hpp"

using namespace cppling;

namespace {

constexpr auto base = "https://example.org/cppling";

struct Site {
    fs::path dir = fs::temp_directory_path() / ("cppling-site-test-" + std::to_string(getpid()));
    std::map<std::string, std::string> pages;  // "roadmap/index.html" -> HTML

    Site() {
        const char* env = std::getenv("CPPLING_ROOT");
        const fs::path repo = env ? fs::path(env) : find_root(fs::current_path());
        const fs::path root = dir / "course";
        fs::remove_all(dir);
        fs::create_directories(root / "src/site");
        fs::copy(repo / "src/site/templates", root / "src/site/templates", fs::copy_options::recursive);
        write_file(root / "curriculum/01_first_steps.toml", R"toml(
id = "01_first_steps"
title = 'Input & output'
part = "Foundations"
summary = 'Reading with `std::cin >> x` and </script><b>printing</b>.'

[[exercise]]
id = "angle"
dir = "01_angle"
title = 'Is a < b & "c"?'
kind = "write tests"
mode = "test"
level = 2
edit = ["angle.hpp"]
concepts = ['std::vector<int>']
docs = ["https://en.cppreference.com/w/cpp/container/vector", "https://example.com/?a=1&b=2"]
hints = ['Compare `a < b` first.', 'SECRET-SECOND-HINT']
)toml");
        write_file(root / "curriculum/02_more.toml", R"toml(
id = "02_more"
title = "More"
part = "Core C++"
summary = 'More.'

[[exercise]]
id = "lists"
dir = "02_lists"
title = "Lists"
kind = "complete"
mode = "test"
edit = ["lists.hpp"]
hints = ['One.', 'Two.']

[[exercise]]
id = "docker"
dir = "01_docker"
title = "Checkpoint: a container"
kind = "project"
mode = "run"
level = 5
edit = ["Dockerfile"]
concepts = ["images"]
hints = ['One.', 'Two.', 'Three.']
expect = 'SECRET-OUTPUT'
)toml");
        write_file(root / "exercises/01_first_steps/01_angle/angle.hpp", R"(// angle: Is a < b & "c"?
//
// Templates use `std::vector<int>` & friends,
// over two lines.
//
//     if (a < b) {
//         swap(a, b);
//     }
//
//   - first point
//     goes on
//   - second point
//
// YOUR TASK: write `less<T>`.
//
// Check it:  ./cppling check angle
#pragma once
int not_part_of_the_comment;
)");
        write_file(root / "exercises/02_more/02_lists/lists.hpp", R"(// lists: Lists
//
// The output is
//
//     * Welcome *
//     # Sale #
//
//     queue   | first in, first out
//     stack   | last in, first out
//
// YOUR TASK: 1. Write `a`, which goes
//               on here.
//            2. Write `b`:
//                 - fast
//                 - and
//                   correct
//
//               Keep it short:
//
//                   b(1);
//            3. Write `c`.
//
// Two rules:
//   * no copies
//   * no leaks
// That is all.
//
// 4. Later:
//        for (;;) {
//        }
// 5. Done. It takes 2
// - 1 = 1 minutes.
//
//     1. Is this numbered list a real one?
//     2. Yes, and it is
//        indented like code.
//
// The parts:
//   push   waits while it is full, and
//          returns false when closed.
//   pop    waits while it is empty.
//   Then three sentences follow that are still prose.
//
// Plan:
//   a) cut
//   b) sew
#pragma once
)");
        write_file(root / "exercises/02_more/01_docker/Dockerfile", "# docker: a container\n#\n# Build small images.\n\nFROM scratch\n");
        write_file(root / "solutions/01_first_steps/01_angle/angle.hpp", "// SECRET-SOLUTION\n");
        write_file(root / "solutions/02_more/01_docker/Dockerfile", "# SECRET-SOLUTION\n");

        std::ostringstream quiet;
        auto* old = std::cout.rdbuf(quiet.rdbuf());
        const int status = build_site(load_course(root), dir / "out", std::string(base) + "/");
        std::cout.rdbuf(old);
        REQUIRE(status == 0);
        for (auto& f : fs::recursive_directory_iterator(dir / "out"))
            if (f.path().extension() == ".html") pages[fs::relative(f.path(), dir / "out").generic_string()] = read_file(f.path());
    }
    ~Site() {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
};

const Site& site() {
    static const Site s;
    return s;
}

std::string first(const std::string& text, const char* pattern) {
    std::smatch m;
    return std::regex_search(text, m, std::regex(pattern)) ? m[1].str() : "";
}

}  // namespace

TEST_CASE("the site has every page and file") {
    for (auto name : {"index.html", "roadmap/index.html", "exercises/index.html", "start/index.html", "404.html", "learn/cpp-first-steps/index.html", "learn/cpp-more/index.html",
                      "sitemap.xml", "robots.txt", "site.webmanifest", "favicon.svg", "style.css"})
        CHECK_MESSAGE(fs::exists(site().dir / "out" / name), name);
}

TEST_CASE("course texts are escaped") {
    const auto& page = site().pages.at("learn/cpp-first-steps/index.html");
    CHECK(page.contains("Is a &lt; b &amp; &quot;c&quot;?"));
    CHECK(page.contains("<code>std::cin &gt;&gt; x</code> and &lt;/script&gt;&lt;b&gt;printing"));
    CHECK(page.contains("https://example.com/?a=1&amp;b=2"));
    for (auto& [name, html] : site().pages) {
        CAPTURE(name);
        CHECK_FALSE(html.contains("<b>printing"));
        CHECK_FALSE(html.contains("vector<int>"));
        CHECK_FALSE(html.contains("{{"));
    }
}

TEST_CASE("the comment at the top becomes paragraphs, code and lists") {
    const auto& page = site().pages.at("learn/cpp-first-steps/index.html");
    CHECK(page.contains("<p>Templates use <code>std::vector&lt;int&gt;</code> &amp; friends, over two lines.</p>"));
    CHECK(page.contains("<code>if (a &lt; b) {\n    swap(a, b);\n}</code></pre>"));
    CHECK(page.contains("<ul><li>first point goes on</li><li>second point</li></ul>"));
    CHECK(page.contains("<strong>Your task:</strong> write <code>less&lt;T&gt;</code>."));
    CHECK_FALSE(page.contains("not_part_of_the_comment"));
    CHECK_FALSE(page.contains("Check it:"));
    CHECK(site().pages.at("learn/cpp-more/index.html").contains("<p>Build small images.</p>"));
}

TEST_CASE("lists in comments keep their items, and code stays code") {
    const auto& page = site().pages.at("learn/cpp-more/index.html");
    auto has = [&](std::string_view html) { CHECK_MESSAGE(page.contains(html), std::string(html)); };
    has("<pre tabindex=\"0\"><code>* Welcome *\n# Sale #\n\nqueue   | first in, first out\nstack   | last in, first out</code></pre>");
    has("<p class=\"task\"><strong>Your task:</strong></p>\n<ol><li>Write <code>a</code>, which goes on here.</li><li>Write <code>b</code>:<ul><li>fast</li><li>and correct</li></ul>\n"
        "<p>Keep it short:</p>\n<pre tabindex=\"0\"><code>b(1);</code></pre>\n</li><li>Write <code>c</code>.</li></ol>");
    has("<p>Two rules:</p>\n<ul><li>no copies</li><li>no leaks</li></ul>\n<p>That is all.</p>");
    has("<ol start=\"4\"><li>Later:<pre tabindex=\"0\"><code>for (;;) {\n}</code></pre>\n</li><li>Done. It takes 2</li></ol>");
    has("<ol><li>Is this numbered list a real one?</li><li>Yes, and it is indented like code.</li></ol>");
    has("<p>The parts:</p>\n<dl><dt>push</dt><dd>waits while it is full, and returns false when closed.</dd><dt>pop</dt><dd>waits while it is empty.</dd></dl>\n<p>Then three sentences");
    has("<ol type=\"a\"><li>cut</li><li>sew</li></ol>");
}

TEST_CASE("answers are never published") {
    for (auto& [name, html] : site().pages) {
        CAPTURE(name);
        CHECK_FALSE(html.contains("SECRET"));
    }
    // The first hint is there, but folded away.
    const auto& page = site().pages.at("learn/cpp-first-steps/index.html");
    CHECK(page.contains("<details class=\"hint\"><summary>Show the first hint</summary><p>Compare <code>a &lt; b</code> first.</p>"));
}

TEST_CASE("every page has its own title, description and address") {
    const auto sitemap = read_file(site().dir / "out/sitemap.xml");
    std::set<std::string> titles, descriptions;
    for (auto& [name, html] : site().pages) {
        CAPTURE(name);
        CHECK(titles.insert(first(html, "<title>([^<]+)</title>")).second);
        CHECK(descriptions.insert(first(html, "<meta name=\"description\" content=\"([^\"]+)\"")).second);
        if (name == "404.html") {
            CHECK(html.contains("noindex"));
            CHECK_FALSE(sitemap.contains("404"));
            continue;
        }
        const std::string url = std::string(base) + "/" + name.substr(0, name.size() - std::string("index.html").size());
        CHECK(html.contains("<link rel=\"canonical\" href=\"" + url + "\">"));
        CHECK(html.contains("<meta property=\"og:url\" content=\"" + url + "\">"));
        CHECK(html.contains("<meta property=\"og:image\" content=\"" + std::string(base) + "/social.png\">"));
        CHECK(html.contains("<script type=\"application/ld+json\">{\"@context\":\"https://schema.org\""));
        CHECK(sitemap.contains("<loc>" + url + "</loc>"));
    }
    CHECK(read_file(site().dir / "out/robots.txt").contains(std::string(base) + "/sitemap.xml"));
}

TEST_CASE("all internal links lead somewhere") {
    static const std::regex link("(?:href|src)=\"([^\"]*)\"");
    for (auto& [name, html] : site().pages) {
        for (std::sregex_iterator it(html.begin(), html.end(), link), end; it != end; ++it) {
            std::string to = (*it)[1];
            CAPTURE(name);
            CAPTURE(to);
            fs::path from = fs::path(name).parent_path();
            if (to.starts_with(base)) {
                to = to.substr(std::string(base).size() + 1);
                from = "";
            }
            if (to.starts_with("http")) continue;
            CHECK_FALSE(to.starts_with("/"));  // would miss the /cppling/ in the address
            std::string anchor;
            if (auto at = to.find('#'); at != to.npos) {
                anchor = to.substr(at + 1);
                to.resize(at);
            }
            to = to.substr(0, to.find('?'));
            std::string target = to.empty() && !anchor.empty() ? name : (from / to).lexically_normal().generic_string();
            if (target == "." || target == "./") target.clear();
            if (target.empty() || target.ends_with('/')) target += "index.html";
            CHECK(fs::exists(site().dir / "out" / target));
            if (!anchor.empty() && site().pages.contains(target)) CHECK(site().pages.at(target).contains("id=\"" + anchor + "\""));
        }
    }
}
