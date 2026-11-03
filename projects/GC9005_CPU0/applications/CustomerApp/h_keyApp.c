#include "h_key.h"
#include "h_can.h"

#include "h_keyApp.h"

#include "h_Uican.h"



/*==================== 私有函数声明 ====================*/
static void App_KeyHandleKey0(const KeyMsg_t *msg);
static void App_KeyHandleKey1(const KeyMsg_t *msg);
static void App_KeyHandleKey2(const KeyMsg_t *msg);
static void App_KeyHandleKey3(const KeyMsg_t *msg);
static void App_KeyHandleKey4(const KeyMsg_t *msg);
static void App_KeyHandleKey5(const KeyMsg_t *msg);
static void App_KeyHandleKey6(const KeyMsg_t *msg);
static void App_KeyHandleKey7(const KeyMsg_t *msg);
static void App_KeyHandleKey8(const KeyMsg_t *msg);
static void App_KeyHandleKey9(const KeyMsg_t *msg);
static void App_KeyHandleKey10(const KeyMsg_t *msg);
static void App_KeyHandleKey11(const KeyMsg_t *msg);
static void App_KeyHandleKey12(const KeyMsg_t *msg);
static void App_KeyHandleKey13(const KeyMsg_t *msg);
static void App_KeyHandleKey14(const KeyMsg_t *msg);


static void App_OnKeyEvent(const KeyMsg_t *msg)
{
    switch (msg->key_id)
	{
		case KEY_ID_0:
			App_KeyHandleKey0(msg);
			break;
	    case KEY_ID_1:
	        App_KeyHandleKey1(msg);
	        break;

	    case KEY_ID_2:
	        App_KeyHandleKey2(msg);
	        break;

	    case KEY_ID_3:
	        App_KeyHandleKey3(msg);
	        break;

	    case KEY_ID_4:
	        App_KeyHandleKey4(msg);
	        break;

	    case KEY_ID_5:
	        App_KeyHandleKey5(msg);
	        break;

	    case KEY_ID_6:
	        App_KeyHandleKey6(msg);
	        break;

	    case KEY_ID_7:
	        App_KeyHandleKey7(msg);
	        break;

	    case KEY_ID_8:
	        App_KeyHandleKey8(msg);
	        break;

	    case KEY_ID_9:
	        App_KeyHandleKey9(msg);
	        break;

	    case KEY_ID_10:
	        App_KeyHandleKey10(msg);
	        break;

	    case KEY_ID_11:
	        App_KeyHandleKey11(msg);
	        break;

	    case KEY_ID_12:
	        App_KeyHandleKey12(msg);
	        break;

	    case KEY_ID_13:
	        App_KeyHandleKey13(msg);
	        break;

	    case KEY_ID_14:
	        App_KeyHandleKey14(msg);
	        break;

	    default:
	        /* 未定义按键 */
	        break;

    }
}


static void App_KeyHandleKey0(const KeyMsg_t *msg)
{
    if(msg -> event == KEY_EVENT_DOWN)
    {
        Keypress_Handle(0x80);
    }
    else if(msg -> event == KEY_EVENT_UP)
    {
        Keypress_Handle(0x00);
    }
    else if(msg -> event == KEY_EVENT_SHORT)
    {

    }
    else if(msg -> event == KEY_EVENT_LONG)
    {

    }
    else if(msg -> event == KEY_EVENT_REPEAT)
    {

    }
}

static void App_KeyHandleKey1(const KeyMsg_t *msg)
{
    if(msg -> event == KEY_EVENT_DOWN)
    {

    }
    else if(msg -> event == KEY_EVENT_UP)
    {

    }
    else if(msg -> event == KEY_EVENT_SHORT)
    {

    }
    else if(msg -> event == KEY_EVENT_LONG)
    {

    }
    else if(msg -> event == KEY_EVENT_REPEAT)
    {
        
    }
}

static void App_KeyHandleKey2(const KeyMsg_t *msg)
{
    if(msg -> event == KEY_EVENT_DOWN)
    {

    }
    else if(msg -> event == KEY_EVENT_UP)
    {

    }
    else if(msg -> event == KEY_EVENT_SHORT)
    {

    }
    else if(msg -> event == KEY_EVENT_LONG)
    {

    }
    else if(msg -> event == KEY_EVENT_REPEAT)
    {
        
    }
}

static void App_KeyHandleKey3(const KeyMsg_t *msg)
{
    if(msg -> event == KEY_EVENT_DOWN)
    {

    }
    else if(msg -> event == KEY_EVENT_UP)
    {

    }
    else if(msg -> event == KEY_EVENT_SHORT)
    {

    }
    else if(msg -> event == KEY_EVENT_LONG)
    {

    }
    else if(msg -> event == KEY_EVENT_REPEAT)
    {
        
    }
}

static void App_KeyHandleKey4(const KeyMsg_t *msg)
{
    if(msg -> event == KEY_EVENT_DOWN)
    {

    }
    else if(msg -> event == KEY_EVENT_UP)
    {

    }
    else if(msg -> event == KEY_EVENT_SHORT)
    {

    }
    else if(msg -> event == KEY_EVENT_LONG)
    {

    }
    else if(msg -> event == KEY_EVENT_REPEAT)
    {
        
    }
}

static void App_KeyHandleKey5(const KeyMsg_t *msg)
{
    if(msg -> event == KEY_EVENT_DOWN)
    {

    }
    else if(msg -> event == KEY_EVENT_UP)
    {

    }
    else if(msg -> event == KEY_EVENT_SHORT)
    {

    }
    else if(msg -> event == KEY_EVENT_LONG)
    {

    }
    else if(msg -> event == KEY_EVENT_REPEAT)
    {
        
    }
}

static void App_KeyHandleKey6(const KeyMsg_t *msg)
{
    if(msg -> event == KEY_EVENT_DOWN)
    {

    }
    else if(msg -> event == KEY_EVENT_UP)
    {

    }
    else if(msg -> event == KEY_EVENT_SHORT)
    {

    }
    else if(msg -> event == KEY_EVENT_LONG)
    {

    }
    else if(msg -> event == KEY_EVENT_REPEAT)
    {
        
    }
}

static void App_KeyHandleKey7(const KeyMsg_t *msg)
{
    if(msg -> event == KEY_EVENT_DOWN)
    {

    }
    else if(msg -> event == KEY_EVENT_UP)
    {

    }
    else if(msg -> event == KEY_EVENT_SHORT)
    {

    }
    else if(msg -> event == KEY_EVENT_LONG)
    {

    }
    else if(msg -> event == KEY_EVENT_REPEAT)
    {
        
    }
}

static void App_KeyHandleKey8(const KeyMsg_t *msg)
{
    if(msg -> event == KEY_EVENT_DOWN)
    {

    }
    else if(msg -> event == KEY_EVENT_UP)
    {

    }
    else if(msg -> event == KEY_EVENT_SHORT)
    {

    }
    else if(msg -> event == KEY_EVENT_LONG)
    {

    }
    else if(msg -> event == KEY_EVENT_REPEAT)
    {
        
    }
}

static void App_KeyHandleKey9(const KeyMsg_t *msg)
{
    if(msg -> event == KEY_EVENT_DOWN)
    {

    }
    else if(msg -> event == KEY_EVENT_UP)
    {

    }
    else if(msg -> event == KEY_EVENT_SHORT)
    {

    }
    else if(msg -> event == KEY_EVENT_LONG)
    {

    }
    else if(msg -> event == KEY_EVENT_REPEAT)
    {
        
    }
}

static void App_KeyHandleKey10(const KeyMsg_t *msg)
{
    if(msg -> event == KEY_EVENT_DOWN)
    {

    }
    else if(msg -> event == KEY_EVENT_UP)
    {

    }
    else if(msg -> event == KEY_EVENT_SHORT)
    {

    }
    else if(msg -> event == KEY_EVENT_LONG)
    {

    }
    else if(msg -> event == KEY_EVENT_REPEAT)
    {
        
    }
}

static void App_KeyHandleKey11(const KeyMsg_t *msg)
{
    if(msg -> event == KEY_EVENT_DOWN)
    {

    }
    else if(msg -> event == KEY_EVENT_UP)
    {

    }
    else if(msg -> event == KEY_EVENT_SHORT)
    {

    }
    else if(msg -> event == KEY_EVENT_LONG)
    {

    }
    else if(msg -> event == KEY_EVENT_REPEAT)
    {
        
    }
}

static void App_KeyHandleKey12(const KeyMsg_t *msg)
{
    if(msg -> event == KEY_EVENT_DOWN)
    {

    }
    else if(msg -> event == KEY_EVENT_UP)
    {

    }
    else if(msg -> event == KEY_EVENT_SHORT)
    {

    }
    else if(msg -> event == KEY_EVENT_LONG)
    {

    }
    else if(msg -> event == KEY_EVENT_REPEAT)
    {
        
    }
}

static void App_KeyHandleKey13(const KeyMsg_t *msg)
{
    if(msg -> event == KEY_EVENT_DOWN)
    {

    }
    else if(msg -> event == KEY_EVENT_UP)
    {

    }
    else if(msg -> event == KEY_EVENT_SHORT)
    {

    }
    else if(msg -> event == KEY_EVENT_LONG)
    {

    }
    else if(msg -> event == KEY_EVENT_REPEAT)
    {
        
    }
}

static void App_KeyHandleKey14(const KeyMsg_t *msg)
{
    if(msg -> event == KEY_EVENT_DOWN)
    {

    }
    else if(msg -> event == KEY_EVENT_UP)
    {

    }
    else if(msg -> event == KEY_EVENT_SHORT)
    {

    }
    else if(msg -> event == KEY_EVENT_LONG)
    {

    }
    else if(msg -> event == KEY_EVENT_REPEAT)
    {
        
    }
}


void KeyApp_Poll(void)
{
    KeyMsg_t msg;

    while(Key_GetMsg(&msg))
    {
        App_OnKeyEvent(&msg);
    }
}


rt_err_t KeyApp_Init(void)
{
    
    return Key_TaskInit();
}