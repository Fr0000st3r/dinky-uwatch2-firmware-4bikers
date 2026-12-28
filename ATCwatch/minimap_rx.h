// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Carlos Urrutia

#pragma once
#include "Arduino.h"

#define MM_MAX_STREETS    128
#define MM_MAX_AVENUES    32
#define MM_MAX_ROUTE      64
#define MM_MAX_BUILDINGS  32
#define MM_MAX_CONTOURS   64

struct mm_seg_u8_t {
  uint8_t x1, y1, x2, y2;
};

struct mm_pt_u8_t {
  uint8_t x, y;
};

struct mm_bldg_u8_t {
  uint8_t x[4];
  uint8_t y[4];
  uint8_t h;
};

struct mm_frame_buf_t {
  mm_seg_u8_t streets[MM_MAX_STREETS];
  mm_seg_u8_t avenues[MM_MAX_AVENUES];
  mm_pt_u8_t route[MM_MAX_ROUTE];
  mm_bldg_u8_t buildings[MM_MAX_BUILDINGS];
  mm_pt_u8_t contours[MM_MAX_CONTOURS];
  uint16_t street_count;
  uint16_t avenue_count;
  uint16_t route_count;
  uint16_t building_count;
  uint16_t contour_count;
};

// Called from ble_written() when raw[0] == 0xA5
void minimap_rx_packet(const uint8_t *data, uint8_t len);

// Called from filterCmd() for AT+MAP=...
void minimap_rx_at_cmd(const String &params);

// Read-only accessors for MiniMapScreen
bool minimap_has_frame();
uint32_t minimap_frame_version();
const mm_frame_buf_t *minimap_get_front();
