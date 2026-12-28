// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Carlos Urrutia

#pragma once
#include "Arduino.h"
#include "class.h"
#include "menu.h"
#include <lvgl.h>

// Tunable colors and widths for on-watch visual adjustment
#define MM_COLOR_BG            LV_COLOR_MAKE(0x06, 0x0A, 0x10) // very dark blue-black
#define MM_COLOR_CONTOUR       LV_COLOR_MAKE(0x16, 0x26, 0x20) // very dark green-gray
#define MM_COLOR_BLDG_SIDE     LV_COLOR_MAKE(0x12, 0x18, 0x22) // darker side wall
#define MM_COLOR_BLDG_ROOF     LV_COLOR_MAKE(0x1E, 0x27, 0x36) // dark blue-gray roof
#define MM_COLOR_BLDG_OUTLINE  LV_COLOR_MAKE(0x2D, 0x3A, 0x4E) // slightly lighter roof edge
#define MM_COLOR_STREET        LV_COLOR_MAKE(0x38, 0x38, 0x38)
#define MM_COLOR_AVENUE        LV_COLOR_MAKE(0x70, 0x70, 0x70)
#define MM_COLOR_ROUTE         LV_COLOR_MAKE(0x00, 0xA8, 0xFF)
#define MM_COLOR_PLAYER_FILL   LV_COLOR_WHITE
#define MM_COLOR_PLAYER_BORDER LV_COLOR_MAKE(0x10, 0x10, 0x10)
#define MM_COLOR_DEST          LV_COLOR_MAKE(0x00, 0xE6, 0x76)

#define MM_EXTRUDE_SCALE       1   // multiplier for fake height -> (dx, dy) px
#define MM_BLDG_OUTLINE_W      1
#define MM_WIDTH_CONTOUR       2
#define MM_WIDTH_STREET        3
#define MM_WIDTH_AVENUE        6
#define MM_WIDTH_ROUTE         9
#define MM_WIDTH_PLAYER_BORDER 6
#define MM_WIDTH_PLAYER_FILL   2
#define MM_DEST_SIZE           14

// 4-corner building footprint + fake height (ready for simplified OSM data via BLE)
struct mm_building_t {
  lv_point_t p[4];
  uint8_t h; // fake extrusion height in px (shifted down-right)
};

// 16 fake buildings placed in city blocks, shorter near the blue route so none cover it
static const mm_building_t mm_buildings[] = {
  // Top-left block (below terrain contours)
  {{{56, 40}, {80, 40}, {80, 62}, {56, 62}}, 5},
  // Top-mid block
  {{{110, 12}, {140, 12}, {140, 44}, {110, 44}}, 6},
  {{{114, 52}, {136, 52}, {136, 68}, {114, 68}}, 3},
  // Top-right block
  {{{196, 12}, {228, 12}, {228, 36}, {196, 36}}, 5},
  {{{202, 46}, {232, 46}, {232, 72}, {202, 72}}, 4},
  // Mid-left block
  {{{8, 86}, {36, 86}, {36, 118}, {8, 118}}, 6},
  {{{48, 88}, {78, 88}, {78, 114}, {48, 114}}, 4},
  // Near route (kept low: h=2..3)
  {{{142, 116}, {166, 116}, {166, 138}, {142, 138}}, 2},
  // Mid-right block
  {{{194, 110}, {228, 110}, {228, 142}, {194, 142}}, 6},
  // Lower-left block
  {{{8, 148}, {38, 148}, {38, 168}, {8, 168}}, 4},
  {{{48, 144}, {70, 144}, {70, 162}, {48, 162}}, 3},
  {{{12, 192}, {48, 192}, {48, 224}, {12, 224}}, 6},
  {{{58, 190}, {84, 190}, {84, 218}, {58, 218}}, 4},
  // Lower-mid/right blocks
  {{{150, 184}, {184, 184}, {184, 216}, {150, 216}}, 5},
  {{{196, 178}, {228, 178}, {228, 214}, {196, 214}}, 6},
  {{{122, 206}, {142, 206}, {142, 228}, {122, 228}}, 2},
};
static const uint16_t mm_building_count = sizeof(mm_buildings) / sizeof(mm_buildings[0]);

// Terrain relief: 3 concentric irregular contour polylines in top-left corner
static const lv_point_t mm_contour_1[] = {
  {0, 20}, {16, 18}, {28, 8}, {34, 0}
};
static const lv_point_t mm_contour_2[] = {
  {0, 38}, {22, 34}, {40, 22}, {48, 6}, {50, 0}
};
static const lv_point_t mm_contour_3[] = {
  {0, 56}, {28, 52}, {52, 36}, {64, 14}, {66, 0}
};

// Static road network in flash (ready to be replaced by BLE data later)
static const lv_point_t mm_street_1[] = {
  {0, 68}, {52, 82}, {98, 70}, {162, 92}, {240, 74}
};
static const lv_point_t mm_street_2[] = {
  {22, 0}, {46, 58}, {68, 126}, {90, 188}, {108, 240}
};
static const lv_point_t mm_street_3[] = {
  {0, 178}, {64, 158}, {140, 174}, {204, 152}, {240, 166}
};
static const lv_point_t mm_street_4[] = {
  {172, 0}, {154, 48}, {182, 118}, {214, 182}, {228, 240}
};

// Wider avenues with irregular angles
static const lv_point_t mm_avenue_1[] = {
  {0, 138}, {78, 128}, {120, 120}, {184, 96}, {240, 88}
};
static const lv_point_t mm_avenue_2[] = {
  {86, 0}, {102, 64}, {120, 120}, {142, 182}, {158, 240}
};

// Bright blue navigation route: enters from bottom, passes center, turns up-right
static const lv_point_t mm_route_pts[] = {
  {110, 240}, {114, 175}, {120, 120}, {136, 86}, {184, 52}
};

// Fixed white player triangle at center (120, 120), ~22x26 px, pointing up
static const lv_point_t mm_player_pts[] = {
  {120, 107}, {131, 133}, {120, 127}, {109, 133}, {120, 107}
};

class MiniMapScreen : public Screen
{
  public:
    virtual void pre()
    {
      // 1. Very dark blue-black background
      lv_style_copy(&style_bg, &lv_style_plain);
      style_bg.body.main_color = MM_COLOR_BG;
      style_bg.body.grad_color = MM_COLOR_BG;
      lv_obj_set_style(lv_scr_act(), &style_bg);

      // Terrain contour style
      lv_style_copy(&style_contour, &lv_style_plain);
      style_contour.line.color = MM_COLOR_CONTOUR;
      style_contour.line.width = MM_WIDTH_CONTOUR;
      style_contour.line.rounded = 1;
      style_contour.line.opa = LV_OPA_COVER;

      // Building side wall style (extruded shadow)
      lv_style_copy(&style_bldg_side, &lv_style_plain);
      style_bldg_side.body.main_color = MM_COLOR_BLDG_SIDE;
      style_bldg_side.body.grad_color = MM_COLOR_BLDG_SIDE;
      style_bldg_side.body.border.width = 0;
      style_bldg_side.body.radius = 0;
      style_bldg_side.body.opa = LV_OPA_COVER;

      // Building roof style (with slightly lighter outline)
      lv_style_copy(&style_bldg_roof, &lv_style_plain);
      style_bldg_roof.body.main_color = MM_COLOR_BLDG_ROOF;
      style_bldg_roof.body.grad_color = MM_COLOR_BLDG_ROOF;
      style_bldg_roof.body.border.color = MM_COLOR_BLDG_OUTLINE;
      style_bldg_roof.body.border.width = MM_BLDG_OUTLINE_W;
      style_bldg_roof.body.border.opa = LV_OPA_COVER;
      style_bldg_roof.body.radius = 0;
      style_bldg_roof.body.opa = LV_OPA_COVER;

      // Street style
      lv_style_copy(&style_street, &lv_style_plain);
      style_street.line.color = MM_COLOR_STREET;
      style_street.line.width = MM_WIDTH_STREET;
      style_street.line.rounded = 1;
      style_street.line.opa = LV_OPA_COVER;

      // Avenue style
      lv_style_copy(&style_avenue, &lv_style_plain);
      style_avenue.line.color = MM_COLOR_AVENUE;
      style_avenue.line.width = MM_WIDTH_AVENUE;
      style_avenue.line.rounded = 1;
      style_avenue.line.opa = LV_OPA_COVER;

      // Route style
      lv_style_copy(&style_route, &lv_style_plain);
      style_route.line.color = MM_COLOR_ROUTE;
      style_route.line.width = MM_WIDTH_ROUTE;
      style_route.line.rounded = 1;
      style_route.line.opa = LV_OPA_COVER;

      // Player border style (dark outline)
      lv_style_copy(&style_player_border, &lv_style_plain);
      style_player_border.line.color = MM_COLOR_PLAYER_BORDER;
      style_player_border.line.width = MM_WIDTH_PLAYER_BORDER;
      style_player_border.line.rounded = 1;
      style_player_border.line.opa = LV_OPA_COVER;

      // Player fill style (white triangle)
      lv_style_copy(&style_player_fill, &lv_style_plain);
      style_player_fill.line.color = MM_COLOR_PLAYER_FILL;
      style_player_fill.line.width = MM_WIDTH_PLAYER_FILL;
      style_player_fill.line.rounded = 1;
      style_player_fill.line.opa = LV_OPA_COVER;

      // Destination marker style (green dot)
      lv_style_copy(&style_dest, &lv_style_plain);
      style_dest.body.main_color = MM_COLOR_DEST;
      style_dest.body.grad_color = MM_COLOR_DEST;
      style_dest.body.border.color = MM_COLOR_PLAYER_BORDER;
      style_dest.body.border.width = 2;
      style_dest.body.radius = LV_RADIUS_CIRCLE;
      style_dest.body.opa = LV_OPA_COVER;

      // 2. Terrain relief contour lines (3 objects)
      add_line(mm_contour_1, sizeof(mm_contour_1) / sizeof(mm_contour_1[0]), &style_contour);
      add_line(mm_contour_2, sizeof(mm_contour_2) / sizeof(mm_contour_2[0]), &style_contour);
      add_line(mm_contour_3, sizeof(mm_contour_3) / sizeof(mm_contour_3[0]), &style_contour);

      // 3a. Extruded building side faces (16 objects)
      for (uint16_t i = 0; i < mm_building_count; i++) {
        lv_coord_t x, y, w, h;
        building_bbox(&mm_buildings[i], x, y, w, h);
        lv_coord_t ext = mm_buildings[i].h * MM_EXTRUDE_SCALE;
        lv_obj_t *side = lv_obj_create(lv_scr_act(), NULL);
        lv_obj_set_size(side, w, h);
        lv_obj_set_pos(side, x + ext, y + ext);
        lv_obj_set_style(side, &style_bldg_side);
        lv_obj_set_click(side, false);
      }

      // 3b. Building roofs on top of side faces (16 objects)
      for (uint16_t i = 0; i < mm_building_count; i++) {
        lv_coord_t x, y, w, h;
        building_bbox(&mm_buildings[i], x, y, w, h);
        lv_obj_t *roof = lv_obj_create(lv_scr_act(), NULL);
        lv_obj_set_size(roof, w, h);
        lv_obj_set_pos(roof, x, y);
        lv_obj_set_style(roof, &style_bldg_roof);
        lv_obj_set_click(roof, false);
      }

      // 4. Streets and avenues on top of buildings (6 objects)
      add_line(mm_street_1, sizeof(mm_street_1) / sizeof(mm_street_1[0]), &style_street);
      add_line(mm_street_2, sizeof(mm_street_2) / sizeof(mm_street_2[0]), &style_street);
      add_line(mm_street_3, sizeof(mm_street_3) / sizeof(mm_street_3[0]), &style_street);
      add_line(mm_street_4, sizeof(mm_street_4) / sizeof(mm_street_4[0]), &style_street);
      add_line(mm_avenue_1, sizeof(mm_avenue_1) / sizeof(mm_avenue_1[0]), &style_avenue);
      add_line(mm_avenue_2, sizeof(mm_avenue_2) / sizeof(mm_avenue_2[0]), &style_avenue);

      // 5. Blue route and green destination marker on top of everything (2 objects)
      add_line(mm_route_pts, sizeof(mm_route_pts) / sizeof(mm_route_pts[0]), &style_route);

      lv_obj_t *dest = lv_obj_create(lv_scr_act(), NULL);
      lv_obj_set_size(dest, MM_DEST_SIZE, MM_DEST_SIZE);
      lv_obj_set_pos(dest, 184 - (MM_DEST_SIZE / 2), 52 - (MM_DEST_SIZE / 2));
      lv_obj_set_style(dest, &style_dest);
      lv_obj_set_click(dest, false);

      // 6. White player triangle at center (2 objects)
      add_line(mm_player_pts, sizeof(mm_player_pts) / sizeof(mm_player_pts[0]), &style_player_border);
      add_line(mm_player_pts, sizeof(mm_player_pts) / sizeof(mm_player_pts[0]), &style_player_fill);
    }

    virtual void main()
    {
    }

    virtual void up() { inc_vars_menu(); }
    virtual void down() { dec_vars_menu(); }
    virtual void left() {}
    virtual void right() {}
    virtual void button_push(int length) { sleep_down(); }
    virtual uint32_t sleepTime()
    {
      return 600000; // 10 minutos
    }

  private:
    lv_style_t style_bg, style_contour;
    lv_style_t style_bldg_side, style_bldg_roof;
    lv_style_t style_street, style_avenue, style_route;
    lv_style_t style_player_border, style_player_fill;
    lv_style_t style_dest;

    void building_bbox(const mm_building_t *b, lv_coord_t &x, lv_coord_t &y, lv_coord_t &w, lv_coord_t &h)
    {
      lv_coord_t min_x = b->p[0].x, max_x = b->p[0].x;
      lv_coord_t min_y = b->p[0].y, max_y = b->p[0].y;
      for (int i = 1; i < 4; i++) {
        if (b->p[i].x < min_x) min_x = b->p[i].x;
        if (b->p[i].x > max_x) max_x = b->p[i].x;
        if (b->p[i].y < min_y) min_y = b->p[i].y;
        if (b->p[i].y > max_y) max_y = b->p[i].y;
      }
      x = min_x;
      y = min_y;
      w = max_x - min_x;
      h = max_y - min_y;
    }

    lv_obj_t *add_line(const lv_point_t *pts, uint16_t count, const lv_style_t *style)
    {
      lv_obj_t *line = lv_line_create(lv_scr_act(), NULL);
      lv_line_set_points(line, pts, count);
      lv_obj_set_style(line, style);
      lv_obj_set_click(line, false);
      return line;
    }
};

MiniMapScreen miniMapScreen;
