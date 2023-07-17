#pragma once
#include <time.h>
#include <string>

time_t get_today_midnight();
std::string time_to_iso_string(time_t in);