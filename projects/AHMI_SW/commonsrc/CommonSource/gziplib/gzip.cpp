#include "string.h"
#include "zlib.h"
#include "gc90x_heap.h"
#include "gc90xx_hal.h"
#include "csi_spiflash.h"
//#include "ahmifsHeap.h"
//#include "ahmifs.h"
#ifndef CHIP_GC9002_NoHyper
#define LogicChunkSize (16*1024)  //16KB
//#define rt_kprintf

#ifdef __cplusplus
extern "C"{
#endif
	#include "csi_hal_driver_flash.h"
#ifdef __cplusplus
};
#endif

uint32_t BlockSizeCompress = 0x4000;
uint32_t lBufferSizeCpr;
uint32_t lBufferSizeUncpr;
uint32_t lSizeCpr;
uint8_t* CprPtr;

uint8_t* flag;   // buffer for flag.

uint16_t* in_huffman;
	
uint8_t* fileBuffer;
	
unsigned char* data_buffer;

int huffman_cnt = 0;
int huffman_cnt1 = 0;
int lz77_cnt = 0;

#define min(a,b)            (((a) < (b)) ? (a) : (b))

//extern void* ahmifsMalloc(size_t size);
//extern void ahmifsFree(u8* ptr);

static inline uint32_t get(uint32_t addr) {
    volatile uint32_t * ptr = (volatile uint32_t *)(addr);
    return *ptr;
}

static inline void set(uint32_t addr, uint32_t value) {
    volatile uint32_t * ptr = (volatile uint32_t *)(addr);
    *ptr = value;
}
static void dma_memcpy(uint8_t ch, uint32_t src_addr, uint32_t dst_addr, uint32_t len) {
    // CONFIG START
    uint32_t src_dev_type = 1; // 0:hw 1:sw
    uint32_t dst_dev_type = 1; // 0:hw 1:sw
    uint32_t src_addr_incr_mode = 0; // 0:incr, 1:decr, 2:fix
    uint32_t dst_addr_incr_mode = 0;
    uint32_t src_hs = 0;
    uint32_t dst_hs = 0;
    // CONFIG END
    uint32_t src_burst_type = 0;
    uint32_t dst_burst_type = 0;
    uint32_t src_width = 0;
    uint32_t dst_width = 0;
    uint32_t length = 0;
//    switch(len & 0x3) {
//        case 0: src_width = 2; length = len >> 2; break;
//        case 1: src_width = 0; length = len; break;
//        case 2: src_width = 1; length = len >> 1; break;
//        case 3: src_width = 0; length = len; break;
//    }
    length = len;
    dst_width = src_width;

    set(0x50200398, 1); // enable dma
    set(0x50200000 + 0x58 * ch, src_addr); // src addr
    set(0x50200008 + 0x58 * ch, dst_addr); // dst addr
    set(0x50200040 + 0x58 * ch, (src_dev_type << 11) | (dst_dev_type << 10));
    set(0x50200044 + 0x58 * ch, 0x1c | (dst_hs << 11) | (src_hs << 7) ); // cfg
    set(0x50200018 + 0x58 * ch, 0x1 | (src_burst_type << 14) | (dst_burst_type << 11) | (src_addr_incr_mode << 9) | (dst_addr_incr_mode << 7) | (src_width << 4) | (dst_width<<1));
    set(0x5020001c + 0x58 * ch, length);
}

static void dma_start(uint8_t ch) {
    uint32_t regvalue;
    regvalue = get(0x502003a0);
    set(0x502003a0, regvalue | (0x101 << ch)); // enable channel
}

static void dma_wait_done(uint8_t ch) {
    uint32_t status;
    do {
      status = get(0x502003a0);
    } while((status & (0x1 << ch)) != 0);
}

static int dma_wait_done_us(uint8_t ch, uint32_t us) {
    uint32_t status;
    for(uint32_t i = 0; i < us; i++)
    {
        status = get(0x502003a0);
        if((status & (0x1 << ch)) != 0)
        {
            __NOP();
        }
        else {
            return 1;
        }
    }
    return 0;
}

int compress_test(uint8_t* outBuffer, uint8_t* FilePtr)
{
    uint32_t i = 0;
	z_stream zcpr;
	int ret=Z_OK;
	uint32_t lOrigToDo = LogicChunkSize;
	uint32_t lOrigDone = 0;
	int step=0;
	uint32_t real_size_tmp = 0, real_size = 0, unit_count = 0, unit_remaineder = 0, test_counter_tmp, check_counter;
//	u8 window[LogicChunkSize * 2];
	uint8_t check_1, check_2, check_3, check_4;

	lBufferSizeCpr = LogicChunkSize + (LogicChunkSize/0x10) + 0x200;
	lBufferSizeUncpr = lBufferSizeCpr;
	
	CprPtr = (uint8_t*)gcMalloc(lBufferSizeCpr + BlockSizeCompress);   // buffer file tobe compress
	memset(CprPtr,0,lBufferSizeCpr + BlockSizeCompress);

	memset(&zcpr,0,sizeof(z_stream));
	deflateInit(&zcpr, Z_DEFAULT_COMPRESSION);

	zcpr.next_in = FilePtr;   // pos of read
	zcpr.next_out = CprPtr;   // pos of write

	do
	{
		long all_read_before = zcpr.total_in;
		zcpr.avail_in = min(lOrigToDo,BlockSizeCompress);
		zcpr.avail_out = BlockSizeCompress;
		ret=deflate(&zcpr,(zcpr.avail_in==lOrigToDo) ? Z_FINISH : Z_SYNC_FLUSH);
		lOrigDone += (zcpr.total_in-all_read_before);
		lOrigToDo -= (zcpr.total_in-all_read_before);
		step++;
	} while (ret==Z_OK);

	lSizeCpr=zcpr.total_out;
	deflateEnd(&zcpr);
	//rt_kprintf("zcpr.total_out:%08x.\n", zcpr.total_out);

	real_size_tmp = ((8*lSizeCpr-19)/8)+1+8;
	//rt_kprintf("real_size_tmp:%08x.\n", real_size_tmp);

	if(real_size_tmp%1024==0)      //当1020<real_size_tmp%1024<1024时，需要补0，此时应该补齐到1024整倍数
		real_size = real_size_tmp;
	else if(real_size_tmp%1024>1020&&real_size_tmp%1024<1024)
		real_size = real_size_tmp  + 1024 - real_size_tmp%1024;
	else
		real_size = real_size_tmp + 4;

	unit_count = (real_size)/1024;
	unit_remaineder = (real_size)%1024;
	if(unit_remaineder != 0)
		unit_count = unit_count + 1;

	int n = 0, q = 0, acf_out_data = 0, adder_window = 0, t = 0;
	uint32_t test_counter = 0;

//  memset(window,0,sizeof(window));
//	for(n=0;n<lSizeCpr;n++)
//	{
//		for(q=1;q<=8;q++)  //在window中从第1位开始保存，不是第0位开始
//		{
//			window[q+8*n] = *CprPtr%2;  //数组中数据从第一位地址开始保存
//			*CprPtr = *CprPtr >> 1;
//		}
//		CprPtr = CprPtr + 1;
//	}
//
//	ahmifsFree(CprPtr - n);
	memset(outBuffer, 0, LogicChunkSize);

	outBuffer[0] = 65; //  A
	outBuffer[1] = 72; //  H
	outBuffer[2] = 77; //  M
	outBuffer[3] = 73; //  I

//	for(adder_window = 20 ,t = 4 , test_counter = 4; adder_window < q-1+8*(lSizeCpr-1) ; )
	for(i = 2, t = 4 , test_counter = 4; i < lSizeCpr; i++)
	{
//		if((adder_window + 8) < (q-1+8*(lSizeCpr-1)))
//		{
//			for(int p=0;p<8;p++)      //以8bit的形式输出已压缩数据
//			{
//				acf_out_data += ( window[adder_window+p] <<(p));
//			}
//		}
//		else
//		{
//			for(int p=0;p<(adder_window + 8)%8;p++)      //以8bit的形式输出已压缩数据
//			{
//				acf_out_data += ( window[adder_window+p] <<(p));
//			}
//		}

        if(i < lSizeCpr -1)
        {
            acf_out_data = (CprPtr[i] & 0xF8) >> 3;
            acf_out_data += (CprPtr[i + 1] & 0x07) << 5;
        }
        else
        {
            acf_out_data = ((CprPtr[i] & 0xF8) >> 3);
        }

		adder_window = adder_window + 8;
		outBuffer[test_counter] = acf_out_data;
		test_counter = test_counter + 1;

		acf_out_data = 0;
		t = t + 1;
	}

	gcFree(CprPtr);

	if((test_counter)%4!=0)    //  校验码生成  test_counter从0开始计数，所以+1
	{
		test_counter_tmp = test_counter + 3-(test_counter)%4;   //test_counter_tmp扩大为4的整数倍
		for(check_counter=0;check_counter<4-(test_counter+1)%4;check_counter++)
		{
			outBuffer[test_counter  + check_counter] = 0;
		}
	}else
	{
		test_counter_tmp = test_counter-1;
	}

	for(check_counter=4;check_counter<test_counter_tmp;check_counter=check_counter+4)
	{
		if(check_counter == 4)
		{
			check_1 = outBuffer[check_counter];
			check_2 = outBuffer[check_counter+1];
			check_3 = outBuffer[check_counter+2];
			check_4 = outBuffer[check_counter+3];
		}else
		{
			check_1 = check_1^outBuffer[check_counter];
			check_2 = check_2^outBuffer[check_counter+1];
			check_3 = check_3^outBuffer[check_counter+2];
			check_4 = check_4^outBuffer[check_counter+3];
		}
	}

	test_counter_tmp = test_counter_tmp+1;
	outBuffer[test_counter_tmp] = check_1;   //生成校验位放入压缩数据后
	test_counter_tmp = test_counter_tmp+1;
	outBuffer[test_counter_tmp] = check_2;
	test_counter_tmp = test_counter_tmp+1;
	outBuffer[test_counter_tmp] = check_3;
	test_counter_tmp = test_counter_tmp+1;
	outBuffer[test_counter_tmp] = check_4;

	return unit_count * 1024;
}

#if 0
int decompression(unsigned char* data , const int lengthofdata, unsigned char* outputbuffer,uint8_t* flag,uint16_t* in_huffman)
{
	int adder, in_huffman_core, extend_L = 0, extend_d = 0;
	int m, n, t, l, i;
//	u8 window[131072];
	//uint8_t window[48];
//	uint8_t flag[16384];
//	uint8_t* flag;
//	uint16_t in_huffman[16384];
//	uint16_t* in_huffman;
	uint8_t table_L_5[4] = {131,163,195,227};
	uint8_t table_L_1[4][2] = {{11,12},
						  {13,14},
						  {15,16},
						  {17,18}};
	uint8_t table_L_2[4][4] = {{19,20,21,22},
						  {23,24,25,26},
						  {27,28,29,30},
					      {31,32,33,34}};
	uint8_t table_L_3[4][8] = {{35,36,37,38,39,40,41,42},
						  {43,44,45,46,47,48,49,50},
						  {51,52,53,54,55,56,57,58},
						  {59,60,61,62,63,64,65,66}};
	uint8_t table_L_4[3] = {67,83,99};
	uint8_t table_d_1[2] = {5,7};
	uint8_t table_d_2[2] = {9,13};
	uint8_t table_d_3[2] = {17,25};
	uint8_t table_d_4[2] = {33,49};
	uint8_t table_d_5[2] = {65,97};
	uint8_t table_d_6[2] = {129,193};
	uint16_t table_d_7[2] = {257,385};
	uint16_t table_d_8[2] = {513,769};
	uint16_t table_d_9[2] = {1025,1537};
	uint16_t table_d_10[2] = {2049,3073};
	uint16_t table_d_11[2] = {4097,6145};
	uint16_t table_d_12[2] = {8193,12289};
	uint16_t table_d_13[2] = {16385,24577};

//	rt_kprintf("decompression in data size:%08x.\n", lengthofdata);
//	rt_kprintf("decompression in data:\n");
//	for(int i = 0; i < 256; i++)
//	{
//	    rt_kprintf("0x%02x,", data[i]);
//	}
//	rt_kprintf("end in_huffman data.\n");

//	flag = (uint8_t*)gcMalloc(16384);   // buffer for flag.
	memset(flag, 0, 16384);

//	in_huffman = (uint16_t*)gcMalloc(16384 * 2);
	memset(in_huffman, 0, 16384 * 2);

//	//将传入函数的整KB的16进制数据转化成二进制数据并保存在window数组中
//	for(int j=0;j<lengthofdata;j++)
//	{
//		for(int k=1;k<=8;k++)  //在window中从第1位开始保存，不是第0位开始
//		{
//			window[k+8*j] = data[j]%2;  //数组中数据从第一位地址开始保存
//			data[j] = data[j] >> 1;
//		}
//	}
//
//	rt_kprintf("window  data:\n");
//	for(int i = 0; i < 48; i++)
//	{
//	    rt_kprintf("%02x ", window[i + 33]);
//	}
//	rt_kprintf("end window data.\n");
//
//	adder = 33;
//
//	for(m=0;;m++)
//	{
//		in_huffman_core = 0;
//
//		for(n=0;n<8;n++)      //查看前8位数据，查看数据是否为字符编码
//		{
//			in_huffman_core += ( window[adder+n] <<(7-n));
//		}
//
//		if(in_huffman_core >= 48 && in_huffman_core <= 191)
//		{
//			in_huffman[m] = in_huffman_core - 48;
//			in_huffman_core = 0;
//			adder = adder + 8;
//			flag[m] = 0;
//		}
//		else if(in_huffman_core >= 192 && in_huffman_core <= 199)
//		{
//			if(in_huffman_core == 192)
//			{
//				for(t=0;t<4;t++)      //查看后4位扩展位
//					extend_L += ( window[adder+n+t] <<(t));  //     扩展位不需要逆位
//				in_huffman[m] = 115 + extend_L;
//				adder = adder + 8 + 4;
//				flag[m] = 1;
//				extend_L = 0;
//			}
//			else if(in_huffman_core>=193 && in_huffman_core<=196)
//			{
//				for(t=0;t<5;t++)      //查看后5位扩展位
//					extend_L += ( window[adder+n+t] <<(t));
//				in_huffman[m] = table_L_5[in_huffman_core-193] + extend_L; //注意查找表对照
//				adder = adder + 8 + 5;
//				flag[m] = 1;
//				extend_L = 0;
//			}
//			else if(in_huffman_core == 197)
//			{
//				in_huffman[m] = 258;
//				adder = adder + 8;
//				flag[m] = 1;
//			}
//		}
//		else
//		{
//			in_huffman_core = 0;
//			for(n=0;n<9;n++)      //查看前9位数据，查看数据是否为字符编码
//				in_huffman_core += ( window[adder+n] <<(8-n));
//			if(in_huffman_core>=400 && in_huffman_core<=511)
//			{
//				in_huffman[m] = 144 + in_huffman_core - 400;
//				adder = adder + 9;
//				flag[m] = 0;
//			}
//			else
//			{
//				in_huffman_core = 0;
//				for(n=0;n<7;n++)      //查看前7位数据，查看数据是否为长度编码
//					in_huffman_core += ( window[adder+n] <<(6-n));
//
//				if(in_huffman_core == 0)
//					break;
//
//				if(in_huffman_core>0 && in_huffman_core<=23)
//				{
//					if(in_huffman_core>=1 && in_huffman_core<= 8)
//					{
//						in_huffman[m] = in_huffman_core + 2;
//						adder = adder + 7;
//						flag[m] = 1;
//					}
//					if(in_huffman_core>=9 && in_huffman_core<=12)
//					{
//						in_huffman[m] = table_L_1[in_huffman_core-9][window[adder+n]];
//						adder = adder + 7 +1;
//						flag[m] = 1;
//					}
//					else if(in_huffman_core>=13 && in_huffman_core<=16)
//					{
//						for(t=0;t<2;t++)      //查看后2位扩展位
//							extend_L += ( window[adder+n+t] <<(t));
//						in_huffman[m] = table_L_2[in_huffman_core-13][extend_L];
//						adder = adder + 7 +2;
//						flag[m] = 1;
//						extend_L = 0;
//					}
//					else if(in_huffman_core>=17 && in_huffman_core<=20)
//					{
//						for(t=0;t<3;t++)      //查看后3位扩展位
//							extend_L += ( window[adder+n+t] <<(t));
//						in_huffman[m] = table_L_3[in_huffman_core-17][extend_L];
//						adder = adder + 7 +3;
//						flag[m] = 1;
//						extend_L = 0;
//					}
//					else if(in_huffman_core>=21 && in_huffman_core<=23)
//					{
//						for(t=0;t<4;t++)      //查看后4位扩展位
//							extend_L += ( window[adder+n+t] <<(t));
//						in_huffman[m] = table_L_4[in_huffman_core-21] + extend_L;
//						adder = adder + 7 + 4;
//						flag[m] = 1;
//						extend_L = 0;
//					}
//				}
//			}
//		}
//		if(flag[m]==1)    //如果解出来的第m个值是一个长度，即flag为1，下面需要进行对距离树进行解码
//		{
//			m = m+1;
//			flag[m] = 0;
//			in_huffman_core = 0;
//			for(n=0;n<5;n++)      //查看前5位数据，此数据编码为距离编码
//			{
//				in_huffman_core += ( window[adder+n] <<(4-n));
//			}
//			if(in_huffman_core>=0 && in_huffman_core<=3)
//			{
//				in_huffman[m] = in_huffman_core + 1;
//				adder = adder + 5;
//			}
//			else if(in_huffman_core>=4 && in_huffman_core<=5)
//			{
//				extend_d =  window[adder+5];    //查看后1位扩展位
//				in_huffman[m] = table_d_1[in_huffman_core-4] + extend_d;
//				adder = adder + 5 + 1;
//				extend_d = 0;
//			}
//			else if(in_huffman_core>=6 && in_huffman_core<=7)
//			{
//				for(t=0;t<2;t++)      //查看后2位扩展位
//					extend_d += ( window[adder+n+t] <<(t));
//				in_huffman[m] = table_d_2[in_huffman_core-6] + extend_d;
//				adder = adder + 5 + 2;
//				extend_d = 0;
//			}
//			else if(in_huffman_core>=8 && in_huffman_core<=9)
//			{
//				for(t=0;t<3;t++)      //查看后3位扩展位
//				extend_d += ( window[adder+n+t] <<(t));
//				in_huffman[m] = table_d_3[in_huffman_core-8] + extend_d;
//				adder = adder + 5 + 3;
//				extend_d = 0;
//			}
//			else if(in_huffman_core>=10 && in_huffman_core<=11)
//			{
//				for(t=0;t<4;t++)      //查看后4位扩展位
//				extend_d += ( window[adder+n+t] <<(t));
//				in_huffman[m] = table_d_4[in_huffman_core-10] + extend_d;
//				adder = adder + 5 + 4;
//				extend_d = 0;
//			}
//			else if(in_huffman_core>=12 && in_huffman_core<=13)
//			{
//				for(t=0;t<5;t++)      //查看后5位扩展位
//				extend_d += ( window[adder+n+t] <<(t));
//				in_huffman[m] = table_d_5[in_huffman_core-12] + extend_d;
//				adder = adder + 5 + 5;
//				extend_d = 0;
//			}
//			else if(in_huffman_core>=14 && in_huffman_core<=15)
//			{
//				for(t=0;t<6;t++)      //查看后6位扩展位
//				extend_d += ( window[adder+n+t] <<(t));
//				in_huffman[m] = table_d_6[in_huffman_core-14] + extend_d;
//				adder = adder + 5 + 6;
//				extend_d = 0;
//			}
//			else if(in_huffman_core>=16 && in_huffman_core<=17)
//			{
//				for(t=0;t<7;t++)      //查看后7位扩展位
//				extend_d += ( window[adder+n+t] <<(t));
//				in_huffman[m] = table_d_7[in_huffman_core-16] + extend_d;
//				adder = adder + 5 + 7;
//				extend_d = 0;
//			}
//			else if(in_huffman_core>=18 && in_huffman_core<=19)
//			{
//				for(t=0;t<8;t++)      //查看后8位扩展位
//				extend_d += ( window[adder+n+t] <<(t));
//				in_huffman[m] = table_d_8[in_huffman_core-18] + extend_d;
//				adder = adder + 5 + 8;
//				extend_d = 0;
//			}
//			else if(in_huffman_core>=20 && in_huffman_core<=21)
//			{
//				for(t=0;t<9;t++)      //查看后9位扩展位
//				extend_d += ( window[adder+n+t] <<(t));
//				in_huffman[m] = table_d_9[in_huffman_core-20] + extend_d;
//				adder = adder + 5 + 9;
//				extend_d = 0;
//			}
//			else if(in_huffman_core>=22 && in_huffman_core<=23)
//			{
//				for(t=0;t<10;t++)      //查看后10位扩展位
//				extend_d += ( window[adder+n+t] <<(t));
//				in_huffman[m] = table_d_10[in_huffman_core-22] + extend_d;
//				adder = adder + 5 + 10;
//				extend_d = 0;
//			}
//			else if(in_huffman_core>=24 && in_huffman_core<=25)
//			{
//				for(t=0;t<11;t++)      //查看后11位扩展位
//				extend_d += ( window[adder+n+t] <<(t));
//				in_huffman[m] = table_d_11[in_huffman_core-24] + extend_d;
//				adder = adder + 5 + 11;
//				extend_d = 0;
//			}
//			else if(in_huffman_core>=26 && in_huffman_core<=27)
//			{
//				for(t=0;t<12;t++)      //查看后12位扩展位
//				extend_d += ( window[adder+n+t] <<(t));
//				in_huffman[m] = table_d_12[in_huffman_core-26] + extend_d;
//				adder = adder + 5 + 12;
//				extend_d = 0;
//			}
//			else if(in_huffman_core>=28 && in_huffman_core<=29)
//			{
//				for(t=0;t<13;t++)      //查看后13位扩展位
//				extend_d += ( window[adder+n+t] <<(t));
//				in_huffman[m] = table_d_13[in_huffman_core-28] + extend_d;
//				adder = adder + 5 + 13;
//				extend_d = 0;
//			}
//		}
//	}


	int byte_counter = 0;
	int bit_adder = 0;
	int old_adder = 0;
	uint8_t temp_char  = 0;

	bit_adder = 32;
	adder = 0;
	old_adder = 0;

    for(m=0;;m++)
    {
        bit_adder += (adder - old_adder);
        byte_counter = bit_adder / 8;
        adder = bit_adder % 8;
        old_adder = adder;

        //for(int j = 0; j < 6; j++)
        //{
        //    temp_char = data[byte_counter];
        //    for(int k = 0; k < 8; k++)  //在window中从第1位开始保存，不是第0位开始
        //    {
        //        window[k + 8 * j] = temp_char % 2;  //数组中数据从第一位地址开始保存
        //        temp_char = temp_char >> 1;
        //    }
		//
        //    byte_counter++;
        //    if(byte_counter >= lengthofdata)
        //        break;
        //}

//        rt_kprintf("byte_counter:%02x ", byte_counter);
//        if((byte_counter == 10) || ((byte_counter == 11)))
//        {
//            rt_kprintf("window  data:\n");
//            for(int i = 0; i < 48; i++)
//            {
//                rt_kprintf("%02x ", window[i]);
//            }
//            rt_kprintf("end window data.\n");
//        }


        in_huffman_core = 0;

        for(n=0;n<8;n++)      //查看前8位数据，查看数据是否为字符编码
        {
            in_huffman_core += ( window[adder+n] <<(7-n));
        }

        if(in_huffman_core >= 48 && in_huffman_core <= 191)
        {
            in_huffman[m] = in_huffman_core - 48;
            in_huffman_core = 0;
            adder = adder + 8;
            flag[m] = 0;
        }
        else if(in_huffman_core >= 192 && in_huffman_core <= 199)
        {
            if(in_huffman_core == 192)
            {
                for(t=0;t<4;t++)      //查看后4位扩展位
                    extend_L += ( window[adder+n+t] <<(t));  //     扩展位不需要逆位
                in_huffman[m] = 115 + extend_L;
                adder = adder + 8 + 4;
                flag[m] = 1;
                extend_L = 0;
            }
            else if(in_huffman_core>=193 && in_huffman_core<=196)
            {
                for(t=0;t<5;t++)      //查看后5位扩展位
                    extend_L += ( window[adder+n+t] <<(t));
                in_huffman[m] = table_L_5[in_huffman_core-193] + extend_L; //注意查找表对照
                adder = adder + 8 + 5;
                flag[m] = 1;
                extend_L = 0;
            }
            else if(in_huffman_core == 197)
            {
                in_huffman[m] = 258;
                adder = adder + 8;
                flag[m] = 1;
            }
        }
        else
        {
            in_huffman_core = 0;
            for(n=0;n<9;n++)      //查看前9位数据，查看数据是否为字符编码
                in_huffman_core += ( window[adder+n] <<(8-n));
            if(in_huffman_core>=400 && in_huffman_core<=511)
            {
                in_huffman[m] = 144 + in_huffman_core - 400;
                adder = adder + 9;
                flag[m] = 0;
            }
            else
            {
                in_huffman_core = 0;
                for(n=0;n<7;n++)      //查看前7位数据，查看数据是否为长度编码
                    in_huffman_core += ( window[adder+n] <<(6-n));

                if(in_huffman_core == 0)
                    break;

                if(in_huffman_core>0 && in_huffman_core<=23)
                {
                    if(in_huffman_core>=1 && in_huffman_core<= 8)
                    {
                        in_huffman[m] = in_huffman_core + 2;
                        adder = adder + 7;
                        flag[m] = 1;
                    }
                    if(in_huffman_core>=9 && in_huffman_core<=12)
                    {
                        in_huffman[m] = table_L_1[in_huffman_core-9][window[adder+n]];
                        adder = adder + 7 +1;
                        flag[m] = 1;
                    }
                    else if(in_huffman_core>=13 && in_huffman_core<=16)
                    {
                        for(t=0;t<2;t++)      //查看后2位扩展位
                            extend_L += ( window[adder+n+t] <<(t));
                        in_huffman[m] = table_L_2[in_huffman_core-13][extend_L];
                        adder = adder + 7 +2;
                        flag[m] = 1;
                        extend_L = 0;
                    }
                    else if(in_huffman_core>=17 && in_huffman_core<=20)
                    {
                        for(t=0;t<3;t++)      //查看后3位扩展位
                            extend_L += ( window[adder+n+t] <<(t));
                        in_huffman[m] = table_L_3[in_huffman_core-17][extend_L];
                        adder = adder + 7 +3;
                        flag[m] = 1;
                        extend_L = 0;
                    }
                    else if(in_huffman_core>=21 && in_huffman_core<=23)
                    {
                        for(t=0;t<4;t++)      //查看后4位扩展位
                            extend_L += ( window[adder+n+t] <<(t));
                        in_huffman[m] = table_L_4[in_huffman_core-21] + extend_L;
                        adder = adder + 7 + 4;
                        flag[m] = 1;
                        extend_L = 0;
                    }
                }
            }
        }
        if(flag[m]==1)    //如果解出来的第m个值是一个长度，即flag为1，下面需要进行对距离树进行解码
        {
            m = m+1;
            flag[m] = 0;
            in_huffman_core = 0;
            for(n=0;n<5;n++)      //查看前5位数据，此数据编码为距离编码
            {
                in_huffman_core += ( window[adder+n] <<(4-n));
            }
            if(in_huffman_core>=0 && in_huffman_core<=3)
            {
                in_huffman[m] = in_huffman_core + 1;
                adder = adder + 5;
            }
            else if(in_huffman_core>=4 && in_huffman_core<=5)
            {
                extend_d =  window[adder+5];    //查看后1位扩展位
                in_huffman[m] = table_d_1[in_huffman_core-4] + extend_d;
                adder = adder + 5 + 1;
                extend_d = 0;
            }
            else if(in_huffman_core>=6 && in_huffman_core<=7)
            {
                for(t=0;t<2;t++)      //查看后2位扩展位
                    extend_d += ( window[adder+n+t] <<(t));
                in_huffman[m] = table_d_2[in_huffman_core-6] + extend_d;
                adder = adder + 5 + 2;
                extend_d = 0;
            }
            else if(in_huffman_core>=8 && in_huffman_core<=9)
            {
                for(t=0;t<3;t++)      //查看后3位扩展位
                extend_d += ( window[adder+n+t] <<(t));
                in_huffman[m] = table_d_3[in_huffman_core-8] + extend_d;
                adder = adder + 5 + 3;
                extend_d = 0;
            }
            else if(in_huffman_core>=10 && in_huffman_core<=11)
            {
                for(t=0;t<4;t++)      //查看后4位扩展位
                extend_d += ( window[adder+n+t] <<(t));
                in_huffman[m] = table_d_4[in_huffman_core-10] + extend_d;
                adder = adder + 5 + 4;
                extend_d = 0;
            }
            else if(in_huffman_core>=12 && in_huffman_core<=13)
            {
                for(t=0;t<5;t++)      //查看后5位扩展位
                extend_d += ( window[adder+n+t] <<(t));
                in_huffman[m] = table_d_5[in_huffman_core-12] + extend_d;
                adder = adder + 5 + 5;
                extend_d = 0;
            }
            else if(in_huffman_core>=14 && in_huffman_core<=15)
            {
                for(t=0;t<6;t++)      //查看后6位扩展位
                extend_d += ( window[adder+n+t] <<(t));
                in_huffman[m] = table_d_6[in_huffman_core-14] + extend_d;
                adder = adder + 5 + 6;
                extend_d = 0;
            }
            else if(in_huffman_core>=16 && in_huffman_core<=17)
            {
                for(t=0;t<7;t++)      //查看后7位扩展位
                extend_d += ( window[adder+n+t] <<(t));
                in_huffman[m] = table_d_7[in_huffman_core-16] + extend_d;
                adder = adder + 5 + 7;
                extend_d = 0;
            }
            else if(in_huffman_core>=18 && in_huffman_core<=19)
            {
                for(t=0;t<8;t++)      //查看后8位扩展位
                extend_d += ( window[adder+n+t] <<(t));
                in_huffman[m] = table_d_8[in_huffman_core-18] + extend_d;
                adder = adder + 5 + 8;
                extend_d = 0;
            }
            else if(in_huffman_core>=20 && in_huffman_core<=21)
            {
                for(t=0;t<9;t++)      //查看后9位扩展位
                extend_d += ( window[adder+n+t] <<(t));
                in_huffman[m] = table_d_9[in_huffman_core-20] + extend_d;
                adder = adder + 5 + 9;
                extend_d = 0;
            }
            else if(in_huffman_core>=22 && in_huffman_core<=23)
            {
                for(t=0;t<10;t++)      //查看后10位扩展位
                extend_d += ( window[adder+n+t] <<(t));
                in_huffman[m] = table_d_10[in_huffman_core-22] + extend_d;
                adder = adder + 5 + 10;
                extend_d = 0;
            }
            else if(in_huffman_core>=24 && in_huffman_core<=25)
            {
                for(t=0;t<11;t++)      //查看后11位扩展位
                extend_d += ( window[adder+n+t] <<(t));
                in_huffman[m] = table_d_11[in_huffman_core-24] + extend_d;
                adder = adder + 5 + 11;
                extend_d = 0;
            }
            else if(in_huffman_core>=26 && in_huffman_core<=27)
            {
                for(t=0;t<12;t++)      //查看后12位扩展位
                extend_d += ( window[adder+n+t] <<(t));
                in_huffman[m] = table_d_12[in_huffman_core-26] + extend_d;
                adder = adder + 5 + 12;
                extend_d = 0;
            }
            else if(in_huffman_core>=28 && in_huffman_core<=29)
            {
                for(t=0;t<13;t++)      //查看后13位扩展位
                extend_d += ( window[adder+n+t] <<(t));
                in_huffman[m] = table_d_13[in_huffman_core-28] + extend_d;
                adder = adder + 5 + 13;
                extend_d = 0;
            }
        }
    }

	//LZ77解码核
	int adder_LZ77 = 0, length = 0, distance = 0;
	for(l = 0,adder_LZ77 = 0; l < m; l++)
	{
		if(flag[l]==0)
		{
			outputbuffer[adder_LZ77] = in_huffman[l];
			adder_LZ77 = adder_LZ77 + 1;
		}
		if(flag[l]==1)
		{
			length = in_huffman[l];
			distance = in_huffman[l+1];
			for(i = 0; i < length; i++)
			{
				outputbuffer[adder_LZ77] = outputbuffer[adder_LZ77-distance];
				adder_LZ77 = adder_LZ77 + 1;
			}
			l = l + 1;
		}
	}
	
//	gcFree(flag);
//	gcFree((uint8_t*)in_huffman);
	return adder_LZ77;
}
#else

inline uint32_t read_from_data(uint32_t data_32_l,uint32_t data_16_h,uint32_t offset)
{
	if(offset < 32)
		return ((data_32_l >> offset) + (data_16_h << (32 - offset)));
	else
		return (data_16_h >> (offset -32));
}


uint32_t length_cnt = 0;
uint32_t length_cnt_long = 0;

int decompression(unsigned char* data , const int lengthofdata, unsigned char* outputbuffer,uint8_t* flag,uint16_t* in_huffman)
{
	int adder, in_huffman_core, extend_L = 0, extend_d = 0;
	int m, n, t, l, i;
//	u8 window[131072];
	uint8_t window[48];
//	uint8_t flag[16384];
//	uint8_t* flag;
//	uint16_t in_huffman[16384];
//	uint16_t* in_huffman;
	uint8_t table_L_5[4] = {131,163,195,227};
	uint8_t table_L_1[4][2] = {{11,12},
						  {13,14},
						  {15,16},
						  {17,18}};
	uint8_t table_L_2[4][4] = {{19,20,21,22},
						  {23,24,25,26},
						  {27,28,29,30},
					      {31,32,33,34}};
	uint8_t table_L_3[4][8] = {{35,36,37,38,39,40,41,42},
						  {43,44,45,46,47,48,49,50},
						  {51,52,53,54,55,56,57,58},
						  {59,60,61,62,63,64,65,66}};
	uint8_t table_L_4[3] = {67,83,99};
	uint8_t table_d_1[2] = {5,7};
    uint16_t table_d[24] ={9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
	unsigned char bit_reverse_table[256] = {
    0x00, 0x80, 0x40, 0xC0, 0x20, 0xA0, 0x60, 0xE0,
    0x10, 0x90, 0x50, 0xD0, 0x30, 0xB0, 0x70, 0xF0,
    0x08, 0x88, 0x48, 0xC8, 0x28, 0xA8, 0x68, 0xE8,
    0x18, 0x98, 0x58, 0xD8, 0x38, 0xB8, 0x78, 0xF8,
    0x04, 0x84, 0x44, 0xC4, 0x24, 0xA4, 0x64, 0xE4,
    0x14, 0x94, 0x54, 0xD4, 0x34, 0xB4, 0x74, 0xF4,
    0x0C, 0x8C, 0x4C, 0xCC, 0x2C, 0xAC, 0x6C, 0xEC,
    0x1C, 0x9C, 0x5C, 0xDC, 0x3C, 0xBC, 0x7C, 0xFC,
    0x02, 0x82, 0x42, 0xC2, 0x22, 0xA2, 0x62, 0xE2,
    0x12, 0x92, 0x52, 0xD2, 0x32, 0xB2, 0x72, 0xF2,
    0x0A, 0x8A, 0x4A, 0xCA, 0x2A, 0xAA, 0x6A, 0xEA,
    0x1A, 0x9A, 0x5A, 0xDA, 0x3A, 0xBA, 0x7A, 0xFA,
    0x06, 0x86, 0x46, 0xC6, 0x26, 0xA6, 0x66, 0xE6,
    0x16, 0x96, 0x56, 0xD6, 0x36, 0xB6, 0x76, 0xF6,
    0x0E, 0x8E, 0x4E, 0xCE, 0x2E, 0xAE, 0x6E, 0xEE,
    0x1E, 0x9E, 0x5E, 0xDE, 0x3E, 0xBE, 0x7E, 0xFE,
    0x01, 0x81, 0x41, 0xC1, 0x21, 0xA1, 0x61, 0xE1,
    0x11, 0x91, 0x51, 0xD1, 0x31, 0xB1, 0x71, 0xF1,
    0x09, 0x89, 0x49, 0xC9, 0x29, 0xA9, 0x69, 0xE9,
    0x19, 0x99, 0x59, 0xD9, 0x39, 0xB9, 0x79, 0xF9,
    0x05, 0x85, 0x45, 0xC5, 0x25, 0xA5, 0x65, 0xE5,
    0x15, 0x95, 0x55, 0xD5, 0x35, 0xB5, 0x75, 0xF5,
    0x0D, 0x8D, 0x4D, 0xCD, 0x2D, 0xAD, 0x6D, 0xED,
    0x1D, 0x9D, 0x5D, 0xDD, 0x3D, 0xBD, 0x7D, 0xFD,
    0x03, 0x83, 0x43, 0xC3, 0x23, 0xA3, 0x63, 0xE3,
    0x13, 0x93, 0x53, 0xD3, 0x33, 0xB3, 0x73, 0xF3,
    0x0B, 0x8B, 0x4B, 0xCB, 0x2B, 0xAB, 0x6B, 0xEB,
    0x1B, 0x9B, 0x5B, 0xDB, 0x3B, 0xBB, 0x7B, 0xFB,
    0x07, 0x87, 0x47, 0xC7, 0x27, 0xA7, 0x67, 0xE7,
    0x17, 0x97, 0x57, 0xD7, 0x37, 0xB7, 0x77, 0xF7,
    0x0F, 0x8F, 0x4F, 0xCF, 0x2F, 0xAF, 0x6F, 0xEF,
    0x1F, 0x9F, 0x5F, 0xDF, 0x3F, 0xBF, 0x7F, 0xFF
};
//	rt_kprintf("decompression in data size:%08x.\n", lengthofdata);
//	rt_kprintf("decompression in data:\n");
//	for(int i = 0; i < 256; i++)
//	{
//	    rt_kprintf("0x%02x,", data[i]);
//	}
//	rt_kprintf("end in_huffman data.\n");

//	flag = (uint8_t*)gcMalloc(16384);   // buffer for flag.
	memset(flag, 0, 16384);

//	in_huffman = (uint16_t*)gcMalloc(16384 * 2);
	memset(in_huffman, 0, 16384 * 2);

	int byte_counter = 0;
	int bit_adder = 0;
	int old_adder = 0;
	uint8_t temp_char  = 0;
	int tickstart;
	int tickend;
	int t_cnt;

	bit_adder = 32;
	adder = 0;
	old_adder = 0;
    uint32_t data_32_l;
	uint32_t data_16_h;
	uint32_t data_32_rev_l = 0;
	uint32_t data_16_rev_h = 0;
    for(m=0;;m++)
    {
        bit_adder += (adder - old_adder);
        byte_counter = bit_adder / 8;
        adder = bit_adder % 8;
        old_adder = adder;

        for(int j = 0; j < 6; j++)
        {
            temp_char = data[byte_counter+j];
            for(int k = 0; k < 8; k++)  //在window中从第1位开始保存，不是第0位开始
            {
                window[k + 8 * j] = temp_char % 2;  //数组中数据从第一位地址开始保存
                temp_char = temp_char >> 1;
            }

            //byte_counter++;
            if(byte_counter >= lengthofdata)
                break;
        }
		data_16_rev_h = (bit_reverse_table[data[byte_counter]] << 8 ) + bit_reverse_table[data[byte_counter+1]];
		data_32_rev_l = (bit_reverse_table[data[byte_counter+2]] << 24 ) + (bit_reverse_table[data[byte_counter+3]] << 16 ) + (bit_reverse_table[data[byte_counter+4]] << 8) +bit_reverse_table[data[byte_counter+5]];
		//byte_counter = bit_adder / 8;
		data_32_l = data[byte_counter] | (data[byte_counter+1] << 8) | (data[byte_counter+2] << 16) | (data[byte_counter+3] << 24);
		data_16_h = data[byte_counter+4] | (data[byte_counter+5] << 8); 
		

//        rt_kprintf("byte_counter:%02x ", byte_counter);
//        if((byte_counter == 10) || ((byte_counter == 11)))
//        {
//            rt_kprintf("window  data:\n");
//            for(int i = 0; i < 48; i++)
//            {
//                rt_kprintf("%02x ", window[i]);
//            }
//            rt_kprintf("end window data.\n");
//        }


      
        in_huffman_core =   read_from_data(data_32_rev_l,data_16_rev_h,40-adder) & 255;
		//tickstart = HAL_GetTick();
        if(in_huffman_core >= 48 && in_huffman_core <= 191)
        {
            in_huffman[m] = in_huffman_core - 48;
            in_huffman_core = 0;
            adder = adder + 8;
            flag[m] = 0;
        }
        else if(in_huffman_core >= 192 && in_huffman_core <= 199)
        {
            if(in_huffman_core == 192)
            {
                //for(t=0;t<4;t++)      //查看后4位扩展位
                //    extend_L += ( window[adder+n+t] <<(t));  //     扩展位不需要逆位
					extend_L = read_from_data(data_32_l,data_16_h,adder+8) & 0xf;
				
                in_huffman[m] = 115 + extend_L;
                adder = adder + 8 + 4;
                flag[m] = 1;
                extend_L = 0;
            }
            else if(in_huffman_core>=193 && in_huffman_core<=196)
            {
                //for(t=0;t<5;t++)      //查看后5位扩展位
                //    extend_L += ( window[adder+n+t] <<(t));
				extend_L = read_from_data(data_32_l,data_16_h,adder+8) & 0x1f;
                in_huffman[m] = table_L_5[in_huffman_core-193] + extend_L; //注意查找表对照
                adder = adder + 8 + 5;
                flag[m] = 1;
                extend_L = 0;
            }
            else if(in_huffman_core == 197)
            {
                in_huffman[m] = 258;
                adder = adder + 8;
                flag[m] = 1;
            }
        }
        else
        {
            in_huffman_core = 0;
            //for(n=0;n<9;n++)      //查看前9位数据，查看数据是否为字符编码
            //    in_huffman_core += ( window[adder+n] <<(8-n));
			in_huffman_core =   read_from_data(data_32_rev_l,data_16_rev_h,39-adder) & 511;
            if(in_huffman_core>=400)// && in_huffman_core<=511)
            {
                in_huffman[m] = 144 + in_huffman_core - 400;
                adder = adder + 9;
                flag[m] = 0;
            }
            else
            {
                in_huffman_core = 0;
                //for(n=0;n<7;n++)      //查看前7位数据，查看数据是否为长度编码
                //    in_huffman_core += ( window[adder+n] <<(6-n));
                in_huffman_core =   read_from_data(data_32_rev_l,data_16_rev_h,41-adder) & 127;
                if(in_huffman_core == 0)
                    break;

                if(in_huffman_core>0 && in_huffman_core<=23)
                {
                    if(in_huffman_core<= 8)
                    {
                        in_huffman[m] = in_huffman_core + 2;
                        adder = adder + 7;
                        flag[m] = 1;
                    }
                    else if(in_huffman_core<=12)
                    {
                        //in_huffman[m] = table_L_1[in_huffman_core-9][window[adder+7]];
						in_huffman[m] = table_L_1[in_huffman_core-9][read_from_data(data_32_l,data_16_h,adder+7) & 0x1];
                        adder = adder + 7 +1;
                        flag[m] = 1;
                    }
                    else if(in_huffman_core<=16)
                    {
                        //for(t=0;t<2;t++)      //查看后2位扩展位
                        //    extend_L += ( window[adder+n+t] <<(t));
					    extend_L = read_from_data(data_32_l,data_16_h,adder+7) & 0x3;
                        in_huffman[m] = table_L_2[in_huffman_core-13][extend_L];
                        adder = adder + 7 +2;
                        flag[m] = 1;
                        extend_L = 0;
                    }
                    else if(in_huffman_core<=20)
                    {
                        //for(t=0;t<3;t++)      //查看后3位扩展位
                        //    extend_L += ( window[adder+n+t] <<(t));
						extend_L = read_from_data(data_32_l,data_16_h,adder+7) & 0x7;
                        in_huffman[m] = table_L_3[in_huffman_core-17][extend_L];
                        adder = adder + 7 +3;
                        flag[m] = 1;
                        extend_L = 0;
                    }
                    else if(in_huffman_core<=23)
                    {
                        //for(t=0;t<4;t++)      //查看后4位扩展位
                        //    extend_L += ( window[adder+n+t] <<(t));
						extend_L = read_from_data(data_32_l,data_16_h,adder+7) & 0xf;
                        in_huffman[m] = table_L_4[in_huffman_core-21] + extend_L;
                        adder = adder + 7 + 4;
                        flag[m] = 1;
                        extend_L = 0;
                    }
                }
            }
        }
		
		//tickend = HAL_GetTick();
		//t_cnt = tickend -tickstart;
		//huffman_cnt1 = huffman_cnt1 + t_cnt;
		
        if(flag[m]==1)    //如果解出来的第m个值是一个长度，即flag为1，下面需要进行对距离树进行解码
        {
			//tickstart = HAL_GetTick();
            m = m+1;
            flag[m] = 0;
            in_huffman_core = 0;
            //for(n=0;n<5;n++)      //查看前5位数据，此数据编码为距离编码
            //{
            //    in_huffman_core += ( window[adder+n] <<(4-n));
            //}
			in_huffman_core =   read_from_data(data_32_rev_l,data_16_rev_h,43-adder) & 31;
			int in_huffman_core_true = (in_huffman_core - 4) >> 1;
            if(in_huffman_core>=0 && in_huffman_core<=3)
            {
                in_huffman[m] = in_huffman_core + 1;
                adder = adder + 5;
            }
            else if(in_huffman_core>=4 && in_huffman_core<=5)
            {
                //extend_d =  window[adder+5];    //查看后1位扩展位
				extend_d =  read_from_data(data_32_l,data_16_h,adder+5) & 1;
                in_huffman[m] = table_d_1[in_huffman_core-4] + extend_d;
                adder = adder + 5 + 1;
                extend_d = 0;
            }
			else 
			{
				extend_d = read_from_data(data_32_l,data_16_h,adder+5) & ((1 << (in_huffman_core_true + 1)) - 1);
				in_huffman[m] = table_d[in_huffman_core-6] + extend_d;
				adder = adder + 5 + in_huffman_core_true + 1;
				
			}
		}
	}
	//tickstart = HAL_GetTick();
	//LZ77解码核
	int adder_LZ77 = 0, length = 0, distance = 0;
	for(l = 0,adder_LZ77 = 0; l < m; l++)
	{
		if(flag[l]==0)
		{
			outputbuffer[adder_LZ77] = in_huffman[l];
			adder_LZ77 = adder_LZ77 + 1;
		}
		else
		{
			length = in_huffman[l];
			distance = in_huffman[l+1];
//			for(i = 0; i < length; i++)
//			{
//				outputbuffer[adder_LZ77] = outputbuffer[adder_LZ77-distance];
//				adder_LZ77 = adder_LZ77 + 1;
//			}
//			if(length < 64)
				memcpy(&outputbuffer[adder_LZ77], &outputbuffer[adder_LZ77-distance], length);
			//else
			//{
			//	dma_memcpy(3, (uint32_t)(&outputbuffer[adder_LZ77-distance]), (uint32_t)(&outputbuffer[adder_LZ77]), length);
			//	dma_start(3);
			//	dma_wait_done(3);
///				memcpy(&outputbuffer[adder_LZ77], &outputbuffer[adder_LZ77-distance], length);
			//}
			
			//length_cnt = length_cnt + 1;
			//if(length > 200)
			//	length_cnt_long = length_cnt_long + 1;
			l = l + 1;
			adder_LZ77 = adder_LZ77 + length;
		}
	}
	
	//tickend = HAL_GetTick();
	//t_cnt = tickend -tickstart;
	//lz77_cnt = lz77_cnt + t_cnt;
	
//	gcFree(flag);
//	gcFree((uint8_t*)in_huffman);
	return adder_LZ77;
}
#endif

 void decompress_test(uint8_t* outBuffer, uint8_t* FilePtr, uint16_t FileSize)
{
	int src_data_adder;
	unsigned char check_1, check_2, check_3, check_4, check_done = 0;
	unsigned long compress_size = 0;
	unsigned long compress_type = 0;
	unsigned long compress_adder = 0;
	uint8_t* flag = (uint8_t*)gcMalloc(16384);   // buffer for flag.
	//memset(flag, 0, 16384);

    uint16_t* in_huffman = (uint16_t*)gcMalloc(16384 * 2);
	//memset(in_huffman, 0, 16384 * 2);
	
	uint8_t* src_buff = FilePtr;
	//uint8_t* src_data = (uint8_t*)gcMalloc(16*1024);
	
	FilePtr += 256*1024;
	
	for(uint32_t src_buff_i=0;;src_buff_i=src_buff_i+4)
	{
		
		//printf("src_buff_i:%d\n",src_buff_i);
		compress_size = src_buff[src_buff_i] + 1;
		compress_type = 0x0f&src_buff[src_buff_i+1];
		compress_adder = (src_buff[src_buff_i+3]<<12) + (src_buff[src_buff_i+2]<<4) + (src_buff[src_buff_i+1]>>4);
		
		if(((compress_size-1)==0)&&(compress_type==0)&&(compress_adder==0))
			break;
		
		
		if(compress_type == 0)	
		{
//			for(src_data_adder=4;src_data_adder<compress_size*1024;src_data_adder=src_data_adder+4)
//			{
//				if(src_data_adder==4)
//				{
//					check_1 = FilePtr[src_data_adder];
//					check_2 = FilePtr[src_data_adder+1];
//					check_3 = FilePtr[src_data_adder+2];
//					check_4 = FilePtr[src_data_adder+3];
//				}
//				else
//				{
//					check_1 = check_1^FilePtr[src_data_adder];
//					check_2 = check_2^FilePtr[src_data_adder+1];
//					check_3 = check_3^FilePtr[src_data_adder+2];
//					check_4 = check_4^FilePtr[src_data_adder+3];
//				}
//				if((check_1==FilePtr[src_data_adder+4])&&(check_2==FilePtr[src_data_adder+5])&&(check_3==FilePtr[src_data_adder+6])&&(check_4==FilePtr[src_data_adder+7]))
//				{
//					check_done = 1;
//					goto check_right;
//				}
//				else
//				{
//					check_done = 0;
//				}
//			}
//			if(check_done == 0)
//				return;
//
//			check_right:
//				if(check_done == 1)
//				{
					int delen = decompression(FilePtr, compress_size*1024, outBuffer,flag,in_huffman);
					outBuffer += delen;
//				}
		}
		else if(compress_type == 1)
		{
			memcpy(outBuffer, FilePtr, compress_size*1024);
			outBuffer += compress_size*1024;
		}
		
		FilePtr += compress_size*1024;
	
	}
	gcFree(flag);
	gcFree((uint8_t*)in_huffman);

}

void decompress_first256bytes(uint8_t* compressedData, uint8_t* outputBuffer) {

    uint8_t* actual_data = compressedData ;
    uint32_t compressed_size = 32;  // 假设输入包含头
    
    // 执行解压
    int decompressed_size = decompression(
        actual_data,       // 输入数据（跳过头）
        compressed_size,   // 输入长度
        data_buffer,          // 输出缓冲
        flag,              // 临时flag缓冲
        in_huffman         // 临时huffman缓冲
    );

    // 拷贝前64字节（或实际解压大小）
    memcpy(outputBuffer, data_buffer, 32);


}
void  decompress_entry(uint8_t* outBuffer, uint8_t* FilePtr,uint8_t *checklistPtr, unsigned int startaddr, unsigned int readsize,uint32_t lutsize)
{
	
	//int read_counter =  256*1024;
	int read_counter =  lutsize*1024;
	unsigned char check_1, check_2, check_3, check_4, check_done = 0;
	unsigned long compress_size = 0;
	unsigned long compress_type = 0;
	unsigned long compress_adder = 0;
//	uint8_t* flag = (uint8_t*)gcMalloc(16384);   // buffer for flag.
//    uint16_t* in_huffman = (uint16_t*)gcMalloc(16384 * 2);
//	unsigned char* data_buffer = (unsigned char*)gcMalloc(16384);
//	memset(flag, 0, 16384);
//	memset(in_huffman, 0, 16384*2);
//	memset(fileBuffer, 0, 1024*16);
//	memset(data_buffer, 0, 16384);
	
	//读取查找表
	uint8_t* src_buff;
	#ifndef CHIP_GC9002_NandFlash
		src_buff = FilePtr;
		
	#else
	csi_hal_internal_flash_take(0);
	csi_hal_extern_flash_read((uint32_t)FilePtr, lutsize*1024, checklistPtr);
	csi_hal_internal_flash_give(0);
	src_buff = checklistPtr;
	
	#endif
	
	//FilePtr += 256*1024;
	FilePtr += lutsize*1024;
	
	int offset = 0;
	for(uint32_t src_buff_i=0;;src_buff_i=src_buff_i+4)
	{
		
	    compress_size = src_buff[src_buff_i] + 1;
		compress_type = 0x0f&src_buff[src_buff_i+1];
		compress_adder = (src_buff[src_buff_i+3]<<12) + (src_buff[src_buff_i+2]<<4) + (src_buff[src_buff_i+1]>>4);
		
		read_counter = compress_size*1024;
		
		if(((compress_size-1)==0)&&(compress_type==0)&&(compress_adder==0))
			break;

		if((src_buff_i * 4 * 1024 )>= (startaddr + readsize))
		{
			break;
			
		}
		else if((src_buff_i + 4) * 4 * 1024 <= startaddr)
		{
			FilePtr += read_counter;
			continue;
		}
		else
		{
			uint8_t*data;
			uint32_t datalen = 0;
			
			uint8_t* tmpFilePtr;
			
			#ifndef CHIP_GC9002_NandFlash
			tmpFilePtr = FilePtr;
		
			#else
			csi_hal_internal_flash_take(0);
			csi_hal_extern_flash_read((uint32_t)FilePtr,read_counter,fileBuffer);
			csi_hal_internal_flash_give(0);
			tmpFilePtr = fileBuffer;
			#endif
			if(compress_type == 0)
			{
				
				datalen = decompression(tmpFilePtr,read_counter,data_buffer,flag,in_huffman);
				data = data_buffer;
			     
			}
			else if(compress_type == 1)
			{
				datalen = read_counter;
				data = tmpFilePtr;
				
			}
			
			//写入数据
			int copyLen = datalen;
			if(src_buff_i * 4 * 1024  <startaddr&&src_buff_i * 4 * 1024 +  datalen > startaddr)
			{
				data += (startaddr - src_buff_i * 4 * 1024);
				copyLen -= startaddr - src_buff_i * 4 * 1024;
			}
			if(src_buff_i * 4 * 1024 +  datalen <= startaddr + readsize)
			{
				memcpy(outBuffer, data,copyLen);
				outBuffer+= copyLen;
			}
			else {
				copyLen -= ((src_buff_i * 4 * 1024+  datalen)-(startaddr + readsize));
				memcpy(outBuffer, data,copyLen);
				outBuffer+= copyLen;
				
//				gcFree(flag);
//				gcFree((uint8_t*)in_huffman);
//				gcFree(data_buffer);
				return ;
			}

			   
		}
		FilePtr += read_counter;
	}
	return ;
//	gcFree(flag);
//	gcFree((uint8_t*)in_huffman);
//	gcFree(data_buffer);
}

void decompress_init()
{
	flag = (uint8_t*)gcMalloc(16384);   // buffer for flag.

    in_huffman = (uint16_t*)gcMalloc(16384 * 2);
	
	fileBuffer = (uint8_t*)gcMalloc(16*1024);
	
	data_buffer = (unsigned char*)gcMalloc(16384);
}


void  decompress_extern(uint8_t* outBuffer, uint32_t FilePtr,uint8_t *checklistPtr , unsigned int startaddr, unsigned int readsize,  uint32_t lutsize)
{
	
	//int read_counter =  256*1024;
	int read_counter =  lutsize*1024;
	unsigned char check_1, check_2, check_3, check_4, check_done = 0;
	unsigned long compress_size = 0;
	unsigned long compress_type = 0;
	unsigned long compress_adder = 0;
//	memset(flag, 0, 16384);
//	memset(in_huffman, 0, 16384*2);
//	memset(fileBuffer, 0, 16384);
//	memset(data_buffer, 0, 16384);
	
	
	uint8_t *src_buff =  checklistPtr;
	
	//FilePtr += 256*1024;
	FilePtr += lutsize*1024;
	
	int offset = 0;
	for(uint32_t src_buff_i=0;;src_buff_i=src_buff_i+4)
	{
	    compress_size = src_buff[src_buff_i] + 1;
		compress_type = 0x0f&src_buff[src_buff_i+1];
		compress_adder = (src_buff[src_buff_i+3]<<12) + (src_buff[src_buff_i+2]<<4) + (src_buff[src_buff_i+1]>>4);
		
		read_counter = compress_size*1024;
		
		if(((compress_size-1)==0)&&(compress_type==0)&&(compress_adder==0))
			break;

		if((src_buff_i * 4 * 1024 )>= (startaddr + readsize))
		{
			break;
			
		}
		else if((src_buff_i + 4) * 4 * 1024 <= startaddr)
		{
			FilePtr += read_counter;
			continue;
		}
		else
		{
			//printf("FilePtr: %x \n",FilePtr);
			//读取解压数据
			//spi_nand_read_fast(FilePtr, fileBuffer, read_counter);
			ExternalFlashRead_fast(FilePtr, fileBuffer, read_counter);
			uint8_t*data;
			uint32_t datalen = 0;
			
			if(compress_type == 0)
			{
				
				datalen = decompression(fileBuffer,read_counter,data_buffer,flag,in_huffman);
				data = data_buffer;
			     
			}
			else if(compress_type == 1)
			{
				datalen = read_counter;
				data = fileBuffer;
				
			}
			
			//写入数据
			int copyLen = datalen;
			if(src_buff_i * 4 * 1024  <startaddr&&src_buff_i * 4 * 1024 +  datalen > startaddr)
			{
				data += (startaddr - src_buff_i * 4 * 1024);
				copyLen -= startaddr - src_buff_i * 4 * 1024;
			}
			if(src_buff_i * 4 * 1024 +  datalen <= startaddr + readsize)
			{
				memcpy(outBuffer, data,copyLen);
				outBuffer+= copyLen;
			}
			else {
				copyLen -= ((src_buff_i * 4 * 1024+  datalen)-(startaddr + readsize));
				memcpy(outBuffer, data,copyLen);
				outBuffer+= copyLen;
				return ;
			}

			   
		}
		FilePtr += read_counter;
	}
	return ;
}

#endif