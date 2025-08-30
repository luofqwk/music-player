#include "audioplay.h"
#include "lvgl.h"
#include "filesystem.h"
#include "xl9555.h"
#include "key.h"
#include "wavplay.h"
#define MUSIC_STK_SIZE1 5*1024  // 与wavplay.c中的堆栈大小保持一致
extern lv_obj_t *musictime;
extern TaskHandle_t MUSICTask_Handler;
extern portMUX_TYPE my_spinlock;
extern __wavctrl wavctrl;  // 使用wavplay.c中的全局wavctrl，避免重复定义
extern esp_err_t i2s_play_end;
extern esp_err_t i2s_play_next_prev;
extern lv_obj_t *musicname;
extern lv_file_struct lv_flie;
const char* audioplay = "audioplay";
static int g_current_idx = -1;            // 当前歌曲在列表中的索引
static _Bool g_is_playing = false;        // 播放状态标记（替代g_is_initialized）
static uint8_t g_last_key = 0;            // 上一次按键值（消抖用）
static TaskHandle_t audio_ctrl_task_handle = NULL;  // 音频控制任务句柄（用于冲突处理）
__audiodev g_audiodev;  /* 音乐播放控制器（确保仅在一处定义） */


/**
 * @brief       开始音频播放
 * @param       无
 * @retval      无
 */
void audio_start(void)
{
    g_audiodev.status = 3 << 0; /* 开始播放+非暂停 */
    i2s_trx_start();
    g_is_playing = true;
}

/**
 * @brief       停止音频播放
 * @param       无
 * @retval      无
 */
void audio_stop(void)
{
    g_audiodev.status = 0;
    i2s_trx_stop();
    g_is_playing = false;
}

/**
 * @brief 释放当前音频资源（文件句柄、缓冲区等）
 */
static void audio_release_resources(void) {
    // 停止I2S传输
    if (g_is_playing) {
        audio_stop();
    }
    // 释放文件资源
    if (g_audiodev.file) {
        f_close(g_audiodev.file);
        free(g_audiodev.file);
        g_audiodev.file = NULL;
    }
    if (g_audiodev.tbuf) {
        free(g_audiodev.tbuf);
        g_audiodev.tbuf = NULL;
    }
    // 重置播放标记
    i2s_play_end = ESP_FAIL;
    i2s_play_next_prev = ESP_FAIL;
}

/**
 * @brief 初始化音频设备并打开指定WAV文件
 * @param filename 要播放的WAV文件路径
 * @return true-成功，false-失败
 */
static bool audio_init_with_file(const char *filename) {
    audio_release_resources();  // 先释放已有资源
    
    // 分配文件句柄和缓冲区
    g_audiodev.file = (FIL*)malloc(sizeof(FIL));
    g_audiodev.tbuf = malloc(WAV_TX_BUFSIZE);
    if (!g_audiodev.file || !g_audiodev.tbuf) {
        ESP_LOGE("AUDIO_TASK", "Malloc failed");
        audio_release_resources();
        return false;
    }
    
    // 解析WAV文件信息（使用全局wavctrl）
    if (wav_decode_init((uint8_t*)filename, &wavctrl) != 0) {
        ESP_LOGE("AUDIO_TASK", "Invalid WAV file: %s", filename);
        audio_release_resources();
        return false;
    }
    
    // 配置I2S采样率和位深
    if (wavctrl.bps == 16) {
        i2s_set_samplerate_bits_sample(wavctrl.samplerate, I2S_BITS_PER_SAMPLE_16BIT);
    } else if (wavctrl.bps == 24) {
        i2s_set_samplerate_bits_sample(wavctrl.samplerate, I2S_BITS_PER_SAMPLE_24BIT);
    }
    
    // 打开文件
    if (f_open(g_audiodev.file, (TCHAR*)filename, FA_READ) != FR_OK) {
        ESP_LOGE("AUDIO_TASK", "Open file failed: %s", filename);
        audio_release_resources();
        return false;
    }
    
    return true;
}

/**
 * @brief 启动或重启music任务（负责底层音频播放）
 */
static void audio_start_music_task(void) {
    // 先删除已有music任务
    if (MUSICTask_Handler != NULL) {
        vTaskDelete(MUSICTask_Handler);
        MUSICTask_Handler = NULL;
    }
    
    // 创建music任务（使用与wavplay.c一致的堆栈大小和优先级）
    taskENTER_CRITICAL(&my_spinlock);
    xTaskCreatePinnedToCore(
        music,                  // 底层播放任务（来自wavplay.c）
        "music",                // 任务名
        MUSIC_STK_SIZE1,        // 堆栈大小
        NULL,                   // 无参数
        4,                      // 优先级（高于控制任务）
        &MUSICTask_Handler,     // 任务句柄
        0                       // 核心0
    );
    taskEXIT_CRITICAL(&my_spinlock);
}

/**
 * @brief 根据文件名查找在LV列表中的索引
 * @param filename 要查找的文件名
 * @return 索引（-1表示未找到）
 */
static int find_index_by_filename(const char *filename) {
    if (!filename || lv_flie.list_flie_nuber <= 0) return -1;
    
    // 遍历LV列表项，匹配文件名
    for (int i = 1; i <= lv_flie.list_flie_nuber; i++) {  // list_btn索引从1开始
        const char *item_name = lv_list_get_btn_text(lv_flie.list, lv_flie.list_btn[i]);
        if (item_name && strcmp(item_name, filename) == 0) {
            return i;  // 找到匹配的索引
        }
    }
    return -1;  // 未找到
}

/**
 * @brief 按键处理函数（暂停/继续、上一首/下一首）
 * @param key 按键值（BOOT_PRES/KEY1_PRES/KEY0_PRES）
 */
static void audio_handle_key(uint8_t key) {
    int total_songs = lv_flie.list_flie_nuber;
    if (total_songs <= 0) return;

    switch (key) {
        case BOOT_PRES:  // 暂停/继续
            if (g_is_playing) {
                audio_stop();
            } else {
                audio_start();
            }
            break;

        case KEY1_PRES:  // 上一首
            // 循环索引（处理边界）
            g_current_idx = (g_current_idx - 1 + total_songs) % total_songs;
            if (g_current_idx <= 0) g_current_idx = total_songs;  // 避免0索引（列表从1开始）
            
            const char *prev_song = lv_list_get_btn_text(lv_flie.list, lv_flie.list_btn[g_current_idx]);
            if (prev_song) {
                ESP_LOGI("AUDIO_TASK", "Previous: %s", prev_song);
                i2s_play_next_prev = ESP_OK;  // 通知当前播放任务终止
                vTaskDelay(200 / portTICK_PERIOD_MS);  // 等待终止
                
                if (audio_init_with_file(prev_song)) {
                    lv_label_set_text(musicname, prev_song);  // 更新显示
                    g_audiodev.status = 0x03;                // 标记播放状态
                    audio_start_music_task();                 // 启动新播放任务
                    g_is_playing = true;
                }
            }
            break;

        case KEY0_PRES:  // 下一首
            // 循环索引（处理边界）
            g_current_idx = (g_current_idx + 1) % (total_songs + 1);
            if (g_current_idx == 0) g_current_idx = 1;  // 跳过0索引
            
            const char *next_song = lv_list_get_btn_text(lv_flie.list, lv_flie.list_btn[g_current_idx]);
            if (next_song) {
                ESP_LOGI("AUDIO_TASK", "Next: %s", next_song);
                i2s_play_next_prev = ESP_OK;  // 通知当前播放任务终止
                vTaskDelay(200 / portTICK_PERIOD_MS);  // 等待终止
                
                if (audio_init_with_file(next_song)) {
                    lv_label_set_text(musicname, next_song);  // 更新显示
                    g_audiodev.status = 0x03;                // 标记播放状态
                    audio_start_music_task();                 // 启动新播放任务
                    g_is_playing = true;
                }
            }
            break;
    }
}

/**
 * @brief 音频控制线程（接收文件名参数，处理按键和播放逻辑）
 * @param pvParameters 传入的文件名（const char*类型）
 */
void audio_control_task(void *pvParameters) {
    const char *initial_filename = (const char*)pvParameters;
    if (!initial_filename) {
        ESP_LOGE("AUDIO_TASK", "Invalid filename");
        vTaskDelete(NULL);
        return;
    }
    
    // 初始化当前索引（通过文件名查找）
    g_current_idx = find_index_by_filename(initial_filename);
    if (g_current_idx == -1) {
        ESP_LOGE("AUDIO_TASK", "File not found in list");
        vTaskDelete(NULL);
        return;
    }
    
    // 总歌曲数（从LV列表获取）
    int total_songs = lv_flie.list_flie_nuber;
    if (total_songs <= 0) {
        ESP_LOGE("AUDIO_TASK", "No songs in list");
        vTaskDelete(NULL);
        return;
    }
    
    // 初始化并启动第一首播放
    if (audio_init_with_file(initial_filename)) {
        lv_label_set_text(musicname, initial_filename);  // 更新显示
        g_audiodev.status = 0x03;                        // 标记播放状态
        audio_start_music_task();                         // 启动底层播放任务
        g_is_playing = true;
    } else {
        ESP_LOGE("AUDIO_TASK", "Init failed for %s", initial_filename);
        vTaskDelete(NULL);
        return;
    }

    // 按键监视循环
    while (1) {
        // 读取按键（扩展IO优先，再读板载按键）
        uint8_t key = xl9555_key_scan(0);
        if (!key) key = key_scan(0);
        
        // 按键消抖
        if (key && key != g_last_key) {
            audio_handle_key(key);
            g_last_key = key;
        } else if (!key) {
            g_last_key = 0;
        }
        
        // 播放结束自动切下一首
        if (i2s_play_end == ESP_OK) {
            ESP_LOGI("AUDIO_TASK", "Play end, switch next");
            i2s_play_end = ESP_FAIL;
            audio_handle_key(KEY0_PRES);  // 触发下一首
        }
        
        vTaskDelay(50 / portTICK_PERIOD_MS);  // 50ms检测周期
    }
    
    // 退出清理
    audio_release_resources();
    if (MUSICTask_Handler) vTaskDelete(MUSICTask_Handler);
    audio_ctrl_task_handle = NULL;
    vTaskDelete(NULL);
}

/**
 * @brief LV列表点击事件中创建音频控制任务（确保单任务实例）
 */

static void start_audio_task(const char *filename) {
    // 先删除旧任务（避免重复创建）
    if (audio_ctrl_task_handle != NULL) {
        vTaskDelete(audio_ctrl_task_handle);
        audio_ctrl_task_handle = NULL;
    }
    
    // 创建新任务（传递文件名参数）
    xTaskCreatePinnedToCore(
        audio_control_task,
        "audio_ctrl",
        40960,                  // 堆栈大小
        (void*)filename,        // 传入文件名（LV列表中的文件名）
        2,                      // 优先级（低于music任务）
        &audio_ctrl_task_handle,// 任务句柄
        0                       // 核心0
    );
}

/**
 * @brief 创建音频控制线程（接收文件名参数）
 * @param filename 要播放的文件名
 */
void create_audio_control_task_with_name(const char *filename) {
    // 先释放已有资源
    audio_release_resources();
    
    // 创建新任务，传递文件名
    xTaskCreatePinnedToCore(
        audio_control_task_with_name,
        "audio_ctrl",
        40960,
        (void*)filename,  // 直接传递文件名
        2,
        NULL,
        0
    );
}

/**
 * @brief 音频控制线程（接收文件名参数）
 * @param pvParameters 文件名（const char*）
 */
void audio_control_task_with_name(void *pvParameters) {
    const char *filename = (const char*)pvParameters;
    bool  g_is_initialized=false;
    if (!filename) {
        ESP_LOGE("AUDIO_TASK", "Invalid filename parameter");
        vTaskDelete(NULL);
        return;
    }
    
    // 在列表中查找文件索引
    int file_index = -1;
    for (int i = 1; i <= lv_flie.list_flie_nuber; i++) {
        const char *list_item = lv_list_get_btn_text(lv_flie.list, lv_flie.list_btn[i]);
        if (list_item && strcmp(list_item, filename) == 0) {
            file_index = i;
            break;
        }
    }
    
    if (file_index == -1) {
        ESP_LOGE("AUDIO_TASK", "File not found in list: %s", filename);
        vTaskDelete(NULL);
        return;
    }
    
    // 初始化当前索引
    g_current_idx = file_index;
    
    // 初始化音频设备并启动播放
    if (audio_init_with_file(filename)) {
        lv_label_set_text(musicname, filename);  // 更新显示
        g_audiodev.status = 0x03;                // 设置为播放状态
        audio_start_music_task();                 // 启动底层播放任务
        g_is_initialized = true;
    } else {
        ESP_LOGE("AUDIO_TASK", "Init failed for file: %s", filename);
        vTaskDelete(NULL);
        return;
    }

    // 按键监视循环（保持原有逻辑不变）
    while (1) {
        // 读取按键（优先扩展IO按键，再读板载按键）
        uint8_t key = xl9555_key_scan(0);
        if (!key) key = key_scan(0);
        
        // 按键消抖（仅处理状态变化的按键）
        if (key && key != g_last_key) {
            audio_handle_key(key);  // 处理按键事件
            g_last_key = key;       // 记录当前按键
        } else if (!key) {
            g_last_key = 0;         // 按键释放时重置
        }
        
        // 播放结束自动切换到下一首
        if (i2s_play_end == ESP_OK) {
            ESP_LOGI("AUDIO_TASK", "Play end, switch to next");
            i2s_play_end = ESP_FAIL;  // 重置结束标记
            audio_handle_key(KEY0_PRES);  // 触发下一首逻辑
        }
        
        vTaskDelay(50 / portTICK_PERIOD_MS);  // 50ms检测周期
    }
    
    // 退出清理
    audio_release_resources();
    if (MUSICTask_Handler) vTaskDelete(MUSICTask_Handler);
    vTaskDelete(NULL);
}
