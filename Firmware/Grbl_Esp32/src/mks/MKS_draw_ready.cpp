#include "MKS_draw_ready.h"

MKS_PAGE_READY ready_src;
lv_style_t bkl_color;    // main

static void disp_imgbtn(void);
static void disp_label(void);
static void disp_img(void);

enum {
    ID_R_CONTRL,
    ID_R_SCULPTURE,
    ID_R_TOOL,
    ID_R_NONE,
};

static uint8_t get_event(lv_obj_t* obj) {
    if (obj == ready_src.ready_imgbtn_Control)         return ID_R_CONTRL;
    else if (obj == ready_src.ready_imgbtn_Sculpture)       return ID_R_SCULPTURE;
    else if (obj == ready_src.ready_imgbtn_Tool)            return ID_R_TOOL;
    else if (obj == ready_src.ready_imgbtn_wifi_status )    return ID_R_NONE;
}


static void event_handler_none(lv_obj_t* obj, lv_event_t event) { 
	
	if (event == LV_EVENT_RELEASED) {

	}
}

static void event_handler(lv_obj_t* obj, lv_event_t event) {

    uint8_t id = get_event(obj);

    if(event == LV_EVENT_PRESSED) { 
        // ts35_beep_on(); 
    }

    mks_ui_page.mks_ui_page = MKS_UI_PAGE_LOADING;
    if((event == LV_EVENT_RELEASED) || (event == LV_EVENT_PRESS_LOST))  {

        if((id != ID_R_NONE)) {
            mks_lv_clean_ui();
        }
        
        switch(id) {
            // case ID_R_ADJUST:        mks_draw_power(); break;
            case ID_R_CONTRL:         mks_draw_move();; break;
            case ID_R_SCULPTURE:     
                file_popup_select_flag = false;
                mks_draw_craving();;
            break;
            case ID_R_TOOL:     mks_draw_tool();  break;
#ifdef ENABLE_WIFI
            // case ID_R_WIFI:  
            //     mks_grbl.wifi_back_from = 0;
            //     mks_draw_wifi(); 
            // break;
#endif
            case ID_R_NONE: break;
        }
    }
}

#ifdef FALCON1_XY_PROFILE
// Start menu laid out like the Makerbase firmware: Engrave, Control and Tool tiles on a gradient.
LV_IMG_DECLARE(falcon_glyph_engrave);
LV_IMG_DECLARE(falcon_glyph_control);
LV_IMG_DECLARE(falcon_glyph_tool);

#define FALCON_COORD_FORMAT(axis) axis ": %.1f"

static lv_style_t falcon_tile_style[3][2];

static lv_obj_t* create_tile(uint8_t index, lv_coord_t x, lv_color_t top, lv_color_t bottom, const lv_img_dsc_t* glyph, const char* text) {
    lv_style_t* released = &falcon_tile_style[index][0];
    lv_style_t* pressed  = &falcon_tile_style[index][1];
    lv_style_copy(released, &lv_style_plain);
    released->body.main_color = top;
    released->body.grad_color = bottom;
    released->body.radius     = 17;
    released->text.color      = LV_COLOR_WHITE;
    lv_style_copy(pressed, released);
    pressed->body.main_color = bottom;

    lv_obj_t* tile = lv_btn_create(mks_global.mks_src, NULL);
    lv_btn_set_layout(tile, LV_LAYOUT_OFF);
    lv_obj_set_size(tile, 150, 100);
    lv_obj_set_pos(tile, x, 210);
    lv_btn_set_style(tile, LV_BTN_STYLE_REL, released);
    lv_btn_set_style(tile, LV_BTN_STYLE_PR, pressed);
    lv_obj_set_event_cb(tile, event_handler);

    lv_obj_t* image = lv_img_create(tile, NULL);
    lv_img_set_src(image, glyph);
    lv_obj_align(image, tile, LV_ALIGN_IN_TOP_MID, 0, 8);

    lv_obj_t* label = lv_label_create(tile, NULL);
    lv_label_set_text(label, text);
    lv_obj_align(label, tile, LV_ALIGN_IN_BOTTOM_MID, 0, -6);
    return tile;
}
#else
#define FALCON_COORD_FORMAT(axis) axis ":%.1f"
#endif

lv_obj_t *logo;
uint32_t logo_count = 0;
void mks_draw_logo(void) {
    mks_ui_page.mks_ui_page = MKS_UI_Logo;      
    mks_global.mks_src = lv_obj_create(NULL, NULL);
    mks_global.mks_src = lv_scr_act();
    lv_obj_set_style(mks_global.mks_src ,&mks_global.mks_src_style);
    logo = mks_lvgl_img_set(mks_global.mks_src, logo, &mks_logo, 0 ,0);
}

void mks_draw_ready(void) {

    mks_ui_page.mks_ui_page = MKS_UI_PAGE_LOADING;

#ifndef FALCON1_XY_PROFILE
    mks_global.mks_src_1 = lv_obj_create(mks_global.mks_src, NULL);
    lv_obj_set_size(mks_global.mks_src_1, READY_src1_x_size, READY_src1_y_size);
    lv_obj_set_pos(mks_global.mks_src_1, READY_src1_x, READY_src1_y);
    lv_obj_set_style(mks_global.mks_src_1 ,&mks_global.mks_src_1_style);
#endif

    disp_imgbtn();
    disp_img();
    disp_label();

    mks_ui_page.mks_ui_page = MKS_UI_Ready;
}

static void disp_imgbtn(void) {

    const lv_img_dsc_t* wifi_icon = mks_get_wifi_status() ? &png_wifi_connect : &png_wifi_disconnect;
    ready_src.ready_imgbtn_wifi_status = lv_imgbtn_creat_n_mks(mks_global.mks_src ,ready_src.ready_imgbtn_wifi_status, wifi_icon, wifi_icon, 0, 0, event_handler);

#ifdef FALCON1_XY_PROFILE
    ready_src.ready_imgbtn_Sculpture = create_tile(0, 8, LV_COLOR_MAKE(0x4C, 0xC0, 0x7C), LV_COLOR_MAKE(0x23, 0x7A, 0x5C), &falcon_glyph_engrave, "Engrave");
    ready_src.ready_imgbtn_Control = create_tile(1, 165, LV_COLOR_MAKE(0x82, 0x66, 0xDE), LV_COLOR_MAKE(0x4C, 0x48, 0x9C), &falcon_glyph_control, mc_language.control);
    ready_src.ready_imgbtn_Tool = create_tile(2, 322, LV_COLOR_MAKE(0x30, 0xA4, 0xE0), LV_COLOR_MAKE(0x1E, 0x66, 0xA0), &falcon_glyph_tool, mc_language.tool);
#else
    ready_src.ready_imgbtn_Control = lv_imgbtn_creat_mks(mks_global.mks_src_1, ready_src.ready_imgbtn_Control, &png_ctrl_pre, &Control, LV_ALIGN_IN_TOP_LEFT,102, 10, event_handler);
    ready_src.ready_imgbtn_Sculpture = lv_imgbtn_creat_mks(mks_global.mks_src_1, ready_src.ready_imgbtn_Sculpture, &png_file_pre, &Sculpture, LV_ALIGN_IN_TOP_LEFT, 202, 10, event_handler);
    ready_src.ready_imgbtn_Tool = lv_imgbtn_creat_mks(mks_global.mks_src_1, ready_src.ready_imgbtn_Tool, &png_tool_pre, &Tool, LV_ALIGN_IN_TOP_LEFT, 302, 10, event_handler);
#endif
}

static void disp_img(void) {

    ready_src.ready_img_wpos = mks_lvgl_img_set_algin(mks_global.mks_src ,ready_src.ready_img_wpos, &png_w_pos, LV_ALIGN_IN_TOP_LEFT, 20, 40);
    ready_src.ready_img_mpos = mks_lvgl_img_set_algin(mks_global.mks_src ,ready_src.ready_img_mpos, &png_m_pos, LV_ALIGN_IN_TOP_LEFT, 250, 40);
}


static void disp_label(void) {

#ifndef FALCON1_XY_PROFILE
    label_for_imgbtn_name(mks_global.mks_src_1, ready_src.ready_label_Control, ready_src.ready_imgbtn_Control, 0, 0, mc_language.control);
    label_for_imgbtn_name(mks_global.mks_src_1, ready_src.ready_label_Sculpture, ready_src.ready_imgbtn_Sculpture, 0, 0, mc_language.sculpture);
    label_for_imgbtn_name(mks_global.mks_src_1, ready_src.ready_label_Tool, ready_src.ready_imgbtn_Tool, 0, 0, mc_language.tool);
#endif

    label_for_text(mks_global.mks_src, ready_src.ready_label_mpos, ready_src.ready_img_mpos, 0, 0, LV_ALIGN_OUT_RIGHT_MID, mc_language.Mpos);
    label_for_text(mks_global.mks_src, ready_src.ready_label_wpos, ready_src.ready_img_wpos, 0, 0, LV_ALIGN_OUT_RIGHT_MID, mc_language.Wpos);


#ifdef FALCON1_XY_PROFILE
    ready_src.ready_label_xpos = label_for_text(mks_global.mks_src,   ready_src.ready_label_xpos, NULL , 60, 97,  LV_ALIGN_IN_TOP_LEFT, "X: 0.0");
    ready_src.ready_label_ypos = label_for_text(mks_global.mks_src,   ready_src.ready_label_ypos, NULL , 60, 143, LV_ALIGN_IN_TOP_LEFT, "Y: 0.0");
    ready_src.ready_label_m_xpos = label_for_text(mks_global.mks_src,   ready_src.ready_label_m_xpos, NULL , 295, 97,  LV_ALIGN_IN_TOP_LEFT, "X: 0.0");
    ready_src.ready_label_m_ypos = label_for_text(mks_global.mks_src,   ready_src.ready_label_m_ypos, NULL , 295, 143, LV_ALIGN_IN_TOP_LEFT, "Y: 0.0");
#else
    ready_src.ready_label_xpos = label_for_text(mks_global.mks_src,   ready_src.ready_label_xpos, NULL , 40, 86,  LV_ALIGN_IN_TOP_LEFT, "X:0");
    ready_src.ready_label_ypos = label_for_text(mks_global.mks_src,   ready_src.ready_label_ypos, NULL , 40, 126, LV_ALIGN_IN_TOP_LEFT, "Y:0");
    ready_src.ready_label_zpos = label_for_text(mks_global.mks_src,   ready_src.ready_label_zpos, NULL , 40, 166, LV_ALIGN_IN_TOP_LEFT, "Z:0");
    ready_src.ready_label_m_xpos = label_for_text(mks_global.mks_src,   ready_src.ready_label_m_xpos, NULL , 280, 86,  LV_ALIGN_IN_TOP_LEFT, "X:0");
    ready_src.ready_label_m_ypos = label_for_text(mks_global.mks_src,   ready_src.ready_label_m_ypos, NULL , 280, 126, LV_ALIGN_IN_TOP_LEFT, "Y:0");
    ready_src.ready_label_m_zpos = label_for_text(mks_global.mks_src,   ready_src.ready_label_m_zpos, NULL , 280, 166, LV_ALIGN_IN_TOP_LEFT, "Z:0");
#endif


    #if defined(ENABLE_WIFI)
        if (mks_get_wifi_status() == false){ 
            ready_src.ready_label_wifi_status = label_for_text(mks_global.mks_src, ready_src.ready_label_wifi_status, NULL, 34, 6, LV_ALIGN_IN_TOP_LEFT, mc_language.wifi_disconnect);
        }else {
            ready_src.ready_label_wifi_status = label_for_text(mks_global.mks_src, ready_src.ready_label_wifi_status, NULL, 34, 6, LV_ALIGN_IN_TOP_LEFT, mc_language.wifi_connect);
        }
    #else 
        // ready_src.ready_label_wifi_status = mks_lv_static_label(ready_src.ready_btn_wifi, ready_src.ready_label_wifi_status, 40, 0, "Disconnect", 110);
        ready_src.ready_label_wifi_status = label_for_btn_name(ready_src.ready_btn_wifi, ready_src.ready_label_wifi_status, 0, 0, "WIFI:Disconnect");
    #endif
}

char xpos_str[50] = "X:0.0";
char ypos_str[50] = "Y:0.0";
char zpos_str[50] = "Z:0.0";

char m_xpos_str[50] = "X:0.0";
char m_ypos_str[50] = "Y:0.0";
char m_zpos_str[50] = "Z:0.0";

char wifi_status_str[50];
char wifi_ip_str[100];

void mks_widi_show_ip(IPAddress ip, uint8_t p) { 
    if(p) {
        strcat(wifi_ip_str, ip.toString().c_str());
    }else {
    }
}


void ready_data_updata(void) {

    static uint8_t wifi_ref_count = 0;
    static float mks_print_position[MAX_N_AXIS];
    float* print_position = system_get_mpos();

    sprintf(xpos_str, FALCON_COORD_FORMAT("X"), print_position[0]);
    sprintf(ypos_str, FALCON_COORD_FORMAT("Y"), print_position[1]);
#ifndef FALCON1_XY_PROFILE
    sprintf(zpos_str, "Z:%.1f", print_position[2]);
#endif

    lv_label_set_static_text(ready_src.ready_label_m_xpos, xpos_str);
    lv_label_set_static_text(ready_src.ready_label_m_ypos, ypos_str);
#ifndef FALCON1_XY_PROFILE
    lv_label_set_static_text(ready_src.ready_label_m_zpos, zpos_str);
#endif

    mpos_to_wpos(print_position);
    sprintf(m_xpos_str, FALCON_COORD_FORMAT("X"), print_position[0]);
    sprintf(m_ypos_str, FALCON_COORD_FORMAT("Y"), print_position[1]);
#ifndef FALCON1_XY_PROFILE
    sprintf(m_zpos_str, "Z:%.1f", print_position[2]);
#endif

    lv_label_set_static_text(ready_src.ready_label_xpos, m_xpos_str);
    lv_label_set_static_text(ready_src.ready_label_ypos, m_ypos_str);
#ifndef FALCON1_XY_PROFILE
    lv_label_set_static_text(ready_src.ready_label_zpos, m_zpos_str);
#endif
    
    #if defined(ENABLE_WIFI)
#ifdef FALCON1_XY_PROFILE
    const char* wifi_text = mks_get_wifi_status() ? mc_language.wifi_connect : mc_language.wifi_disconnect;
#else
    const char* wifi_text = mks_get_wifi_status() ? "WIFI:Connect" : "WIFI:Disconnect";
#endif
    ready_src.ready_label_wifi_status = mks_lv_label_updata(ready_src.ready_label_wifi_status, wifi_text);

    // The page is usually drawn before Wi-Fi has connected, so the icon has to follow.
    const lv_img_dsc_t* wifi_icon = mks_get_wifi_status() ? &png_wifi_connect : &png_wifi_disconnect;
    if (lv_imgbtn_get_src(ready_src.ready_imgbtn_wifi_status, LV_BTN_STATE_REL) != wifi_icon) {
        lv_imgbtn_set_src(ready_src.ready_imgbtn_wifi_status, LV_BTN_STATE_REL, wifi_icon);
        lv_imgbtn_set_src(ready_src.ready_imgbtn_wifi_status, LV_BTN_STATE_PR, wifi_icon);
    }
    #endif
}




