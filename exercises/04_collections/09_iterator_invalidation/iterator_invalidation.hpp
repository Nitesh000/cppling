// The declarations of the three functions. You don't need to change this file.
#pragma once

#include <map>
#include <string>
#include <vector>

void remove_cancelled(std::vector<std::string>& guests, const std::string& cancelled);
void add_friends(std::vector<std::string>& guests, int count);
int check_out(std::map<int, int>& nights_by_room);
