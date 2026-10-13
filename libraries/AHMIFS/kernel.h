/*
 * kernel.h
 *
 *  Created on: 2022��3��14��
 *      Author: zeyuc
 */

#ifndef COMMONSOURCE_AHMI_AHMIFS_KERNEL_H_
#define COMMONSOURCE_AHMI_AHMIFS_KERNEL_H_


#include "ahmifsType.h"
#include "ahmifsTrace.h"

#define GFP_KERNEL (0)



//#define offsetof(TYPE, MEMBER) ((size_t) &((TYPE *)0)->MEMBER)



 /**
  * container_of - cast a member of a structure out to the containing structure
  * @ptr:	the pointer to the member.
  * @type:	the type of the container struct this is embedded in.
  * @member:	the name of the member within the struct.
  *
  */
 //#define container_of(ptr, type, member) ({			\
 //	const typeof( ((type *)0)->member ) *__mptr = (ptr);	\
 //	(type *)( (char *)__mptr - offsetof(type,member) );})


//#define container_of(ptr, type, member) ( (type *)( (char *)((typeof( ((type *)0)->member ) *)ptr) - offsetof(type,member) ))

static inline void* kmalloc(size_t len, u32 flags)
{
	//TODO
	return 0;
}

static inline void kfree(void* buf)
{
	//TODO
}

//TODO
#define WATCHDOG_RESET()

//TODO
#define CONFIG_SYS_HZ  (1)

#define DIV_ROUND_UP(n,d) (((n) + (d) - 1) / (d))

#define unlikely(x) ( !!(x) )
#define likely(x) ( !!(x) )

#define pr_debug(fmt, ...) \
        AHMIFS_ERROR_PRINT(fmt)

#define pr_notice(fmt, ...) \
        AHMIFS_ERROR_PRINT(fmt)

#define pr_info(fmt,...)	AHMIFS_ERROR_PRINT(fmt)
#define pr_warn(fmt,...)	AHMIFS_ERROR_PRINT(fmt)
#define pr_err(fmt,...)		AHMIFS_ERROR_PRINT(fmt)
#define pr_crit(fmt,...)    AHMIFS_ERROR_PRINT(fmt)
#define pr_cont(fmt,...)	AHMIFS_ERROR_PRINT(fmt)


#define BUG() pr_debug("bug")

#define BUG_ON(...) pr_debug("bug_on")

/*
 * ..and if you can't take the strict
 * types, you can specify one yourself.
 *
 * Or not use min/max/clamp at all, of course.
 */
//#define min_t(type, x, y) ({			\
//	type __min1 = (x);			\
//	type __min2 = (y);			\
//	__min1 < __min2 ? __min1: __min2; })
//
//#define max_t(type, x, y) ({			\
//	type __max1 = (x);			\
//	type __max2 = (y);			\
//	__max1 > __max2 ? __max1: __max2; })


#define min_t(type, x, y) ( (x < y) ? (x) : (y) )

#define max_t(type, x, y) ( (x > y) ? (x) : (y))

/*
 * min()/max()/clamp() macros that also do
 * strict type-checking.. See the
 * "unnecessary" pointer comparison.
 */
//#define min123(x, y) ( (x < y) ? (x) : (y) )

//#define max(x, y) ( (x > y) ? (x) : (y) )

#define AHMIFS_ALIGN(len, chunk) ( (len % chunk) != 0 ? (len + chunk - (len % chunk) ) : (len) )

//#define min(x, y) ({				\
//	typeof(x) _min1 = (x);			\
//	typeof(y) _min2 = (y);			\
//	(void) (&_min1 == &_min2);		\
//	_min1 < _min2 ? _min1 : _min2; })
//
//#define max(x, y) ({				\
//	typeof(x) _max1 = (x);			\
//	typeof(y) _max2 = (y);			\
//	(void) (&_max1 == &_max2);		\
//	_max1 > _max2 ? _max1 : _max2; })

#define cpu_to_le16(x)      ((unsigned short)(x))

//static inline void udelay(u64 delay)
//{
//	//TODO
//}

static inline void ndelay(u64 delay)
{
	//TODO
}

static inline u32 get_timer(u32 id)
{
	//TODO
	return 0;
}



#endif


