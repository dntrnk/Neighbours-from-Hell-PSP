#include "../../objects/scene_manager.h"

#include <stdbool.h>
#include <math.h>

#include "../../engine/graphics/g2d.h"
#include "../../engine/fonts/intraFont.h"
#include "../../engine/controls/controls.h"
#include "../../engine/NFHSound/NFHSound.h"

#include "../../objects/localizations.h"

#define CG_MENU_GRAY G2D_RGB(199, 199, 199)
#define MENU_BLUE G2D_RGB(0, 96, 254)

#define BUTTON_DEFAULT 0
#define BUTTON_SELECTED 1
#define BUTTON_PRESSED 2

extern Scene Tutorial1Scene;
extern Scene LevelPeepScene;

extern g2dImage* SpriteAtlas_MENU_SPRITES;
extern g2dImage* SpriteAtlas_INGAMEUI;

extern g2dImage* SpriteList_BUTTONS;

extern g2dImage* BG_CINEMA;
extern g2dImage* BG_NEW_GAME;

extern g2dImage* Sprite_NFH_LOGO;
extern g2dImage* Sprite_Punkt;

extern g2dImage* Icon_tutorial_1;
extern g2dImage* Icon_level_peep;

extern g2dImage* Button_tut1_normal;
extern g2dImage* Button_tut1_normal_pressed;
extern g2dImage* Button_peep_normal;
extern g2dImage* Button_peep_normal_pressed;

extern intraFont* Font_ACMESA;
extern intraFont* Font_ACMESAI_13;
extern intraFont* Font_BLUEHIGH_8;
extern intraFont* Font_BLUEHIGH_10;
extern intraFont* Font_BLUEHIGB_10;
extern intraFont* Font_BLUEHIGB_18;

// new_game_menu //

static intraFont* new_game_menu_font;
static int new_game_menu_text_offset_y;

static char episode_selection_text[64];
static char episode_description_text[64];
static char introduction_text[64];
static char season_1_text[64];
static char season_2_text[64];
static char season_3_text[64];
static char return_to_main_menu_text[64];
static char record_text[64];

static bool tutorial_selected;

static float new_scroll_y;
static float new_scroll_y_target;
static int scroll_y_limit;
static int scroll_y;

static inline int clamp(int x, int min, int max) {
    return (x < min) ? min : ((x > max) ? max : x);
}

static inline float lerp(float a, float b, float t) {
    return b + (a - b) * t;
}

static void new_game_menu_init(void) {
    char loc_filename[512];
    sprintf(loc_filename, "data/localizations/%s/newgame.json", current_lang_code);

    FILE* loc_file = fopen(loc_filename, "r");

    if (!loc_file) {
        scene_error("Не удалось открыть файл %s", loc_filename);
    }

    fseek(loc_file, 0, SEEK_END);
    long loc_size = ftell(loc_file);
    fseek(loc_file, 0, SEEK_SET);
    char* loc_json = malloc(loc_size + 1);
    fread(loc_json, 1, loc_size, loc_file);
    loc_json[loc_size] = '\0';
    fclose(loc_file);
    cJSON* parsed_loc_json = cJSON_Parse(loc_json);
    free(loc_json);

    strcpy(episode_selection_text, json_get_item_string(parsed_loc_json, "episode_selection", 63));
    strcpy(episode_description_text, json_get_item_string(parsed_loc_json, "episode_description", 63));
    strcpy(introduction_text, json_get_item_string(parsed_loc_json, "introduction", 63));
    strcpy(season_1_text, json_get_item_string(parsed_loc_json, "season_1", 63));
    strcpy(season_2_text, json_get_item_string(parsed_loc_json, "season_2", 63));
    strcpy(season_3_text, json_get_item_string(parsed_loc_json, "season_3", 63));
    strcpy(return_to_main_menu_text, json_get_item_string(parsed_loc_json, "return_to_main_menu", 63));
    strcpy(record_text, json_get_item_string(parsed_loc_json, "record", 63));

    cJSON_Delete(parsed_loc_json);

    switch (current_lang) {
        case LANG_ENGLISH:
            new_game_menu_font = Font_ACMESAI_13;
            new_game_menu_text_offset_y = -1;

            scroll_y_limit = 0;
            
            break;
        case LANG_RUSSIAN:
            new_game_menu_font = Font_ACMESA;
            new_game_menu_text_offset_y = 0;

            scroll_y_limit = -8;

            break;
    }

    tutorial_selected = true;
    new_scroll_y = 0.0f;
    new_scroll_y_target = 0.0f;
    scroll_y = 0;
}

static void new_game_menu_update(void) {
    controls_read();

    // Через стик можно будет "листать" описание
    int stick_y = controls_AnalogY();

    if (abs(stick_y) > 65) {
        new_scroll_y_target = clamp(new_scroll_y - clamp(stick_y, -10, 10), scroll_y_limit, 0);
    }

    if (abs(new_scroll_y - new_scroll_y_target) < 1) {
        new_scroll_y = new_scroll_y_target;
        scroll_y = floor(new_scroll_y);
    } else {
        new_scroll_y = lerp(new_scroll_y, new_scroll_y_target, 0.8);
        scroll_y = floor(new_scroll_y);
    }

    // Выбор уровня посредством стрелочек
    if (controls_pressed(PSP_CTRL_UP)) {
        if (!tutorial_selected) {
            tutorial_selected = true;
            new_scroll_y = 0.0f;
            new_scroll_y_target = 0.0f;
            scroll_y = 0;
            switch (current_lang) {
                case LANG_ENGLISH: scroll_y_limit = 0; break;
                case LANG_RUSSIAN: scroll_y_limit = -8; break;
            }
            NFHSoundPlay(SOUND_BUT_HOVER1);
        }
    } else if (controls_pressed(PSP_CTRL_DOWN)) {
        if (tutorial_selected) {
            tutorial_selected = false;
            new_scroll_y = 0.0f;
            new_scroll_y_target = 0.0f;
            scroll_y = 0;
            switch (current_lang) {
                case LANG_ENGLISH: scroll_y_limit = -16; break;
                case LANG_RUSSIAN: scroll_y_limit = -8; break;
            }
            NFHSoundPlay(SOUND_BUT_HOVER1);
        }
    }

    // Выход из меню по кнопке O
    if (controls_pressed(PSP_CTRL_CIRCLE)) {
        NFHSoundPlay(SOUND_BUT1);
    } else if (controls_released(PSP_CTRL_CIRCLE)) {
        scene_pop();
    }

    // Заход в уровень по кнопке X
    if (controls_pressed(PSP_CTRL_CROSS)) {
        NFHSoundPlay(SOUND_BUT1);
    } else if (controls_released(PSP_CTRL_CROSS)) {
        if (tutorial_selected) {
            scene_change(&Tutorial1Scene);
        } else {
            scene_change(&LevelPeepScene);
        }
    }
}

static void new_game_menu_draw(void) {
    g2d_Clear(BLACK);

    g2d_DrawImageExt(BG_NEW_GAME, 0, 129, 480, 80, WHITE, 0, 129, 480, 80, 0, 255, G2D_UP_LEFT);

    // Описание уровня
    intraFontSetStyle(Font_BLUEHIGB_10, 1, BLACK, 0, 0, INTRAFONT_ALIGN_LEFT);
    intraFontActivate(Font_BLUEHIGB_10, 1);

    if (tutorial_selected) {
        switch (current_lang) {
            case LANG_ENGLISH:
                intraFontPrint(Font_BLUEHIGB_10, 253, 129 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "The first step is always the");
                intraFontPrint(Font_BLUEHIGB_10, 253, 137 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "hardest! On this level you can");
                intraFontPrint(Font_BLUEHIGB_10, 253, 145 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "practise before the show begins.");

                intraFontPrint(Font_BLUEHIGB_10, 253, 157 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "Here you can try out controlling");
                intraFontPrint(Font_BLUEHIGB_10, 253, 165 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "Woody, making him go through");
                intraFontPrint(Font_BLUEHIGB_10, 253, 173 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "doors and change floors.");

                intraFontPrint(Font_BLUEHIGB_10, 253, 185 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "Try this out before plunging into");
                intraFontPrint(Font_BLUEHIGB_10, 253, 193 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "the first episode...");

                break;
            case LANG_RUSSIAN:
                intraFontPrint(Font_BLUEHIGB_10, 253, 129 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "Поначалу всегда тяжело. Если вы");
                intraFontPrint(Font_BLUEHIGB_10, 253, 137 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "прочитали руководство,");
                intraFontPrint(Font_BLUEHIGB_10, 253, 145 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "потренируйтесь с Вуди, пока не");
                intraFontPrint(Font_BLUEHIGB_10, 253, 153 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "прозвучала команда \'Мотор!\'");

                intraFontPrint(Font_BLUEHIGB_10, 253, 165 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "Научитесь водить Вуди по дому,");
                intraFontPrint(Font_BLUEHIGB_10, 253, 173 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "путешествовать между комнатами");
                intraFontPrint(Font_BLUEHIGB_10, 253, 181 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "и этажами.");

                intraFontPrint(Font_BLUEHIGB_10, 253, 193 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "Советуем пройти это вступление,");
                intraFontPrint(Font_BLUEHIGB_10, 253, 201 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "прежде чем переходить");
                intraFontPrint(Font_BLUEHIGB_10, 253, 209 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "к съемкам.");

                break;
        }
    } else {
        switch (current_lang) {
            case LANG_ENGLISH:
                intraFontPrint(Font_BLUEHIGB_10, 253, 129 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "The neighbour is quite a nasty");
                intraFontPrint(Font_BLUEHIGB_10, 253, 137 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "customer, as will obvious over time.");

                intraFontPrint(Font_BLUEHIGB_10, 253, 149 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "It's a rare thing to find him");
                intraFontPrint(Font_BLUEHIGB_10, 253, 157 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "quietly sitting on his sofa. And we");
                intraFontPrint(Font_BLUEHIGB_10, 253, 165 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "all know the exception proves the");
                intraFontPrint(Font_BLUEHIGB_10, 253, 173 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "rule... But what if he keeps so");
                intraFontPrint(Font_BLUEHIGB_10, 253, 181 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "quiet only to keep a more watchful");
                intraFontPrint(Font_BLUEHIGB_10, 253, 189 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "eye on everything around him?");

                intraFontPrint(Font_BLUEHIGB_10, 253, 201 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "Woody, for one, doesn't like it at");
                intraFontPrint(Font_BLUEHIGB_10, 253, 209 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "all, so he decides to drop in on");
                intraFontPrint(Font_BLUEHIGB_10, 253, 217 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "his neighbour...");

                break;
            case LANG_RUSSIAN:
                intraFontPrint(Font_BLUEHIGB_10, 253, 129 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "Как мы скоро увидим, наш сосед");
                intraFontPrint(Font_BLUEHIGB_10, 253, 137 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "тот еще тип.");

                intraFontPrint(Font_BLUEHIGB_10, 253, 149 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "Редко застанешь его мирно");
                intraFontPrint(Font_BLUEHIGB_10, 253, 157 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "сидящим в кресле.");
                intraFontPrint(Font_BLUEHIGB_10, 253, 165 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "Исключения только");
                intraFontPrint(Font_BLUEHIGB_10, 253, 173 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "подтверждают правило...");
                intraFontPrint(Font_BLUEHIGB_10, 253, 181 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "Может, он просто затаился");
                intraFontPrint(Font_BLUEHIGB_10, 253, 189 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "и что то высматривает?");
                intraFontPrint(Font_BLUEHIGB_10, 275, 187 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, ".");
                intraFontPrint(Font_BLUEHIGB_10, 276, 187 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, ".");

                intraFontPrint(Font_BLUEHIGB_10, 253, 201 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "Вуди это не по душе. Придется");
                intraFontPrint(Font_BLUEHIGB_10, 253, 209 + intraFontTextHeight(Font_BLUEHIGB_10) + scroll_y, "навестить соседушку...");

                break;
        }
    }

    g2d_DrawImageExt(BG_NEW_GAME, 0, 0, 480, 129, WHITE, 0, 0, 480, 129, 0, 255, G2D_UP_LEFT);
    g2d_DrawImageExt(BG_NEW_GAME, 0, 209, 480, 63, WHITE, 0, 209, 480, 63, 0, 255, G2D_UP_LEFT);

    // Подпись к иконке
    intraFontSetStyle(Font_BLUEHIGH_8, 1, BLACK, 0, 0, INTRAFONT_ALIGN_LEFT);
    intraFontActivate(Font_BLUEHIGH_8, 0);

    if (tutorial_selected) {
        switch (current_lang) {
            case LANG_ENGLISH:
                intraFontPrint(Font_BLUEHIGH_8, 253, 120 + intraFontTextHeight(Font_BLUEHIGH_8), "Woody, our hero");

                break;
            case LANG_RUSSIAN:
                intraFontPrint(Font_BLUEHIGH_8, 253, 120 + intraFontTextHeight(Font_BLUEHIGH_8), "Наш герой - Вуди!");
                
                break;
        }
    } else {
        switch (current_lang) {
            case LANG_ENGLISH:
                intraFontPrint(Font_BLUEHIGH_8, 253, 120 + intraFontTextHeight(Font_BLUEHIGH_8), "The nosy neighbour");


                break;
            case LANG_RUSSIAN:
                intraFontPrint(Font_BLUEHIGH_8, 253, 120 + intraFontTextHeight(Font_BLUEHIGH_8), "Любопытный сосед");
                
                break;
        }
    }

    intraFontSetStyle(new_game_menu_font, 0.65, WHITE, 0, 0, INTRAFONT_ALIGN_LEFT);
    intraFontActivate(new_game_menu_font, 1);
    intraFontPrint(new_game_menu_font, 94, 7 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, episode_selection_text);
    intraFontPrint(new_game_menu_font, 94, 7 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, episode_selection_text);

    intraFontSetStyle(new_game_menu_font, 0.65, WHITE, 0, 0, INTRAFONT_ALIGN_RIGHT);
    intraFontActivate(new_game_menu_font, 1);
    intraFontPrint(new_game_menu_font, 409, 7 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, episode_description_text);
    intraFontPrint(new_game_menu_font, 409, 7 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, episode_description_text);

    intraFontSetStyle(new_game_menu_font, 0.65, BLACK, 0, 0, INTRAFONT_ALIGN_LEFT);
    intraFontActivate(new_game_menu_font, 1);
    intraFontPrint(new_game_menu_font, 79, 29 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, introduction_text);
    intraFontPrint(new_game_menu_font, 79, 29 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, introduction_text);

    intraFontPrint(new_game_menu_font, 79, 74 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, season_1_text);
    intraFontPrint(new_game_menu_font, 79, 74 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, season_1_text);

    intraFontPrint(new_game_menu_font, 79, 148 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, season_2_text);
    intraFontPrint(new_game_menu_font, 79, 148 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, season_2_text);

    intraFontPrint(new_game_menu_font, 79, 193 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, season_3_text);
    intraFontPrint(new_game_menu_font, 79, 193 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, season_3_text);

    intraFontPrint(new_game_menu_font, 101, 237 + intraFontTextHeight(new_game_menu_font), return_to_main_menu_text);
    intraFontPrint(new_game_menu_font, 101, 237 + intraFontTextHeight(new_game_menu_font), return_to_main_menu_text);

    intraFontPrint(new_game_menu_font, 270, 217 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, record_text);
    intraFontPrint(new_game_menu_font, 270, 217 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, record_text);

    intraFontSetStyle(Font_ACMESA, 0.65, BLACK, 0, 0, INTRAFONT_ALIGN_LEFT);
    intraFontActivate(Font_ACMESA, 1);

    switch (current_lang) {
        case LANG_ENGLISH:
            intraFontPrint(Font_ACMESA, 369, 221 + intraFontTextHeight(Font_ACMESA), "   play");
            intraFontPrint(Font_ACMESA, 369, 221 + intraFontTextHeight(Font_ACMESA), "   play");
            intraFontPrint(Font_ACMESA, 370, 220 + intraFontTextHeight(Font_ACMESA), "\n\n\n\nepisode");
            intraFontPrint(Font_ACMESA, 370, 220 + intraFontTextHeight(Font_ACMESA), "\n\n\n\nepisode");

            intraFontPrint(Font_ACMESA, 262, 227 + intraFontTextHeight(Font_ACMESA), "tricks played");
            intraFontPrint(Font_ACMESA, 262, 227 + intraFontTextHeight(Font_ACMESA), "tricks played");

            intraFontPrint(Font_ACMESA, 328, 227 + intraFontTextHeight(Font_ACMESA), "rating");
            intraFontPrint(Font_ACMESA, 328, 227 + intraFontTextHeight(Font_ACMESA), "rating");

            break;
        case LANG_RUSSIAN:
            intraFontPrint(Font_ACMESA, 370, 226 + intraFontTextHeight(Font_ACMESA), "Съемка");
            intraFontPrint(Font_ACMESA, 370, 226 + intraFontTextHeight(Font_ACMESA), "Съемка");

            intraFontPrint(Font_ACMESA, 270, 227 + intraFontTextHeight(Font_ACMESA), "Пакостей");
            intraFontPrint(Font_ACMESA, 270, 227 + intraFontTextHeight(Font_ACMESA), "Пакостей");

            intraFontPrint(Font_ACMESA, 326, 227 + intraFontTextHeight(Font_ACMESA), "Оценка");
            intraFontPrint(Font_ACMESA, 326, 227 + intraFontTextHeight(Font_ACMESA), "Оценка");
            
            break;
    }

    // Статистика уровня... ну пока что просто заглушка будет
    intraFontSetStyle(Font_BLUEHIGB_10, 1, BLACK, 0, 0, INTRAFONT_ALIGN_RIGHT);
    intraFontActivate(Font_BLUEHIGB_10, 1);

    if (tutorial_selected) {
        intraFontPrint(Font_BLUEHIGB_10, 322, 239 + intraFontTextHeight(Font_BLUEHIGB_10), "0/1");
        intraFontPrint(Font_BLUEHIGB_10, 322, 239 + intraFontTextHeight(Font_BLUEHIGB_10), "0/1");
    } else {
        intraFontPrint(Font_BLUEHIGB_10, 322, 239 + intraFontTextHeight(Font_BLUEHIGB_10), "0/4");
        intraFontPrint(Font_BLUEHIGB_10, 322, 239 + intraFontTextHeight(Font_BLUEHIGB_10), "0/4");
    }
    
    intraFontPrint(Font_BLUEHIGB_10, 352, 239 + intraFontTextHeight(Font_BLUEHIGB_10), "0%");
    intraFontPrint(Font_BLUEHIGB_10, 352, 239 + intraFontTextHeight(Font_BLUEHIGB_10), "0%");

    if (tutorial_selected) {
        g2d_DrawImage(Sprite_Punkt, 255, 240, WHITE, 0, 255, G2D_UP_LEFT);
    } else {
        g2d_DrawImage(Sprite_Punkt, 255, 240, WHITE, 0, 255, G2D_UP_LEFT);
        g2d_DrawImage(Sprite_Punkt, 260, 240, WHITE, 0, 255, G2D_UP_LEFT);
        g2d_DrawImage(Sprite_Punkt, 265, 240, WHITE, 0, 255, G2D_UP_LEFT);
        g2d_DrawImage(Sprite_Punkt, 270, 240, WHITE, 0, 255, G2D_UP_LEFT);
    }

    // Квота
    intraFontSetStyle(Font_BLUEHIGH_10, 1, WHITE, 0, 0, INTRAFONT_ALIGN_LEFT);
    intraFontActivate(Font_BLUEHIGH_10, 1);

    switch (current_lang) {
        case LANG_ENGLISH:
            intraFontPrint(Font_BLUEHIGH_10, 330, 80 + intraFontTextHeight(Font_BLUEHIGH_10), "Rating");
            intraFontPrint(Font_BLUEHIGH_10, 369, 80 + intraFontTextHeight(Font_BLUEHIGH_10), "Duration");

            break;
        case LANG_RUSSIAN:
            intraFontPrint(Font_BLUEHIGH_10, 329, 80 + intraFontTextHeight(Font_BLUEHIGH_10), "Оценка");
            intraFontPrint(Font_BLUEHIGH_10, 374, 80 + intraFontTextHeight(Font_BLUEHIGH_10), "Время");

            break;
    }

    intraFontSetStyle(Font_BLUEHIGB_10, 1, WHITE, 0, 0, INTRAFONT_ALIGN_RIGHT);
    intraFontActivate(Font_BLUEHIGB_10, 1);
    
    if (tutorial_selected) {
        intraFontPrint(Font_BLUEHIGB_10, 362, 71 + intraFontTextHeight(Font_BLUEHIGB_10), "100%");
        intraFontPrint(Font_BLUEHIGB_10, 362, 71 + intraFontTextHeight(Font_BLUEHIGB_10), "100%");

        switch (current_lang) {
            case LANG_ENGLISH:
                intraFontPrint(Font_BLUEHIGB_10, 406, 71 + intraFontTextHeight(Font_BLUEHIGB_10), "0:00min");
                intraFontPrint(Font_BLUEHIGB_10, 406, 71 + intraFontTextHeight(Font_BLUEHIGB_10), "0:00min");

                break;
            case LANG_RUSSIAN:
                intraFontPrint(Font_BLUEHIGB_10, 407, 71 + intraFontTextHeight(Font_BLUEHIGB_10), "0:00мин");
                intraFontPrint(Font_BLUEHIGB_10, 407, 71 + intraFontTextHeight(Font_BLUEHIGB_10), "0:00мин");

                break;
        }
    } else {
        intraFontPrint(Font_BLUEHIGB_10, 362, 71 + intraFontTextHeight(Font_BLUEHIGB_10), "50%");
        intraFontPrint(Font_BLUEHIGB_10, 362, 71 + intraFontTextHeight(Font_BLUEHIGB_10), "50%");

        switch (current_lang) {
            case LANG_ENGLISH:
                intraFontPrint(Font_BLUEHIGB_10, 406, 71 + intraFontTextHeight(Font_BLUEHIGB_10), "5:00min");
                intraFontPrint(Font_BLUEHIGB_10, 406, 71 + intraFontTextHeight(Font_BLUEHIGB_10), "5:00min");

                break;
            case LANG_RUSSIAN:
                intraFontPrint(Font_BLUEHIGB_10, 407, 71 + intraFontTextHeight(Font_BLUEHIGB_10), "5:00мин");
                intraFontPrint(Font_BLUEHIGB_10, 407, 71 + intraFontTextHeight(Font_BLUEHIGB_10), "5:00мин");

                break;
        }
    }

    // Подсказка
    intraFontSetStyle(Font_BLUEHIGB_10, 1, MENU_BLUE, 0, 0, INTRAFONT_ALIGN_LEFT);
    intraFontActivate(Font_BLUEHIGB_10, 1);

    switch (current_lang) {
        case LANG_ENGLISH:
            intraFontPrint(Font_BLUEHIGB_10, 355, 94 + intraFontTextHeight(Font_BLUEHIGB_10), "Hint!");

            break;
        case LANG_RUSSIAN:    
            intraFontPrint(Font_BLUEHIGB_10, 341, 94 + intraFontTextHeight(Font_BLUEHIGB_10), "Подсказка!");

            break;
    }

    intraFontSetStyle(Font_BLUEHIGH_8, 1, BLACK, 0, 0, INTRAFONT_ALIGN_LEFT);
    intraFontActivate(Font_BLUEHIGH_8, 0);

    if (tutorial_selected) {
        switch (current_lang) {
            case LANG_ENGLISH:
                intraFontPrint(Font_BLUEHIGH_8, 334, 101 + intraFontTextHeight(Font_BLUEHIGH_8), "Listen carefully to");
                intraFontPrint(Font_BLUEHIGH_8, 329, 101+6 + intraFontTextHeight(Font_BLUEHIGH_8), "what the director has");
                intraFontPrint(Font_BLUEHIGH_8, 326, 101+6+6 + intraFontTextHeight(Font_BLUEHIGH_8), "to tell you! It will make");
                intraFontPrint(Font_BLUEHIGH_8, 335, 101+6+6+6 + intraFontTextHeight(Font_BLUEHIGH_8), "things a lot easier.");

                break;
            case LANG_RUSSIAN:
                intraFontPrint(Font_BLUEHIGH_8, 335, 101 + intraFontTextHeight(Font_BLUEHIGH_8), "Слушайте советы");
                intraFontPrint(Font_BLUEHIGH_8, 339, 101+6 + intraFontTextHeight(Font_BLUEHIGH_8), "режиссера! Он");
                intraFontPrint(Font_BLUEHIGH_8, 332, 101+6+6 + intraFontTextHeight(Font_BLUEHIGH_8), "подскажет вам, что");
                intraFontPrint(Font_BLUEHIGH_8, 354, 101+6+6+6 + intraFontTextHeight(Font_BLUEHIGH_8), "делать.");

                break;
        }
    } else {
        switch (current_lang) {
            case LANG_ENGLISH:
                intraFontPrint(Font_BLUEHIGH_8, 328, 104 + intraFontTextHeight(Font_BLUEHIGH_8), "You don't have to find");
                intraFontPrint(Font_BLUEHIGH_8, 332, 104+6 + intraFontTextHeight(Font_BLUEHIGH_8), "all the tricks in one");
                intraFontPrint(Font_BLUEHIGH_8, 327, 104+6+6 + intraFontTextHeight(Font_BLUEHIGH_8), "episode to complete it!");

                break;
            case LANG_RUSSIAN:
                intraFontPrint(Font_BLUEHIGH_8, 330, 104 + intraFontTextHeight(Font_BLUEHIGH_8), "Некоторые пакости в");
                intraFontPrint(Font_BLUEHIGH_8, 340, 104+6 + intraFontTextHeight(Font_BLUEHIGH_8), "сериях можно");
                intraFontPrint(Font_BLUEHIGH_8, 345, 104+6+6 + intraFontTextHeight(Font_BLUEHIGH_8), "пропускать.");

                break;
        }
    }

    g2d_DrawImageExt(SpriteList_BUTTONS, 386 + 9, 241 + 9, 23, 23, WHITE, 0, 0, 23, 23, 0, 255, G2D_UP_LEFT); // CROSS
    g2d_DrawImageExt(SpriteList_BUTTONS, 71 + 9, 241 + 9, 23, 23, WHITE, 23, 0, 23, 23, 0, 255, G2D_UP_LEFT); // CIRCLE


    // Название уровня
    intraFontSetStyle(new_game_menu_font, 0.8, BLACK, 0, 0, INTRAFONT_ALIGN_LEFT);
    intraFontActivate(new_game_menu_font, 1);
    
    if (tutorial_selected) {
        switch (current_lang) {
            case LANG_ENGLISH:
                intraFontPrint(new_game_menu_font, 255, 35 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, "first steps");
                intraFontPrint(new_game_menu_font, 255, 35 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, "first steps");

                break;
            case LANG_RUSSIAN:
                intraFontPrint(new_game_menu_font, 255, 35 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, "Первые шаги");
                intraFontPrint(new_game_menu_font, 255, 35 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, "Первые шаги");

                break;
        }
    } else {
        switch (current_lang) {
            case LANG_ENGLISH:
                intraFontPrint(new_game_menu_font, 255, 35 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, "the first trick");
                intraFontPrint(new_game_menu_font, 255, 35 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, "the first trick");
                
                break;
            case LANG_RUSSIAN:
                intraFontPrint(new_game_menu_font, 255, 29 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, "Сделал гадость - сердцу\n\n\n\nрадость");
                intraFontPrint(new_game_menu_font, 255, 29 + intraFontTextHeight(new_game_menu_font) + new_game_menu_text_offset_y, "Сделал гадость - сердцу\n\n\n\nрадость");

                break;
        }
    }

    if (tutorial_selected) {
        g2d_DrawImage(Icon_tutorial_1, 253, 55, WHITE, 0, 255, G2D_UP_LEFT);
    } else {
        g2d_DrawImage(Icon_level_peep, 253, 55, WHITE, 0, 255, G2D_UP_LEFT);
    }

    if (tutorial_selected) {
        g2d_DrawImage(Button_tut1_normal_pressed, 71, 39, WHITE, 0, 255, G2D_UP_LEFT);
        g2d_DrawImage(Button_peep_normal, 71, 84, WHITE, 0, 255, G2D_UP_LEFT);
    } else {
        g2d_DrawImage(Button_tut1_normal, 71, 39, WHITE, 0, 255, G2D_UP_LEFT);
        g2d_DrawImage(Button_peep_normal_pressed, 71, 84, WHITE, 0, 255, G2D_UP_LEFT);
    }

    g2d_Flip(G2D_VSYNC);
}

Scene NewGameMenuScene = {
    .init = new_game_menu_init,
    .update = new_game_menu_update,
    .draw = new_game_menu_draw,
    .unload = NULL
};

// credits_menu //

static char original_game_by_text[256];
static char psp_version_by_text[256];
static char return_to_menu_text[64];

static void credits_menu_init(void) {
    char loc_filename[512];
    sprintf(loc_filename, "data/localizations/%s/creditsmenu.json", current_lang_code);

    FILE* loc_file = fopen(loc_filename, "r");

    if (!loc_file) {
        scene_error("Не удалось открыть файл %s", loc_filename);
    }

    fseek(loc_file, 0, SEEK_END);
    long loc_size = ftell(loc_file);
    fseek(loc_file, 0, SEEK_SET);
    char* loc_json = malloc(loc_size + 1);
    fread(loc_json, 1, loc_size, loc_file);
    loc_json[loc_size] = '\0';
    fclose(loc_file);
    cJSON* parsed_loc_json = cJSON_Parse(loc_json);
    free(loc_json);

    strcpy(original_game_by_text, json_get_item_string(parsed_loc_json, "original_game_by", 255));
    strcpy(psp_version_by_text, json_get_item_string(parsed_loc_json, "psp_version_by", 255));
    strcpy(return_to_menu_text, json_get_item_string(parsed_loc_json, "return_to_menu", 63));

    cJSON_Delete(parsed_loc_json);
}

static void credits_menu_update(void) {
    controls_read();

    if (controls_pressed(PSP_CTRL_CIRCLE)) {
        scene_pop();
    }
}

static void credits_menu_draw(void) {
    g2d_Clear(BLACK);

    g2d_DrawImage(BG_CINEMA, 0, 0, WHITE, 0, 255, G2D_UP_LEFT);

    intraFontSetStyle(Font_BLUEHIGB_18, 0.661f, BLACK, 0, 0, INTRAFONT_ALIGN_LEFT);
    intraFontActivate(Font_BLUEHIGB_18, 1);
    intraFontPrint(Font_BLUEHIGB_18, 62, 42 + intraFontTextHeight(Font_BLUEHIGB_18), original_game_by_text);
    intraFontPrint(Font_BLUEHIGB_18, 62, 56 + intraFontTextHeight(Font_BLUEHIGB_18), psp_version_by_text);

    intraFontPrint(Font_BLUEHIGB_18, 326, 42 + intraFontTextHeight(Font_BLUEHIGB_18), return_to_menu_text);
    g2d_DrawImageExt(SpriteList_BUTTONS, 300, 35, 23, 23, WHITE, 23, 0, 23, 23, 0, 255, G2D_UP_LEFT); // CIRCLE

    intraFontSetStyle(Font_BLUEHIGB_10, 1, BLACK, 0, 0, INTRAFONT_ALIGN_LEFT);
    intraFontActivate(Font_BLUEHIGB_10, 0);
    intraFontPrint(Font_BLUEHIGB_10, 62, 188 + intraFontTextHeight(Font_BLUEHIGB_10), "t.me/pspdevlogdntrnk");

    g2d_Flip(G2D_VSYNC);
}

Scene CreditsMenuScene = {
    .init = credits_menu_init,
    .update = credits_menu_update,
    .draw = credits_menu_draw,
    .unload = NULL
};

// mainmenu //

static int game_logo_x;
static int game_logo_y;

static intraFont* menu_buttons_font;
static int menu_buttons_text_offset_y;

static char start_game_text[64];
static char credits_text[64];
static char options_text[64];
static char quit_game_text[64];

static int clicked_button;
static int selected_button;
static int menu_buttons[3];
static g2dColor menu_buttons_colors[3];

static void mainmenu_init(void) {
    char loc_filename[512];
    sprintf(loc_filename, "data/localizations/%s/mainmenu.json", current_lang_code);

    FILE* loc_file = fopen(loc_filename, "r");

    if (!loc_file) {
        scene_error("Не удалось открыть файл %s", loc_filename);
    }

    fseek(loc_file, 0, SEEK_END);
    long loc_size = ftell(loc_file);
    fseek(loc_file, 0, SEEK_SET);
    char* loc_json = malloc(loc_size + 1);
    fread(loc_json, 1, loc_size, loc_file);
    loc_json[loc_size] = '\0';
    fclose(loc_file);
    cJSON* parsed_loc_json = cJSON_Parse(loc_json);
    free(loc_json);

    strcpy(start_game_text, json_get_item_string(parsed_loc_json, "start_game", 63));
    strcpy(credits_text, json_get_item_string(parsed_loc_json, "credits", 63));
    strcpy(options_text, json_get_item_string(parsed_loc_json, "options", 63));
    strcpy(quit_game_text, json_get_item_string(parsed_loc_json, "quit_game", 63));

    cJSON_Delete(parsed_loc_json);

    switch (current_lang) {
        case LANG_ENGLISH:
            game_logo_x = 164;
            game_logo_y = 17;

            menu_buttons_font = Font_ACMESAI_13;
            menu_buttons_text_offset_y = -1;

            break;
        case LANG_RUSSIAN:
            game_logo_x = 186;
            game_logo_y = 7;

            menu_buttons_font = Font_ACMESA;
            menu_buttons_text_offset_y = 0;

            break;
    }

    selected_button = 0; // Кнопка, выбранная посредством стрелочек
    clicked_button = 1; // Кнопка, на которой нажали X

    menu_buttons[0] = BUTTON_SELECTED;
    menu_buttons[1] = BUTTON_DEFAULT;
    menu_buttons[2] = BUTTON_DEFAULT;

    menu_buttons_colors[0] = WHITE;
    menu_buttons_colors[1] = CG_MENU_GRAY;
    menu_buttons_colors[2] = CG_MENU_GRAY;

    /* ^^^ Что значит таблица menu_buttons ^^^
    Это состояния кнопок. Цифры также означают и спрайт для отрисовки:
        0 - кнопка не выбрана
        1 - кнопка выбрана
        2 - кнопка нажата
    
    Индексы:
        0 - Играть
        1 - Авторы
        2 - Выход
    */

    NFHMusicPlay(MUSIC_TITEL, true);
}

static void mainmenu_buttons_update(void) {
    // Сначала обнуляем все значения
    menu_buttons[0] = BUTTON_DEFAULT;
    menu_buttons[1] = BUTTON_DEFAULT;
    menu_buttons[2] = BUTTON_DEFAULT;

    menu_buttons_colors[0] = CG_MENU_GRAY;
    menu_buttons_colors[1] = CG_MENU_GRAY;
    menu_buttons_colors[2] = CG_MENU_GRAY;

    // А потом устанавливаем выбранной кнопке BUTTON_SELECTED (1) и белый цвет
    menu_buttons[selected_button] = BUTTON_SELECTED;
    menu_buttons_colors[selected_button] = WHITE;

    NFHSoundPlay(SOUND_BUT_HOVER1);
}

static void mainmenu_update(void) {
    controls_read();

    // Управление кнопками через стрелки вверх/вниз
    if (controls_pressed(PSP_CTRL_UP)) {
        if (selected_button != 0) {
            selected_button--;
            
            mainmenu_buttons_update();
        }
    } else if (controls_pressed(PSP_CTRL_DOWN)) {
        if (selected_button != 2) {
            selected_button++;

            mainmenu_buttons_update();
        }
    }

    /*
        Нажатие кнопки с "залипанием" как в оригинальной игре
        Действие происходит если:
            Кнопку Х только что отпустили
            Положение кнопки не поменялось
    */

    if (controls_pressed(PSP_CTRL_CROSS)) {
        menu_buttons[selected_button] = 2;
        clicked_button = selected_button;
        NFHSoundPlay(SOUND_BUT1);
    } else if (controls_released(PSP_CTRL_CROSS) && menu_buttons[clicked_button] == BUTTON_PRESSED) {
        switch (clicked_button) {
            case 0: // Играть
                scene_push(&NewGameMenuScene);

                break;
            case 1: // Авторы
                scene_push(&CreditsMenuScene);

                break;
            case 2: // Выход
                sceKernelExitGame();
            
                break;
        }

        menu_buttons[clicked_button] = BUTTON_SELECTED;
    }
}

static void mainmenu_draw(void) {
    g2d_Clear(BLACK);

    // BG
    g2d_DrawImageExt(SpriteAtlas_MENU_SPRITES, 0, 0, 480, 272, WHITE, 0, 72, 480, 272, 0, 255, G2D_UP_LEFT);

    // Отрисовка кнопок, состояние кнопки совпадает со спрайтом (не выбран/выбран/нажат)
    g2d_DrawImageExt(SpriteAtlas_MENU_SPRITES, 173, 130, 150, 24, WHITE, menu_buttons[0] * 150, 0, 150, 24, 0, 255, G2D_UP_LEFT);
    g2d_DrawImageExt(SpriteAtlas_MENU_SPRITES, 173, 155, 150, 24, WHITE, menu_buttons[1] * 150, 24, 150, 24, 0, 255, G2D_UP_LEFT);
    g2d_DrawImageExt(SpriteAtlas_MENU_SPRITES, 173, 180, 150, 24, WHITE, menu_buttons[2] * 150, 48, 150, 24, 0, 255, G2D_UP_LEFT);

    // Logo
    g2d_DrawImage(Sprite_NFH_LOGO, game_logo_x, game_logo_y, WHITE, 0, 255, G2D_UP_LEFT);
    
    intraFontSetStyle(menu_buttons_font, 0.8, menu_buttons_colors[0], 0, 0, INTRAFONT_ALIGN_CENTER);
    intraFontActivate(menu_buttons_font, 1);
    intraFontPrint(menu_buttons_font, 248, 137 + intraFontTextHeight(menu_buttons_font) + menu_buttons_text_offset_y, start_game_text);

    intraFontSetStyle(menu_buttons_font, 0.8, menu_buttons_colors[1], 0, 0, INTRAFONT_ALIGN_CENTER);
    intraFontPrint(menu_buttons_font, 248, 162 + intraFontTextHeight(menu_buttons_font) + menu_buttons_text_offset_y, credits_text);

    intraFontSetStyle(menu_buttons_font, 0.8, menu_buttons_colors[2], 0, 0, INTRAFONT_ALIGN_CENTER);
    intraFontPrint(menu_buttons_font, 248, 187 + intraFontTextHeight(menu_buttons_font) + menu_buttons_text_offset_y, quit_game_text);

    g2d_Flip(G2D_VSYNC);
}

Scene MainMenuScene = {
    .init = mainmenu_init,
    .update = mainmenu_update,
    .draw = mainmenu_draw,
    .unload = NULL
};
