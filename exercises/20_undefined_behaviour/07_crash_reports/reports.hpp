// Three programs and their reports. Nothing to change here: read, and write
// your answers into crash_reports.hpp. (Only some boring lines about the
// inside of the standard library were left out.)
#pragma once

#include <string_view>

// ===== 1: inbox.cpp =====

inline constexpr std::string_view program_1 = R"(
  1 | #include <iostream>
  2 | #include <vector>
  3 | 
  4 | struct Inbox {
  5 |     std::vector<int> ids;
  6 | 
  7 |     void receive(int id) {
  8 |         ids.push_back(id);
  9 |     }
 10 | };
 11 | 
 12 | void print(const int& id) {
 13 |     std::cout << "message " << id << '\n';
 14 | }
 15 | 
 16 | int main() {
 17 |     Inbox inbox;
 18 |     inbox.receive(100);
 19 |     const int& first = inbox.ids.front();
 20 |     print(first);
 21 |     inbox.receive(200);
 22 |     print(first);
 23 | }
)";

inline constexpr std::string_view report_1 = R"!(
=================================================================
==11809==ERROR: AddressSanitizer: heap-use-after-free on address 0x502000000010 at pc 0x55e690b0f44d bp 0x7ffd436c8b90 sp 0x7ffd436c8b80
READ of size 4 at 0x502000000010 thread T0
    #0 0x55e690b0f44c in print(int const&) inbox.cpp:13
    #1 0x55e690b0f567 in main inbox.cpp:22

0x502000000010 is located 0 bytes inside of 4-byte region [0x502000000010,0x502000000014)
freed by thread T0 here:
    #0 0x7f12d22ff5e8 in operator delete(void*, unsigned long) asan_new_delete.cpp:164
    #1 0x55e690b101b8 in std::vector<int>::_M_realloc_insert(...) vector.tcc:519
    #2 0x55e690b0f9d1 in std::vector<int>::push_back(int const&) stl_vector.h:1292
    #3 0x55e690b0f72e in Inbox::receive(int) inbox.cpp:8
    #4 0x55e690b0f558 in main inbox.cpp:21

previously allocated by thread T0 here:
    #0 0x7f12d22fe548 in operator new(unsigned long) asan_new_delete.cpp:95
    #1 0x55e690b0ff61 in std::vector<int>::_M_realloc_insert(...) vector.tcc:459
    #2 0x55e690b0f9d1 in std::vector<int>::push_back(int const&) stl_vector.h:1292
    #3 0x55e690b0f72e in Inbox::receive(int) inbox.cpp:8
    #4 0x55e690b0f525 in main inbox.cpp:18
)!";

// ===== 2: week.cpp =====

inline constexpr std::string_view program_2 = R"(
  1 | #include <iostream>
  2 | 
  3 | int sum(const int* values, int count) {
  4 |     int total = 0;
  5 |     for (int i = 0; i <= count; ++i)
  6 |         total += values[i];
  7 |     return total;
  8 | }
  9 | 
 10 | int main() {
 11 |     int hours[7] = {8, 8, 7, 8, 6, 0, 0};
 12 |     std::cout << sum(hours, 7) << '\n';
 13 | }
)";

inline constexpr std::string_view report_2 = R"!(
=================================================================
==11820==ERROR: AddressSanitizer: stack-buffer-overflow on address 0x7fdb0de0003c at pc 0x5579354e92d8 bp 0x7ffd18184e60 sp 0x7ffd18184e50
READ of size 4 at 0x7fdb0de0003c thread T0
    #0 0x5579354e92d7 in sum(int const*, int) week.cpp:6
    #1 0x5579354e954e in main week.cpp:12

Address 0x7fdb0de0003c is located in stack of thread T0 at offset 60 in frame
    #0 0x5579354e92fd in main week.cpp:10

  This frame has 1 object(s):
    [32, 60) 'hours' (line 11) <== Memory access at offset 60 overflows this variable
)!";

// ===== 3: shop.cpp =====

inline constexpr std::string_view program_3 = R"(
  1 | #include <cstring>
  2 | #include <map>
  3 | #include <string>
  4 | 
  5 | std::map<std::string, const char*> labels{{"tea", "Green tea"}};
  6 | 
  7 | std::size_t text_width(const char* text) {
  8 |     return std::strlen(text) + 2;
  9 | }
 10 | 
 11 | std::size_t box_width(const char* label, int copies) {
 12 |     return text_width(label) * copies;
 13 | }
 14 | 
 15 | std::size_t price_tag(const std::string& item) {
 16 |     const char* label = labels[item];
 17 |     return box_width(label, 2);
 18 | }
 19 | 
 20 | int main() {
 21 |     return price_tag("coffee") > 40;
 22 | }
)";

inline constexpr std::string_view report_3 = R"!(
Program received signal SIGSEGV, Segmentation fault.
(gdb) bt
#0  __strlen_evex () at ../sysdeps/x86_64/multiarch/strlen-evex-base.S:81
#1  0x00005555555564a5 in text_width (text=0x0) at shop.cpp:8
#2  0x00005555555564ca in box_width (label=0x0, copies=2) at shop.cpp:12
#3  0x0000555555556514 in price_tag (item="coffee") at shop.cpp:17
#4  0x0000555555556562 in main () at shop.cpp:21
)!";
