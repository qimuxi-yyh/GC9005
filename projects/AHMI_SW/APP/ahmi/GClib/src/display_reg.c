//
//#include "gc90x_display.h"
////#include "gc90x_lvds.h"
//#include "display_reg.h"
////#include "CPU1_CMSDK_CM0.h"
////#include "core_cm0.h"
//
//extern uint16_t gDisplayWidth;
//extern uint16_t gDisplayHeight;
//
//void initial_regs(
//    DISP_REG_TYPE* p_disp_reg,
//    display_cntl_struct* p_disp_cntl,
//    display_timing_param_struct* p_disp_timing_param,
//    display_update_area_struct* p_display_update_area
//    )
//{
//    set_display_cntl(p_disp_reg, p_disp_cntl); //set reg0
//    set_display_timing_param(p_disp_reg, p_disp_timing_param);
//    set_display_update_area(p_disp_reg, p_display_update_area);
//    set_display_tearing_threshold(p_disp_reg, 0x500);
//}
//
//void set_display_cntl(
//    DISP_REG_TYPE* p_disp_reg,
//    display_cntl_struct* p_disp_cntl
//    )
//{
//    p_disp_reg->display_cntl =
//    (p_disp_cntl->enable                ) +
//    (p_disp_cntl->invert_oclk      << 1 ) +
//    (p_disp_cntl->invert_hs        << 2 ) +
//    (p_disp_cntl->invert_vs        << 3 ) +
//    (p_disp_cntl->update_ram       << 4 ) +
//    (p_disp_cntl->fg_enable        << 5 ) +
//    (p_disp_cntl->dithering        << 6 ) +
//    (p_disp_cntl->input_color_mode << 7 ) +
//    (p_disp_cntl->output_color_mode<< 10) +
//    (p_disp_cntl->interface_type   << 13) +
//    (p_disp_cntl->running_type     << 16) +
//    (p_disp_cntl->tearing_en       << 18) +
//    (p_disp_cntl->update_en        << 19) +
//    (p_disp_cntl->clk_spi_div      << 20) +
//    (p_disp_cntl->invert_lcd_reset << 24) +
//    (p_disp_cntl->lcd_mv           << 25);
//
//}
//
//void set_display_timing_param( //set reg3-reg6
//    DISP_REG_TYPE* p_disp_reg,
//    display_timing_param_struct* p_disp_timing_param
//    )
//{
//    p_disp_reg->timing_param0 = (p_disp_timing_param->hpixels << 16) +
//                                 p_disp_timing_param->hsyncpw;
//
//    p_disp_reg->timing_param1 = (p_disp_timing_param->hfnprch << 16) +
//                                 p_disp_timing_param->hbkprch;
//
//    p_disp_reg->timing_param2 = (p_disp_timing_param->vlines << 16) +
//                                 p_disp_timing_param->vsyncpw;
//
//    p_disp_reg->timing_param3 = (p_disp_timing_param->vfnprch << 16) +
//                                 p_disp_timing_param->vbkprch;
//}
//
//void set_display_update_area( //set reg3-reg6
//    DISP_REG_TYPE* p_disp_reg,
//    display_update_area_struct* p_disp_timing_param
//    )
//{
//    p_disp_reg->row_update_area = (p_disp_timing_param->end_row << 16) +
//                                 p_disp_timing_param->start_row;
//
//    p_disp_reg->col_update_area = (p_disp_timing_param->end_col << 16) +
//                                 p_disp_timing_param->start_col;
//
//}
//
//void transfer_lcd_init_cmd( //
//    DISP_REG_TYPE* p_disp_reg,
//    uint32_t* array,
//    uint32_t  num
//    )
//{
//    int i;
//	uint32_t array_data;
//    //int dcx;
//    for(i = 0; i < num; i++)
//    {
//		array_data = array[i];
//        p_disp_reg->cmd_fifo_input = array_data;
//    }
//}
//
//void transfer_lcd_one_cmd(
//    DISP_REG_TYPE* p_disp_reg,
//    uint32_t  cmd
//    )
//{
//    p_disp_reg->cmd_fifo_input = cmd;
//}
//
//void transfer_lcd_read_cmd(
//    DISP_REG_TYPE* p_disp_reg,
//    uint32_t  regID,
//	uint32_t  read_byte
//    )
//{
//    p_disp_reg->cmd_fifo_input = (read_byte << 12)+(1<<10)+regID;
//}
//
//void set_display_tearing_threshold(
//    DISP_REG_TYPE* p_disp_reg,
//    uint32_t  threshold
//    )
//{
//    p_disp_reg -> tearing_threshold = threshold;
//}
//
//void disp_delay(uint32_t num)
//{
//    uint32_t i;
//    for(i = 0; i < num; i++)
//    {
//        ;
//    }
//}
//
//void disp_reset(DISP_REG_TYPE* p_disp_reg) //reset screen
//{
//    p_disp_reg->lcd_rst_cntl = 0;//set reset pin as 0
//	//GPIO0_REG->p13 = 0x00000000;
//}
//
//
//void disp_set(DISP_REG_TYPE* p_disp_reg) //set reset pin as high
//{
//    p_disp_reg->lcd_rst_cntl = 1;//set reset pin as 1
//	//GPIO0_REG->p13 = 0x00000001;
//}
//
//void disp_set_master_regs(DISP_REG_TYPE* p_disp_reg, set_master_struct* p_set_master)
//{
//    p_disp_reg->base_addr      = p_set_master -> base_addr     ;
//    p_disp_reg->total_byte_cnt = p_set_master -> total_byte_cnt;
//    p_disp_reg->burst_length   = p_set_master -> burst_length  ;
//}
//
//void disp_set_wqspi_inst(DISP_REG_TYPE* p_disp_reg,
//    uint32_t wr_4p_inst,
//    uint32_t wr_4color_inst,
//	uint32_t wr_color_inst,
//	uint32_t wr_cmd_inst) //set wqspi instructions
//{
//	uint32_t wqspi_inst = (wr_cmd_inst & 0xff)
//	                            + ((wr_color_inst & 0xff) << 8)
//                                + ((wr_4color_inst & 0xff) << 16)
//                                + ((wr_4p_inst & 0xff) << 24);
//	p_disp_reg->set_wqspi_inst = wqspi_inst;
//}
//
//void disp_set_active_inst(DISP_REG_TYPE* p_disp_reg,
//    uint32_t qspi_rd_type,
//    uint32_t qspi_color_type,
//    uint32_t qspi_cmd_type,
//	uint32_t vs_inst,
//	uint32_t hs_inst) //set wqspi instructions
//{
//	uint32_t active_inst = (hs_inst & 0xff)
//	                            + ((vs_inst & 0xff) << 8)
//                                + ((qspi_cmd_type & 0x3) << 16)
//                                + ((qspi_color_type & 0x3) << 20)
//								+ ((qspi_rd_type & 0x3) << 24);
//	p_disp_reg->set_active_inst =   active_inst;
//}
//
//void disp_set_rc_inst(
//    DISP_REG_TYPE* p_disp_reg,
//    uint32_t set_row_inst,
//    uint32_t set_col_inst,
//	uint32_t wr_ram_inst,
//	uint32_t inst_type_sel)
//	{
//		uint32_t rc_inst = (set_row_inst & 0xff) +
//		                   ((set_col_inst & 0xff) << 8) +
//						   ((wr_ram_inst & 0xff) << 16 ) +
//						   ((inst_type_sel & 0xff) << 24);
//		p_disp_reg->set_rc_inst = rc_inst;
//	}
//
//uint32_t lcd_rd_data(
//    DISP_REG_TYPE* p_disp_reg)
//	{
//		return (uint32_t) (p_disp_reg->data_fifo_output) & 0xff;
//	}
//
//uint32_t lcd_data_fifo_empty(DISP_REG_TYPE* p_disp_reg)
//	{
//		uint32_t fifo_status = p_disp_reg->fifo_status;
//		if( (fifo_status & 0x10) == 0)
//			return (uint32_t) 0;
//		else
//			return (uint32_t) 1;
//	}
//
//void InitDisplayByBin(  uint32_t PolarityPara,
//						uint16_t Hpixels,
//                        uint16_t VLines,
//                        uint16_t HSyncPW,
//                        uint16_t VSyncPW,
//                        uint16_t HFnPrch,
//                        uint16_t VFnPrch,
//                        uint16_t HBkPrch,
//                        uint16_t VBkPrch,
//                        uint32_t VCOMutiply,
//                        uint32_t CLKINDevide,
//                        uint32_t PLLOutputDivide,
//                        uint32_t BaseAddr
//                    )
//{
//	display_cntl_struct s_disp_cntl;
//    display_timing_param_struct s_disp_timing_param;
//    display_update_area_struct s_disp_update_area;
//	set_master_struct s_set_master;
//	int i = 0;
//
//	s_disp_cntl.enable            = 1;
//	if(PolarityPara & 0x1)
//	{
//		s_disp_cntl.invert_oclk       = 1;
//	}else{
//		s_disp_cntl.invert_oclk       = 0;
//	}
//	if(PolarityPara & 0x2)
//	{
//		s_disp_cntl.invert_hs         = 1;
//	}else{
//		s_disp_cntl.invert_hs         = 0;
//	}
//	if(PolarityPara & 0x4)
//	{
//		s_disp_cntl.invert_vs         = 1;
//	}else{
//		s_disp_cntl.invert_vs         = 0;
//	}
//    s_disp_cntl.update_ram        = 1;
//    s_disp_cntl.fg_enable         = 1;
//    s_disp_cntl.dithering         = 1;
//    s_disp_cntl.input_color_mode  = INPUT_COLOR_MODE_RGB565; //rgba8888
//    s_disp_cntl.output_color_mode = OUTPUT_COLOR_MODE_RGB565; //rgb565
//    s_disp_cntl.interface_type    = INTERFACE_TYPE_24B;
//    s_disp_cntl.running_type      = RUNNING_TYPE_MA;
//    s_disp_cntl.tearing_en        = 0;
//    s_disp_cntl.update_en         = 1;
//    s_disp_cntl.clk_spi_div       = 0; //lowest clock
//    s_disp_cntl.invert_lcd_reset  = 0;
//    s_disp_cntl.lcd_mv            = 0;
//
//    s_disp_timing_param.hpixels   = Hpixels;
//    s_disp_timing_param.hsyncpw   = HSyncPW;
//    s_disp_timing_param.hfnprch   = HFnPrch;
//    s_disp_timing_param.hbkprch   = HBkPrch;
//    s_disp_timing_param.vlines    = VLines;
//    s_disp_timing_param.vsyncpw   = VSyncPW;
//    s_disp_timing_param.vfnprch   = VFnPrch;
//    s_disp_timing_param.vbkprch   = VBkPrch;
//
//	s_disp_update_area.start_row = 0;
//    s_disp_update_area.end_row   = Hpixels-1;
//    s_disp_update_area.start_col = 0;
//    s_disp_update_area.end_col   = VLines-1;
//	
//	s_set_master.base_addr      = BaseAddr; //hyper ram
//    s_set_master.total_byte_cnt = Hpixels*VLines*2;
//    s_set_master.burst_length   = 4; //one byte 8 pixels
//
//	disp_set_master_regs(DISPLAY, &s_set_master);
//
//	initial_regs(DISPLAY,
//                &s_disp_cntl,
//                &s_disp_timing_param,
//                &s_disp_update_area);
//	DISPLAY_ITConfig(DISPLAY_IT_PFDD, ENABLE);
//	for(i = 0; i < 20; i++)
//	{
//		*(uint32_t*)(0x4000a000 + 4*i) = 0x01010001;
//	}
////	GPIO0_REG->p0 = 0x01010001; //output
////	GPIO0_REG->p1 = 0x01010001; //output
////	GPIO0_REG->p2 = 0x01010001; //output
////	GPIO0_REG->p3 = 0x01010001; //output
////	GPIO0_REG->p4 = 0x01010001; //output
////	GPIO0_REG->p5 = 0x01010001; //inout
////	GPIO0_REG->p6 = 0x01010001; //inout
////	GPIO0_REG->p7 = 0x01010001; //inout
////	GPIO0_REG->p8 = 0x01010001; //inout
////	GPIO0_REG->p9 = 0x01010001; //inout
////	GPIO0_REG->p10 = 0x01010001; //inout
////	GPIO0_REG->p11 = 0x01010001; //inout
////	GPIO0_REG->p12 = 0x01010001; //inout
////	GPIO0_REG->p13 = 0x01010001; //inout
////	GPIO0_REG->p14 = 0x01010001; //inout
////	GPIO0_REG->p15 = 0x01010001; //input
////	GPIO0_REG->p16 = 0x01010001; //input
////	GPIO0_REG->p17 = 0x01010001; //input
////	GPIO0_REG->p18 = 0x01010001; //input
////	GPIO0_REG->p19 = 0x01010001; //input
//
////	uint32_t CLK_PolarityPara, HSYNC_PolarityPara, VSYNC_PolarityPara;
////    DISPLAY_InitTypeDef DISPLAY_InitStruct;
////
////    DISPLAY_Cmd(DISABLE);
////
////	DISPLAY_StructInit(&DISPLAY_InitStruct);
////	DISPLAY_Init(&DISPLAY_InitStruct);
////
////	DISPLAY_ITConfig(DISPLAY_IT_PFDD, ENABLE);
////	DISPLAY_ITConfig(DISPLAY_IT_PREF, ENABLE);
////	DISPLAY_ITConfig(DISPLAY_IT_SFDD, DISABLE);
////	DISPLAY_ITConfig(DISPLAY_IT_SREF, DISABLE);
////	DISPLAY_SetPriAddress(BaseAddr);
////
////    gDisplayWidth = Hpixels;
////	gDisplayHeight = VLines;
////    DISPLAY_SetPriParam(Hpixels, HSyncPW, HFnPrch, HBkPrch, VLines, VSyncPW, VFnPrch, VBkPrch);
////
////	if(PolarityPara & 0x1)
////	{
////		CLK_PolarityPara = PRI_CLK_INV;
////	}else{
////		CLK_PolarityPara = PRI_CLK_NINV;
////	}
////
////	if(PolarityPara & 0x2)
////	{
////		HSYNC_PolarityPara = PRI_HSYNC_POLAL;
////	}else{
////		HSYNC_PolarityPara = PRI_HSYNC_POLAH;
////	}
////
////	if(PolarityPara & 0x4)
////	{
////		VSYNC_PolarityPara = PRI_VSYNC_POLAL;
////	}else{
////		VSYNC_PolarityPara = PRI_VSYNC_POLAH;
////	}
////
////	DISPLAY_PriConfig(DISP_OUTPUT_PDLVDS, DISP_PRICOLOR24_MODE, DISP_PRISPWG_MODE, CLK_PolarityPara/*PRI_CLK_NINV*/, LVDS_PRIDATA_NINV, HSYNC_PolarityPara/*PRI_HSYNC_POLAH*/, VSYNC_PolarityPara/*PRI_VSYNC_POLAH*/, PRI_BL96);
////	DISPLAY_SetClock(VCOMutiply, CLKINDevide, PLLOutputDivide);
////    DISPLAY_PLLCmd(ENABLE);
////	DISPLAY_Cmd(ENABLE);
//}
