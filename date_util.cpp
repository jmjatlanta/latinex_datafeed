#include "date_util.h"

time_t get_today_midnight()
{
    time_t now = ::time(nullptr);
    tm *time_struct = ::gmtime(&now);
    time_struct->tm_sec = 0;
    time_struct->tm_min = 0;
    time_struct->tm_hour = 0;
    return timegm(time_struct);
}

std::string time_to_iso_string(time_t in)
{
    // time_t to tm
    tm* timeResult = gmtime(&in);
    char strResult[100];
    strftime(&strResult[0], 99, "%F %T", timeResult);
    return std::string(strResult);
}