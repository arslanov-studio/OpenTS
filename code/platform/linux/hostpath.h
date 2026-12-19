#pragma once
#include <cstdio>
#include <string>

// Returns the path as this file system spells it: backslashes become slashes and each
// component matches an existing entry whatever its letter case. A path with no match keeps
// its own spelling apart from the slashes.
std::string Host_Path(char const * name);
FILE * Host_Fopen(char const * name, char const * mode);
