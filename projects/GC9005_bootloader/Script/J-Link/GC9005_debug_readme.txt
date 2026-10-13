为了实现无须改代码正常调试，需要做以下操作（适用于J-Link 7.50）：
1. 修改.\RT-ThreadStudio\repo\Extract\Debugger_Support_Packages\SEGGER\J-Link\v7.50目录下的JLinkDevices.xml文件：增加JLinkScriptFile字段，如下：

  <Device>
	<ChipInfo Vendor="SXW" Name="GC9005" Core="JLINK_CORE_RISC_V" WorkRAMAddr="0x00080000" WorkRAMSize="0x00008000" JLinkScriptFile="Devices/Thorsianway/GC9005_Bootloader.JLinkScript"/>
	<FlashBankInfo Name="QSPI Flash" BaseAddr="0x00088000" MaxSize="0xA0300000" Loader="Devices/Thorsianway/GC9005.elf" LoaderType="FLASH_ALGO_TYPE_OPEN" />
  </Device>
  将GC9005_Bootloader.JLinkScript放置到.\RT-ThreadStudio\repo\Extract\Debugger_Support_Packages\SEGGER\J-Link\v7.50a\Devices\Thorsianway目录下；
  
2. 硬件改动：需要将J-Link Reset Pin(15脚)引线到CPU Reset脚，确保J-Link可以正常复位CPU。注意： 因复位芯片MAX809S驱动能力强，而J-Link Reset驱动能力较弱，需要将开发板上复位按键附近用于上拉的R4去掉；

3. 因GC9005需要bootloader从Flash搬移代码到DDR中运行，故在搬移代码到DDR之前，不能在运行于DDR的代码处打断点（如main函数），否则会出错。
当前默认在startup_gc9005_bootloader.S:342处设置了断点，当运行完DDR及FLASH初始化函数后，即可随意设置用户断点。