// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Carlos Urrutia

#include "minimap_rx.h"
#include "ble.h"

// Static double buffers (no malloc)
// Total RAM: 2 * (128*4 + 32*4 + 64*2 + 32*9 + 64*2 + 10) = 2 * 1194 = 2,388 bytes
static mm_frame_buf_t mm_buffers[2];
static uint8_t mm_front_idx = 0;
static bool mm_has_any_frame = false;
static uint32_t mm_version = 0;

// Active RX transaction state
static bool mm_rx_active = false;
static bool mm_rx_error = false;
static uint32_t mm_rx_frame_id = 0;
static uint16_t mm_rx_expected = 0;
static uint16_t mm_rx_received = 0;

static uint8_t minimap_crc8(const uint8_t *data, uint8_t len) {
  uint8_t crc = 0x00;
  for (uint8_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (uint8_t b = 0; b < 8; b++) {
      if (crc & 0x80) {
        crc = (uint8_t)((crc << 1) ^ 0x07);
      } else {
        crc = (uint8_t)(crc << 1);
      }
    }
  }
  return crc;
}

static void minimap_reset_buf(mm_frame_buf_t *buf) {
  buf->street_count = 0;
  buf->avenue_count = 0;
  buf->route_count = 0;
  buf->building_count = 0;
  buf->contour_count = 0;
}

void minimap_rx_at_cmd(const String &params) {
  if (params.startsWith("BEGIN|")) {
    int p1 = params.indexOf('|');
    int p2 = params.indexOf('|', p1 + 1);
    if (p2 < 0) {
      mm_rx_active = false;
      ble_write("AT+MAP:ERR|0|0");
      return;
    }
    mm_rx_frame_id = (uint32_t)params.substring(p1 + 1, p2).toInt();
    mm_rx_expected = (uint16_t)params.substring(p2 + 1).toInt();
    mm_rx_received = 0;
    mm_rx_error = false;
    mm_rx_active = true;
    minimap_reset_buf(&mm_buffers[1 - mm_front_idx]);
    return;
  }

  if (params.startsWith("END|")) {
    uint32_t end_id = (uint32_t)params.substring(4).toInt();
    uint16_t recvd = mm_rx_received;
    bool ok = mm_rx_active && !mm_rx_error && (end_id == mm_rx_frame_id) && (recvd == mm_rx_expected);
    mm_rx_active = false;
    if (ok) {
      mm_front_idx = (uint8_t)(1 - mm_front_idx);
      mm_has_any_frame = true;
      mm_version++;
      ble_write("AT+MAP:OK|" + String(end_id));
    } else {
      ble_write("AT+MAP:ERR|" + String(end_id) + "|" + String(recvd));
    }
    return;
  }
}

void minimap_rx_packet(const uint8_t *data, uint8_t len) {
  if (!mm_rx_active || len < 5 || len > 20 || data[0] != 0xA5) {
    mm_rx_error = true;
    return;
  }

  uint8_t expected_crc = minimap_crc8(data, (uint8_t)(len - 1));
  if (data[len - 1] != expected_crc) {
    mm_rx_error = true;
    return;
  }

  uint8_t tipo = data[1];
  // data[2] is sequence number
  uint8_t count = data[3];
  const uint8_t *payload = &data[4];
  uint8_t payload_len = (uint8_t)(len - 5);
  mm_frame_buf_t *back = &mm_buffers[1 - mm_front_idx];

  switch (tipo) {
    case 1: // minor streets (4 B per segment)
      if (payload_len != count * 4 || (back->street_count + count) > MM_MAX_STREETS) {
        mm_rx_error = true;
        return;
      }
      for (uint8_t i = 0; i < count; i++) {
        mm_seg_u8_t &s = back->streets[back->street_count++];
        s.x1 = payload[i * 4 + 0];
        s.y1 = payload[i * 4 + 1];
        s.x2 = payload[i * 4 + 2];
        s.y2 = payload[i * 4 + 3];
      }
      break;

    case 2: // avenues (4 B per segment)
      if (payload_len != count * 4 || (back->avenue_count + count) > MM_MAX_AVENUES) {
        mm_rx_error = true;
        return;
      }
      for (uint8_t i = 0; i < count; i++) {
        mm_seg_u8_t &s = back->avenues[back->avenue_count++];
        s.x1 = payload[i * 4 + 0];
        s.y1 = payload[i * 4 + 1];
        s.x2 = payload[i * 4 + 2];
        s.y2 = payload[i * 4 + 3];
      }
      break;

    case 3: // route (2 B per point)
      if (payload_len != count * 2 || (back->route_count + count) > MM_MAX_ROUTE) {
        mm_rx_error = true;
        return;
      }
      for (uint8_t i = 0; i < count; i++) {
        mm_pt_u8_t &pt = back->route[back->route_count++];
        pt.x = payload[i * 2 + 0];
        pt.y = payload[i * 2 + 1];
      }
      break;

    case 4: // buildings (9 B per building: 4 corners + h)
      if (payload_len != count * 9 || (back->building_count + count) > MM_MAX_BUILDINGS) {
        mm_rx_error = true;
        return;
      }
      for (uint8_t i = 0; i < count; i++) {
        mm_bldg_u8_t &b = back->buildings[back->building_count++];
        const uint8_t *bp = &payload[i * 9];
        b.x[0] = bp[0]; b.y[0] = bp[1];
        b.x[1] = bp[2]; b.y[1] = bp[3];
        b.x[2] = bp[4]; b.y[2] = bp[5];
        b.x[3] = bp[6]; b.y[3] = bp[7];
        b.h    = bp[8];
      }
      break;

    case 5: // contours (2 B per point)
      if (payload_len != count * 2 || (back->contour_count + count) > MM_MAX_CONTOURS) {
        mm_rx_error = true;
        return;
      }
      for (uint8_t i = 0; i < count; i++) {
        mm_pt_u8_t &pt = back->contours[back->contour_count++];
        pt.x = payload[i * 2 + 0];
        pt.y = payload[i * 2 + 1];
      }
      break;

    default:
      mm_rx_error = true;
      return;
  }

  mm_rx_received++;
}

bool minimap_has_frame() {
  return mm_has_any_frame;
}

uint32_t minimap_frame_version() {
  return mm_version;
}

const mm_frame_buf_t *minimap_get_front() {
  return &mm_buffers[mm_front_idx];
}
