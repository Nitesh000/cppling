// checkpoint_crawler: Checkpoint: a web crawler
//
// A search engine finds pages by following links: read a page, collect its links, read those pages, and so on.
// Reading a page means waiting for a server, so it pays to read many at once.
//
//              start
//             /     \           Pages can link to each other in circles.
//          about --- news       Two workers can find the same link at the same moment.
//             \     /           And the tricky one: when is the work finished?
//             contact
//
// An empty list of pages to read does NOT mean that you're done. Another worker may still be reading a page, and is
// about to add ten new links. It is over when the list is empty and nobody is reading.
//
// YOUR TASK: write crawl().
//   - Start with `start` and follow all links. fetch(url) returns the links on a page. It may be slow.
//   - Fetch every page exactly once.
//   - At most `workers` calls of fetch at the same time, and really that many when there is enough to do.
//   - If fetch throws a std::exception, put its what() in errors[url] and go on with the other pages.
//   - `pages` holds everything that was fetched successfully.
//   - When a stop is requested, start no more fetches, wait for the running ones, and return what you have.
//
// Workers that have nothing to do must sleep, not spin.
//
// Check it:  ./cppling check checkpoint_crawler
// Stuck?     ./cppling hint checkpoint_crawler

#pragma once

#include <functional>
#include <map>
#include <set>
#include <stop_token>
#include <string>
#include <vector>

struct CrawlResult {
    std::set<std::string> pages;
    std::map<std::string, std::string> errors;
};

using Fetch = std::function<std::vector<std::string>(const std::string& url)>;

inline CrawlResult crawl(const std::string& start, const Fetch& fetch, int workers, std::stop_token stop = {}) {
    // TODO
    return {};
}
