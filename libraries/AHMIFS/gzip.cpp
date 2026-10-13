#include "string.h"
#include "zlib.h"
#include "ahmifsHeap.h"
#include "ahmifs.h"

uint32_t BlockSizeCompress = 0x4000;
uint32_t lBufferSizeCpr;
uint32_t lBufferSizeUncpr;
uint32_t lSizeCpr;
uint8_t* CprPtr;

#define min(a,b)            (((a) < (b)) ? (a) : (b))

extern void* ahmifsMalloc(size_t size);
extern void ahmifsFree(u8* ptr);

int compress_test(uint8_t* outBuffer, uint8_t* FilePtr)
{
    int i = 0;
	z_stream zcpr;
	int ret=Z_OK;
	long lOrigToDo = LogicChunkSize;
	long lOrigDone = 0;
	int step=0;
	uint32_t real_size_tmp = 0, real_size = 0, unit_count = 0, unit_remaineder = 0, test_counter_tmp, check_counter;
//	u8 window[LogicChunkSize * 2];
	uint8_t check_1, check_2, check_3, check_4;

	lBufferSizeCpr = LogicChunkSize + (LogicChunkSize/0x10) + 0x200;
	lBufferSizeUncpr = lBufferSizeCpr;

	CprPtr = (uint8_t*)ahmifsMalloc(lBufferSizeCpr + BlockSizeCompress);   // buffer file tobe compress
	ahmifs_memset(CprPtr,0,lBufferSizeCpr + BlockSizeCompress);

	ahmifs_memset(&zcpr,0,sizeof(z_stream));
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
	rt_kprintf("zcpr.total_out:%08x.\n", zcpr.total_out);

	real_size_tmp = ((8*lSizeCpr-19)/8)+1+8;
	rt_kprintf("real_size_tmp:%08x.\n", real_size_tmp);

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

	int n = 0, q = 0, acf_out_data = 0, adder_window = 0, t = 0, test_counter = 0;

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
	ahmifs_memset(outBuffer, 0, LogicChunkSize);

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

	ahmifsFree(CprPtr);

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

extern void rt_kprintf(const char *fmt, ...);

void decompression(unsigned char* data , const int lengthofdata, unsigned char* outputbuffer)
{
	int adder, in_huffman_core, extend_L = 0, extend_d = 0;
	int m, n, t, l, i;
//	u8 window[131072];
	u8 window[48];
//	u8 flag[16384];
	u8* flag;
//	u16 in_huffman[16384];
	u16* in_huffman;
	u8 table_L_5[4] = {131,163,195,227};
	u8 table_L_1[4][2] = {{11,12},
						  {13,14},
						  {15,16},
						  {17,18}};
	u8 table_L_2[4][4] = {{19,20,21,22},
						  {23,24,25,26},
						  {27,28,29,30},
					      {31,32,33,34}};
	u8 table_L_3[4][8] = {{35,36,37,38,39,40,41,42},
						  {43,44,45,46,47,48,49,50},
						  {51,52,53,54,55,56,57,58},
						  {59,60,61,62,63,64,65,66}};
	u8 table_L_4[3] = {67,83,99};
	u8 table_d_1[2] = {5,7};
	u8 table_d_2[2] = {9,13};
	u8 table_d_3[2] = {17,25};
	u8 table_d_4[2] = {33,49};
	u8 table_d_5[2] = {65,97};
	u8 table_d_6[2] = {129,193};
	u16 table_d_7[2] = {257,385};
	u16 table_d_8[2] = {513,769};
	u16 table_d_9[2] = {1025,1537};
	u16 table_d_10[2] = {2049,3073};
	u16 table_d_11[2] = {4097,6145};
	u16 table_d_12[2] = {8193,12289};
	u16 table_d_13[2] = {16385,24577};

//	rt_kprintf("decompression in data size:%08x.\n", lengthofdata);
//	rt_kprintf("decompression in data:\n");
//	for(int i = 0; i < 256; i++)
//	{
//	    rt_kprintf("0x%02x,", data[i]);
//	}
//	rt_kprintf("end in_huffman data.\n");

	flag = (uint8_t*)ahmifsMalloc(16384);   // buffer for flag.
	ahmifs_memset(flag, 0, 16384);

	in_huffman = (uint16_t*)ahmifsMalloc(16384 * 2);
	ahmifs_memset(in_huffman, 0, 16384 * 2);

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
	u8 temp_char  = 0;

	bit_adder = 32;
	adder = 0;
	old_adder = 0;

    for(m=0;;m++)
    {
        bit_adder += (adder - old_adder);
        byte_counter = bit_adder / 8;
        adder = bit_adder % 8;
        old_adder = adder;

        for(int j = 0; j < 6; j++)
        {
            temp_char = data[byte_counter];
            for(int k = 0; k < 8; k++)  //在window中从第1位开始保存，不是第0位开始
            {
                window[k + 8 * j] = temp_char % 2;  //数组中数据从第一位地址开始保存
                temp_char = temp_char >> 1;
            }

            byte_counter++;
            if(byte_counter >= lengthofdata)
                break;
        }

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

	ahmifsFree(flag);
	ahmifsFree((u8*)in_huffman);
}

void decompress_test(uint8_t* outBuffer, uint8_t* FilePtr, uint16_t FileSize)
{
	int src_data_adder;
	unsigned char check_1, check_2, check_3, check_4, check_done = 0;

	for(src_data_adder=4;src_data_adder<FileSize;src_data_adder=src_data_adder+4)
	{
		if(src_data_adder==4)
		{
			check_1 = FilePtr[src_data_adder];
			check_2 = FilePtr[src_data_adder+1];
			check_3 = FilePtr[src_data_adder+2];
			check_4 = FilePtr[src_data_adder+3];
		}
		else
		{
			check_1 = check_1^FilePtr[src_data_adder];
			check_2 = check_2^FilePtr[src_data_adder+1];
			check_3 = check_3^FilePtr[src_data_adder+2];
			check_4 = check_4^FilePtr[src_data_adder+3];
		}
		if((check_1==FilePtr[src_data_adder+4])&&(check_2==FilePtr[src_data_adder+5])&&(check_3==FilePtr[src_data_adder+6])&&(check_4==FilePtr[src_data_adder+7]))
		{
			check_done = 1;
			goto check_right;
		}
		else
		{
			check_done = 0;
		}
	}

	if(check_done == 0)
		return;

	check_right:
	if(check_done == 1)
	{
		decompression(FilePtr, FileSize, outBuffer);
	}
}
