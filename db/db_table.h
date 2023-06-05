#pragma once

class DbTable
{

    protected:

    template<class T>
    bool set_value(T& out, const T& in)
    {
        if (in == out)
            return false;
        out = in;
        is_dirty = true;
        return true;
    }

    bool is_dirty = false;
};
