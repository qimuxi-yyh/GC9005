#include <string.h>
#include "IntervalClass.h"
#include "publicInclude.h"

Interval::Interval(){
	nowTime = 0;
}

Interval::Interval(IntervalCB cb,void* arg, u16 intervalTime){
	intervalCB = cb;
	arg = arg;
	intervalTime = intervalTime;
	nowTime = 0;
}

Interval::~Interval(){
}

void Interval::execute(){
	intervalCB(arg);
}

u32 IntervalManager::init(){
	intervals = (Interval*)csi_kernel_malloc(sizeof(Interval)* IntervalMaxNum, NULL);
	if(intervals == NULL)
	{
		ERROR_PRINT("intervals Initial failed.\r\n");
		return (EM_enErrRetModularInterval | EM_ErrRetInterval_NULLPointerErr);
	}
    
	/* Init animation massage array. */
	memset((void *)intervals, 0 , sizeof(Interval)* IntervalMaxNum);

	return AHMI_FUNC_SUCCESS;
}

#ifdef CHIP_GC9002
#include "csi_hal_core.h"
#endif
int IntervalManager::getIDLEInterval(){
	if(intervals == NULL)
	{
		init();
	}

	#ifdef CHIP_GC9002
	uint32_t irq;
	irq = csi_irq_save();
	#elif defined CHIP_GC9005
	rt_base_t level;
	level = rt_hw_interrupt_disable();
	#endif
	for (int i = 0; i < IntervalMaxNum; i++)
	{
		if (intervals[i].status == IntervalStatus_IDLE)
		{
			intervals[i].status = IntervalStatus_CONFIG;
			#ifdef CHIP_GC9002
			csi_irq_restore(irq);
			#elif defined CHIP_GC9005
			rt_hw_interrupt_enable(level);
			#endif
			return i;
		}
	}
	#ifdef CHIP_GC9002
	csi_irq_restore(irq);
	#elif defined CHIP_GC9005
	rt_hw_interrupt_enable(level);
	#endif
	return -1;
}

int IntervalManager::getRunningIntervalIdxByArg(void* arg){
	if(intervals == NULL)
	{
		init();
	}

	for (int i = 0; i < IntervalMaxNum; i++)
	{
		if (intervals[i].status == IntervalStatus_RUNNING && intervals[i].arg == arg)
		{
			return i;
		}
	}

	return -1;
}

int IntervalManager::addInterval(IntervalCB cb, void* arg,u16 intervalTime){
	if(intervals == NULL)
		return -1;

	for (int i = 0; i < IntervalMaxNum; i++)
	{
		if (intervals[i].status == IntervalStatus_IDLE)
		{
			intervals[i].intervalCB = cb;
			intervals[i].arg = arg;
			intervals[i].intervalTime = intervalTime;
			intervals[i].nowTime = 0;
			intervals[i].status = IntervalStatus_RUNNING;
			return i;
		}
	}
	return -1;
}

int IntervalManager::setInterval(int intervalIdx,IntervalCB cb, void* arg,u16 intervalTime){
	if(intervals == NULL)
		return -1;

	if (intervalIdx>=0 && intervalIdx<IntervalMaxNum)
	{
		intervals[intervalIdx].intervalCB = cb;
		intervals[intervalIdx].arg = arg;
		intervals[intervalIdx].intervalTime = intervalTime;
		intervals[intervalIdx].nowTime = 0;
		intervals[intervalIdx].status = IntervalStatus_RUNNING;
		return intervalIdx;
	}
	return -1;
}

funcStatus IntervalManager::addIntervalByIdx(int idx, IntervalCB cb, void* arg, u16 intervalTime){
	if(intervals == NULL)
		return -1;

	if (idx>=0 && idx < IntervalMaxNum && intervals[idx].status == IntervalStatus_IDLE)
	{
		intervals[idx].intervalCB = cb;
		intervals[idx].arg = arg;
		intervals[idx].intervalTime = intervalTime;
		intervals[idx].nowTime = 0;
		intervals[idx].status = IntervalStatus_RUNNING;
		return 1;
	}
	return 0;
}

funcStatus IntervalManager::clearInterval(int id){
	if(intervals == NULL)
		return 0;

	if (id >=0 && id < IntervalMaxNum)
	{
		intervals[id].status = IntervalStatus_IDLE;
		return 1;
	}
	return 0;
}

funcStatus IntervalManager::startMaintain(u8 refreshTime){
	if(intervals == NULL)
		return 1;

	for (int i = 0; i < IntervalMaxNum; i++)
	{
		if (intervals[i].status == IntervalStatus_RUNNING)
		{
			if (intervals[i].nowTime < intervals[i].intervalTime)
			{
				intervals[i].nowTime += refreshTime;
			}
		}
	}
	return 1;
}

funcStatus IntervalManager::maintainExe(void){
	if(intervals == NULL)
		return 1;

	for (int i = 0; i < IntervalMaxNum; i++)
	{
		if (intervals[i].status == IntervalStatus_RUNNING)
		{
			if (intervals[i].nowTime >= intervals[i].intervalTime)
			{
				//time to execute
				intervals[i].nowTime = 0;
				intervals[i].execute();
			}
		}
	}
	return 1;
}

funcStatus IntervalManager::reset(){
	if(intervals == NULL)
		return 1;

	for (int i = 0; i < IntervalMaxNum; i++)
	{
		intervals[i].status = IntervalStatus_IDLE;
	}
	return 1;
}
