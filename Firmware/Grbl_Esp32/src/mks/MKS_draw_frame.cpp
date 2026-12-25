#include "MKS_draw_frame.h"
#include "../WebUI/Commands.h"
#include "../WebUI/WebSettings.h"
#include "../WebUI/ESPResponse.h"
#include "../SDCard.h"
#include <ctype.h>
#include <cmath>
#include <stdlib.h>


FRAME_CRTL_T frame_ctrl;
FRAME_PAGE_T frame_page;

static constexpr int FRAME_FEED_RATE = 3000;

// 创建内核对象句柄
SemaphoreHandle_t is_fram_need = NULL;

LV_IMG_DECLARE(back);		

static void event_handler_cancle(lv_obj_t* obj, lv_event_t event) {

    if(event == LV_EVENT_RELEASED) {
        
        if(frame_ctrl.cancle_enable == true) {
            mks_ui_page.mks_ui_page = MKS_UI_PAGE_LOADING;
            mks_ui_page.wait_count = 1;
            lv_obj_clean(mks_src);
            mks_draw_ready();
        }
    }
}

void mks_draw_frame(void) { 

    mks_frame_init();

    BaseType_t sem_give = pdPASS;

    lv_style_copy(&frame_page.frame_src_style, &lv_style_scr);
    frame_page.frame_src_style.body.main_color = LV_COLOR_MAKE(0x1F, 0x23, 0x33); 
    frame_page.frame_src_style.body.grad_color = LV_COLOR_MAKE(0x1F, 0x23, 0x33); 
    frame_page.frame_src_style.text.color = LV_COLOR_WHITE;
    frame_page.frame_src_style.body.radius = 17;

    frame_page.frame_src = lv_obj_create(mks_global.mks_src, NULL);

    lv_obj_set_size(frame_page.frame_src ,FRAME_SRC_SIZE_X, FRAME_SRC_SIZE_Y);
	lv_obj_set_pos(frame_page.frame_src, FRAME_SRC_X, FRAME_SRC_Y);
	lv_obj_set_style(frame_page.frame_src, &frame_page.frame_src_style);

    frame_page.label_text = mks_lvgl_long_sroll_label_with_wight_set_center(frame_page.frame_src, 
                                                                            frame_page.label_text, 
                                                                            FRAME_LABEL_RUN_STATUS_X, 
                                                                            FRAME_LABEL_RUN_STATUS_Y+10, 
                                                                            "Loading File...", 
                                                                            255);
    mks_ui_page.mks_ui_page = MKS_UI_Frame;
    mks_ui_page.wait_count = 1;
    lv_refr_now(lv_refr_get_disp_refreshing());

    // 重新获取文件信息
    memset(frame_ctrl.current_file_name, 0, sizeof(frame_ctrl.current_file_name));
	memcpy(frame_ctrl.current_file_name, frame_ctrl.file_name, 128);
    frame_ctrl.current_file_size = mks_file_list.file_size[mks_file_list.file_choose]; 

    // 发送信号量通知线程进入巡边
    sem_give = xSemaphoreGive(is_fram_need);

    if(sem_give == pdTRUE) {
        grbl_send(CLIENT_SERIAL ,"sem send succeed\n");
    }
    else{
        grbl_send(CLIENT_SERIAL ,"sem send fail\n");
    }
}

static bool mks_openSDFile(char* parameter) {
    
    if (!parameter || *parameter == '\0') {
        return false;
    }

    String path = trim(parameter);
    if (!path.startsWith("/")) {
        path = "/" + path;
    }
    
    SDState state = get_sd_state(true);
    if (state != SDState::Idle) {
        if (state == SDState::NotPresent) {
            // webPrintln("No SD Card");
            return false;
        } 
        else 
        {
            // webPrintln("SD Card Busy");
            return false;
        }
    }

    if (!openFile(SD, path.c_str())) {
        return false;
    }
    return true;
}

struct FrameBounds {
    float min_x = 0;
    float max_x = 0;
    float min_y = 0;
    float max_y = 0;
    float metadata_x[2] = {};
    float metadata_y[2] = {};
    int metadata_x_count = 0;
    int metadata_y_count = 0;
    bool has_x = false;
    bool has_y = false;
    bool absolute = true;
    bool millimeters = true;
    bool unsupported_motion = false;
    bool unsupported_coordinate_context = false;
    bool has_motion_coordinates = false;
    int motion_mode = -1;
    int coord_select = 0;
};

static void include_frame_axis(float value, float& minimum, float& maximum, bool& has_value) {
    if (!has_value) {
        minimum = maximum = value;
        has_value = true;
        return;
    }
    minimum = MIN(minimum, value);
    maximum = MAX(maximum, value);
}

static void parse_bounds_metadata(const char* line, FrameBounds& bounds) {
    String lower = line;
    lower.toLowerCase();
    int bounds_pos = lower.indexOf("bounds");
    if (bounds_pos < 0) {
        return;
    }

    const char* cursor = line + bounds_pos + 6;
    while (*cursor && (bounds.metadata_x_count < 2 || bounds.metadata_y_count < 2)) {
        char axis = toupper(static_cast<unsigned char>(*cursor));
        if (axis != 'X' && axis != 'Y') {
            cursor++;
            continue;
        }
        cursor++;
        while (*cursor == ':' || *cursor == '=' || isspace(static_cast<unsigned char>(*cursor))) {
            cursor++;
        }
        char* end = NULL;
        float value = strtof(cursor, &end);
        if (end == cursor || !std::isfinite(value)) {
            continue;
        }
        if (axis == 'X' && bounds.metadata_x_count < 2) {
            bounds.metadata_x[bounds.metadata_x_count++] = value;
        } else if (axis == 'Y' && bounds.metadata_y_count < 2) {
            bounds.metadata_y[bounds.metadata_y_count++] = value;
        }
        cursor = end;
    }
}

static bool parse_frame_gcode_line(char* line, FrameBounds& bounds) {
    struct Word {
        char letter;
        float value;
    };
    Word words[64];
    size_t word_count = 0;
    bool in_parenthesis = false;
    for (char* cursor = line; *cursor; cursor++) {
        if (*cursor == '(') {
            in_parenthesis = true;
            *cursor = ' ';
        } else if (*cursor == ')') {
            in_parenthesis = false;
            *cursor = ' ';
        } else if (in_parenthesis || *cursor == ';') {
            *cursor = '\0';
            break;
        }
    }

    char* cursor = line;
    while (*cursor) {
        if (!isalpha(static_cast<unsigned char>(*cursor))) {
            cursor++;
            continue;
        }
        char letter = toupper(static_cast<unsigned char>(*cursor++));
        char* end = NULL;
        float value = strtof(cursor, &end);
        if (end == cursor) {
            continue;
        }
        if (!std::isfinite(value)) {
            return false;
        }
        if (word_count == sizeof(words) / sizeof(words[0])) {
            return false;
        }
        words[word_count++] = { letter, value };
        cursor = end;
    }

    for (size_t i = 0; i < word_count; i++) {
        if (words[i].letter != 'G') {
            continue;
        }
        float code = words[i].value;
        if (code == 0 || code == 1) {
            bounds.motion_mode = static_cast<int>(code);
        } else if (code == 2 || code == 3 || code == 28 || code == 30 ||
                   floorf(code) != code) {
            bounds.unsupported_motion = true;
        } else if (code == 53 || code == 92 || code == 10) {
            bounds.unsupported_coordinate_context = true;
        } else if (code >= 54 && code <= 59) {
            int selected = static_cast<int>(code) - 54;
            if (bounds.has_motion_coordinates && selected != bounds.coord_select) {
                bounds.unsupported_coordinate_context = true;
            }
            bounds.coord_select = selected;
        } else if (code == 20) {
            bounds.millimeters = false;
        } else if (code == 21) {
            bounds.millimeters = true;
        } else if (code == 90) {
            bounds.absolute = true;
        } else if (code == 91) {
            bounds.absolute = false;
        }
    }

    bool has_x_word = false;
    bool has_y_word = false;
    float x = 0;
    float y = 0;
    for (size_t i = 0; i < word_count; i++) {
        if (words[i].letter == 'X') {
            x = words[i].value;
            has_x_word = true;
        } else if (words[i].letter == 'Y') {
            y = words[i].value;
            has_y_word = true;
        }
    }
    if ((!has_x_word && !has_y_word) || bounds.motion_mode < 0) {
        return true;
    }
    if (!bounds.absolute) {
        bounds.unsupported_motion = true;
        return true;
    }

    float units = bounds.millimeters ? 1.0f : 25.4f;
    if (has_x_word) {
        include_frame_axis(x * units, bounds.min_x, bounds.max_x, bounds.has_x);
        bounds.has_motion_coordinates = true;
    }
    if (has_y_word) {
        include_frame_axis(y * units, bounds.min_y, bounds.max_y, bounds.has_y);
        bounds.has_motion_coordinates = true;
    }
    return true;
}

static bool calculate_frame_bounds(char* path, int& coord_select) {
    if (!mks_openSDFile(path)) {
        return false;
    }

    FrameBounds bounds;
    bounds.absolute = gc_state.modal.distance == Distance::Absolute;
    bounds.millimeters = gc_state.modal.units == Units::Mm;
    bounds.coord_select = static_cast<int>(gc_state.modal.coord_select);
    if (gc_state.modal.motion == Motion::Seek) {
        bounds.motion_mode = 0;
    } else if (gc_state.modal.motion == Motion::Linear) {
        bounds.motion_mode = 1;
    } else if (gc_state.modal.motion != Motion::None) {
        bounds.unsupported_motion = true;
    }
    char line[FRAME_READ_FILE_BUFF] = {};
    bool read_error = false;
    while (myFile.available()) {
        memset(line, 0, sizeof(line));
        if (!readFileLine(line, sizeof(line))) {
            read_error = myFile.available() > 0;
            break;
        }
        parse_bounds_metadata(line, bounds);
        if (!parse_frame_gcode_line(line, bounds)) {
            read_error = true;
            break;
        }
        WebUI::COMMANDS::wait(0);
    }
    closeFile();

    if (read_error) {
        return false;
    }
    if (bounds.unsupported_coordinate_context) {
        return false;
    }
    if (bounds.metadata_x_count == 2 && bounds.metadata_y_count == 2) {
        bounds.min_x = MIN(bounds.metadata_x[0], bounds.metadata_x[1]);
        bounds.max_x = MAX(bounds.metadata_x[0], bounds.metadata_x[1]);
        bounds.min_y = MIN(bounds.metadata_y[0], bounds.metadata_y[1]);
        bounds.max_y = MAX(bounds.metadata_y[0], bounds.metadata_y[1]);
    } else if (bounds.unsupported_motion || !bounds.has_x || !bounds.has_y) {
        return false;
    }

    if (!std::isfinite(bounds.min_x) || !std::isfinite(bounds.max_x) ||
        !std::isfinite(bounds.min_y) || !std::isfinite(bounds.max_y) ||
        bounds.min_x >= bounds.max_x || bounds.min_y >= bounds.max_y) {
        return false;
    }
    frame_ctrl.x_min = bounds.min_x;
    frame_ctrl.x_max = bounds.max_x;
    frame_ctrl.y_min = bounds.min_y;
    frame_ctrl.y_max = bounds.max_y;
    coord_select = bounds.coord_select;
    return true;
}

void mks_frame_init(void) { 

    frame_ctrl.frame_starus = FRAME_NONE;

    if(frame_ctrl.is_use_same_file != true) {
        frame_ctrl.x_max = 0;
        frame_ctrl.x_min = 0;
        frame_ctrl.y_max = 0;
        frame_ctrl.y_min = 0;
    }
    
    frame_ctrl.cancle_enable = false;
    frame_ctrl.is_begin_run = false;
    frame_ctrl.is_finsh_run = false;
    frame_ctrl.decision = FRAME_DECISION_NONE;
}


void event_handle_yes(lv_obj_t* obj, lv_event_t event) {

    if(event == LV_EVENT_RELEASED) {
        lv_obj_del(com_p1.com_popup_src);
        frame_ctrl.out = false;
        mks_ui_page.mks_ui_page = MKS_UI_PAGE_LOADING; 
	    mks_ui_page.wait_count = DEFAULT_UI_COUNT;
        mks_lv_clean_ui();
        start_print();
    }
}

void event_handle_no(lv_obj_t* obj, lv_event_t event) {

    if(event == LV_EVENT_RELEASED) {
        lv_obj_del(com_p1.com_popup_src);
        mks_ui_page.mks_ui_page = MKS_UI_PAGE_LOADING; 
	    mks_ui_page.wait_count = DEFAULT_UI_COUNT;
        frame_ctrl.out = false;
        mks_lv_clean_ui();
        // mks_draw_craving();
        mks_draw_inFile(frame_ctrl.current_file_name);
    }
}


void mks_run_frame(char *parameter) {

    char frame_cmd[64];
    Units previous_units = gc_state.modal.units;
    Distance previous_distance = gc_state.modal.distance;
    FeedRate previous_feed_mode = gc_state.modal.feed_rate;
    float previous_feed_rate = gc_state.feed_rate;
    int previous_coord_select = static_cast<int>(gc_state.modal.coord_select);
    int frame_coord_select = previous_coord_select;
    frame_ctrl.cancle_enable = true;
    frame_ctrl.out = true;

    if (sys.state != State::Idle && sys.state != State::Alarm) {    // 判断SD卡状态
        mks_lv_label_updata(frame_page.label_text, "SD is busy...");
        lv_refr_now(lv_refr_get_disp_refreshing());
        frame_ctrl.cancle_enable = true;
        return ;
    }

    grbl_sendf(CLIENT_SERIAL, "frame file:%s\n", frame_ctrl.file_name);
    if (!calculate_frame_bounds(parameter, frame_coord_select)) {
        mks_lv_label_updata(frame_page.label_text, "Cannot calculate frame");
        grbl_send(CLIENT_SERIAL, "[MSG:Frame unavailable: unsupported or invalid G-code bounds]\r\n");
        frame_ctrl.is_begin_run = false;
        return;
    }

    frame_ctrl.is_use_same_file = true;

    grbl_sendf(CLIENT_SERIAL ,"(%.2f, %.2f), (%.2f, %.2f)", 
                                frame_ctrl.x_min, 
                                frame_ctrl.y_min, 
                                frame_ctrl.x_max, 
                                frame_ctrl.y_max);
    closeFile();
    mks_lv_label_updata(frame_page.label_text, "Running...");
    lv_refr_now(lv_refr_get_disp_refreshing()); 

    MKS_GRBL_CMD_SEND("G21 G90 G94\n");
    if (frame_coord_select != previous_coord_select) {
        sprintf(frame_cmd, "G%d\n", 54 + frame_coord_select);
        MKS_GRBL_CMD_SEND(frame_cmd);
    }
    MKS_GRBL_CMD_SEND("M3 S5\n");

    sprintf(frame_cmd, "G0 X%f Y%f\n", frame_ctrl.x_min, frame_ctrl.y_min); // point 0
    MKS_GRBL_CMD_SEND(frame_cmd);
    grbl_send(CLIENT_SERIAL ,frame_cmd);

    sprintf(frame_cmd, "G1 Y%f F%d\n", frame_ctrl.y_max, FRAME_FEED_RATE);  // point 1
    MKS_GRBL_CMD_SEND(frame_cmd);
    grbl_send(CLIENT_SERIAL ,frame_cmd);

    sprintf(frame_cmd, "G1 X%f F%d\n", frame_ctrl.x_max, FRAME_FEED_RATE); // point 2
    MKS_GRBL_CMD_SEND(frame_cmd);
    grbl_send(CLIENT_SERIAL ,frame_cmd);

    sprintf(frame_cmd, "G1 Y%f F%d\n", frame_ctrl.y_min, FRAME_FEED_RATE); // point 3
    MKS_GRBL_CMD_SEND(frame_cmd);
    grbl_send(CLIENT_SERIAL ,frame_cmd);

    sprintf(frame_cmd, "G1 X%f F%d\n", frame_ctrl.x_min, FRAME_FEED_RATE); // point 4
    MKS_GRBL_CMD_SEND(frame_cmd);
    grbl_send(CLIENT_SERIAL ,frame_cmd);
    
    MKS_GRBL_CMD_SEND("M5\n");
    MKS_GRBL_CMD_SEND("G0 X0 Y0\n");
    if (previous_feed_mode == FeedRate::UnitsPerMin && previous_feed_rate > 0) {
        sprintf(frame_cmd, "F%.3f\n", previous_feed_rate);
        MKS_GRBL_CMD_SEND(frame_cmd);
    }
    if (frame_coord_select != previous_coord_select) {
        sprintf(frame_cmd, "G%d\n", 54 + previous_coord_select);
        MKS_GRBL_CMD_SEND(frame_cmd);
    }
    if (previous_units == Units::Inches) {
        MKS_GRBL_CMD_SEND("G20\n");
    }
    if (previous_distance == Distance::Incremental) {
        MKS_GRBL_CMD_SEND("G91\n");
    }
    if (previous_feed_mode == FeedRate::InverseTime) {
        MKS_GRBL_CMD_SEND("G93\n");
    }

    // frame_run(frame_ctrl.is_use_lb);
    frame_ctrl.is_begin_run = true;
    frame_ctrl.cancle_enable = true;
    grbl_send(CLIENT_SERIAL ,"frame finsh\n");
    return ;
}

void frame_run(bool is_lb) {
    char frame_cmd[64];

    if(!is_lb) {
        MKS_GRBL_CMD_SEND("M3 S5\n");
        sprintf(frame_cmd, "G0 X%f Y%f 300\n",frame_ctrl.x_min, frame_ctrl.y_min); // point 0
        MKS_GRBL_CMD_SEND(frame_cmd);

        sprintf(frame_cmd, "G1 Y%f F%d\n", frame_ctrl.y_max, FRAME_FEED_RATE);  // point 1
        MKS_GRBL_CMD_SEND(frame_cmd);

        sprintf(frame_cmd, "G1 X%f F%d\n", frame_ctrl.x_max, FRAME_FEED_RATE); // point 2
        MKS_GRBL_CMD_SEND(frame_cmd);

        sprintf(frame_cmd, "G1 Y%f F%d\n", frame_ctrl.y_min, FRAME_FEED_RATE); // point 3
        MKS_GRBL_CMD_SEND(frame_cmd);

        sprintf(frame_cmd, "G1 X%f F%d\n", frame_ctrl.x_min, FRAME_FEED_RATE); // point 4
        MKS_GRBL_CMD_SEND(frame_cmd);
        
        MKS_GRBL_CMD_SEND("M5\n");
        MKS_GRBL_CMD_SEND("G0 X0 Y0 F300\n");
    }else {
        MKS_GRBL_CMD_SEND("M3 S5\n");
        // MKS_GRBL_CMD_SEND("G91\n");
        sprintf(frame_cmd, "G0 X%f Y%f 300\n",frame_ctrl.x_min, frame_ctrl.y_min); // point 0
        MKS_GRBL_CMD_SEND(frame_cmd);

        // MKS_GRBL_CMD_SEND("G90\n");

        sprintf(frame_cmd, "G1 Y%f F%d\n", abs(frame_ctrl.y_max - frame_ctrl.y_min), FRAME_FEED_RATE);  // point 1
        MKS_GRBL_CMD_SEND(frame_cmd);

        sprintf(frame_cmd, "G1 X%f F%d\n", abs(frame_ctrl.x_max - frame_ctrl.x_min), FRAME_FEED_RATE); // point 2
        MKS_GRBL_CMD_SEND(frame_cmd);

        sprintf(frame_cmd, "G1 Y%f F%d\n", -abs(frame_ctrl.y_max - frame_ctrl.y_min), FRAME_FEED_RATE); // point 3
        MKS_GRBL_CMD_SEND(frame_cmd);

        sprintf(frame_cmd, "G1 X%f F%d\n", -abs(frame_ctrl.x_max - frame_ctrl.x_min), FRAME_FEED_RATE); // point 4
        MKS_GRBL_CMD_SEND(frame_cmd);
        
        MKS_GRBL_CMD_SEND("M5\n");
        MKS_GRBL_CMD_SEND("G0 X0 Y0 F300\n");
    }
}


static void event_handler_cave_yes(lv_obj_t* obj, lv_event_t event) {

	if (event == LV_EVENT_RELEASED) {
        cavre_popup_del();
        frame_ctrl.decision = FRAME_DECISION_START;
	}
}

static void event_handler_cave_no(lv_obj_t* obj, lv_event_t event) {

	if (event == LV_EVENT_RELEASED) {
        cavre_popup_del();
        frame_ctrl.decision = FRAME_DECISION_CANCEL;
	}
}


void frame_finsh_popup(void) {
    char temp[128];
    memset(temp, 0, sizeof(temp));
    memcpy(temp, mks_file_list.filename_str[mks_file_list.file_choose], sizeof(temp));
    if(temp[0] == '/') temp[0] = ' ';
    mks_draw_cavre_popup(temp, event_handler_cave_yes, event_handler_cave_no);
}

void mks_frame_cycle_finished(void) {
    frame_ctrl.is_begin_run = false;

    if (frame_ctrl.decision == FRAME_DECISION_START) {
        frame_ctrl.decision = FRAME_DECISION_NONE;
        frame_ctrl.out = false;
        mks_ui_page.mks_ui_page = MKS_UI_PAGE_LOADING;
        mks_lv_clean_ui();
        start_print();
        return;
    }

    if (frame_ctrl.decision == FRAME_DECISION_CANCEL) {
        char filename[128];
        memset(filename, 0, sizeof(filename));
        memcpy(filename, mks_file_list.filename_str[mks_file_list.file_choose], sizeof(filename));
        if (filename[0] == '/') {
            filename[0] = ' ';
        }
        frame_ctrl.decision = FRAME_DECISION_NONE;
        frame_ctrl.out = false;
        mks_lv_clean_ui();
        mks_draw_inFile(filename);
        return;
    }

    frame_finsh_popup();
    if (xSemaphoreGive(is_fram_need) != pdTRUE) {
        grbl_send(CLIENT_SERIAL, "frame repeat scheduling failed\n");
        return;
    }
    grbl_send(CLIENT_SERIAL, "frame repeat scheduled\n");
}

bool mks_get_frame_status(void) { 

    if(sys.state == State::Idle) {
        frame_ctrl.is_finsh_run = true;
    }else{
        frame_ctrl.is_finsh_run = false;
    }
    return frame_ctrl.is_finsh_run;
}




