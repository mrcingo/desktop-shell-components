#include <glib.h>

#include "display-arrangement-geometry.h"

/* The user's laptop with a 1080p monitor to its right. */
static const struct display_rectangle laptop_and_monitor[] = {
    {0,    0, 1920, 1200},
    {1920, 0, 1920, 1080},
};

struct snap_case {
    const char *description;
    int         wished_x;
    int         wished_y;
    int         expected_x;
    int         expected_y;
};

static const struct snap_case monitor_snap_cases[] = {
    {"near the laptop's bottom edge lines up the bottoms", 1950,  110,   1920,  120  },
    {"dropped on the laptop moves beside it",              1500,  300,   1920,  300  },
    {"far above slides back to share the edge",            2400,  -1500, 1920,  -720 },
    {"to the left, near the top, lines up the tops",       -1990, 12,    -1920, 0    },
    {"above the laptop, near centered, centers",           10,    -1100, 0,     -1080},
    {"far to the lower right slides up to share a third",  3000,  1250,  1920,  840  },
};

static void
assert_monitor_snaps(
    const struct snap_case *snap_case
)
{
    int snapped_x = 0;
    int snapped_y = 0;

    display_arrangement_snap_dragged_display(
        laptop_and_monitor,
        G_N_ELEMENTS(laptop_and_monitor),
        1,
        snap_case->wished_x,
        snap_case->wished_y,
        40,
        &snapped_x,
        &snapped_y
    );

    g_test_message("%s", snap_case->description);
    g_assert_cmpint(snapped_x, ==, snap_case->expected_x);
    g_assert_cmpint(snapped_y, ==, snap_case->expected_y);
}

static void
test_dragged_monitor_snaps_beside_the_laptop(void)
{
    for (size_t i = 0; i < G_N_ELEMENTS(monitor_snap_cases); i++) {
        assert_monitor_snaps(&monitor_snap_cases[i]);
    }
}

static void
test_three_monitors_never_overlap(void)
{
    const struct display_rectangle displays[] = {
        {0,    0, 1000, 1000},
        {1000, 0, 1000, 1000},
        {2000, 0, 1000, 1000},
    };
    int snapped_x = 0;
    int snapped_y = 0;

    display_arrangement_snap_dragged_display(displays, 3, 2, 900, 10, 40, &snapped_x, &snapped_y);

    g_assert_cmpint(snapped_x, ==, 900);
    g_assert_cmpint(snapped_y, ==, 1000);
}

static void
test_single_monitor_stays_put(void)
{
    const struct display_rectangle displays[] = {
        {0, 0, 1920, 1200},
    };
    int snapped_x = -1;
    int snapped_y = -1;

    display_arrangement_snap_dragged_display(displays, 1, 0, 500, 500, 40, &snapped_x, &snapped_y);

    g_assert_cmpint(snapped_x, ==, 0);
    g_assert_cmpint(snapped_y, ==, 0);
}

static void
assert_side_by_side_in_order(
    const struct display_rectangle *displays
)
{
    g_assert_cmpint(displays[1].x, ==, 0);
    g_assert_cmpint(displays[0].x, ==, 1920);
    g_assert_cmpint(displays[2].x, ==, 3840);
    g_assert_cmpint(displays[0].y + displays[1].y + displays[2].y, ==, 0);
}

static void
assert_moved_to_origin(
    struct display_rectangle *displays
)
{
    displays[1].x = -1920;
    displays[1].y = -60;

    display_arrangement_move_to_origin(displays, 3);

    g_assert_cmpint(displays[1].x, ==, 0);
    g_assert_cmpint(displays[0].y, ==, 60);
}

static void
test_side_by_side_keeps_order_and_moves_to_origin(void)
{
    struct display_rectangle displays[] = {
        {500,  300, 1920, 1080},
        {-200, 900, 1920, 1200},
        {4000, 0,   1280, 1024},
    };

    display_arrangement_place_side_by_side(displays, 3);
    assert_side_by_side_in_order(displays);
    assert_moved_to_origin(displays);
}

static const struct {
    const char *test_path;
    GTestFunc   test_function;
} registered_tests[] = {
    {"/display-arrangement-geometry/snaps-beside-laptop", test_dragged_monitor_snaps_beside_the_laptop     },
    {"/display-arrangement-geometry/never-overlap",       test_three_monitors_never_overlap                },
    {"/display-arrangement-geometry/single-monitor",      test_single_monitor_stays_put                    },
    {"/display-arrangement-geometry/side-by-side",        test_side_by_side_keeps_order_and_moves_to_origin},
};

int
main(
    int   argc,
    char *argv[]
)
{
    g_test_init(&argc, &argv, NULL);

    for (size_t i = 0; i < G_N_ELEMENTS(registered_tests); i++) {
        g_test_add_func(registered_tests[i].test_path, registered_tests[i].test_function);
    }

    return g_test_run();
}
