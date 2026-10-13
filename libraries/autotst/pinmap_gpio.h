
#ifndef _PINMAP_GPIO_20130207_H__
#define _PINMAP_GPIO_20130207_H__

#include "gc90xx_hal_def.h"

 
typedef struct
{
    int num;
    uint32_t reg;
} pinmap_gpio_t;
//
//pinmap_gpio_t pinmap_gpio[] = {
////DSI
//{50,   gpio50,},
//{51,   gpio51,},
//
////CAM
//{40,   gpio40,},
//{41,   gpio41,},
//{42,   gpio42,},
//{43,   gpio43,},
//{44,   gpio44,},
//{45,   gpio45,},
//{46,   gpio46,},
//{47,   gpio47,},
//{48,   gpio48,},
//{49,   gpio49,},
//
//
////CTP
//{121,	gpio121,},
//{122,	gpio122,},
//{123,	gpio123,},
//{124,	gpio124,},
//{125,	gpio125,},
//{126,	gpio126,},
//{144,	gpio144,},
//{145,	gpio145,},
//{146,	gpio146,},
//{147,	gpio147,},
//
////SIM
//{157,	gpio157,},
//{158,	gpio158,},
//{159,	gpio159,},
//{160,	gpio160,},
//{161,	gpio161,},
//{162,	gpio162,},
//
////TCARD
//{148,	gpio148,},
//{149,	gpio149,},
//{150,	gpio150,},
//{151,	gpio151,},
//{152,	gpio152,},
//{153,	gpio153,},
//};
struct regulator *autotest_regulator = NULL;

#define ANA_REG_BIC(_r, _b) sci_adi_write(_r, 0, _b)


#endif // _PINMAP_GPIO_20130207_H__
