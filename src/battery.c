#include "battery.h"

int percent_from_millivolts(int millivolts)
{
    static const struct { int mv, percent; } curve[] = {
        {4186, 100}, {4067, 90}, {3989, 80}, {3922, 70}, {3859, 60}, {3811, 50}, {3778, 40},
        {3751, 30}, {3717, 20}, {3671, 10}, {3646, 5}, {3579, 2}, {3500, 0}
    };
    const int last = sizeof curve / sizeof *curve - 1;

    if (millivolts >= curve[0].mv)
        return 100;
    for (int i = 1; i <= last; i++) {
        if (millivolts >= curve[i].mv) {
            int span = curve[i - 1].mv - curve[i].mv;
            int gain = curve[i - 1].percent - curve[i].percent;
            return curve[i].percent + (millivolts - curve[i].mv) * gain / span;
        }
    }
    return 0;
}
