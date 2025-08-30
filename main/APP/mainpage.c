#include "lvgl.h"
#include "audioplay.h"
#include "wavplay.h"

#define scr_act_width()  lv_obj_get_width(lv_scr_act())
#define scr_act_height() lv_obj_get_height(lv_scr_act())

LV_FONT_DECLARE(myFont24)
LV_FONT_DECLARE(myFont18)
LV_FONT_DECLARE(myFont14)

extern lv_obj_t *tab1;
lv_obj_t *led;
lv_obj_t *musictime;
lv_obj_t *musicname;


void prevSong(void)
{
    play_previous_song();
}

void nextSong(void)
{
	play_previous_song();
}

void switchSong(void)
{
	//toggle_play_pause(currentfilename);
}

void setBar(void)
{

}

void setVolume(void)
{

}

void mainpage_create(void)
{
	// 标签
	//lv_obj_t * btn_prev = lv_btn_create(tab1);
	//lv_obj_t *label_prev = lv_label_create(btn_prev);
	//lv_label_set_text(label_prev, LV_SYMBOL_PREV);
	//lv_obj_set_style_text_font(label_prev, &lv_font_montserrat_20, LV_STATE_DEFAULT);
    //lv_obj_set_style_text_color(label_prev, lv_color_hex(0xb7472a), LV_PART_MAIN);
	//lv_obj_align(btn_prev, LV_ALIGN_CENTER, -scr_act_width()/6, scr_act_height() / 4 );
	//lv_obj_add_event_cb(btn_prev, prevSong, LV_EVENT_CLICKED, NULL);
	//lv_obj_set_style_bg_color(btn_prev, lv_color_hex(0x000000), LV_STATE_DEFAULT); // 黑色透明（0x000000）
	//lv_obj_set_style_bg_opa(btn_prev, LV_OPA_TRANSP, LV_STATE_DEFAULT); // 完全透明
	//lv_obj_set_style_border_color(btn_prev, lv_color_hex(0x000000), LV_STATE_DEFAULT); // 黑色透明边框
	//lv_obj_set_style_border_opa(btn_prev, LV_OPA_TRANSP, LV_STATE_DEFAULT); // 边框透明
	//lv_obj_set_style_border_width(btn_prev, 0, LV_STATE_DEFAULT); // 可选：移除边框宽度

	//lv_obj_t * btn_next = lv_btn_create(tab1);
	//lv_obj_t *label_next = lv_label_create(btn_next);
	//lv_label_set_text(label_next, LV_SYMBOL_NEXT);
	//lv_obj_set_style_text_font(label_next, &lv_font_montserrat_20, LV_STATE_DEFAULT);
	//lv_obj_set_style_text_color(label_next, lv_color_hex(0xb7472a), LV_PART_MAIN);
    //lv_obj_align(btn_next, LV_ALIGN_CENTER, scr_act_width()/6, scr_act_height()/4 );
	//lv_obj_add_event_cb(btn_next, nextSong, LV_EVENT_CLICKED, NULL);
	//lv_obj_set_style_bg_color(btn_next, lv_color_hex(0x000000), LV_STATE_DEFAULT); // 黑色透明（0x000000）
	//lv_obj_set_style_bg_opa(btn_next, LV_OPA_TRANSP, LV_STATE_DEFAULT); // 完全透明
	//lv_obj_set_style_border_color(btn_next, lv_color_hex(0x000000), LV_STATE_DEFAULT); // 黑色透明边框
	//lv_obj_set_style_border_opa(btn_next, LV_OPA_TRANSP, LV_STATE_DEFAULT); // 边框透明
	//lv_obj_set_style_border_width(btn_next, 0, LV_STATE_DEFAULT); // 可选：移除边框宽度

	//lv_obj_t *btn_play = lv_btn_create(tab1);
	//lv_obj_t *label_play = lv_label_create(btn_play);
	//lv_label_set_text(label_play, LV_SYMBOL_PLAY);
	//lv_obj_set_style_text_font(label_play, &lv_font_montserrat_20, LV_STATE_DEFAULT);
    //lv_obj_set_style_text_color(label_play, lv_color_hex(0xb7472a), LV_PART_MAIN);
	//lv_obj_align(btn_play, LV_ALIGN_CENTER, 0, scr_act_height()/4 );
	//lv_obj_add_event_cb(btn_play, switchSong, LV_EVENT_CLICKED, lv_label_get_text(label_play));
	//lv_obj_set_style_bg_color(btn_play, lv_color_hex(0x000000), LV_STATE_DEFAULT); // 黑色透明（0x000000）
	//lv_obj_set_style_bg_opa(btn_play, LV_OPA_TRANSP, LV_STATE_DEFAULT); // 完全透明
	//lv_obj_set_style_border_color(btn_play, lv_color_hex(0x000000), LV_STATE_DEFAULT); // 黑色透明边框
	//lv_obj_set_style_border_opa(btn_play, LV_OPA_TRANSP, LV_STATE_DEFAULT); // 边框透明
	//lv_obj_set_style_border_width(btn_play, 0, LV_STATE_DEFAULT); // 可选：移除边框宽度

	//lv_obj_t *btn_setting = lv_btn_create(tab1);
	//lv_obj_t *label_setting = lv_label_create(btn_setting);
	//lv_label_set_text(label_setting, LV_SYMBOL_SETTINGS);
	//lv_obj_set_style_text_font(label_setting, &lv_font_montserrat_20, LV_STATE_DEFAULT);
    //lv_obj_set_style_text_color(label_setting, lv_color_hex(0xb7472a), LV_PART_MAIN);
	//lv_obj_align(btn_setting, LV_ALIGN_CENTER, scr_act_width()/3, scr_act_height()/4 );
	//lv_obj_add_event_cb(btn_setting, setVolume, LV_EVENT_CLICKED, NULL);
	//lv_obj_set_style_bg_color(btn_setting, lv_color_hex(0x000000), LV_STATE_DEFAULT); // 黑色透明（0x000000）
	//lv_obj_set_style_bg_opa(btn_setting, LV_OPA_TRANSP, LV_STATE_DEFAULT); // 完全透明
	//lv_obj_set_style_border_color(btn_setting, lv_color_hex(0x000000), LV_STATE_DEFAULT); // 黑色透明边框
	//lv_obj_set_style_border_opa(btn_setting, LV_OPA_TRANSP, LV_STATE_DEFAULT); // 边框透明
	//lv_obj_set_style_border_width(btn_setting, 0, LV_STATE_DEFAULT); // 可选：移除边框宽度

	// 进度条
	lv_obj_t *bar = lv_bar_create(tab1);                            /* 创建进度条 */
    lv_obj_align(bar, LV_ALIGN_CENTER, 0, scr_act_height()/12);                       /* 设置位置 */
    lv_obj_set_size(bar, scr_act_width() * 4 / 5, 8);            /* 设置大小 */
	lv_obj_set_style_anim_time(bar, 100, LV_STATE_DEFAULT); // 进度条动画变化时间

	// 软件灯
	//led = lv_led_create(tab1);                                                     /* 创建LED */
    //lv_obj_set_size(led, scr_act_height() /8 , scr_act_height() /8);                        /* 设置LED大小 */
    //lv_obj_align(led, LV_ALIGN_LEFT_MID, 0, -scr_act_height() /4);                           /* 设置LED位置 */
    //lv_led_set_color(led, lv_color_hex(0xff0000));                                          /* 设置LED颜色 */
    //lv_led_on(led);                                                                         /* 打开LED */

	// 歌名标签
	musicname = lv_label_create(tab1);
	lv_label_set_text(musicname, "Song Name");
	lv_obj_set_style_text_font(musicname, &myFont24, LV_STATE_DEFAULT);
	lv_obj_set_style_text_color(musicname, lv_color_hex(0xb7472a), LV_PART_MAIN);
    lv_obj_align(musicname, LV_ALIGN_CENTER, -scr_act_width()/4, 0);

	// 播放时间标签
	musictime = lv_label_create(tab1);
	lv_label_set_text(musictime, "Play Time");
	lv_obj_set_style_text_font(musictime, &myFont24, LV_STATE_DEFAULT);
	lv_obj_set_style_text_color(musictime, lv_color_hex(0xb7472a), LV_PART_MAIN);
    lv_obj_align(musictime, LV_ALIGN_CENTER, scr_act_width()/4, 0);
}