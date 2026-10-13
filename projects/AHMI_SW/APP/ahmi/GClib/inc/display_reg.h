//#include <stdio.h>
////#include "cm0ikmcu.h"
////#include "CPU1_CMSDK_CM0.h"
//#if defined(CHIP_GC9002)
//#include "core_rv32.h"
//#endif
//
//typedef struct
//{
//    volatile uint32_t display_cntl          ; //reg0  0x0
//    volatile uint32_t interrupt_mask        ; //reg1  0x4
//    volatile uint32_t interrupt             ; //reg2  0x8
//    volatile uint32_t timing_param0         ; //reg3  0xc
//    volatile uint32_t timing_param1         ; //reg4  0x10
//    volatile uint32_t timing_param2         ; //reg5  0x14
//    volatile uint32_t timing_param3         ; //reg6  0x18
//    volatile uint32_t ccm_matrix_r          ; //reg7  0x1c
//    volatile uint32_t ccm_matrix_g          ; //reg8  0x20
//    volatile uint32_t ccm_matrix_b          ; //reg9  0x24
//    volatile uint32_t adjust_ram_param      ; //reg10 0x28
//    volatile uint32_t base_addr             ; //reg11 0x2c
//    volatile uint32_t total_byte_cnt        ; //reg12 0x30
//    volatile uint32_t row_update_area       ; //reg13 0x34
//    volatile uint32_t col_update_area       ; //reg14 0x38
//    volatile uint32_t reserved_r15          ; //reg15 0x3c
//    volatile uint32_t burst_length          ; //reg16 0x40
//    volatile uint32_t cmd_fifo_input        ; //reg17 0x44
//    volatile uint32_t data_fifo_output      ; //reg18 0x48
//    volatile uint32_t fifo_status           ; //reg19 0x4c
//    volatile uint32_t fifo_cntl             ; //reg20 0x50
//    volatile uint32_t tearing_int_interval  ; //reg21 0x54
//    volatile uint32_t set_rc_inst           ; //reg22 0x58
//    volatile uint32_t set_wqspi_inst        ; //reg23 0x5c
//    volatile uint32_t lcd_rst_cntl          ; //reg24 0x60
//    volatile uint32_t set_active_inst       ; //reg25 0x64
//    volatile uint32_t set_rqspi_inst        ; //reg26 0x68
//    volatile uint32_t rd_capture_dly        ; //reg27 0x6c
//    volatile uint32_t tearing_threshold     ; //reg28 0x70
//}DISP_REG_TYPE;
//
//#define    DISP_REG_BASE_ADDR    ((uint32_t)0x50006000)
//#define    DISPLAY    ((DISP_REG_TYPE*) DISP_REG_BASE_ADDR)
//
////display regs
//typedef struct
//{
//    uint32_t enable           ;
//    uint32_t invert_oclk      ;
//    uint32_t invert_hs        ;
//    uint32_t invert_vs        ;
//    uint32_t update_ram       ;
//    uint32_t fg_enable        ;
//    uint32_t dithering        ;
//    uint32_t input_color_mode ;
//    uint32_t output_color_mode;
//    uint32_t interface_type   ;
//    uint32_t running_type     ;
//    uint32_t tearing_en       ;
//    uint32_t update_en        ;
//    uint32_t clk_spi_div      ;
//    uint32_t invert_lcd_reset ;
//    uint32_t lcd_mv           ;
//}display_cntl_struct;
//
//#define INPUT_COLOR_MODE_RGBA8888 0
//#define INPUT_COLOR_MODE_RGB565   1
//#define INPUT_COLOR_MODE_Y8       4
//
//#define OUTPUT_COLOR_MODE_Y8 0
//#define OUTPUT_COLOR_MODE_Y4 1
//#define OUTPUT_COLOR_MODE_Y2 2
//#define OUTPUT_COLOR_MODE_Y1 3
//#define OUTPUT_COLOR_MODE_RGB565 4
//#define OUTPUT_COLOR_MODE_RGB666 5 //reserved
//#define OUTPUT_COLOR_MODE_RGB888 6
//
//#define INTERFACE_TYPE_SPI3 0
//#define INTERFACE_TYPE_SPI4 1
//#define INTERFACE_TYPE_QSPI 3
//#define INTERFACE_TYPE_8B   4
//#define INTERFACE_TYPE_24B  5
//
//#define RUNNING_TYPE_MA  0 //master active
//#define RUNNING_TYPE_MP  1 //master passive
//#define RUNNING_TYPE_SP  2 //slave passive
//#define RUNNING_TYPE_CFG 3 //configuration mode
//
//
//typedef struct
//{
//    uint32_t hpixels          ;
//    uint32_t hsyncpw          ;
//    uint32_t hfnprch          ;
//    uint32_t hbkprch          ;
//    uint32_t vlines           ;
//    uint32_t vsyncpw          ;
//    uint32_t vfnprch          ;
//    uint32_t vbkprch          ;
//
//}display_timing_param_struct;
//
////note : start and end is included for rendering
//typedef struct
//{
//    uint32_t start_row        ;
//    uint32_t end_row          ;
//    uint32_t start_col        ;
//    uint32_t end_col          ;
//
//}display_update_area_struct;
//
//typedef struct
//{
//    uint32_t set_row_inst  ;
//    uint32_t set_col_inst  ;
//    uint32_t set_ram_inst  ;
//    uint32_t inst_type_sel ;
//}set_rc_inst_struct;
//
//
//typedef struct
//{
//    uint32_t wr_cmd_inst  ;
//    uint32_t wr_color_inst  ;
//    uint32_t wr_4color_inst  ;
//    uint32_t wr_4p_inst ;
//}set_wqspi_inst_struct;
//
//typedef struct
//{
//    uint32_t hs_inst  ;
//    uint32_t vs_inst  ;
//    uint32_t qspi_cmd_type  ;
//    uint32_t qspi_color_type ;
//    uint32_t qspi_rd_type;
//
//}set_active_inst_struct;
//
//typedef struct
//{
//    uint32_t base_addr;
//    uint32_t total_byte_cnt;
//    uint32_t burst_length;
//}set_master_struct;
//
////function for setting display regs
//void initial_regs(
//    DISP_REG_TYPE* p_disp_reg,
//    display_cntl_struct* p_disp_cntl,
//    display_timing_param_struct* p_disp_timing_param,
//    display_update_area_struct* p_display_update_area
//    );
//
////function for setting display control regs
//void set_display_cntl( //set reg0
//    DISP_REG_TYPE* p_disp_reg,
//    display_cntl_struct* p_disp_cntl
//    );
//
//void set_display_timing_param( //set reg3-reg6
//    DISP_REG_TYPE* p_disp_reg,
//    display_timing_param_struct* p_disp_timing_param
//    );
//
//void set_display_update_area( //set reg3-reg6
//    DISP_REG_TYPE* p_disp_reg,
//    display_update_area_struct* p_display_update_area
//    );
//
//void transfer_lcd_init_cmd( //
//    DISP_REG_TYPE* p_disp_reg,
//    uint32_t* array,
//    uint32_t  num
//    );
//
//void transfer_lcd_one_cmd(
//    DISP_REG_TYPE* p_disp_reg,
//    uint32_t  cmd
//    );
//
//void transfer_lcd_read_cmd(
//    DISP_REG_TYPE* p_disp_reg,
//    uint32_t  regID,
//	uint32_t  read_byte
//    );
//
//void set_display_tearing_threshold(
//    DISP_REG_TYPE* p_disp_reg,
//    uint32_t  threshold
//    );
//
//void disp_delay(uint32_t num);
//
//void disp_reset(DISP_REG_TYPE* p_disp_reg); //reset screen
//void disp_set(DISP_REG_TYPE* p_disp_reg); //set reset pin as high
//
//void disp_set_master_regs(DISP_REG_TYPE* p_disp_reg, set_master_struct* p_set_master);
//
//void disp_set_wqspi_inst(
//    DISP_REG_TYPE* p_disp_reg,
//    uint32_t wr_4p_inst,
//    uint32_t wr_4color_inst,
//	uint32_t wr_color_inst,
//	uint32_t wr_cmd_inst);
//
//void disp_set_active_inst(
//    DISP_REG_TYPE* p_disp_reg,
//    uint32_t qspi_rd_type,
//    uint32_t qspi_color_type,
//    uint32_t qspi_cmd_type,
//	uint32_t vs_inst,
//	uint32_t hs_inst);
//
//void disp_set_rc_inst(
//    DISP_REG_TYPE* p_disp_reg,
//    uint32_t set_row_inst,
//    uint32_t set_col_inst,
//	uint32_t wr_ram_inst,
//	uint32_t inst_type_sel);
//
//#ifdef __cplusplus
//extern "C" {
//#endif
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
//                    );
//#ifdef __cplusplus
//}
//#endif
//
//
//
