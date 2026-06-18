#include "bsp_key.h"

#include "gpio.h"
#include "app_config.h"

#include <string.h>


#define BSP_KEY_COUNT                4U
#define BSP_KEY_EVENT_QUEUE_SIZE     8U
#define BSP_KEY_DEBOUNCE_COUNT       3U
#define BSP_KEY_LONG_PRESS_MS        1000U


typedef struct
{
    KeyId id;
    GPIO_TypeDef *gpio_port;
    uint16_t gpio_pin;

    bool stable_pressed;
    bool last_raw_pressed;

    uint8_t debounce_count;

    uint32_t press_start_ms;
} KeyRuntime;


static KeyRuntime s_keys[BSP_KEY_COUNT];

static KeyEvent s_event_queue[BSP_KEY_EVENT_QUEUE_SIZE];
static uint8_t s_event_head = 0U;
static uint8_t s_event_tail = 0U;

static uint16_t s_key_mask = KEY_MASK_NONE;
static uint32_t s_last_scan_ms = 0U;


static uint8_t EventQueueNext(uint8_t index)
{
    return (uint8_t)((index + 1U) % BSP_KEY_EVENT_QUEUE_SIZE);
}


static bool EventQueueIsFull(void)
{
    return EventQueueNext(s_event_head) == s_event_tail;
}


static bool EventQueueIsEmpty(void)
{
    return s_event_head == s_event_tail;
}


static void PushEvent(KeyId key_id, KeyEventType event_type)
{
    if (EventQueueIsFull())
    {
        return;
    }

    s_event_queue[s_event_head].timestamp_ms = HAL_GetTick();
    s_event_queue[s_event_head].key_id = key_id;
    s_event_queue[s_event_head].event_type = event_type;

    s_event_head = EventQueueNext(s_event_head);
}


static bool ReadKeyPressed(const KeyRuntime *key)
{
    /*
     * 按键使用内部上拉：
     *   未按下 -> GPIO_PIN_SET
     *   按下   -> GPIO_PIN_RESET
     */
    return HAL_GPIO_ReadPin(key->gpio_port, key->gpio_pin) == GPIO_PIN_RESET;
}


static uint16_t KeyIdToMask(KeyId key_id)
{
    switch (key_id)
    {
        case KEY_ID_MODE:
            return KEY_MASK_MODE;

        case KEY_ID_ACK:
            return KEY_MASK_ACK;

        case KEY_ID_CALIB:
            return KEY_MASK_CALIB;

        case KEY_ID_TEST:
            return KEY_MASK_TEST;

        default:
            return KEY_MASK_NONE;
    }
}


static void UpdateKeyMask(KeyId key_id, bool pressed)
{
    uint16_t mask = KeyIdToMask(key_id);

    if (pressed)
    {
        s_key_mask |= mask;
    }
    else
    {
        s_key_mask &= (uint16_t)(~mask);
    }
}


void BSP_Key_Init(void)
{
    memset(s_keys, 0, sizeof(s_keys));
    memset(s_event_queue, 0, sizeof(s_event_queue));

    s_keys[0].id = KEY_ID_MODE;
    s_keys[0].gpio_port = KEY_MODE_GPIO_Port;
    s_keys[0].gpio_pin = KEY_MODE_Pin;

    s_keys[1].id = KEY_ID_ACK;
    s_keys[1].gpio_port = KEY_ACK_GPIO_Port;
    s_keys[1].gpio_pin = KEY_ACK_Pin;

    s_keys[2].id = KEY_ID_CALIB;
    s_keys[2].gpio_port = KEY_CALIB_GPIO_Port;
    s_keys[2].gpio_pin = KEY_CALIB_Pin;

    s_keys[3].id = KEY_ID_TEST;
    s_keys[3].gpio_port = KEY_TEST_GPIO_Port;
    s_keys[3].gpio_pin = KEY_TEST_Pin;

    for (uint8_t i = 0; i < BSP_KEY_COUNT; i++)
    {
        s_keys[i].stable_pressed = false;
        s_keys[i].last_raw_pressed = false;
        s_keys[i].debounce_count = 0U;
        s_keys[i].press_start_ms = 0U;
    }

    s_event_head = 0U;
    s_event_tail = 0U;
    s_key_mask = KEY_MASK_NONE;
    s_last_scan_ms = HAL_GetTick();
}


void BSP_Key_Task(void)
{
    uint32_t now = HAL_GetTick();

    if ((now - s_last_scan_ms) < APP_TASK_KEY_SCAN_PERIOD_MS)
    {
        return;
    }

    s_last_scan_ms = now;

    for (uint8_t i = 0; i < BSP_KEY_COUNT; i++)
    {
        bool raw_pressed = ReadKeyPressed(&s_keys[i]);

        if (raw_pressed == s_keys[i].last_raw_pressed)
        {
            if (s_keys[i].debounce_count < BSP_KEY_DEBOUNCE_COUNT)
            {
                s_keys[i].debounce_count++;
            }
        }
        else
        {
            s_keys[i].debounce_count = 0U;
            s_keys[i].last_raw_pressed = raw_pressed;
        }

        if (s_keys[i].debounce_count < BSP_KEY_DEBOUNCE_COUNT)
        {
            continue;
        }

        if (raw_pressed == s_keys[i].stable_pressed)
        {
            continue;
        }

        s_keys[i].stable_pressed = raw_pressed;
        UpdateKeyMask(s_keys[i].id, raw_pressed);

        if (raw_pressed)
        {
            s_keys[i].press_start_ms = now;
            PushEvent(s_keys[i].id, KEY_EVENT_DOWN);
        }
        else
        {
            uint32_t press_duration = now - s_keys[i].press_start_ms;

            PushEvent(s_keys[i].id, KEY_EVENT_UP);

            if (press_duration >= BSP_KEY_LONG_PRESS_MS)
            {
                PushEvent(s_keys[i].id, KEY_EVENT_LONG_PRESS);
            }
            else
            {
                PushEvent(s_keys[i].id, KEY_EVENT_SHORT_PRESS);
            }
        }
    }
}


uint16_t BSP_Key_GetMask(void)
{
    return s_key_mask;
}


bool BSP_Key_PopEvent(KeyEvent *event)
{
    if (event == NULL)
    {
        return false;
    }

    if (EventQueueIsEmpty())
    {
        return false;
    }

    *event = s_event_queue[s_event_tail];
    s_event_tail = EventQueueNext(s_event_tail);

    return true;
}


void BSP_Key_ClearEvents(void)
{
    s_event_head = 0U;
    s_event_tail = 0U;
}