#ifndef __FONTS_H
#define __FONTS_H

#include "u8g2_font.h"

/**
 * Character list:
 * All ASCII characters (32-128)
 * Lunar months: 1st through 12th month, winter month, preserved meat month, leap month marker
 * Lunar dates: 1st through 10th day
 * Lunar dates: 11th through 20th day
 * Lunar dates: 21st through 30th day
 * Weekdays: Monday through Sunday, week
 * Chinese zodiac: Monkey Rooster Dog Pig Rat Ox Tiger Rabbit Dragon Snake Horse Goat
 * Heavenly stems: Geng Xin Ren Gui Jia Yi Bing Ding Wu Ji
 * Earthly branches: Shen You Xu Hai Zi Chou Yin Mao Chen Si Wu Wei
 * 24 solar terms: Minor Cold Major Cold Start of Spring Rain Water Awakening of Insects Spring Equinox Clear and Bright Grain Rain Start of Summer Grain Full Grain in Ear Summer Solstice Minor Heat Major Heat Start of Autumn Limit of Heat White Dew Autumn Equinox Cold Dew Frost's Descent Start of Winter Minor Snow Major Snow Winter Solstice
 * Year month day
 * Away remaining days
 * °C
 * Solar festivals: New Year Valentine Women Arbor April Fools Qingming Labor Youth Children Party Army Teachers National Day
 * Mother Father Halloween Thanksgiving Christmas Eve Christmas
 * Lunar festivals: Spring Lantern Dragon Head Raising Dragon Boat Qixi Ghost Mid-Autumn Double Ninth Han Clothing Laba New Year's Eve
 * Work rest day
 */
#define INKTAG_GUI_FONT_ASSET_MAGIC 0x44464b49u /* IKFD, fixed auxiliary resources */
#define INKTAG_GUI_FONT_ASSET_SCHEMA 1u
#define INKTAG_GUI_FONT_ASSET_HEADER_SIZE 16u
#define INKTAG_GUI_FONT_WQY9_SIZE 4315u
#define INKTAG_GUI_FONT_WQY12_SIZE 4830u
#define INKTAG_GUI_FONT_HELVB14_SIZE 287u
#define INKTAG_GUI_FONT_HELVB18_SIZE 389u
#define INKTAG_GUI_DEVICE_QR_SIZE 79u
#define INKTAG_GUI_LUNAR_SOLAR_SIZE 220u
#define INKTAG_GUI_LUNAR_MONTH_SIZE 220u
#define INKTAG_GUI_SOLAR_TERM_SIZE 160u
#define INKTAG_GUI_FONT_ASSET_PAYLOAD_SIZE \
    (INKTAG_GUI_FONT_WQY9_SIZE + INKTAG_GUI_FONT_WQY12_SIZE + \
     INKTAG_GUI_FONT_HELVB14_SIZE + INKTAG_GUI_FONT_HELVB18_SIZE + \
     INKTAG_GUI_DEVICE_QR_SIZE + INKTAG_GUI_LUNAR_SOLAR_SIZE + \
     INKTAG_GUI_LUNAR_MONTH_SIZE + INKTAG_GUI_SOLAR_TERM_SIZE)

#if defined(INKTAG_GUI_ATOMIC_FONT_ASSETS)
#include "inktag_gui_assets.h"
#define u8g2_font_wqy9_t_lunar inktag_gui_asset_font(0u)
#define u8g2_font_wqy12_t_lunar inktag_gui_asset_font(1u)
#define u8g2_font_helvB14_tn inktag_gui_asset_font(2u)
#define u8g2_font_helvB18_tn inktag_gui_asset_font(3u)
#elif defined(INKTAG_GUI_EXTERNAL_FONT_ASSETS)
#define INKTAG_GUI_FONT_ASSET_VIRTUAL_BASE 0x60000000u
#define INKTAG_GUI_FONT_WQY9_OFFSET INKTAG_GUI_FONT_ASSET_HEADER_SIZE
#define INKTAG_GUI_FONT_WQY12_OFFSET \
    (INKTAG_GUI_FONT_WQY9_OFFSET + INKTAG_GUI_FONT_WQY9_SIZE)
#define INKTAG_GUI_FONT_HELVB14_OFFSET \
    (INKTAG_GUI_FONT_WQY12_OFFSET + INKTAG_GUI_FONT_WQY12_SIZE)
#define INKTAG_GUI_FONT_HELVB18_OFFSET \
    (INKTAG_GUI_FONT_HELVB14_OFFSET + INKTAG_GUI_FONT_HELVB14_SIZE)
#define INKTAG_GUI_DEVICE_QR_OFFSET \
    (INKTAG_GUI_FONT_HELVB18_OFFSET + INKTAG_GUI_FONT_HELVB18_SIZE)
#define INKTAG_GUI_LUNAR_SOLAR_OFFSET \
    (INKTAG_GUI_DEVICE_QR_OFFSET + INKTAG_GUI_DEVICE_QR_SIZE)
#define INKTAG_GUI_LUNAR_MONTH_OFFSET \
    (INKTAG_GUI_LUNAR_SOLAR_OFFSET + INKTAG_GUI_LUNAR_SOLAR_SIZE)
#define INKTAG_GUI_SOLAR_TERM_OFFSET \
    (INKTAG_GUI_LUNAR_MONTH_OFFSET + INKTAG_GUI_LUNAR_MONTH_SIZE)
#define INKTAG_GUI_EXTERNAL_FONT(offset) \
    ((const uint8_t *)(uintptr_t)(INKTAG_GUI_FONT_ASSET_VIRTUAL_BASE + (offset)))
#define u8g2_font_wqy9_t_lunar \
    INKTAG_GUI_EXTERNAL_FONT(INKTAG_GUI_FONT_WQY9_OFFSET)
#define u8g2_font_wqy12_t_lunar \
    INKTAG_GUI_EXTERNAL_FONT(INKTAG_GUI_FONT_WQY12_OFFSET)
#define u8g2_font_helvB14_tn \
    INKTAG_GUI_EXTERNAL_FONT(INKTAG_GUI_FONT_HELVB14_OFFSET)
#define u8g2_font_helvB18_tn \
    INKTAG_GUI_EXTERNAL_FONT(INKTAG_GUI_FONT_HELVB18_OFFSET)
#else

// Numeric fonts from u8g2, used for displaying digits
extern const uint8_t u8g2_font_helvB14_tn[] U8G2_FONT_SECTION("u8g2_font_helvB14_tn");
extern const uint8_t u8g2_font_helvB18_tn[] U8G2_FONT_SECTION("u8g2_font_helvB18_tn");

#include "fonts_ui.h"
#endif
#endif
