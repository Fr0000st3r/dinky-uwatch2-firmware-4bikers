// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Carlos Urrutia

#pragma once
#include "Arduino.h"
#include "class.h"
#include "menu.h"
#include "minimap_rx.h"
#include <lvgl.h>

// Set to 1 for light background (dark streets) or 0 for dark background (light streets)
#define MM_SUNLIGHT_LIGHT_BG   1

#if MM_SUNLIGHT_LIGHT_BG
#define MM_COLOR_BG            LV_COLOR_WHITE
#define MM_COLOR_STREET        LV_COLOR_MAKE(0x20, 0x20, 0x20)
#define MM_COLOR_AVENUE        LV_COLOR_MAKE(0xE6, 0xA0, 0x00)
#define MM_COLOR_ROUTE         LV_COLOR_MAKE(0xE0, 0x00, 0xA0)
#define MM_COLOR_PLAYER_FILL   LV_COLOR_MAKE(0x00, 0xFF, 0x00)
#define MM_COLOR_PLAYER_BORDER LV_COLOR_BLACK
#define MM_COLOR_DEST          LV_COLOR_MAKE(0x00, 0xA0, 0x30)
#else
#define MM_COLOR_BG            LV_COLOR_BLACK
#define MM_COLOR_STREET        LV_COLOR_MAKE(0xE0, 0xE0, 0xE0)
#define MM_COLOR_AVENUE        LV_COLOR_MAKE(0xFF, 0xD6, 0x00)
#define MM_COLOR_ROUTE         LV_COLOR_MAKE(0x00, 0xE5, 0xFF)
#define MM_COLOR_PLAYER_FILL   LV_COLOR_MAKE(0x00, 0xFF, 0x00)
#define MM_COLOR_PLAYER_BORDER LV_COLOR_BLACK
#define MM_COLOR_DEST          LV_COLOR_MAKE(0x00, 0xE6, 0x76)
#endif

// Sunlight-legible line widths and marker sizes (no magic numbers)
#define MM_WIDTH_STREET        5
#define MM_WIDTH_AVENUE        7
#define MM_WIDTH_ROUTE         10
#define MM_WIDTH_PLAYER_BORDER 6
#define MM_WIDTH_PLAYER_FILL   5
#define MM_DEST_SIZE           16
#define MM_DEST_BORDER_W       2
#define MM_SCREEN_CENTER_X     120
#define MM_SCREEN_CENTER_Y     120
#define MM_DEMO_DEST_X         184
#define MM_DEMO_DEST_Y         52

// Bounded LVGL object pool caps for BLE frames (avoids exhausting nRF52832 RAM)
#define MM_MAX_DRAW_STREETS    32
#define MM_MAX_DRAW_AVENUES    16

static lv_point_t ble_street_pts[MM_MAX_DRAW_STREETS][2];
static lv_point_t ble_avenue_pts[MM_MAX_DRAW_AVENUES][2];
static lv_point_t ble_route_pts[MM_MAX_ROUTE];

// Static road network in flash (fallback when no BLE frame has arrived yet)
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
  {0, 138}, {78, 128}, {MM_SCREEN_CENTER_X, MM_SCREEN_CENTER_Y}, {184, 96}, {240, 88}
};
static const lv_point_t mm_avenue_2[] = {
  {86, 0}, {102, 64}, {MM_SCREEN_CENTER_X, MM_SCREEN_CENTER_Y}, {142, 182}, {158, 240}
};

// Bright navigation route: enters from bottom, passes center, turns up-right
static const lv_point_t mm_route_pts[] = {
  {110, 240}, {114, 175}, {MM_SCREEN_CENTER_X, MM_SCREEN_CENTER_Y}, {136, 86}, {MM_DEMO_DEST_X, MM_DEMO_DEST_Y}
};

// Large player triangle centered at (120, 120), ~26x30 px, pointing up
static const lv_point_t mm_player_border_pts[] = {
  {120, 105}, {133, 135}, {120, 128}, {107, 135}, {120, 105}
};

// Solid white fill strokes inside the dark border
static const lv_point_t mm_player_fill_pts[] = {
  {120, 110}, {112, 130}, {120, 124}, {128, 130}, {120, 110}, {120, 124}
};

class MiniMapScreen : public Screen
{
  public:
    virtual void pre()
    {
      lv_style_copy(&style_bg, &lv_style_plain);
      style_bg.body.main_color = MM_COLOR_BG;
      style_bg.body.grad_color = MM_COLOR_BG;
      lv_obj_set_style(lv_scr_act(), &style_bg);

      lv_style_copy(&style_street, &lv_style_plain);
      style_street.line.color = MM_COLOR_STREET;
      style_street.line.width = MM_WIDTH_STREET;
      style_street.line.rounded = 1;
      style_street.line.opa = LV_OPA_COVER;

      lv_style_copy(&style_avenue, &lv_style_plain);
      style_avenue.line.color = MM_COLOR_AVENUE;
      style_avenue.line.width = MM_WIDTH_AVENUE;
      style_avenue.line.rounded = 1;
      style_avenue.line.opa = LV_OPA_COVER;

      lv_style_copy(&style_route, &lv_style_plain);
      style_route.line.color = MM_COLOR_ROUTE;
      style_route.line.width = MM_WIDTH_ROUTE;
      style_route.line.rounded = 1;
      style_route.line.opa = LV_OPA_COVER;

      lv_style_copy(&style_player_border, &lv_style_plain);
      style_player_border.line.color = MM_COLOR_PLAYER_BORDER;
      style_player_border.line.width = MM_WIDTH_PLAYER_BORDER;
      style_player_border.line.rounded = 1;
      style_player_border.line.opa = LV_OPA_COVER;

      lv_style_copy(&style_player_fill, &lv_style_plain);
      style_player_fill.line.color = MM_COLOR_PLAYER_FILL;
      style_player_fill.line.width = MM_WIDTH_PLAYER_FILL;
      style_player_fill.line.rounded = 1;
      style_player_fill.line.opa = LV_OPA_COVER;

      lv_style_copy(&style_dest, &lv_style_plain);
      style_dest.body.main_color = MM_COLOR_DEST;
      style_dest.body.grad_color = MM_COLOR_DEST;
      style_dest.body.border.color = MM_COLOR_PLAYER_BORDER;
      style_dest.body.border.width = MM_DEST_BORDER_W;
      style_dest.body.radius = LV_RADIUS_CIRCLE;
      style_dest.body.opa = LV_OPA_COVER;

      last_drawn_version = 0;
      if (minimap_has_frame()) {
        render_ble_frame(minimap_get_front());
        last_drawn_version = minimap_frame_version();
      } else {
        render_static_demo();
      }
    }

    virtual void main()
    {
      if (minimap_has_frame() && minimap_frame_version() != last_drawn_version) {
        lv_obj_clean(lv_scr_act());
        render_ble_frame(minimap_get_front());
        last_drawn_version = minimap_frame_version();
      }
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
    lv_style_t style_bg;
    lv_style_t style_street, style_avenue, style_route;
    lv_style_t style_player_border, style_player_fill;
    lv_style_t style_dest;
    uint32_t last_drawn_version;

    void render_static_demo()
    {
      add_line(mm_street_1, sizeof(mm_street_1) / sizeof(mm_street_1[0]), &style_street);
      add_line(mm_street_2, sizeof(mm_street_2) / sizeof(mm_street_2[0]), &style_street);
      add_line(mm_street_3, sizeof(mm_street_3) / sizeof(mm_street_3[0]), &style_street);
      add_line(mm_street_4, sizeof(mm_street_4) / sizeof(mm_street_4[0]), &style_street);
      add_line(mm_avenue_1, sizeof(mm_avenue_1) / sizeof(mm_avenue_1[0]), &style_avenue);
      add_line(mm_avenue_2, sizeof(mm_avenue_2) / sizeof(mm_avenue_2[0]), &style_avenue);

      add_line(mm_route_pts, sizeof(mm_route_pts) / sizeof(mm_route_pts[0]), &style_route);

      lv_obj_t *dest = lv_obj_create(lv_scr_act(), NULL);
      lv_obj_set_size(dest, MM_DEST_SIZE, MM_DEST_SIZE);
      lv_obj_set_pos(dest, MM_DEMO_DEST_X - (MM_DEST_SIZE / 2), MM_DEMO_DEST_Y - (MM_DEST_SIZE / 2));
      lv_obj_set_style(dest, &style_dest);
      lv_obj_set_click(dest, false);

      add_line(mm_player_border_pts, sizeof(mm_player_border_pts) / sizeof(mm_player_border_pts[0]), &style_player_border);
      add_line(mm_player_fill_pts, sizeof(mm_player_fill_pts) / sizeof(mm_player_fill_pts[0]), &style_player_fill);
    }

    void render_ble_frame(const mm_frame_buf_t *f)
    {
      // Minor streets
      uint16_t ns = (f->street_count <= MM_MAX_DRAW_STREETS) ? f->street_count : MM_MAX_DRAW_STREETS;
      for (uint16_t i = 0; i < ns; i++) {
        ble_street_pts[i][0].x = f->streets[i].x1;
        ble_street_pts[i][0].y = f->streets[i].y1;
        ble_street_pts[i][1].x = f->streets[i].x2;
        ble_street_pts[i][1].y = f->streets[i].y2;
        add_line(ble_street_pts[i], 2, &style_street);
      }

      // Avenues
      uint16_t na = (f->avenue_count <= MM_MAX_DRAW_AVENUES) ? f->avenue_count : MM_MAX_DRAW_AVENUES;
      for (uint16_t i = 0; i < na; i++) {
        ble_avenue_pts[i][0].x = f->avenues[i].x1;
        ble_avenue_pts[i][0].y = f->avenues[i].y1;
        ble_avenue_pts[i][1].x = f->avenues[i].x2;
        ble_avenue_pts[i][1].y = f->avenues[i].y2;
        add_line(ble_avenue_pts[i], 2, &style_avenue);
      }

      // Route + destination marker at last route point
      if (f->route_count >= 2) {
        uint16_t nr = (f->route_count <= MM_MAX_ROUTE) ? f->route_count : MM_MAX_ROUTE;
        for (uint16_t i = 0; i < nr; i++) {
          ble_route_pts[i].x = f->route[i].x;
          ble_route_pts[i].y = f->route[i].y;
        }
        add_line(ble_route_pts, nr, &style_route);

        lv_obj_t *dest = lv_obj_create(lv_scr_act(), NULL);
        lv_obj_set_size(dest, MM_DEST_SIZE, MM_DEST_SIZE);
        lv_obj_set_pos(dest, ble_route_pts[nr - 1].x - (MM_DEST_SIZE / 2), ble_route_pts[nr - 1].y - (MM_DEST_SIZE / 2));
        lv_obj_set_style(dest, &style_dest);
        lv_obj_set_click(dest, false);
      }

      // Player triangle at center (dark border + solid white fill)
      add_line(mm_player_border_pts, sizeof(mm_player_border_pts) / sizeof(mm_player_border_pts[0]), &style_player_border);
      add_line(mm_player_fill_pts, sizeof(mm_player_fill_pts) / sizeof(mm_player_fill_pts[0]), &style_player_fill);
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
