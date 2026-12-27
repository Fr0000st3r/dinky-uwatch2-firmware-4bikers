// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Carlos Urrutia

#pragma once
#include "Arduino.h"
#include "class.h"
#include "menu.h"
#include "fonts.h"
#include "arrows_motonav.h"
#include <lvgl.h>
extern String motoArrow, motoDist, motoStreet;

class MotoNavScreen : public Screen
{
  public:
    virtual void pre()
    {
      lv_style_copy(&st, &lv_style_plain);
      st.text.color = LV_COLOR_WHITE;
      st.text.font = &mksd50;

      lv_style_copy(&style_arrow, &lv_style_plain);
      style_arrow.image.color = LV_COLOR_WHITE;
      style_arrow.image.opa = LV_OPA_COVER;

      img_arrow = lv_img_create(lv_scr_act(), NULL);
      lv_img_set_src(img_arrow, &arrow_left);
      lv_obj_set_style(img_arrow, &style_arrow);
      lv_obj_align(img_arrow, NULL, LV_ALIGN_CENTER, 0, -62);
      lastArrowShown = "";

      label_dist = lv_label_create(lv_scr_act(), NULL);
      lv_label_set_text(label_dist, "550m");
      lv_obj_set_style(label_dist, &st);
      lv_obj_align(label_dist, NULL, LV_ALIGN_CENTER, 0, 20);

      label_street = lv_label_create(lv_scr_act(), NULL);
      lv_label_set_text(label_street, "Av. Central");
      lv_obj_align(label_street, NULL, LV_ALIGN_CENTER, 0, 80);
    }
    virtual void main()
    {
      if (motoArrow != lastArrowShown) {
        lastArrowShown = motoArrow;
        if (motoArrow == "<") lv_img_set_src(img_arrow, &arrow_left);
        else if (motoArrow == ">") lv_img_set_src(img_arrow, &arrow_right);
        else lv_img_set_src(img_arrow, &arrow_straight);
      }
      lv_label_set_text(label_dist, motoDist.c_str());
      lv_label_set_text(label_street, motoStreet.c_str());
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
    lv_style_t st;
    lv_obj_t *label_arrow, *label_dist, *label_street;
    lv_obj_t *img_arrow;
    lv_style_t style_arrow;
    String lastArrowShown;
};

MotoNavScreen motoNavScreen;